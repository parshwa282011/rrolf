// Copyright (C) 2024  Paul Johnson

// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Affero General Public License as
// published by the Free Software Foundation, either version 3 of the
// License, or (at your option) any later version.

// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Affero General Public License for more details.

// You should have received a copy of the GNU Affero General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include <stdint.h>

#include "util.h"

// Storage interface. Every backend implements `struct ms_db` and is selected
// in ms_db_open() with a switch on MS_CONFIG.db_type, so another engine is one
// new file plus one `case`. All functions are blocking and thread safe (each
// backend owns its connection pool). Sections: accounts, rysteria, gardn,
// leaderboards.

#define MS_DB_OK 0
#define MS_DB_NOT_FOUND 1
#define MS_DB_CONFLICT_USERNAME 2
#define MS_DB_CONFLICT_EMAIL 3
#define MS_DB_CONFLICT_LINK 4
#define MS_DB_ERROR (-1)

#define MS_PW_HASH_SIZE 128
#define MS_GARDN_MAX_SAVES 100
#define MS_NICKNAME_SIZE 32
#define MS_PROVIDER_SIZE 16
#define MS_TAG_SIZE 16 // with the 0 at the end: the 'role' of the game servers is 16 too

struct ms_db_account
{
    char uuid[MS_UUID_SIZE];
    char username[65];
    char email[256]; // "" when the account has none (social signups)
    int email_verified;
    char pw_hash[MS_PW_HASH_SIZE]; // libsodium argon2id string
    uint8_t token_key[32];
    int is_dev;
    // A name the account carries in the games ("Spider", "Supporter"), shown beside the
    // player and, for some, changing how their flower looks (Shared/Tags.h). "" when the
    // account has none, which is also what every account made before the tag existed reads as
    char tag[MS_TAG_SIZE];
    int64_t created_at;
    int64_t last_login_at;
};

struct ms_db_link
{
    char provider[MS_PROVIDER_SIZE]; // discord | google | apple
    char provider_user_id[64];
    char provider_email[256];
    char display_name[128];
    int64_t linked_at;
    // Apple only: the refresh token, sealed with the master's secret, kept so that it can
    // be revoked when the account is deleted (Apple requires that). "" otherwise
    char token[400];
};

// Maps are stored exactly as the old node master did: json objects keyed by
// "id:rarity". Fields are malloc'd json text ("{}" when empty).
struct ms_db_parteria
{
    double xp;
    // checkpoints of the three saved biomes (hell creek, pvp, garden), one byte
    // each: cp0 | cp1 << 8 | cp2 << 16
    int checkpoint;
    int64_t pvp_points;
    char *petals;
    char *failed_crafts;
    char *mob_kills;
    char *loadout; // json object "slot" -> [id, rarity]
    char nickname[MS_NICKNAME_SIZE];
};

// One player's progress in a batch (parteria_put_many)
struct ms_db_parteria_row
{
    char uuid[MS_UUID_SIZE];
    struct ms_db_parteria const *v;
};

struct ms_db_gsave
{
    char save_id[40];
    uint32_t score;
    char *loadout; // malloc'd json array
    int64_t created_at;
};

// One signed-in player of the gardn server as it last reported them
// (gardn.crash_backups): what they would get back if the server died now.
struct ms_db_backup
{
    char uuid[MS_UUID_SIZE];
    uint32_t score;
    char *loadout; // malloc'd json array (NULL in what gardn_backup_restore returns)
};

// how often a petal id is in the loadouts of the gardn saves (stats page)
struct ms_db_petal_stat
{
    int id;
    int64_t copies; // slots holding it, in all saves
    int64_t saves;  // saves holding it at least once
};

struct ms_db_lb_entry
{
    char uuid[MS_UUID_SIZE];
    double score;
    char *extra; // malloc'd json
};

// how lb_apply combines the new value with what the board holds
enum ms_lb_mode
{
    ms_lb_set, // exactly this value; 0 or less takes the player off the board
    ms_lb_max, // the larger of the two
    ms_lb_add  // adds to it
};

// who an account is, for walking through all of them
// One change of a leaderboard in a batch (lb_apply_many): what lb_apply takes
struct ms_db_lb_op
{
    char board[48];
    char uuid[MS_UUID_SIZE];
    double value;
    enum ms_lb_mode mode;
    char extra_json[200]; // {"name": ...}
};

struct ms_db_account_ref
{
    char uuid[MS_UUID_SIZE];
    char username[65];
    int is_dev;
};

