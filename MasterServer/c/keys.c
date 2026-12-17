#include "keys.h"

#include <ctype.h>
#include <fcntl.h>
#include <pthread.h>
#include <sodium.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "util.h"

#define MAX_KEYS 64

struct key
{
    char id[MS_KEY_ID_SIZE];
    char name[48];
    char hash[crypto_hash_sha256_BYTES * 2 + 1];
    enum ms_scope scope;
    char prefix[MS_KEY_PREFIX_SIZE]; // "" = none
    long long created, last_used;
    int revoked;
};

static struct key keys[MAX_KEYS];
static int key_count;
static char file[512];
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

static void hash_of(char const *secret, char out[crypto_hash_sha256_BYTES * 2 + 1])
{
    unsigned char h[crypto_hash_sha256_BYTES];
    crypto_hash_sha256(h, (unsigned char const *)secret, strlen(secret));
    sodium_bin2hex(out, crypto_hash_sha256_BYTES * 2 + 1, h, sizeof h);
}

static cJSON *key_json(struct key const *k, int with_hash)
{
    cJSON *o = cJSON_CreateObject();
    cJSON_AddStringToObject(o, "id", k->id);
    cJSON_AddStringToObject(o, "name", k->name);
    cJSON_AddStringToObject(o, "type",
                            k->scope == ms_scope_write  ? "write"
                            : k->scope == ms_scope_test ? "test"
                                                        : "read");
    cJSON_AddStringToObject(o, "prefix", k->prefix);
    cJSON_AddNumberToObject(o, "created", (double)k->created);
    cJSON_AddNumberToObject(o, "last_used", (double)k->last_used);
    cJSON_AddBoolToObject(o, "revoked", k->revoked);
    if (with_hash)
        cJSON_AddStringToObject(o, "hash", k->hash);
    return o;
}

// call with the lock held. Written to a new file and renamed over the old one
static int save()
{
    cJSON *a = cJSON_CreateArray();
    for (int i = 0; i < key_count; ++i)
        cJSON_AddItemToArray(a, key_json(&keys[i], 1));
    char *text = cJSON_Print(a);
    cJSON_Delete(a);
    if (text == NULL)
        return -1;
    char tmp[520];
    snprintf(tmp, sizeof tmp, "%s.new", file);
    int fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    int ok = fd >= 0 && write(fd, text, strlen(text)) == (ssize_t)strlen(text) &&
             fsync(fd) == 0;
    if (fd >= 0)
        close(fd);
    free(text);
    if (!ok || rename(tmp, file) != 0)
    {
        ms_log("keys", "could not write %s", file);
        return -1;
    }
    return 0;
}

int ms_keys_load(char const *path)
{
    pthread_mutex_lock(&lock);
    ms_strlcpy(file, path, sizeof file);
    key_count = 0;
    FILE *f = fopen(file, "r");
    if (f == NULL)
    {
        pthread_mutex_unlock(&lock);
        return 0;
    }
    static char text[64 * 1024];
    size_t n = fread(text, 1, sizeof text - 1, f);
    fclose(f);
    text[n] = 0;
    cJSON *a = cJSON_Parse(text);
    if (!cJSON_IsArray(a))
    {
        cJSON_Delete(a);
        pthread_mutex_unlock(&lock);
        return -1;
    }
    cJSON *o;
    cJSON_ArrayForEach(o, a)
    {
        char const *id = cJSON_GetStringValue(cJSON_GetObjectItem(o, "id"));
        char const *name = cJSON_GetStringValue(cJSON_GetObjectItem(o, "name"));
        char const *type = cJSON_GetStringValue(cJSON_GetObjectItem(o, "type"));
        char const *hash = cJSON_GetStringValue(cJSON_GetObjectItem(o, "hash"));
        if (key_count >= MAX_KEYS || !id || !name || !type || !hash)
            continue;
        struct key *k = &keys[key_count++];
        memset(k, 0, sizeof *k);
        ms_strlcpy(k->id, id, sizeof k->id);
        ms_strlcpy(k->name, name, sizeof k->name);
        ms_strlcpy(k->hash, hash, sizeof k->hash);
        k->scope = strcmp(type, "write") == 0  ? ms_scope_write
                   : strcmp(type, "test") == 0 ? ms_scope_test
                                               : ms_scope_read;
        // (a file from before the prefixes has none; one that is not valid is dropped)
        char const *prefix = cJSON_GetStringValue(cJSON_GetObjectItem(o, "prefix"));
        if (k->scope == ms_scope_test && prefix != NULL)
            if (!ms_prefix_normalize(prefix, k->prefix))
                k->prefix[0] = 0;
        cJSON *v = cJSON_GetObjectItem(o, "created");
        k->created = v ? (long long)v->valuedouble : 0;
        v = cJSON_GetObjectItem(o, "last_used");
        k->last_used = v ? (long long)v->valuedouble : 0;
        k->revoked = cJSON_IsTrue(cJSON_GetObjectItem(o, "revoked"));
    }
    cJSON_Delete(a);
    pthread_mutex_unlock(&lock);
    return 0;
}

enum ms_scope ms_keys_check(char const *secret, char id[MS_KEY_ID_SIZE])
{
    return ms_keys_check_ex(secret, id, NULL);
}

