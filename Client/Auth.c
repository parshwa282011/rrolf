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

#include <Client/Auth.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef EMSCRIPTEN
#include <emscripten.h>
#endif
#ifdef RR_NATIVE
#include <Client/Native/Host.h>
extern struct rr_host const *rr_host_table;
#endif

#include <Client/Game.h>
#include <Shared/Api.h>

static struct rr_game *auth_game;

static void set_message(struct rr_game *game, char const *text)
{
    snprintf(game->auth.message, sizeof game->auth.message, "%s", text);
}

#ifdef EMSCRIPTEN
// Sends the browser to the log in page, which brings it back here afterwards.
// `hash` is passed on (a Discord/Google/Apple sign in returns with
// #oauth_code=... and the page finishes it)
static void go_to_login(char const *hash)
{
    EM_ASM(
        {
            const hash = UTF8ToString($0);
            const next = window.location.pathname + window.location.search;
            window.location.replace("/login?next=" + encodeURIComponent(next) +
                                    hash);
        },
        hash);
}

// Asks the master whether the stored login still holds. A login that does not
// (expired, other password, email not confirmed yet) goes to the log in page;
// only a working one, or no answer at all, comes back to rr_auth_on_response.
static void check_session()
{
    EM_ASM(
        {
            const base = UTF8ToString($0);
            const S = function(v)
            {
                v = (v == null) ? "" : String(v);
                const b = new TextEncoder().encode(v);
                const p = _malloc(b.length + 1);
                HEAPU8.set(b, p);
                HEAPU8[p + b.length] = 0;
                return p;
            };
            const toLogin = function()
            {
                delete window.localStorage["PL-T"];
                delete window.localStorage["PL-P"];
                window.location.replace(
                    "/login?next=" +
                    encodeURIComponent(window.location.pathname +
                                       window.location.search));
            };
            fetch(base + "auth/session", {
                "method" : "POST",
                "headers" : {"content-type" : "application/json"},
                "body" : JSON.stringify({
                    "uuid" : window.localStorage["uuid"],
                    "pl_t" : window.localStorage["PL-T"],
                    "pl_p" : window.localStorage["PL-P"]
                })
            })
                .then(function(r) {
                    return r.json().then(function(j) { return [ r.status, j ]; });
                })
                .catch(function(e) { return [ 0, {} ]; })
                .then(function(res) {
                    const status = res[0];
                    const j = res[1] || {};
                    if (status == 401 || status == 403)
                    {
                        toLogin();
                        return;
                    }
                    const args = [
                        status, S(j["uuid"] || window.localStorage["uuid"]),
                        S(window.localStorage["PL-P"]), S(j["username"])
                    ];
                    _rr_auth_on_response(args[0], args[1], args[2], args[3]);
                    for (let i = 1; i < args.length; ++i)
                        _free(args[i]);
                });
        },
        RR_BASE_API_URL);
}
#endif

static void finish_login(struct rr_game *game, char const *uuid,
                         char const *username, char const *pl_p)
{
    snprintf(game->rivet_account.uuid, sizeof game->rivet_account.uuid, "%s",
             uuid);
    snprintf(game->rivet_account.name, sizeof game->rivet_account.name, "%s",
             username);
    // the game server receives the PL-P where the rivet token used to be
    snprintf(game->rivet_player_token, sizeof game->rivet_player_token, "%s",
             pl_p);
    game->account_linked = 1;
    game->logged_in = 1;
    game->account_synced = 0;
    game->auth.screen = rr_auth_screen_none;
    game->auth.message[0] = 0;
    rr_game_connect_socket(game);
}

