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

// reads the file; a missing file is an empty list. -1 = the file is unreadable
int ms_keys_load(char const *path);
// the scope of a key, ms_scope_none if unknown or revoked. `id` may be NULL
enum ms_scope ms_keys_check(char const *secret, char id[MS_KEY_ID_SIZE]);
int ms_keys_revoked(char const *id);
// `secret` gets the key, the only time it exists in the clear. 0 = made
int ms_keys_create(char const *name, enum ms_scope scope,
                   char secret[MS_KEY_SECRET_SIZE]);
int ms_keys_revoke(char const *id);
// [{id, name, type, created, last_used, revoked}], no secrets and no hashes
cJSON *ms_keys_list();
