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

#include <Server/Client.h>

#include <libwebsockets.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Server/EntityAllocation.h>
#include <Server/Server.h>
#include <Server/Simulation.h>
#include <Shared/Binary.h>
#include <Shared/Component/PlayerInfo.h>
#include <Shared/Crypto.h>
#include <Shared/Entity.h>
#include <Shared/pb.h>
#include <Shared/MagicNumber.h>

double CRAFT_XP_GAINS[rr_rarity_id_max - 1] = {1, 8, 60, 750, 25000, 1000000, 100000000, 10000000000.0};

void rr_server_client_init(struct rr_server_client *this)
{
    memset(this, 0, sizeof *this);
    this->clientbound_encryption_key = rr_get_rand();
    this->serverbound_encryption_key = rr_get_rand();
    this->requested_verification = rr_get_rand();
    this->quick_verification = RR_SECRET8;
    this->nonce = rr_get_rand();
    memset(&this->dev_cheats, 0, sizeof(struct rr_server_client_dev_cheats));
    this->dev_cheats.speed_percent = 1;
    this->dev_cheats.fov_percent = 1;
}

void rr_server_client_create_flower(struct rr_server_client *this)
{
    if (this->player_info == NULL)
        return;
    if (this->player_info->flower_id != RR_NULL_ENTITY)
        return;
    struct rr_simulation *simulation = &this->server->simulation;
    EntityIdx p =
        rr_simulation_alloc_player(simulation, 1, this->player_info->parent_id);
    uint32_t spawn_zone =
        this->player_info->level / 25 > 3 ? 3 : this->player_info->level / 25;
    struct rr_component_physical *physical =
        rr_simulation_get_physical(simulation, p);
    struct rr_component_arena *arena =
        rr_simulation_get_arena(simulation, physical->arena);
#ifdef CTF
    // at the team's base
    float spawn_x, spawn_y;
    rr_ctf_spawn_position(this->server, this, &spawn_x, &spawn_y);
    rr_component_physical_set_x(physical, spawn_x);
    rr_component_physical_set_y(physical, spawn_y);
#else
    struct rr_maze_declaration *decl = &RR_MAZES[RR_GLOBAL_BIOME];
    uint8_t checkpoint = this->checkpoint[RR_GLOBAL_BIOME];
    rr_component_physical_set_x(
        physical,
        2 * decl->grid_size * (decl->checkpoints[checkpoint].spawn_x +
                               rr_frand()));
    rr_component_physical_set_y(
        physical,
        2 * decl->grid_size * (decl->checkpoints[checkpoint].spawn_y +
                               rr_frand()));
#endif
    struct rr_binary_encoder encoder;
    rr_binary_encoder_init(&encoder, outgoing_message);
    rr_binary_encoder_write_uint8(&encoder, 3);
    for (uint64_t i = 0; i < RR_MAX_SLOT_COUNT; i++)
    {
        struct rr_component_player_info_petal_slot *slot =
            this->player_info->slots + i;
        rr_binary_encoder_write_uint8(&encoder, slot->id);
        rr_binary_encoder_write_uint8(&encoder, slot->rarity);
    }
    for (uint64_t i = 0; i < RR_MAX_SLOT_COUNT; i++)
    {
        struct rr_component_player_info_petal_slot *slot =
            this->player_info->secondary_slots + i;
        rr_binary_encoder_write_uint8(&encoder, slot->id);
        rr_binary_encoder_write_uint8(&encoder, slot->rarity);
    }
    rr_binary_encoder_write_uint8(&encoder, 0);
    lws_write(this->server->api_client, encoder.start,
              encoder.at - encoder.start, LWS_WRITE_BINARY);
}