#ifdef EMSCRIPTEN
// No login in this browser: play as a guest. The guest id and its secret are
// made for this tab (sessionStorage): the master keeps the progress in memory
// while the tab plays and a little after, and never saves it. A guest id
// starts with 00000000- and the secret with "guest:" (games.c on the master)
static void guest_login(struct rr_game *game)
{
    // (a script of its own: EM_ASM does not take the regular expressions)
    static char const script[] =
        "(function () {"
        "  var hex = function (n) { var a = new Uint8Array(n); crypto.getRandomValues(a);"
        "    var o = ''; for (var i = 0; i < n; ++i) o += (a[i] < 16 ? '0' : '') + a[i].toString(16); return o; };"
        "  var u = '', s = '';"
        "  try { u = sessionStorage.getItem('guest_uuid') || ''; s = sessionStorage.getItem('guest_secret') || ''; } catch (e) {}"
        "  if (!/^00000000-[0-9a-f]{4}-4[0-9a-f]{3}-[89ab][0-9a-f]{3}-[0-9a-f]{12}$/.test(u) || !/^guest:[0-9a-f]{48}$/.test(s)) {"
        "    var h = hex(12);"
        "    u = '00000000-' + h.slice(0, 4) + '-4' + h.slice(4, 7) + '-' + '89ab'[parseInt(h[7], 16) & 3] +"
        "        h.slice(8, 11) + '-' + h.slice(11, 23);"
        "    s = 'guest:' + hex(24);"
        "    try { sessionStorage.setItem('guest_uuid', u); sessionStorage.setItem('guest_secret', s); } catch (e) {}"
        "  }"
        "  return u + ' ' + s;"
        "})()";
    char uuid[64] = "", secret[128] = "";
    char const *both = emscripten_run_script_string(script);
    if (both == NULL || sscanf(both, "%63s %127s", uuid, secret) != 2)
    {
        set_message(game, "Could not start a guest game. Reload the page.");
        return;
    }
    game->auth.guest = 1;
    finish_login(game, uuid, "Guest", secret);
}
#endif

void rr_auth_on_response(int status, char *uuid, char *pl_p, char *username)
{
    struct rr_game *game = auth_game;
    if (game == NULL)
        return;
    if (status >= 200 && status < 300 && uuid[0] && pl_p[0])
        finish_login(game, uuid, username[0] ? username : "player", pl_p);
    else
        // the master could not be reached (the log in page would not help)
        set_message(game, "Could not reach the account server. Reload the "
                          "page to try again.");
}

#if defined(EMSCRIPTEN) && defined(RR_TEST_SITE)
// A test site has no log in of its own: the real site hands a test login over
// in the address (#uuid=..&plp=..&name=..&exp=..). Kept for the tab, a day
static void test_login()
{
    EM_ASM(
        {
            const login = UTF8ToString($0);
            const h = window.location.hash || "";
            const find = function(key)
            {
                const m = new RegExp("[#&]" + key + "=([^&]*)").exec(h);
                try
                {
                    return m ? decodeURIComponent(m[1]).slice(0, 190) : "";
                }
                catch (e)
                {
                    return "";
                }
            };
            const keys = ([ "uuid", "plp", "name", "exp" ]);
            const v = {};
            if (find("uuid") && find("plp"))
            {
                for (const k of keys)
                {
                    v[k] = find(k);
                    try { window.sessionStorage["test_" + k] = v[k]; } catch (e) {}
                }
                window.history.replaceState(null, "", window.location.pathname +
                                                          window.location.search);
            }
            else
                for (const k of keys)
                    try { v[k] = window.sessionStorage["test_" + k] || ""; }
                    catch (e) { v[k] = ""; }
            if (!v["uuid"] || !v["plp"] || Number(v["exp"]) * 1000 < Date.now())
            {
                window.location.replace(
                    login + "?to=" +
                    encodeURIComponent(window.location.origin +
                                       window.location.pathname));
                return;
            }
            const S = function(t)
            {
                const b = new TextEncoder().encode(t);
                const p = _malloc(b.length + 1);
                HEAPU8.set(b, p);
                HEAPU8[p + b.length] = 0;
                return p;
            };
            const args = ([ S(v["uuid"]), S(v["plp"]), S(v["name"] || "tester") ]);
            _rr_auth_on_response(200, args[0], args[1], args[2]);
            for (const p of args)
                _free(p);
        },
        RR_TEST_LOGIN_URL);
}
#endif

