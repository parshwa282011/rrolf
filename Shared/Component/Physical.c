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

#include <Shared/Component/Physical.h>

#include <string.h>

#include <Shared/pb.h>

enum
{
    state_flags_y = 0b00001,
    state_flags_radius = 0b00010,
    state_flags_angle = 0b00100,
    state_flags_x = 0b01000,
    state_flags_all = 0b01111
};

// The fields go over the wire in this order. angle, x and y do not go as the
// float32 they are: an angle as a 16 bit fraction of a turn (about 1/10000 of a
// radian) and a position as a number of 1/16 units from -8192 (see below). Both
// are finer than anything a screen can show. Together x, y and angle go from
// 12 bytes to about 8 (2 for the angle, 3 for each position)
#define PHYSICAL_POSITION_OFFSET 8192.0f
#define PHYSICAL_POSITION_STEPS 16.0f

void rr_component_physical_init(struct rr_component_physical *this,
                                struct rr_simulation *simulation)
{
    memset(this, 0, sizeof *this);
    RR_SERVER_ONLY(this->mass = 1;)
    RR_SERVER_ONLY(this->acceleration_scale = 1;)
    RR_SERVER_ONLY(this->knockback_scale = 1;)
    RR_SERVER_ONLY(this->aggro_range_multiplier = 1;)
    RR_SERVER_ONLY(this->shell_ignore_ticks = 5 * 25;)
}

void rr_component_physical_free(struct rr_component_physical *this,
                                struct rr_simulation *simulation)
{
}

#ifdef RR_SERVER
#include <math.h>

#include <Shared/Component/PlayerInfo.h>

static uint64_t encode_position(float v)
{
    float steps = (v + PHYSICAL_POSITION_OFFSET) * PHYSICAL_POSITION_STEPS;
    return steps <= 0 ? 0 : (uint64_t)(steps + 0.5f);
}

static uint16_t encode_angle(float angle)
{
    float turns = fmodf(angle, 2 * (float)M_PI) / (2 * (float)M_PI);
    if (turns < 0)
        turns += 1;
    return (uint16_t)((uint32_t)(turns * 65536.0f + 0.5f) & 0xffff);
}

// How far from the middle of what a client sees a wild mob has to be for its
// movement to be sent every other tick instead of every tick (as a part of the
// way to the edge of what is sent at all, see rr_simulation_find_entities_in_view)
#define PHYSICAL_FAR_FRACTION 0.7f

static uint8_t is_far_for(struct rr_component_physical *this,
                          struct rr_component_player_info *client)
{
    float view_width = 1280.0f / client->camera_fov;
    float view_height = 720.0f / client->camera_fov;
    return fabsf(this->x - client->camera_x) > PHYSICAL_FAR_FRACTION * view_width ||
           fabsf(this->y - client->camera_y) > PHYSICAL_FAR_FRACTION * view_height;
}

void rr_component_physical_write(struct rr_component_physical *this,
                                 struct proto_bug *encoder, int is_creation,
                                 struct rr_component_player_info *client)
{
    uint64_t state = this->protocol_state | (state_flags_all * is_creation);
    if (!is_creation && this->holds_back_far)
    {
        // What a far away wild mob did on a tick it was left out is sent on the
        // next one, so its last position is never lost; they take turns by their
        // id so that not all of them are held back on the same tick
        uint64_t moves = state_flags_x | state_flags_y | state_flags_angle;
        state |= this->last_protocol_state & moves;
        if (((this->hold_phase ^ this->parent_id) & 1) && is_far_for(this, client))
            state &= ~moves;
    }
    proto_bug_write_varuint(encoder, state, "physical component state");
    if (state & state_flags_angle)
    {
        // two bytes by hand: proto_bug_write_uint16 / read_uint16 do not give back what they were given
        uint16_t angle = encode_angle(this->angle);
        proto_bug_write_uint8(encoder, angle & 0xff, "field angle low");
        proto_bug_write_uint8(encoder, angle >> 8, "field angle high");
    }
    if (state & state_flags_radius)
        proto_bug_write_float32(encoder, this->radius, "field radius");
    if (state & state_flags_x)
        proto_bug_write_varuint(encoder, encode_position(this->x), "field x");
    if (state & state_flags_y)
        proto_bug_write_varuint(encoder, encode_position(this->y), "field y");
}

RR_DEFINE_PUBLIC_FIELD(physical, float, x)
RR_DEFINE_PUBLIC_FIELD(physical, float, y)
RR_DEFINE_PUBLIC_FIELD(physical, float, angle)
RR_DEFINE_PUBLIC_FIELD(physical, float, radius)
#endif

#ifdef RR_CLIENT
#include <math.h>

void rr_component_physical_read(struct rr_component_physical *this,
                                struct proto_bug *encoder)
{
    uint64_t state =
        proto_bug_read_varuint(encoder, "physical component state");
    if (state & state_flags_angle)
    {
        uint32_t low = proto_bug_read_uint8(encoder, "field angle low");
        uint32_t high = proto_bug_read_uint8(encoder, "field angle high");
        this->angle = (low | high << 8) * (2 * (float)M_PI / 65536.0f);
    }
    if (state & state_flags_radius)
        this->radius = proto_bug_read_float32(encoder, "field radius");
    if (state & state_flags_x)
        this->x = proto_bug_read_varuint(encoder, "field x") /
                      PHYSICAL_POSITION_STEPS -
                  PHYSICAL_POSITION_OFFSET;
    if (state & state_flags_y)
        this->y = proto_bug_read_varuint(encoder, "field y") /
                      PHYSICAL_POSITION_STEPS -
                  PHYSICAL_POSITION_OFFSET;
}
#endif