void rr_server_client_write_message(struct rr_server_client *this,
                                    uint8_t *data, uint64_t size)
{
    if (this->message_length++ >= 512)
    {
        this->pending_kick = 1;
        lws_callback_on_writable(this->socket_handle);
        return;
    }
    if (this->received_first_packet)
    {
        this->clientbound_encryption_key =
            rr_get_hash(this->clientbound_encryption_key);
        rr_encrypt(data, size, this->clientbound_encryption_key);
    }
    struct rr_server_client_message *message = malloc(sizeof *message);
    uint8_t *packet = malloc(LWS_PRE + size);
    memcpy(packet + LWS_PRE, data, size);
    message->next = NULL;
    message->len = size;
    message->packet = packet;
    if (this->message_root == NULL)
        this->message_root = message;
    else
        this->message_at->next = message;
    this->message_at = message;
    lws_callback_on_writable(this->socket_handle);
    // lws_write(this->socket_handle, data, size, LWS_WRITE_BINARY);
}

void rr_server_client_write_account(struct rr_server_client *client)
{
    struct proto_bug encoder;
    proto_bug_init(&encoder, outgoing_message);
    proto_bug_write_uint8(&encoder, rr_clientbound_account_result, "header");
    proto_bug_write_float64(&encoder, client->experience, "xp");
    for (uint8_t id = 1; id < rr_petal_id_max; ++id)
        for (uint8_t rarity = 0; rarity < rr_rarity_id_max; ++rarity)
        {
            if (client->inventory[id][rarity] == 0)
                continue;
            proto_bug_write_uint8(&encoder, id, "id");
            proto_bug_write_uint8(&encoder, rarity, "rarity");
            proto_bug_write_varuint(&encoder, client->inventory[id][rarity],
                                    "count");
        }
    proto_bug_write_uint8(&encoder, 0, "id");
    for (uint8_t id = 1; id < rr_petal_id_max; ++id)
        for (uint8_t rarity = 0; rarity < rr_rarity_id_max; ++rarity)
        {
            if (client->craft_fails[id][rarity] == 0)
                continue;
            proto_bug_write_uint8(&encoder, id, "id");
            proto_bug_write_uint8(&encoder, rarity, "rarity");
            proto_bug_write_varuint(&encoder, client->craft_fails[id][rarity],
                                    "count");
        }
    proto_bug_write_uint8(&encoder, 0, "id");
    for (uint8_t id = 0; id < rr_mob_id_max; ++id)
        for (uint8_t rarity = 0; rarity < rr_rarity_id_max; ++rarity)
        {
            if (client->mob_gallery[id][rarity] == 0)
                continue;
            proto_bug_write_uint8(&encoder, id + 1, "id");
            proto_bug_write_uint8(&encoder, rarity, "rarity");
            proto_bug_write_varuint(&encoder, client->mob_gallery[id][rarity],
                                    "count");
        }
    proto_bug_write_uint8(&encoder, 0, "id");
    // what the master remembers besides the inventory: loadout slots (1-based)
    // and nickname
    for (uint8_t slot = 0; slot < 20; ++slot)
    {
        if (client->saved_loadout[slot].id == 0)
            continue;
        proto_bug_write_uint8(&encoder, slot + 1, "slot");
        proto_bug_write_uint8(&encoder, client->saved_loadout[slot].id, "id");
        proto_bug_write_uint8(&encoder, client->saved_loadout[slot].rarity,
                              "rarity");
    }
    proto_bug_write_uint8(&encoder, 0, "slot");
    proto_bug_write_string(&encoder, client->saved_nickname,
                           sizeof client->saved_nickname, "nickname");
    rr_server_client_write_message(client, encoder.start,
                                   encoder.current - encoder.start);
}

void rr_server_client_report_pvp_score(struct rr_server_client *this)
{
#ifdef PVP
    if (this->rivet_account.cg_id[0] == 0 || this->pvp_points == 0)
        return;
    struct rr_binary_encoder encoder;
    rr_binary_encoder_init(&encoder, outgoing_message);
    rr_binary_encoder_write_uint8(&encoder, 4);
    rr_binary_encoder_write_nt_string(&encoder, this->rivet_account.uuid);
    rr_binary_encoder_write_float64(&encoder, (double)this->pvp_points);
    lws_write(this->server->api_client, encoder.start,
              encoder.at - encoder.start, LWS_WRITE_BINARY);
#endif
}

