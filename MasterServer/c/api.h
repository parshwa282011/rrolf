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

#include <cJSON.h>
#include <stddef.h>
#include <stdint.h>

#include "db.h"
#include "keys.h"
#include "tokens.h"

// Transport independent request/response used by every HTTP handler. Handlers
// run on worker threads, never on the event loop.

struct ms_req
{
    char method[12];
    char path[256];
    char query[512];
    char origin[160];
    char ip[64];
    char server_secret[160];
    char proxy_key[160]; // X-Proxy-Key: the web server in front of the master
    char host[96];
    char cookie[256];
    int test_key; // the key of a server route is a "test" key
    char key_prefix[MS_KEY_PREFIX_SIZE]; // its table prefix ("" = none), see keys.h
    int has_admin_header;
    int from_public; // came in on the TLS port: a key is needed
    int from_admin;  // came in on the key page's port
    char *body; // NUL terminated, may be NULL
    size_t body_len;
};

struct ms_res
{
    int status;
    char *body; // malloc'd
    size_t body_len;
    char content_type[48];
    char location[768]; // when non-empty: Location header
    char set_cookie[200];
    char allow_origin[160]; // when non-empty: CORS headers are added
};


// returns 1 if `origin` is one of ALLOWED_ORIGINS
int ms_origin_allowed(char const *origin);

// dispatches to the handler for req->path; applies origin checks, secrets and
// rate limits. Always fills `res`.
void ms_route(struct ms_req *req, struct ms_res *res);
void ms_res_free(struct ms_res *);

// response helpers (take ownership of `obj`)
void ms_res_json(struct ms_res *, int status, cJSON *obj);
void ms_res_error(struct ms_res *, int status, char const *code,
                  char const *message);
void ms_res_redirect(struct ms_res *, char const *url);

// parses the request body; NULL if absent or not a json object
cJSON *ms_req_json(struct ms_req const *);
// string member or NULL
char const *ms_json_str(cJSON const *obj, char const *key);
// query string value, url-decoded into out; returns 1 if present
int ms_query_arg(char const *query, char const *name, char *out, size_t size);

// ---- handlers (auth.c, reset.c, oauth.c, srv.c) ----
typedef void (*ms_handler)(struct ms_req *, struct ms_res *);

void ms_h_signup(struct ms_req *, struct ms_res *);
void ms_h_login(struct ms_req *, struct ms_res *);
void ms_h_session(struct ms_req *, struct ms_res *);
void ms_h_logout_all(struct ms_req *, struct ms_res *);
void ms_h_complete_profile(struct ms_req *, struct ms_res *);

void ms_h_reset_start(struct ms_req *, struct ms_res *);
void ms_h_reset_send(struct ms_req *, struct ms_res *);
void ms_h_reset_confirm(struct ms_req *, struct ms_res *);

void ms_h_discord_start(struct ms_req *, struct ms_res *);
void ms_h_discord_callback(struct ms_req *, struct ms_res *);
void ms_h_discord_link_start(struct ms_req *, struct ms_res *);
void ms_h_google_start(struct ms_req *, struct ms_res *);
void ms_h_google_callback(struct ms_req *, struct ms_res *);
void ms_h_google_link_start(struct ms_req *, struct ms_res *);
void ms_h_apple_start(struct ms_req *, struct ms_res *);
void ms_h_apple_callback(struct ms_req *, struct ms_res *);
void ms_h_apple_native(struct ms_req *, struct ms_res *);
void ms_h_apple_link_start(struct ms_req *, struct ms_res *);
// GET /oauth/providers: which ways to sign in are on
void ms_h_providers(struct ms_req *, struct ms_res *);
// GET /.well-known/apple-developer-domain-association.txt: the file Apple
// wants to see on the domain of the Sign in with Apple return URL
void ms_h_apple_domain_file(struct ms_req *, struct ms_res *);
// account.c
void ms_h_email_add(struct ms_req *, struct ms_res *);
void ms_h_delete_start(struct ms_req *, struct ms_res *); // reset.c
void ms_h_apple_notify(struct ms_req *, struct ms_res *);
// 0 when the account and everything of it is gone
int ms_account_delete_now(char const *uuid);
void ms_h_oauth_exchange(struct ms_req *, struct ms_res *);
void ms_h_unlink(struct ms_req *, struct ms_res *);
void ms_h_account_info(struct ms_req *, struct ms_res *);
void ms_h_provider_unavailable(struct ms_req *, struct ms_res *);

