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

#include <Shared/Entity.h>
#include <Shared/StaticData.h>

#define SPATIAL_HASH_GRID_SIZE (1024)
#define RR_SPATIAL_HASH_GRID_LENGTH                                            \
    (((RR_ARENA_LENGTH + SPATIAL_HASH_GRID_SIZE - 1) / SPATIAL_HASH_GRID_SIZE))
#define RR_SPATIAL_HASH_CELL_MAX_ENTITY_COUNT (2048)

struct rr_simulation;

struct rr_spatial_hash_cell
{
    uint32_t entities_in_use;
    EntityIdx entities[RR_SPATIAL_HASH_CELL_MAX_ENTITY_COUNT];
};

// something a mob may go for (see Server/EntityDetection.c) and the cell it is in
struct rr_spatial_hash_target
{
    EntityIdx entity;
    uint16_t cell_x;
    uint16_t cell_y;
};

struct rr_spatial_hash
{
    struct rr_spatial_hash_cell *cells;
    struct rr_simulation *simulation;
    uint32_t size;
    // one bit per cell: it has entities. The cells are ~4 KB each (the main
    // arena's are 26 MB), so reset, collide and query only look at a cell when
    // its bit says there is something in it, which keeps them out of the
    // memory bus when almost every cell is empty
    uint64_t *used_bits;
    uint32_t used_words;
    // The few entities a mob can go for (flowers and what belongs to the
    // players), in the order a query of the cells would find them, so a mob that
    // looks for something to attack walks this short list instead of every cell
    // around it. Filled by rr_spatial_hash_add_target, sorted by
    // rr_spatial_hash_finish_targets once per tick
    struct rr_spatial_hash_target *targets;
    uint32_t target_count;
    uint32_t target_cap;
};

void rr_spatial_hash_init(struct rr_spatial_hash *, struct rr_simulation *,
                          float);
void rr_spatial_hash_free(struct rr_spatial_hash *);
void rr_spatial_hash_insert(struct rr_spatial_hash *, EntityIdx);
// the entity is a target as well (after rr_spatial_hash_insert of it, same tick)
void rr_spatial_hash_add_target(struct rr_spatial_hash *, EntityIdx);
// all targets are in: puts them in the order of a query
void rr_spatial_hash_finish_targets(struct rr_spatial_hash *);
void rr_spatial_hash_update(struct rr_spatial_hash *, EntityIdx);
void rr_spatial_hash_query(struct rr_spatial_hash *, float, float, float, float,
                           void *, void (*)(EntityIdx, void *));
// the same as rr_spatial_hash_query, but only the targets are visited (the
// others would have been ignored by the callback anyway), in the same order
void rr_spatial_hash_query_targets(struct rr_spatial_hash *, float, float,
                                   float, float, void *,
                                   void (*)(EntityIdx, void *));
void rr_spatial_hash_find_possible_collisions(struct rr_spatial_hash *, void *,
                                              void (*)(struct rr_simulation *,
                                                       EntityIdx, EntityIdx,
                                                       void *));
void rr_spatial_hash_reset(struct rr_spatial_hash *);