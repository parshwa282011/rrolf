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

#include <Shared/SimulationCommon.h>

EntityIdx rr_simulation_alloc_entity(struct rr_simulation *);
EntityIdx rr_simulation_alloc_petal(struct rr_simulation *, EntityIdx, float,
                                    float, uint8_t, uint8_t, EntityIdx);
EntityIdx rr_simulation_alloc_mob(struct rr_simulation *, EntityIdx, float,
                                  float, enum rr_mob_id, enum rr_rarity_id,
                                  enum rr_simulation_team_id);
EntityIdx rr_simulation_alloc_player(struct rr_simulation *, EntityIdx,
                                     EntityIdx);

// The boss tag (the developer menu): which mobs can be one, and making a mob one: 10x the
// health, 2x the damage, 5x the size, and the ability of its kind (Server/System/Boss.c).
// A centipede becomes a boss from head to tail.
uint8_t rr_mob_can_be_boss(enum rr_mob_id);
void rr_simulation_make_boss(struct rr_simulation *, EntityIdx);