void rr_server_client_write_oauth2_data(struct rr_server_client *client) {
    struct proto_bug encoder;
    proto_bug_init(&encoder, outgoing_message);
    proto_bug_write_uint8(&encoder, rr_clientbound_oauth2_data, "header");
    proto_bug_write_string(&encoder, client->rivet_account.uuid,
                           sizeof client->rivet_account.uuid, "uuid");
    proto_bug_write_string(&encoder, client->rivet_account.token,
                           sizeof client->rivet_account.token, "token");
    proto_bug_write_string(&encoder, client->rivet_account.name,
                           sizeof client->rivet_account.name, "name");
    proto_bug_write_uint8(&encoder, client->rivet_account.cg_id[0] != 0,
                          "crazygames linked");
    rr_server_client_write_message(client, encoder.start,
                                   encoder.current - encoder.start);
}

void rr_server_client_write_account_reply(struct rr_server_client *client,
                                          uint8_t ok, uint8_t kind,
                                          char const *message, char const *uuid,
                                          char const *token, char const *code)
{
    struct proto_bug encoder;
    proto_bug_init(&encoder, outgoing_message);
    proto_bug_write_uint8(&encoder, rr_clientbound_account_reply, "header");
    proto_bug_write_uint8(&encoder, ok, "ok");
    proto_bug_write_uint8(&encoder, kind, "kind");
    proto_bug_write_string(&encoder, message, 96, "message");
    proto_bug_write_string(&encoder, uuid, sizeof client->rivet_account.uuid,
                           "uuid");
    proto_bug_write_string(&encoder, token, sizeof client->rivet_account.token,
                           "token");
    proto_bug_write_string(&encoder, code, 24, "code");
    rr_server_client_write_message(client, encoder.start,
                                   encoder.current - encoder.start);
}

void rr_server_client_craft_petal(struct rr_server_client *this,
                                  struct rr_server *server, uint8_t id,
                                  uint8_t rarity, uint64_t count)
{
    if (id >= rr_petal_id_max || rarity >= rr_rarity_id_max - 1)
        return;
    if (count < 5)
        return;
    if (this->inventory[id][rarity] < count)
        return;
    uint64_t now = count;
    uint64_t success = 0;
    uint32_t last_fails = this->craft_fails[id][rarity];
    double base = RR_CRAFT_CHANCES[rarity];
    if (id == rr_petal_id_basic)
        base = rarity > 0 ? RR_CRAFT_CHANCES[rarity - 1] : 1;
#ifdef CTF
    // a match is not about craft luck: every craft succeeds
    base = 1;
#endif
    double xp_gain = 0;
    while (now >= 5)
    {
        // every try at an Ancient counts for the leaderboard, win or lose
        if (rarity == rr_rarity_id_exotic)
            ++this->lb_ancient_attempts;
        last_fails = this->craft_fails[id][rarity];
        if (rr_frand() < base * (++this->craft_fails[id][rarity]))
        {
            ++success;
            this->craft_fails[id][rarity] = 0;
            now -= 5;
        }
        else
            now -= 1 + rand() % 4;
        xp_gain += CRAFT_XP_GAINS[rarity];
    }
    if (success > 0)
        printf("[craft] %s: %s %s x%llu\n", this->rivet_account.uuid,
               RR_RARITY_NAMES[rarity + 1], RR_PETAL_NAMES[id],
               (unsigned long long)success);
    this->inventory[id][rarity] -= (count - now);
    this->inventory[id][rarity + 1] += success;
    this->experience += xp_gain;
    uint32_t level = level_from_xp(this->experience);
    if (this->in_squad)
        rr_squad_get_client_slot(server, this)->level = level;
    if (this->player_info != NULL)
    {
        this->player_info->level = level;
        if (this->player_info->flower_id != RR_NULL_ENTITY)
        {
            rr_component_flower_set_level(
                rr_simulation_get_flower(&server->simulation,
                                         this->player_info->flower_id), level);
            struct rr_component_health *health =
                rr_simulation_get_health(&server->simulation,
                                         this->player_info->flower_id);
            rr_component_health_set_max_health(
                health, RR_MAX_HEALTH_FROM_LEVEL(RR_GLOBAL_BIOME, level));
            health->damage = health->max_health * 0.1;
        }
    }
    rr_server_client_write_to_api(this);

    struct proto_bug encoder;
    proto_bug_init(&encoder, outgoing_message);
    proto_bug_write_uint8(&encoder, rr_clientbound_craft_result, "header");
    proto_bug_write_uint8(&encoder, id, "craft id");
    proto_bug_write_uint8(&encoder, rarity, "craft rarity");
    proto_bug_write_varuint(&encoder, success, "success count");
    proto_bug_write_varuint(&encoder, count - now, "fail count");
    proto_bug_write_varuint(&encoder, this->craft_fails[id][rarity],
                            "attempts");
    proto_bug_write_varuint(&encoder, last_fails, "last attempts");
    proto_bug_write_float64(&encoder, xp_gain, "craft xp");
    rr_server_client_write_message(this, encoder.start,
                                   encoder.current - encoder.start);
}

