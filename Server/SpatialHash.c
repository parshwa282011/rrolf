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

#include <Server/SpatialHash.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <Shared/Bitset.h>
#include <Shared/SimulationCommon.h>

#define spatial_hash_get(x, y) &this->cells[(x) * this->size + (y)]
void rr_spatial_hash_init(struct rr_spatial_hash *this,
                          struct rr_simulation *simulation, float size)
{
    memset(this, 0, sizeof *this);
    this->size = (size + SPATIAL_HASH_GRID_SIZE - 0.1) / SPATIAL_HASH_GRID_SIZE;
    this->simulation = simulation;
    this->cells =
        calloc(sizeof(struct rr_spatial_hash_cell), this->size * this->size);
    this->used_words = (this->size * this->size + 63) / 64;
    this->used_bits = calloc(sizeof(uint64_t), this->used_words);
}

void rr_spatial_hash_free(struct rr_spatial_hash *this)
{
    free(this->cells);
    free(this->used_bits);
    free(this->targets);
    this->cells = NULL;
    this->used_bits = NULL;
    this->targets = NULL;
    this->used_words = this->target_count = this->target_cap = 0;
}

#define spatial_hash_used(this, idx)                                           \
    ((this)->used_bits[(idx) >> 6] >> ((idx) & 63) & 1)

void rr_spatial_hash_insert(struct rr_spatial_hash *this, EntityIdx entity)
{
    struct rr_component_physical *physical =
        rr_simulation_get_physical(this->simulation, entity);

    // force positions unsigned for a significantly better hash function
    uint32_t x =
        rr_fclamp(physical->x, physical->radius,
                  this->size * SPATIAL_HASH_GRID_SIZE - physical->radius) /
        SPATIAL_HASH_GRID_SIZE;
    uint32_t y =
        rr_fclamp(physical->y, physical->radius,
                  this->size * SPATIAL_HASH_GRID_SIZE - physical->radius) /
        SPATIAL_HASH_GRID_SIZE;
    struct rr_spatial_hash_cell *cell = spatial_hash_get(x, y);
    cell->entities[cell->entities_in_use++] = entity;
    uint32_t idx = x * this->size + y;
    this->used_bits[idx >> 6] |= 1ull << (idx & 63);
}

void rr_spatial_hash_add_target(struct rr_spatial_hash *this, EntityIdx entity)
{
    struct rr_component_physical *physical =
        rr_simulation_get_physical(this->simulation, entity);
    // the same cell rr_spatial_hash_insert put it in
    uint32_t x =
        rr_fclamp(physical->x, physical->radius,
                  this->size * SPATIAL_HASH_GRID_SIZE - physical->radius) /
        SPATIAL_HASH_GRID_SIZE;
    uint32_t y =
        rr_fclamp(physical->y, physical->radius,
                  this->size * SPATIAL_HASH_GRID_SIZE - physical->radius) /
        SPATIAL_HASH_GRID_SIZE;
    if (this->target_count == this->target_cap)
    {
        this->target_cap = this->target_cap ? this->target_cap * 2 : 64;
        this->targets = realloc(this->targets,
                                this->target_cap * sizeof *this->targets);
    }
    struct rr_spatial_hash_target *t = &this->targets[this->target_count++];
    t->entity = entity;
    t->cell_x = x;
    t->cell_y = y;
}

void rr_spatial_hash_finish_targets(struct rr_spatial_hash *this)
{
    // a query goes over the cells row by row (y, then x), and over the
    // entities of a cell in the order they were put in. An insertion sort that
    // keeps equal cells as they are gives exactly that, and there are few
    for (uint32_t i = 1; i < this->target_count; ++i)
    {
        struct rr_spatial_hash_target t = this->targets[i];
        uint32_t key = (uint32_t)t.cell_y << 16 | t.cell_x;
        uint32_t j = i;
        while (j > 0 &&
               ((uint32_t)this->targets[j - 1].cell_y << 16 |
                this->targets[j - 1].cell_x) > key)
        {
            this->targets[j] = this->targets[j - 1];
            --j;
        }
        this->targets[j] = t;
    }
}

void rr_spatial_hash_update(struct rr_spatial_hash *this, EntityIdx entity) {}

