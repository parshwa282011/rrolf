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

void rr_simulation_tick(struct rr_simulation *);

int rr_simulation_entity_alive(struct rr_simulation *,
                               EntityHash); // stricter version

EntityHash rr_simulation_get_entity_hash(struct rr_simulation *, EntityIdx);

// How many flowers are in each ant hole and beehive. Counted once at the start
// of every tick (rr_system_collision_detection_tick)
void rr_simulation_count_occupants(struct rr_simulation *);
// Is this mob in an ant hole or a beehive that nobody is in? Nobody can see it
// or reach it, so for as long as that is so it is left out of the tick: it does
// not move, think, hatch or touch anything, and it picks up where it was when
// somebody comes in
uint8_t rr_simulation_mob_asleep(struct rr_simulation *, EntityIdx);
