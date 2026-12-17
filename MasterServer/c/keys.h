// The keys the game servers (and anything else that talks to the master) prove
// themselves with. Each is 32 random bytes shown once when it is made; only its
// SHA-256 is kept, in KEYS_FILE (mode 0600). A key can read, or read and write,
// or be a "test" key: for test sites that other people run (only test logins,
// nothing is ever written).
// Every function is safe to call from any thread.

#pragma once

#include <cJSON.h>
#include <stddef.h>

enum ms_scope
{
    ms_scope_none = 0,
    ms_scope_read = 1,
    ms_scope_write = 2, // includes reading
    ms_scope_test = 3   // test servers: see api.c and games.c
};

#define MS_KEY_ID_SIZE 13
#define MS_KEY_SECRET_SIZE 64
// "SEEKER": up to 16 letters and digits, always upper case (with the 0 at the end)
#define MS_KEY_PREFIX_SIZE 17

// A test key may carry a table prefix. With one, its holder is a separate instance of a game: it
// reads the accounts like any test site, but its saves, backups, progress and leaderboards are
// kept in tables of its own, PREFIX_saves and so on (db.h, ms_db_view), and it may write there.
// 1 = `p` is a prefix (letters and digits, 1-16, starting with a letter); `out` gets it in upper case
int ms_prefix_normalize(char const *p, char out[MS_KEY_PREFIX_SIZE]);

// reads the file; a missing file is an empty list. -1 = the file is unreadable
int ms_keys_load(char const *path);
// the scope of a key, ms_scope_none if unknown or revoked. `id` may be NULL
enum ms_scope ms_keys_check(char const *secret, char id[MS_KEY_ID_SIZE]);
// the same, and the table prefix of the key ("" = none). `id` and `prefix` may be NULL
enum ms_scope ms_keys_check_ex(char const *secret, char id[MS_KEY_ID_SIZE],
                               char prefix[MS_KEY_PREFIX_SIZE]);
// the prefix of a key that is in use, by id: "" if it has none or is unknown or revoked
void ms_keys_prefix_of(char const *id, char prefix[MS_KEY_PREFIX_SIZE]);
// every prefix of a key that is not revoked, each once. Returns how many
int ms_keys_prefixes(char out[][MS_KEY_PREFIX_SIZE], int max);
int ms_keys_revoked(char const *id);
// `secret` gets the key, the only time it exists in the clear. 0 = made
// `prefix` ("" = none, only a test key may have one) must already be normalised
int ms_keys_create(char const *name, enum ms_scope scope, char const *prefix,
                   char secret[MS_KEY_SECRET_SIZE]);
// 0 = changed (a test key only; "" takes it away), -1 = unknown or not allowed
int ms_keys_set_prefix(char const *id, char const *prefix);
int ms_keys_revoke(char const *id);
// [{id, name, type, prefix, created, last_used, revoked}], no secrets and no hashes
cJSON *ms_keys_list();