enum ms_db_account_key
{
    ms_db_by_uuid,
    ms_db_by_username, // a = lowercased username
    ms_db_by_email,    // a = lowercased email
    ms_db_by_link      // a = provider, b = provider user id
};

struct ms_db
{
    char const *name;
    void *ctx;
    char prefix[17]; // "" = the main database, else the table prefix of this view

    // MS_DB_OK, MS_DB_CONFLICT_USERNAME, MS_DB_CONFLICT_EMAIL, MS_DB_ERROR
    int (*account_create)(struct ms_db *, struct ms_db_account const *);
    // MS_DB_OK, MS_DB_NOT_FOUND, MS_DB_ERROR
    int (*account_get)(struct ms_db *, enum ms_db_account_key, char const *a,
                       char const *b, struct ms_db_account *out);
    int (*account_set_credentials)(struct ms_db *, char const *uuid,
                                   char const *pw_hash,
                                   uint8_t const token_key[32]);
    // MS_DB_OK, MS_DB_CONFLICT_USERNAME (taken, case-insensitive), MS_DB_ERROR
    int (*account_set_username)(struct ms_db *, char const *uuid,
                                char const *username);
    int (*account_set_last_login)(struct ms_db *, char const *uuid,
                                  int64_t when);
    // the account's email address has been proven (a code typed back)
    int (*account_set_email_verified)(struct ms_db *, char const *uuid);
    // another address, not verified yet. MS_DB_OK, MS_DB_CONFLICT_EMAIL, MS_DB_ERROR
    int (*account_set_email)(struct ms_db *, char const *uuid,
                             char const *email);

    // MS_DB_OK, MS_DB_CONFLICT_LINK (provider id belongs to another uuid)
    int (*link_put)(struct ms_db *, char const *uuid,
                    struct ms_db_link const *);
    int (*link_delete)(struct ms_db *, char const *uuid, char const *provider);
    // Removes the account and everything of it: logins, links, progress, gardn
    // saves, leaderboard entries. MS_DB_OK (also when it was already gone), MS_DB_ERROR
    int (*account_delete)(struct ms_db *, char const *uuid);
    // returns the number of links written to out, or MS_DB_ERROR
    int (*links_get)(struct ms_db *, char const *uuid, struct ms_db_link *out,
                     int max);

    int (*parteria_get)(struct ms_db *, char const *uuid,
                        struct ms_db_parteria *out);
    int (*parteria_put)(struct ms_db *, char const *uuid,
                        struct ms_db_parteria const *);
    // The progress of several players in ONE request to the database (one
    // statement on PostgreSQL). All or nothing. MS_DB_OK, MS_DB_ERROR
    int (*parteria_put_many)(struct ms_db *, struct ms_db_parteria_row const *rows,
                             int count);

    int (*gardn_list)(struct ms_db *, char const *uuid, struct ms_db_gsave *out,
                      int max);
    // idempotent: upserts by save_id, then deletes `remove`, then trims to
    // MS_GARDN_MAX_SAVES (oldest first)
    int (*gardn_apply)(struct ms_db *, char const *uuid,
                       struct ms_db_gsave const *add, int add_count,
                       char const (*remove)[40], int remove_count);

    // Removes ONE save and hands it back, in one step (a save can only be
    // restored once, however many servers ask). MS_DB_OK (*out is filled, its
    // loadout is malloc'd), MS_DB_NOT_FOUND, MS_DB_ERROR
    int (*gardn_take)(struct ms_db *, char const *uuid, char const *save_id,
                      struct ms_db_gsave *out);

    // Crash backups. The gardn server reports every signed-in player it has
    // every 30 seconds; the table then holds EXACTLY these players (rows of
    // players that left or were not reported are removed). Nothing else ever
    // removes a row, so after the gardn server died the rows are what its
    // players held. NULL when the backend has no such table.
    int (*gardn_backup_replace)(struct ms_db *, struct ms_db_backup const *in,
                                int count);
    // Moves every crash backup into the owner's gardn saves (a new save each,
    // players with a score of 0 are dropped) and empties the table. Writes the
    // accounts and scores to `out` (at most `max`). Returns how many were moved
    // or MS_DB_ERROR
    int (*gardn_backup_restore)(struct ms_db *, struct ms_db_backup *out,
                                int max);

