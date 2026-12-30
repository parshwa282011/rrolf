// Copyright (C) 2024 Paul Johnson
// Copyright (C) 2024-2025 Maxim Nesterov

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

#include <Server/Client.h>
#include <Server/Ctf.h>
#include <Server/Simulation.h>
#include <Server/Snail.h>
#include <Server/Squad.h>

#ifndef NDEBUG
#define MESSAGE_BUFFER_SIZE (32 * 1024 * 1024)
#else
#define MESSAGE_BUFFER_SIZE (1024 * 1024)
#endif

extern uint8_t lws_message_data[MESSAGE_BUFFER_SIZE];
extern uint8_t *outgoing_message;

struct lws_context;
struct lws;
struct rr_server;
struct rr_squad_member;

// a squad of another game server, as the master reports it. The players of this
// server see them all in one list
#define RR_REMOTE_SQUAD_MAX 120
struct rr_remote_squad
{
    char server[16];
    char code[16];
    char leader[17];
    uint8_t members;
    uint8_t is_private;
};

// set by SIGTERM / SIGINT: the server tells the master it is stopping on
// purpose (so it is not restarted) and exits
extern volatile int RR_SERVER_STOP_REQUESTED;

struct rr_server
{
    struct rr_simulation simulation;
    uint8_t clients_in_use[RR_BITSET_ROUND(RR_MAX_CLIENT_COUNT)];
    struct rr_server_client clients[RR_MAX_CLIENT_COUNT];
    struct lws_context *server;
    struct lws_context *api_client_context;
    struct lws *api_client;
    struct rr_squad squads[RR_MAX_CLIENT_COUNT];
    // capture the flag, only used by the -DCTF build
    struct rr_ctf_match ctf;
    // the Garden's snail run, only ticks in the Garden
    struct rr_snail snail;
    uint8_t api_ws_ready;
    char server_alias[16];
    // squads of the other game servers (master op 5), sent to the players
    struct rr_remote_squad remote_squads[RR_REMOTE_SQUAD_MAX];
    uint8_t remote_squad_count;
    uint32_t directory_ticks;
};

void rr_server_init(struct rr_server *);
// puts a player's squad slot into the game, the flower comes from
// rr_server_client_create_flower
void rr_server_client_create_player_info(struct rr_server *,
                                         struct rr_server_client *);
void rr_server_free(struct rr_server *);
// the /tp chat command of a developer: brings the player with that nickname or
// account name (any case, the start of it is enough) to the developer. Writes
// what happened to `reply`, returns 1 if somebody was moved
uint8_t rr_server_dev_bring_player(struct rr_server *,
                                   struct rr_server_client *, char const *name,
                                   char *reply, size_t reply_size);

uint8_t rr_client_create_squad(struct rr_server *, struct rr_server_client *);
uint8_t rr_client_find_squad(struct rr_server *, struct rr_server_client *);
uint8_t rr_client_join_squad_with_code(struct rr_server *,
                                       struct rr_server_client *, char *);
uint8_t rr_client_join_squad(struct rr_server *, struct rr_server_client *,
                             uint8_t);
void rr_client_leave_squad(struct rr_server *, struct rr_server_client *);
struct rr_squad_member *rr_squad_get_client_slot(struct rr_server *,
                                                 struct rr_server_client *);
struct rr_squad *rr_client_get_squad(struct rr_server *,
                                     struct rr_server_client *);

// Blocking function. The only time this function will never end unless the
// server crashes
void rr_server_run(struct rr_server *);
