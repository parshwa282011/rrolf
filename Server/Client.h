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

#include <stddef.h>
#include <stdint.h>

#include <Shared/Bitset.h>
#include <Shared/Entity.h>
#include <Shared/Rivet.h>
#include <Shared/StaticData.h>
#include <Shared/Tags.h>

#define dev_cheat_enabled(simulation, entity, cheat_name)                      \
    (rr_simulation_entity_alive(simulation,                                    \
         rr_simulation_get_relations(simulation, entity)->root_owner) &&       \
     rr_simulation_has_player_info(simulation,                                 \
         rr_simulation_get_relations(simulation, entity)->root_owner) &&       \
     rr_simulation_get_player_info(simulation,                                 \
         rr_simulation_get_relations(simulation, entity)->root_owner)          \
             ->client->dev_cheats.cheat_name)

struct rr_binary_encoder;

struct rr_server_client_message
{
    struct rr_server_client_message *next;
    uint64_t len;
    uint8_t *packet;
};

struct rr_server_client_dev_cheats
{
    uint8_t invisible : 1;
    uint8_t invulnerable : 1;
    uint8_t no_aggro : 1;
    uint8_t no_wall_collision : 1;
    uint8_t no_collision : 1;
    uint8_t no_grid_influence : 1;
    float speed_percent;
    float fov_percent;
};

struct rr_server_client
{
    struct rr_rivet_account rivet_account;
    char tag[RR_TAG_SIZE]; // the tag of the account (Shared/Tags.h), "" for none
    uint64_t clientbound_encryption_key;
    uint64_t serverbound_encryption_key;
    uint64_t requested_verification;
    uint8_t quick_verification;
    uint16_t nonce;
    uint64_t message_length;
    struct rr_server *server;
    struct lws *socket_handle;
    struct rr_server_client_message *message_root;
    struct rr_server_client_message *message_at;
    struct rr_component_player_info *player_info;
    struct rr_server_client_dev_cheats dev_cheats;
    double experience;
    uint64_t pvp_points;
    // for the leaderboards (MasterServer/c/leaderboard.c): the highest PvP score
    // this player reached, and the Ancient craft attempts made since the master
    // was last told, and the players this one killed in the PvP zone since then
    uint64_t pvp_best;
    uint64_t lb_ancient_attempts;
    uint64_t lb_pvp_kills;
    float player_accel_x;
    float player_accel_y;
    char ip_address[100];
    char afk_challenge[7];

    uint64_t inventory[rr_petal_id_max][rr_rarity_id_max];
    uint32_t craft_fails[rr_petal_id_max][rr_rarity_id_max];
    uint64_t mob_gallery[rr_mob_id_max][rr_rarity_id_max];
    // persisted by the master next to the inventory (account server side copy
    // of what used to live only in the browser)
    struct rr_id_rarity_pair saved_loadout[20];
    char saved_nickname[32];
    uint32_t ticks_to_next_squad_action;
    uint32_t ticks_to_next_kick_vote;
    uint32_t ticks_to_next_dev_pin;
    uint8_t dev_pin_failures;
    // capture the flag: ticks since the flower died, and what the host or
    // player was last told, see Server/Ctf.c
    uint16_t ctf_respawn_ticks;
    // minigames: the real account while a match gives its own level and petals.
    // Nothing a match does is saved; the real data comes back when it ends
    uint8_t mg_backup_valid;
    uint8_t mg_played;  // was in the match that is running (for the result)
    uint8_t mg_out;     // hide and seek: died, can't enter again
    uint8_t mg_forfeit; // team deathmatch: may leave before the team is dead
    double mg_experience;
    uint64_t mg_inventory[rr_petal_id_max][rr_rarity_id_max];
    uint32_t mg_craft_fails[rr_petal_id_max][rr_rarity_id_max];
    uint64_t mg_mob_gallery[rr_mob_id_max][rr_rarity_id_max];
    // the next update that puts the player in the game tells the client to throw
    // away the world it has first, see rr_server_client_broadcast_update
    uint8_t ctf_world_reset;
    uint8_t ctf_message;
    uint8_t ctf_message_arg;
    uint8_t ctf_message_ticks;
    uint32_t disconnected_ticks;
    uint32_t afk_ticks;
    // level_from_xp walks the whole curve (a pow() for every level) and the AFK
    // check asks it for every client on every tick: the answer is kept until the
    // experience changes (see client_level in Server.c)
    double level_cache_xp;
    uint32_t level_cache;
    uint8_t level_cache_valid;
    // the squad dump goes to a client when it differs from the last one it got,
    // and once in a while anyway (see server_tick)
    uint64_t squad_dump_hash;
    uint32_t squad_dump_size;
    uint8_t squad_dump_age;
    // the same for the squad part of the update (rr_server_client_broadcast_update)
    uint64_t squad_update_hash;
    uint32_t squad_update_size;
    uint8_t squad_update_age;
    uint8_t joined_squad_before[RR_BITSET_ROUND(RR_SQUAD_COUNT)];
    char blocked_clients[RR_MAX_CLIENT_COUNT][37];
    uint8_t squad_pos;
    uint8_t squad;
    // hell creek, pvp and garden are saved (see RR_CLIENT_SAVED_BIOMES), the
    // other biomes only need the slot so indexing by RR_GLOBAL_BIOME is safe
    uint8_t checkpoint[rr_biome_id_max];
    uint8_t received_first_packet : 1;
    uint8_t verified : 1;
    // the account is a developer (accounts.is_dev on the master), and the player has the dev
    // hacks switched on in the main menu: only then is `dev` set, and it is what gives the
    // tools, the dev inventory and the dev skin. Off, the account plays as any other
    uint8_t dev_account : 1;
    uint8_t dev_wanted : 1;
    uint8_t dev : 1;
    // a developer gave this player dev tools for as long as they stay on this server (dev is on
    // as well). Nothing is told to the master. no_save: that happened in this session, so none of
    // it is saved, even when the tools are taken back
    uint8_t temp_dev : 1;
    uint8_t no_save : 1;
    uint8_t in_squad : 1;
    uint8_t pending_kick : 1;
    uint8_t in_use : 1;
    uint8_t pending_quick_join : 1;
    uint8_t disconnected : 1;
};

void rr_server_client_init(struct rr_server_client *);
void rr_server_client_create_flower(struct rr_server_client *);

void rr_server_client_write_message(struct rr_server_client *, uint8_t *,
                                    uint64_t);
void rr_server_client_write_account(struct rr_server_client *);
void rr_server_client_write_oauth2_data(struct rr_server_client *);

void rr_server_client_write_account_reply(struct rr_server_client *, uint8_t ok,
                                          uint8_t kind, char const *message,
                                          char const *uuid, char const *token,
                                          char const *code);
void rr_server_client_report_pvp_score(struct rr_server_client *);

void rr_server_client_craft_petal(struct rr_server_client *, struct rr_server *,
                                  uint8_t, uint8_t, uint64_t);
#ifdef CTF
// the level, petals and everything else a player starts a match with. Also how
// a record is wiped when a match ends, see Server/Ctf.c
void rr_server_client_reset_ctf_data(struct rr_server_client *);
#endif
// `size` is how long the master's message is: what it says after the nickname (the tag) is
// only read when it is there, so a master from before the tags still works
int rr_server_client_read_from_api(struct rr_server_client *,
                                   struct rr_binary_encoder *, size_t size);
void rr_server_client_write_to_api(struct rr_server_client *);