    int (*lb_submit)(struct ms_db *, char const *board, char const *uuid,
                     double score, char const *extra_json);
    // best first, equal scores in the order they were reached, players with a
    // score of 0 or less are never listed. Returns the count or MS_DB_ERROR
    int (*lb_top)(struct ms_db *, char const *board, int limit,
                  struct ms_db_lb_entry *out);
    // The leaderboard of the leaderboard page: one number per player and board
    // that follows the player's data (set), only ever grows (max, add), and
    // carries the name to show in `extra_json`. Idempotent for set and max.
    int (*lb_apply)(struct ms_db *, char const *board, char const *uuid,
                    double value, enum ms_lb_mode mode,
                    char const *extra_json);
    // Many lb_apply in ONE request to the database (one statement on PostgreSQL).
    // Every (board, uuid) at most once. All or nothing. MS_DB_OK, MS_DB_ERROR
    int (*lb_apply_many)(struct ms_db *, struct ms_db_lb_op const *ops, int count);
    // a player's own place on a board (1 = best): MS_DB_OK, MS_DB_NOT_FOUND
    // (not listed) or MS_DB_ERROR
    int (*lb_rank)(struct ms_db *, char const *board, char const *uuid,
                   double *score, int64_t *rank);
    // a player's entry on a board, listed or not: its score and the json kept
    // with it (*extra is malloc'd). MS_DB_OK, MS_DB_NOT_FOUND or MS_DB_ERROR
    int (*lb_get)(struct ms_db *, char const *board, char const *uuid,
                  double *score, char **extra);
    // Counts every petal in the loadouts of all gardn saves (nothing, id 0, is
    // not counted), most copies first, at most `max` of them. `saves` and
    // `players` receive how many saves and how many accounts with saves there are.
    // Reads every save: call it rarely. Returns the count or MS_DB_ERROR
    int (*gardn_petal_stats)(struct ms_db *, struct ms_db_petal_stat *out,
                             int max, int64_t *saves, int64_t *players);
    // every account in a stable order, `limit` at a time from `offset`;
    // returns how many were written or MS_DB_ERROR
    int (*account_page)(struct ms_db *, int offset, int limit,
                        struct ms_db_account_ref *out);

    // usernames that start with `prefix` (lowercased, only username characters),
    // by name, never a dev account; returns how many were written (at most
    // `limit`) or MS_DB_ERROR. For the stats page search
    int (*account_search)(struct ms_db *, char const *prefix, int limit,
                          struct ms_db_account_ref *out);

    int (*ping)(struct ms_db *);
    void (*close)(struct ms_db *);
};

// Creates the backend selected by MS_CONFIG.db_type and its schema.
// Returns NULL (after logging) on failure or if the backend was not compiled in.
struct ms_db *ms_db_open();
void ms_db_close(struct ms_db *);

// ---- views: the data of a key with a table prefix ----
// The database the master itself uses is MS_DB_MAIN. A key with a table prefix (keys.h) gets a
// "view" of it: the same accounts and links, read only, and tables of its own for everything
// else (PREFIX_saves, PREFIX_players, ...), see db_postgres.c. MS_DB is what the code in this
// thread is to use: the main database, unless ms_db_tls was set (ms_route does it for a request
// of such a key, and the jobs of games.c for their connection's). Jobs start with it reset.
extern struct ms_db *MS_DB_MAIN;
extern __thread struct ms_db *ms_db_tls;
#define MS_DB (ms_db_tls != NULL ? ms_db_tls : MS_DB_MAIN)
// The view of `prefix` (normalised), made on first use, tables included. "" is the main database.
// NULL when it cannot be made (the log says why)
struct ms_db *ms_db_view(char const *prefix);
// the prefix a view was made for, "" for the main database
char const *ms_db_view_prefix(struct ms_db const *);
void ms_db_views_close();

// backend constructors (db_postgres.c / db_mongo.c)
struct ms_db *ms_db_postgres_open();
// the game tables named for a prefix: gardn.saves -> gardn."SEEKER_saves" (malloc'd). Exposed for tests
char *ms_pg_rewrite_sql(char const *sql, char const *prefix);
// a view with its own tables (see ms_db_view); `tablespace` "" = the default one
struct ms_db *ms_db_postgres_view(char const *prefix, char const *tablespace);
struct ms_db *ms_db_mongo_open();

// helpers
void ms_db_parteria_init(struct ms_db_parteria *);
void ms_db_parteria_free(struct ms_db_parteria *);
void ms_db_gsave_free(struct ms_db_gsave *, int count);
void ms_db_lb_free(struct ms_db_lb_entry *, int count);
