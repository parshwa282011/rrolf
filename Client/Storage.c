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

#include <Client/Storage.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif
#ifdef RR_NATIVE
#include <Client/Native/Host.h>
extern struct rr_host const *rr_host_table;
#endif

#include <Client/Game.h>
#include <Shared/Binary.h>

char storage_buf1[8 * 1024] = {0};
char storage_buf2[8 * 1024] = {0};

uint32_t rr_local_storage_get_string(char *name)
{
#ifdef __EMSCRIPTEN__
    return EM_ASM_INT(
        {
            let string = UTF8ToString($0);
            if (!window.localStorage[string])
                return 0;
            string = new TextEncoder().encode(window.localStorage[string]);
            HEAPU8.set(string, $1);
            return string.length;
        },
        name, storage_buf1);
#elif defined(RR_NATIVE)
    if (rr_host_table != NULL && rr_host_table->storage_get != NULL)
        return rr_host_table->storage_get(rr_host_table->user, name,
                                          storage_buf1, sizeof storage_buf1);
#endif

    return 0;
}

void rr_local_storage_store_string(char *name, char *contents)
{
#ifdef __EMSCRIPTEN__
    EM_ASM(
        {
            const string = UTF8ToString($0);
            const string2 = UTF8ToString($1);
            window.localStorage[string] = string2;
        },
        name, contents);
#elif defined(RR_NATIVE)
    if (rr_host_table != NULL && rr_host_table->storage_set != NULL)
        rr_host_table->storage_set(rr_host_table->user, name, contents);
#endif
}

void rr_local_storage_store_bytes(char *label, void const *bytes, uint64_t size)
{
    int new_size = rr_base_64_encode(storage_buf1, bytes, size);
#ifdef __EMSCRIPTEN__
    EM_ASM(
        {
            const string = UTF8ToString($0);
            const bytes =
                new TextDecoder().decode(HEAPU8.subarray($1, $1 + $2 - 1));

            window.localStorage[string] = bytes;
        },
        label, storage_buf1, new_size);
#elif defined(RR_NATIVE)
    (void)new_size;
    if (rr_host_table != NULL && rr_host_table->storage_set != NULL)
        rr_host_table->storage_set(rr_host_table->user, label, storage_buf1);
#endif
}

uint32_t rr_local_storage_get_bytes(char *label, void *bytes)
{
#ifdef __EMSCRIPTEN__
    int len = EM_ASM_INT(
        {
            const string = UTF8ToString($0);
            let bytes = window.localStorage[string];
            if (!bytes)
                return 0;
            HEAPU8.set(new TextEncoder().encode(bytes), $1);
            return bytes.length;
        },
        label, storage_buf1);
    return rr_base_64_decode(bytes, storage_buf1);
#elif defined(RR_NATIVE)
    if (rr_host_table != NULL && rr_host_table->storage_get != NULL)
    {
        uint32_t len = rr_host_table->storage_get(
            rr_host_table->user, label, storage_buf1, sizeof storage_buf1 - 1);
        if (len == 0)
            return 0;
        storage_buf1[len] = 0;
        return rr_base_64_decode(bytes, storage_buf1);
    }
#endif
    return 0;
}

#define STORE_ID_RARITY(encoder, start, id_count, rarity_count)                \
    {                                                                          \
        for (uint8_t id = 0; id < id_count; ++id)                              \
        {                                                                      \
            for (uint8_t rarity = 0; rarity < rarity_count; ++rarity)          \
            {                                                                  \
                if (start[id][rarity] == 0)                                    \
                    continue;                                                  \
                rr_binary_encoder_write_uint8(encoder, id + 1);                \
                rr_binary_encoder_write_uint8(encoder, rarity);                \
                rr_binary_encoder_write_varuint(encoder, start[id][rarity]);   \
            }                                                                  \
        }                                                                      \
        rr_binary_encoder_write_uint8(encoder, 0);                             \
    }

#define STORE_LOADOUT                                                          \
    {                                                                          \
        for (uint32_t n = 0; n < RR_MAX_SLOT_COUNT * 2; ++n)                   \
        {                                                                      \
            if (this->cache.loadout[n].id == 0)                                \
                continue;                                                      \
            rr_binary_encoder_write_uint8(&encoder, n + 1);                    \
            rr_binary_encoder_write_uint8(&encoder,                            \
                                          this->cache.loadout[n].id);          \
            rr_binary_encoder_write_uint8(&encoder,                            \
                                          this->cache.loadout[n].rarity);      \
        }                                                                      \
        rr_binary_encoder_write_uint8(&encoder, 0);                            \
    }