#ifdef CTF
void rr_server_client_reset_ctf_data(struct rr_server_client *this)
{
    memset(this->checkpoint, 0, sizeof this->checkpoint);
    this->pvp_points = 0;
    this->experience = 0;
    for (uint32_t lvl = 2; lvl <= RR_CTF_START_LEVEL; ++lvl)
        this->experience += xp_to_reach_level(lvl);
    memset(this->inventory, 0, sizeof this->inventory);
    memset(this->craft_fails, 0, sizeof this->craft_fails);
    memset(this->mob_gallery, 0, sizeof this->mob_gallery);
    memset(this->saved_loadout, 0, sizeof this->saved_loadout);
    this->inventory[rr_petal_id_basic][rr_rarity_id_epic] = RR_CTF_START_PETALS;
    this->inventory[rr_petal_id_azalea][rr_rarity_id_epic] = RR_CTF_START_AZALEAS;
}
#endif

int rr_server_client_read_from_api(struct rr_server_client *this,
                                   struct rr_binary_encoder *encoder,
                                   size_t size)
{
    memset(this->tag, 0, sizeof this->tag);
    memset(this->inventory, 0, sizeof this->inventory);
    memset(this->craft_fails, 0, sizeof this->craft_fails);
    memset(this->mob_gallery, 0, sizeof this->mob_gallery);
    memset(this->saved_loadout, 0, sizeof this->saved_loadout);
    memset(this->saved_nickname, 0, sizeof this->saved_nickname);
    if (rr_binary_encoder_read_varuint(encoder) != this->nonce)
        return 0;
    rr_binary_encoder_read_nt_string(encoder, this->rivet_account.uuid);
    rr_binary_encoder_read_nt_string(encoder, this->rivet_account.token);
    rr_binary_encoder_read_nt_string(encoder, this->rivet_account.name);
    rr_binary_encoder_read_nt_string(encoder, this->rivet_account.id);
    rr_binary_encoder_read_nt_string(encoder, this->rivet_account.cg_id);
    // dev status is the is_dev flag of the account on the master, and it only counts while the
    // player has the dev hacks on (the switch of the main menu, sent when connecting). With the
    // hacks off a developer account is a normal one: its own inventory, saved as usual
    this->dev_account = rr_binary_encoder_read_uint8(encoder) != 0;
    this->dev = this->dev_account && this->dev_wanted;
    // (a new session: nothing of an earlier one is held against this account)
    this->temp_dev = 0;
    this->no_save = 0;
    if (this->dev)
    {
        memset(this->checkpoint, 0, sizeof this->checkpoint);
        this->experience = 0;
        for (uint32_t lvl = 2; lvl <= 140; ++lvl)
            this->experience += xp_to_reach_level(lvl);
        for (uint8_t id = 1; id < rr_petal_id_max; ++id)
            for (uint8_t rarity = 0; rarity < rr_rarity_id_max; ++rarity)
                this->inventory[id][rarity] = 1000;
        for (uint8_t id = 0; id < rr_mob_id_max; ++id)
            for (uint8_t rarity = 0; rarity < rr_rarity_id_max; ++rarity)
                this->mob_gallery[id][rarity] = 1;
        return 1;
    }
    this->experience = rr_binary_encoder_read_float64(encoder);
    this->pvp_points = rr_binary_encoder_read_varuint(encoder);
    this->pvp_best = this->pvp_points;
    this->lb_ancient_attempts = 0;
    this->lb_pvp_kills = 0;
    for (uint8_t biome = 0; biome < RR_CLIENT_SAVED_BIOMES; ++biome)
    {
        this->checkpoint[biome] = rr_binary_encoder_read_uint8(encoder);
        if (this->checkpoint[biome] >= RR_MAZES[biome].checkpoint_count)
            this->checkpoint[biome] = 0;
    }
    uint8_t id = rr_binary_encoder_read_uint8(encoder);
    while (id)
    {
        uint8_t rarity = rr_binary_encoder_read_uint8(encoder);
        uint64_t count = rr_binary_encoder_read_varuint(encoder);
        if (id < rr_petal_id_max && rarity < rr_rarity_id_max)
            this->inventory[id][rarity] = count;
        id = rr_binary_encoder_read_uint8(encoder);
    }
    id = rr_binary_encoder_read_uint8(encoder);
    while (id)
    {
        uint8_t rarity = rr_binary_encoder_read_uint8(encoder);
        uint32_t count = rr_binary_encoder_read_varuint(encoder);
        if (id < rr_petal_id_max && rarity < rr_rarity_id_max)
            this->craft_fails[id][rarity] = count;
        id = rr_binary_encoder_read_uint8(encoder);
    }
    // tail added by the C master: loadout and nickname
    id = rr_binary_encoder_read_uint8(encoder);
    while (id)
    {
        uint8_t rarity = rr_binary_encoder_read_uint8(encoder);
        uint64_t count = rr_binary_encoder_read_varuint(encoder);
        if (id - 1 < rr_mob_id_max && rarity < rr_rarity_id_max)
            this->mob_gallery[id - 1][rarity] = count;
        id = rr_binary_encoder_read_uint8(encoder);
    }
    uint8_t slot = rr_binary_encoder_read_uint8(encoder);
    while (slot)
    {
        uint8_t pid = rr_binary_encoder_read_uint8(encoder);
        uint8_t rarity = rr_binary_encoder_read_uint8(encoder);
        if (slot <= 20 && pid < rr_petal_id_max && rarity < rr_rarity_id_max)
        {
            this->saved_loadout[slot - 1].id = pid;
            this->saved_loadout[slot - 1].rarity = rarity;
        }
        slot = rr_binary_encoder_read_uint8(encoder);
    }
    char nickname[256];
    rr_binary_encoder_read_nt_string(encoder, nickname);
    strncpy(this->saved_nickname, nickname, sizeof this->saved_nickname - 1);
    // the tag of the account follows the nickname. A master from before the tags ends the
    // message there, and then the player has none. It is read byte by byte up to the end of
    // the message and cut to what a tag can hold
    size_t used = (size_t)(encoder->at - encoder->start);
    for (size_t n = 0; used < size && encoder->start[used] != 0 &&
                       n + 1 < sizeof this->tag;
         ++used, ++n)
        this->tag[n] = (char)encoder->start[used];
    return 1;
}