void rr_auth_start(struct rr_game *game)
{
    auth_game = game;
#if defined(EMSCRIPTEN) && defined(RR_TEST_SITE)
    game->auth.screen = rr_auth_screen_checking;
    test_login();
#elif defined(EMSCRIPTEN)
    // a Discord/Google/Apple sign in returns here as #oauth_code=<one time
    // code> (or #oauth_error=...): the log in page finishes it. A finished
    // account link (#oauth=linked) is only taken out of the address.
    int to_login = EM_ASM_INT({
        const h = window.location.hash || "";
        if (h.indexOf("oauth_code=") >= 0 || h.indexOf("oauth_error=") >= 0)
            return 1;
        if (h.indexOf("oauth=linked") >= 0)
            window.history.replaceState(null, "", window.location.pathname +
                                                      window.location.search);
        return 0;
    });
    if (to_login)
    {
        char hash[256] = "";
        EM_ASM({
            const h = window.location.hash || "";
            const b = new TextEncoder().encode(h.substring(0, 200));
            HEAPU8.set(b, $0);
            HEAPU8[$0 + b.length] = 0;
        }, hash);
        go_to_login(hash);
        game->auth.screen = rr_auth_screen_checking;
        return;
    }
    int have_session = EM_ASM_INT({
        return window.localStorage["uuid"] && window.localStorage["PL-T"] &&
               window.localStorage["PL-P"]
                   ? 1
                   : 0;
    });
    game->auth.screen = rr_auth_screen_checking;
    if (have_session)
        // PL-T + PL-P go to the master only; the game server gets the PL-P
        check_session();
    else
        // nobody logged in here (a new player, a search engine): play as a guest
        guest_login(game);
#elif defined(RR_NATIVE)
    // the app logs in (the login page of the site) and answers with rr_auth_on_response
    game->auth.screen = rr_auth_screen_checking;
    if (rr_host_table != NULL && rr_host_table->auth_start != NULL)
        rr_host_table->auth_start(rr_host_table->user);
#else
    // native debug build: no browser, no accounts
    finish_login(game, "00000000-0000-4000-8000-000000000000", "native", "");
#endif
}

void rr_auth_login(struct rr_game *game)
{
#ifdef EMSCRIPTEN
    go_to_login("");
#elif defined(RR_NATIVE)
    rr_auth_start(game);
#endif
}

void rr_auth_link_discord(struct rr_game *game)
{
#ifdef EMSCRIPTEN
    if (game->auth.guest)
    {
        go_to_login("");
        return;
    }
#endif
#ifdef EMSCRIPTEN
    // linking Discord, Google or Apple, an email, deleting the account: the account page
    EM_ASM({ window.location.href = "/account"; });
#elif defined(RR_NATIVE)
    if (rr_host_table != NULL && rr_host_table->auth_account != NULL)
        rr_host_table->auth_account(rr_host_table->user);
#endif
}

void rr_auth_logout(struct rr_game *game)
{
#if defined(EMSCRIPTEN) && defined(RR_TEST_SITE)
    EM_ASM(
        {
            for (const k of [ "uuid", "plp", "name", "exp" ])
                try { window.sessionStorage.removeItem("test_" + k); } catch (e) {}
            window.location.replace(UTF8ToString($0) + "?to=" +
                                    encodeURIComponent(window.location.origin +
                                                       window.location.pathname));
        },
        RR_TEST_LOGIN_URL);
#elif defined(EMSCRIPTEN)
    EM_ASM({
        delete window.localStorage["PL-T"];
        delete window.localStorage["PL-P"];
        delete window.localStorage["uuid"];
        window.location.replace("/login");
    });
#elif defined(RR_NATIVE)
    if (rr_host_table != NULL && rr_host_table->auth_logout != NULL)
        rr_host_table->auth_logout(rr_host_table->user);
#endif
}