#define READ_LOADOUT                                                           \
    {                                                                          \
        uint8_t pos = rr_binary_encoder_read_uint8(&decoder);                  \
        while (pos && pos <= RR_MAX_SLOT_COUNT * 2)                            \
        {                                                                      \
            this->cache.loadout[pos - 1].id =                                  \
                rr_binary_encoder_read_uint8(&decoder);                        \
            this->cache.loadout[pos - 1].rarity =                              \
                rr_binary_encoder_read_uint8(&decoder);                        \
            pos = rr_binary_encoder_read_uint8(&decoder);                      \
        }                                                                      \
    }

// the ids and rarities that are in the table are kept, the others (a cache written by a newer
// client, which has more mobs or petals) are read and left out
#define GET_ID_RARITY(encoder, start, id_count, rarity_count)                  \
    {                                                                          \
        uint8_t id = rr_binary_encoder_read_uint8(encoder);                    \
        while (id)                                                             \
        {                                                                      \
            uint8_t rarity = rr_binary_encoder_read_uint8(encoder);            \
            uint64_t count = rr_binary_encoder_read_varuint(encoder);          \
            if (id - 1 < (id_count) && rarity < (rarity_count))                \
                start[id - 1][rarity] = count;                                 \
            id = rr_binary_encoder_read_uint8(encoder);                        \
        }                                                                      \
    }

void rr_game_cache_data(struct rr_game *this)
{
    struct rr_binary_encoder encoder;
    rr_binary_encoder_init(&encoder, (uint8_t *)storage_buf2);
    STORE_LOADOUT;
    STORE_ID_RARITY(&encoder, this->inventory, rr_petal_id_max,
                    rr_rarity_id_max);
    STORE_ID_RARITY(&encoder, this->cache.mob_kills, rr_mob_id_max,
                    rr_rarity_id_max);
    rr_binary_encoder_write_uint8(&encoder, this->cache.show_coordinates);
    rr_binary_encoder_write_uint8(&encoder, this->cache.screen_shake);
    rr_binary_encoder_write_uint8(&encoder, this->cache.show_hitboxes);
    rr_binary_encoder_write_uint8(&encoder, this->cache.use_mouse);
    rr_binary_encoder_write_nt_string(&encoder, this->cache.nickname);
    rr_binary_encoder_write_float64(&encoder, this->cache.experience);
    rr_binary_encoder_write_uint8(&encoder, this->cache.disable_leave_hotkey);
    rr_binary_encoder_write_uint8(&encoder, this->selected_biome);
    rr_binary_encoder_write_varuint(&encoder, this->dev_flag);
    rr_binary_encoder_write_uint8(&encoder, this->cache.hide_drops_below);
    rr_local_storage_store_bytes("rrolf_account_data", encoder.start,
                                 encoder.at - encoder.start);
}

void rr_game_cache_load(struct rr_game *this)
{
    struct rr_binary_encoder decoder;
    rr_local_storage_get_bytes("rrolf_account_data", storage_buf2);
    rr_binary_encoder_init(&decoder, (uint8_t *)storage_buf2);
    READ_LOADOUT;
    GET_ID_RARITY(&decoder, this->inventory, rr_petal_id_max, rr_rarity_id_max);
    GET_ID_RARITY(&decoder, this->cache.mob_kills, rr_mob_id_max,
                  rr_rarity_id_max);
    this->cache.show_coordinates = rr_binary_encoder_read_uint8(&decoder) & 1;
    this->cache.screen_shake = rr_binary_encoder_read_uint8(&decoder) & 1;
    this->cache.show_hitboxes = rr_binary_encoder_read_uint8(&decoder) & 1;
    this->cache.use_mouse = rr_binary_encoder_read_uint8(&decoder) & 1;
    rr_binary_encoder_read_nt_string(&decoder, this->cache.nickname);
    this->cache.experience = rr_binary_encoder_read_float64(&decoder);
    this->cache.disable_leave_hotkey =
        rr_binary_encoder_read_uint8(&decoder) & 1;
    this->selected_biome = rr_binary_encoder_read_uint8(&decoder);
    this->dev_flag = rr_binary_encoder_read_varuint(&decoder);
    // (not there in what an older client kept: reads as 0, show every drop)
    this->cache.hide_drops_below = rr_binary_encoder_read_uint8(&decoder);
    if (this->cache.hide_drops_below >= rr_rarity_id_max)
        this->cache.hide_drops_below = 0;
}