void rr_server_client_write_to_api(struct rr_server_client *this)
{
#ifdef CTF
    // saveless, nothing from a match is kept
    return;
#endif
    if (this->dev || this->no_save)
        return;
    struct rr_binary_encoder encoder;
    rr_binary_encoder_init(&encoder, outgoing_message);
    rr_binary_encoder_write_uint8(&encoder, 2);
    rr_binary_encoder_write_nt_string(&encoder, this->rivet_account.uuid);
    rr_binary_encoder_write_float64(&encoder, this->experience);
    rr_binary_encoder_write_varuint(&encoder, this->pvp_points);
    for (uint8_t biome = 0; biome < RR_CLIENT_SAVED_BIOMES; ++biome)
        rr_binary_encoder_write_uint8(&encoder, this->checkpoint[biome]);
    for (uint8_t id = 1; id < rr_petal_id_max; ++id)
        for (uint8_t rarity = 0; rarity < rr_rarity_id_max; ++rarity)
        {
            if (this->inventory[id][rarity] == 0)
                continue;
            rr_binary_encoder_write_uint8(&encoder, id);
            rr_binary_encoder_write_uint8(&encoder, rarity);
            rr_binary_encoder_write_varuint(&encoder,
                                            this->inventory[id][rarity]);
        }
    rr_binary_encoder_write_uint8(&encoder, 0);
    for (uint8_t id = 1; id < rr_petal_id_max; ++id)
        for (uint8_t rarity = 0; rarity < rr_rarity_id_max; ++rarity)
        {
            if (this->craft_fails[id][rarity] == 0)
                continue;
            rr_binary_encoder_write_uint8(&encoder, id);
            rr_binary_encoder_write_uint8(&encoder, rarity);
            rr_binary_encoder_write_varuint(&encoder,
                                            this->craft_fails[id][rarity]);
        }
    rr_binary_encoder_write_uint8(&encoder, 0);
    for (uint8_t id = 0; id < rr_mob_id_max; ++id)
        for (uint8_t rarity = 0; rarity < rr_rarity_id_max; ++rarity)
        {
            if (this->mob_gallery[id][rarity] == 0)
                continue;
            rr_binary_encoder_write_uint8(&encoder, id + 1);
            rr_binary_encoder_write_uint8(&encoder, rarity);
            rr_binary_encoder_write_varuint(&encoder,
                                            this->mob_gallery[id][rarity]);
        }
    rr_binary_encoder_write_uint8(&encoder, 0);
    for (uint8_t slot = 0; slot < 20; ++slot)
    {
        if (this->saved_loadout[slot].id == 0)
            continue;
        rr_binary_encoder_write_uint8(&encoder, slot + 1);
        rr_binary_encoder_write_uint8(&encoder, this->saved_loadout[slot].id);
        rr_binary_encoder_write_uint8(&encoder,
                                      this->saved_loadout[slot].rarity);
    }
    rr_binary_encoder_write_uint8(&encoder, 0);
    rr_binary_encoder_write_nt_string(&encoder, this->saved_nickname);
    // for the leaderboards: the attempts since the last save, the best PvP
    // score (this is called on every change of the points) and the players
    // killed in PvP since the last save
    if (this->pvp_points > this->pvp_best)
        this->pvp_best = this->pvp_points;
    rr_binary_encoder_write_varuint(&encoder, this->lb_ancient_attempts);
    rr_binary_encoder_write_varuint(&encoder, this->pvp_best);
    rr_binary_encoder_write_varuint(&encoder, this->lb_pvp_kills);
    this->lb_ancient_attempts = 0;
    this->lb_pvp_kills = 0;
    lws_write(this->server->api_client, encoder.start,
              encoder.at - encoder.start, LWS_WRITE_BINARY);
}