void ms_h_srv_verify(struct ms_req *, struct ms_res *);
void ms_h_srv_gardn_load(struct ms_req *, struct ms_res *);
void ms_h_srv_gardn_flush(struct ms_req *, struct ms_res *);
void ms_h_srv_gardn_take(struct ms_req *, struct ms_res *);
void ms_h_srv_gardn_backup(struct ms_req *, struct ms_res *);
// Moves the crash backups into the saves; returns how many or -1. At start-up
int ms_gardn_backup_restore();
void ms_gardn_backup_restore_at_start();
void ms_h_srv_lb_submit(struct ms_req *, struct ms_res *);
void ms_h_srv_lb_top(struct ms_req *, struct ms_res *);

void ms_h_health(struct ms_req *, struct ms_res *);

// ---- shared auth helpers (auth.c) ----
enum ms_auth_result
{
    ms_auth_ok,
    ms_auth_invalid,
    ms_auth_expired,
    ms_auth_error,
    ms_auth_unverified // the account's email address has not been proven yet
};

// Looks up `uuid` and verifies PL-P (and PL-T when `pl_t` is non-NULL).
enum ms_auth_result ms_auth_verify(char const *uuid, char const *pl_t,
                                   char const *pl_p,
                                   struct ms_db_account *out);
// the same for a test token (tokens.h): what a test server's players log in with
enum ms_auth_result ms_auth_verify_test(char const *uuid, char const *token,
                                        struct ms_db_account *out);
// POST /auth/test-token {uuid, pl_t, pl_p} -> {ok, test_token, expires_at}
void ms_h_test_token(struct ms_req *, struct ms_res *);
// 1 when this account has to prove its email address before it can be used: it
// has one, nobody proved it, codes can be mailed and REQUIRE_EMAIL_VERIFICATION
// is on. Accounts made with Discord/Google/Apple have no address and never wait.
int ms_auth_needs_verification(struct ms_db_account const *);
// answers { error: "email_unverified", verify_id, email_hint } (reset.c): the
// verify_id is what /auth/verify/send and /auth/verify/confirm take
void ms_verify_required(struct ms_res *, int status, struct ms_db_account const *);
void ms_h_verify_send(struct ms_req *, struct ms_res *);
void ms_h_verify_confirm(struct ms_req *, struct ms_res *);
// builds { ok, uuid, username, is_dev, pl_t, pl_p, expires_at }
cJSON *ms_auth_login_json(struct ms_db_account const *);
// 1 = the password matches the hash
int ms_auth_verify_password(char const *hash, char const *password);
int ms_auth_hash_password(char out[MS_PW_HASH_SIZE], char const *password);
int ms_auth_valid_username(char const *);
int ms_auth_valid_password(char const *);
int ms_auth_valid_email(char const *);
// find by "name or email"; MS_DB_OK / MS_DB_NOT_FOUND / MS_DB_ERROR
int ms_auth_find_account(char const *identifier, struct ms_db_account *out);
// creates an account; fills a->uuid/token_key/pw_hash; returns MS_DB_* code
int ms_auth_create_account(struct ms_db_account *a, char const *username,
                           char const *email, char const *password);
// Applies an auth failure to a response (401 invalid/expired, 500 error)
void ms_auth_res_failure(struct ms_res *, enum ms_auth_result);

// provided by games.c: disconnect any live game session of this account
void ms_games_kick_uuid(char const *uuid);
// the account is being deleted: the player is kicked and whatever the master still holds
// for them in memory is thrown away instead of being written to the database
void ms_games_drop_uuid(char const *uuid);