enum ms_scope ms_keys_check_ex(char const *secret, char id[MS_KEY_ID_SIZE],
                               char prefix[MS_KEY_PREFIX_SIZE])
{
    if (id != NULL)
        id[0] = 0;
    if (prefix != NULL)
        prefix[0] = 0;
    if (secret == NULL || strncmp(secret, "rys_", 4) != 0 || strlen(secret) < 40)
        return ms_scope_none;
    char hash[crypto_hash_sha256_BYTES * 2 + 1];
    hash_of(secret, hash);
    enum ms_scope scope = ms_scope_none;
    pthread_mutex_lock(&lock);
    for (int i = 0; i < key_count; ++i)
        if (!keys[i].revoked && ms_ct_str_equal(hash, keys[i].hash))
        {
            scope = keys[i].scope;
            // (written with the next change of the list, not on every request)
            keys[i].last_used = (long long)ms_now();
            if (id != NULL)
                ms_strlcpy(id, keys[i].id, MS_KEY_ID_SIZE);
            if (prefix != NULL)
                ms_strlcpy(prefix, keys[i].prefix, MS_KEY_PREFIX_SIZE);
            break;
        }
    pthread_mutex_unlock(&lock);
    return scope;
}

int ms_keys_revoked(char const *id)
{
    int revoked = 1;
    pthread_mutex_lock(&lock);
    for (int i = 0; i < key_count; ++i)
        if (strcmp(keys[i].id, id) == 0)
            revoked = keys[i].revoked;
    pthread_mutex_unlock(&lock);
    return revoked;
}

int ms_prefix_normalize(char const *p, char out[MS_KEY_PREFIX_SIZE])
{
    out[0] = 0;
    if (p == NULL || !isalpha((unsigned char)p[0]))
        return 0;
    size_t n = 0;
    for (; p[n]; ++n)
        if (n >= MS_KEY_PREFIX_SIZE - 1 || !isalnum((unsigned char)p[n]))
            return 0;
    for (size_t i = 0; i < n; ++i)
        out[i] = (char)toupper((unsigned char)p[i]);
    out[n] = 0;
    return 1;
}

void ms_keys_prefix_of(char const *id, char prefix[MS_KEY_PREFIX_SIZE])
{
    prefix[0] = 0;
    pthread_mutex_lock(&lock);
    for (int i = 0; i < key_count; ++i)
        if (!keys[i].revoked && strcmp(keys[i].id, id) == 0)
            ms_strlcpy(prefix, keys[i].prefix, MS_KEY_PREFIX_SIZE);
    pthread_mutex_unlock(&lock);
}

int ms_keys_prefixes(char out[][MS_KEY_PREFIX_SIZE], int max)
{
    int n = 0;
    pthread_mutex_lock(&lock);
    for (int i = 0; i < key_count; ++i)
    {
        if (keys[i].revoked || keys[i].prefix[0] == 0)
            continue;
        int seen = 0;
        for (int j = 0; j < n; ++j)
            seen |= strcmp(out[j], keys[i].prefix) == 0;
        if (!seen && n < max)
            ms_strlcpy(out[n++], keys[i].prefix, MS_KEY_PREFIX_SIZE);
    }
    pthread_mutex_unlock(&lock);
    return n;
}

int ms_keys_create(char const *name, enum ms_scope scope, char const *prefix,
                   char secret[MS_KEY_SECRET_SIZE])
{
    if (prefix == NULL)
        prefix = "";
    if (prefix[0] != 0 && scope != ms_scope_test)
        return -1;
    unsigned char raw[32], idraw[6];
    randombytes_buf(raw, sizeof raw);
    randombytes_buf(idraw, sizeof idraw);
    char hex[sizeof raw * 2 + 1];
    sodium_bin2hex(hex, sizeof hex, raw, sizeof raw);
    // (the letter only tells the holder what the key is; the list decides)
    snprintf(secret, MS_KEY_SECRET_SIZE, "rys_%c_%.52s",
             scope == ms_scope_write  ? 'w'
             : scope == ms_scope_test ? 't'
                                      : 'r',
             hex);
    pthread_mutex_lock(&lock);
    int rc = -1;
    // the places of revoked keys are used again when the list is full
    int at = key_count;
    for (int i = 0; at >= MAX_KEYS && i < key_count; ++i)
        if (keys[i].revoked)
            at = i;
    if (at < MAX_KEYS)
    {
        struct key *k = &keys[at];
        memset(k, 0, sizeof *k);
        sodium_bin2hex(k->id, sizeof k->id, idraw, sizeof idraw);
        ms_strlcpy(k->name, name, sizeof k->name);
        hash_of(secret, k->hash);
        k->scope = scope;
        ms_strlcpy(k->prefix, prefix, sizeof k->prefix);
        k->created = (long long)ms_now();
        if (at == key_count)
            ++key_count;
        rc = save();
    }
    pthread_mutex_unlock(&lock);
    sodium_memzero(raw, sizeof raw);
    sodium_memzero(hex, sizeof hex);
    return rc;
}

int ms_keys_set_prefix(char const *id, char const *prefix)
{
    int rc = -1;
    pthread_mutex_lock(&lock);
    for (int i = 0; i < key_count; ++i)
        if (!keys[i].revoked && strcmp(keys[i].id, id) == 0 &&
            keys[i].scope == ms_scope_test)
        {
            ms_strlcpy(keys[i].prefix, prefix, sizeof keys[i].prefix);
            rc = save();
        }
    pthread_mutex_unlock(&lock);
    return rc;
}

int ms_keys_revoke(char const *id)
{
    int rc = -1;
    pthread_mutex_lock(&lock);
    for (int i = 0; i < key_count; ++i)
        if (strcmp(keys[i].id, id) == 0)
        {
            keys[i].revoked = 1;
            rc = save();
        }
    pthread_mutex_unlock(&lock);
    return rc;
}

cJSON *ms_keys_list()
{
    cJSON *a = cJSON_CreateArray();
    pthread_mutex_lock(&lock);
    for (int i = 0; i < key_count; ++i)
        cJSON_AddItemToArray(a, key_json(&keys[i], 0));
    pthread_mutex_unlock(&lock);
    return a;
}