void rr_spatial_hash_query(struct rr_spatial_hash *this, float fx, float fy,
                           float fw, float fh, void *user_captures,
                           void (*cb)(EntityIdx, void *))
{
    float x = fmaxf(fx - fw, 0);
    float y = fmaxf(fy - fh, 0);
    // should not take in an entity id like insert does. the reason is so stuff
    // like ai can query a large radius without a viewing entity
    uint32_t s_x =
        rr_fclamp((fx - fw - SPATIAL_HASH_GRID_SIZE) / SPATIAL_HASH_GRID_SIZE,
                  0, this->size - 1);

    uint32_t s_y =
        rr_fclamp((fy - fh - SPATIAL_HASH_GRID_SIZE) / SPATIAL_HASH_GRID_SIZE,
                  0, this->size - 1);

    uint32_t e_x =
        rr_fclamp((fx + fw + SPATIAL_HASH_GRID_SIZE) / SPATIAL_HASH_GRID_SIZE,
                  0, this->size - 1);

    uint32_t e_y =
        rr_fclamp((fy + fh + SPATIAL_HASH_GRID_SIZE) / SPATIAL_HASH_GRID_SIZE,
                  0, this->size - 1);

    for (uint32_t y = s_y; y <= e_y; y++)
        for (uint32_t x = s_x; x <= e_x; x++)
        {
            if (!spatial_hash_used(this, x * this->size + y))
                continue;
            struct rr_spatial_hash_cell *cell = spatial_hash_get(x, y);
            for (uint64_t i = 0; i < cell->entities_in_use; i++)
                cb(cell->entities[i], user_captures);
        }
}

void rr_spatial_hash_query_targets(struct rr_spatial_hash *this, float fx,
                                   float fy, float fw, float fh,
                                   void *user_captures,
                                   void (*cb)(EntityIdx, void *))
{
    // the cells rr_spatial_hash_query goes over
    uint32_t s_x =
        rr_fclamp((fx - fw - SPATIAL_HASH_GRID_SIZE) / SPATIAL_HASH_GRID_SIZE,
                  0, this->size - 1);
    uint32_t s_y =
        rr_fclamp((fy - fh - SPATIAL_HASH_GRID_SIZE) / SPATIAL_HASH_GRID_SIZE,
                  0, this->size - 1);
    uint32_t e_x =
        rr_fclamp((fx + fw + SPATIAL_HASH_GRID_SIZE) / SPATIAL_HASH_GRID_SIZE,
                  0, this->size - 1);
    uint32_t e_y =
        rr_fclamp((fy + fh + SPATIAL_HASH_GRID_SIZE) / SPATIAL_HASH_GRID_SIZE,
                  0, this->size - 1);
    for (uint32_t i = 0; i < this->target_count; ++i)
    {
        struct rr_spatial_hash_target *t = &this->targets[i];
        if (t->cell_y < s_y)
            continue;
        if (t->cell_y > e_y)
            break; // sorted by row
        if (t->cell_x < s_x || t->cell_x > e_x)
            continue;
        cb(t->entity, user_captures);
    }
}

void rr_spatial_hash_find_possible_collisions(
    struct rr_spatial_hash *this, void *user_captures,
    void (*cb)(struct rr_simulation *, EntityIdx, EntityIdx, void *))
{
    // the cells in use, in the order of the cells themselves (x, then y)
    for (uint32_t w = 0; w < this->used_words; ++w)
    {
        uint64_t bits = this->used_bits[w];
        while (bits)
        {
            uint32_t idx = w * 64 + __builtin_ctzll(bits);
            bits &= bits - 1;
            uint64_t x = idx / this->size;
            uint64_t y = idx % this->size;
            struct rr_spatial_hash_cell *cell = spatial_hash_get(x, y);
            for (uint64_t i = 0; i < cell->entities_in_use; ++i)
            {
                for (uint64_t j = i + 1; j < cell->entities_in_use; ++j)
                    cb(this->simulation, cell->entities[i], cell->entities[j],
                       user_captures);
                if (x > 0)
                {
                    struct rr_spatial_hash_cell *adj =
                        spatial_hash_get(x - 1, y);
                    for (uint64_t j = 0; j < adj->entities_in_use; ++j)
                        cb(this->simulation, cell->entities[i],
                           adj->entities[j], user_captures);
                    if (y > 0)
                    {
                        struct rr_spatial_hash_cell *adj =
                            spatial_hash_get(x - 1, y - 1);
                        for (uint64_t j = 0; j < adj->entities_in_use; ++j)
                            cb(this->simulation, cell->entities[i],
                               adj->entities[j], user_captures);
                    }
                }
                if (y > 0)
                {
                    struct rr_spatial_hash_cell *adj =
                        spatial_hash_get(x, y - 1);
                    for (uint64_t j = 0; j < adj->entities_in_use; ++j)
                        cb(this->simulation, cell->entities[i],
                           adj->entities[j], user_captures);
                    if (x + 1 < this->size)
                    {
                        struct rr_spatial_hash_cell *adj =
                            spatial_hash_get(x + 1, y - 1);
                        for (uint64_t j = 0; j < adj->entities_in_use; ++j)
                            cb(this->simulation, cell->entities[i],
                               adj->entities[j], user_captures);
                    }
                }
            }
        }
    }
}

void rr_spatial_hash_reset(struct rr_spatial_hash *this)
{
    for (uint32_t w = 0; w < this->used_words; ++w)
    {
        uint64_t bits = this->used_bits[w];
        while (bits)
        {
            this->cells[w * 64 + __builtin_ctzll(bits)].entities_in_use = 0;
            bits &= bits - 1;
        }
        this->used_bits[w] = 0;
    }
    this->target_count = 0;
}
