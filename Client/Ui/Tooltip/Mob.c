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

#include <Client/Ui/Ui.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <Client/Assets/RenderFunctions.h>
#include <Client/Game.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Ui/Engine.h>

#include <Shared/StaticData.h>
#include <Shared/Utilities.h>

static void get_count(struct rr_ui_element *this, struct rr_game *game)
{
    struct rr_ui_dynamic_text_metadata *data = this->data;
    struct rr_ui_tooltip_metadata *tooltip_data = data->data;
    if (tooltip_data->count)
        sprintf(data->text, "x%llu", (unsigned long long)tooltip_data->count);
    else
        data->text[0] = 0;
}

static void inventory_button_on_render(struct rr_ui_element *this,
                                       struct rr_game *game)
{
    struct rr_id_rarity_pair *data = this->data;
    struct rr_renderer *renderer = game->renderer;
    rr_renderer_scale(renderer, renderer->scale * this->width / 60);
    rr_renderer_draw_background(renderer, data->rarity, 1);
    rr_renderer_draw_petal_with_name(renderer, data->id, data->rarity);
}

static struct rr_ui_element *tooltip_petal_icon_init(uint8_t id, uint8_t rarity)
{
    struct rr_ui_element *this = rr_ui_element_init();
    struct rr_id_rarity_pair *data = malloc(sizeof *data);
    data->id = id;
    data->rarity = rarity;
    this->data = data;
    this->abs_width = this->abs_height = this->width = this->height = 40;
    this->on_render = inventory_button_on_render;
    return this;
}

static void add_label_line(struct rr_ui_element *, char const *, char *);

// 25%, 0.15%, 0.003%: as many decimals as it takes to show something
static char *percent_text(float pct)
{
    char *d = malloc(16);
    if (pct >= 10)
        sprintf(d, "%.0f%%", pct);
    else if (pct >= 1)
        sprintf(d, "%.1f%%", pct);
    else if (pct >= 0.1)
        sprintf(d, "%.2f%%", pct);
    else
        sprintf(d, "%.3f%%", pct);
    return d;
}

// What a snail that gets home gives the players near it, see reward_players in
// Server/Snail.c: nazars by the table, and for shell and mint exactly one, its
// rarity rolled from RR_SNAIL_REWARD_TIER_CHANCE. A snail has no loot[] of its own
static void add_snail_drops(struct rr_ui_element *this, uint8_t rarity)
{
    rr_ui_container_add_element(
        this, rr_ui_set_justify(
                  rr_ui_text_init("Rewards for those near it at the hole", 12,
                                  0xffafafaf),
                  -1, 0));
    if (rarity >= RR_SNAIL_MIN_RARITY)
    {
        float total = 0;
        for (uint8_t r = 0; r < rr_rarity_id_max; ++r)
            total += RR_SNAIL_RARITY_WEIGHTS[r];
        char *text = malloc(16);
        sprintf(text, "%.3g%%", 100 * RR_SNAIL_RARITY_WEIGHTS[rarity] / total);
        add_label_line(this, "Chance a snail run is this rarity: ", text);
    }
    if (rarity < RR_SNAIL_MIN_RARITY)
    {
        rr_ui_container_add_element(
            this, rr_ui_set_justify(rr_ui_text_init("Never found below Epic", 11,
                                                    0xffffffff),
                                    -1, 0));
        return;
    }
    static uint8_t const rewards[3] = {rr_petal_id_nazar, rr_petal_id_shell,
                                       rr_petal_id_mint};
    for (uint8_t i = 0; i < 3; ++i)
    {
        uint8_t petal = rewards[i];
        uint8_t min = RR_PETAL_DATA[petal].min_rarity;
        struct rr_ui_element *row =
            rr_ui_h_container_init(rr_ui_container_init(), 0, 10, NULL);
        for (uint8_t r = 0; r < rr_rarity_id_max; ++r)
        {
            float pct = 0;
            if (petal == rr_petal_id_nazar)
                pct = RR_SNAIL_NAZAR_CHANCE[rarity][r];
            else
            {
                // a roll below the petal's lowest rarity gives the lowest
                for (uint8_t below = 0; below < 4; ++below)
                {
                    int given = (int)rarity - below;
                    if (given < min)
                        given = min;
                    if (given == r)
                        pct += RR_SNAIL_REWARD_TIER_CHANCE[rarity][below];
                }
            }
            if (pct <= 0)
                continue;
            rr_ui_container_add_element(
                row, rr_ui_v_container_init(
                         rr_ui_container_init(), 0, 5,
                         tooltip_petal_icon_init(petal, r),
                         rr_ui_text_init(percent_text(pct), 11, 0xffffffff),
                         NULL));
        }
        if (row->elements.size == 0)
            continue;
        rr_ui_h_container_set(row);
        row->width = row->abs_width;
        row->height = row->abs_height;
        rr_ui_container_add_element(this, rr_ui_set_justify(row, -1, -1));
    }
}

static void add_label_line(struct rr_ui_element *this, char const *label,
                           char *value)
{
    rr_ui_container_add_element(
        this, rr_ui_set_justify(
                  rr_ui_h_container_init(
                      rr_ui_container_init(), 0, 0,
                      rr_ui_text_init((char *)label, 12, 0xffffd966),
                      rr_ui_text_init(value, 12, 0xffffffff), NULL),
                  -1, 0));
}

// What a mob makes besides itself: plants that leave a hive or a hole behind
// when they die (Shared/Component/Mob.c), the queen ant's eggs and what they
// become (Server/MobAi/Ant.c). The numbers are the ones the server uses
static void add_spawn_lines(struct rr_ui_element *this, uint8_t id,
                            uint8_t rarity)
{
    char *text = malloc(96);
    switch (id)
    {
    case rr_mob_id_tree:
        sprintf(text, "%s of %.0f%%, as rare as the tree",
                RR_MOB_NAMES[rr_mob_id_beehive],
                100 * RR_BEEHIVE_FROM_TREE_CHANCE);
        add_label_line(this, "May leave behind: ", text);
        break;
    case rr_mob_id_bush:
        sprintf(text, "%s of %.0f%%, as rare as the bush",
                RR_MOB_NAMES[rr_mob_id_ant_hole],
                100 * RR_ANT_HOLE_FROM_BUSH_CHANCE);
        add_label_line(this, "May leave behind: ", text);
        break;
    case rr_mob_id_fern:
        sprintf(text, "%s of %.0f%% in the Garden",
                RR_MOB_NAMES[rr_mob_id_ant_hole],
                100 * RR_ANT_HOLE_FROM_FERN_CHANCE);
        add_label_line(this, "May leave behind: ", text);
        break;
    case rr_mob_id_queen_ant:
        sprintf(text, "%s every 8s, up to %u at a time",
                RR_MOB_NAMES[rr_mob_id_ant_egg],
                RR_ANT_HOLE_RARITY_SCALING[rarity].egg_count);
        add_label_line(this, "Lays: ", text);
        break;
    case rr_mob_id_ant_egg:
        sprintf(text, "%s after 6 to 9s", RR_MOB_NAMES[rr_mob_id_baby_ant]);
        add_label_line(this, "Hatches into: ", text);
        break;
    default:
        free(text);
        return;
    }
}

struct rr_ui_element *rr_ui_mob_tooltip_init(uint8_t id, uint8_t rarity)
{
    char *hp = malloc((sizeof *hp) * 16);
    rr_sprintf(hp,
               RR_MOB_DATA[id].health * RR_MOB_RARITY_SCALING[rarity].health);
    char *dmg = malloc((sizeof *dmg) * 16);
    rr_sprintf(dmg,
               RR_MOB_DATA[id].damage * RR_MOB_RARITY_SCALING[rarity].damage);

    struct rr_ui_tooltip_metadata *tooltip_data = malloc(sizeof *tooltip_data);
    tooltip_data->id = id;
    tooltip_data->rarity = rarity;
    struct rr_ui_element *count = rr_ui_dynamic_text_init(16, 0xffffffff,
                                                          get_count);
    struct rr_ui_dynamic_text_metadata *d_data = count->data;
    d_data->data = tooltip_data;
    struct rr_ui_element *this = rr_ui_set_background(
        rr_ui_v_container_init(
            rr_ui_tooltip_container_init(), 10, 5,
            rr_ui_set_justify(
                rr_ui_h_container_init(rr_ui_container_init(), 0, 10,
                    rr_ui_text_init(RR_MOB_NAMES[id], 24, 0xffffffff),
                    count,
                    NULL
                ),
            -1, -1),
            rr_ui_set_justify(rr_ui_text_init(RR_RARITY_NAMES[rarity], 16,
                                              RR_RARITY_COLORS[rarity]),
                              -1, -1),
            rr_ui_static_space_init(10),
            rr_ui_set_justify(rr_ui_h_container_init(
                                  rr_ui_container_init(), 0, 0,
                                  rr_ui_text_init("Health: ", 12, 0xff44ff44),
                                  rr_ui_text_init(hp, 12, 0xffffffff), NULL),
                              -1, 0),
            rr_ui_set_justify(rr_ui_h_container_init(
                                  rr_ui_container_init(), 0, 0,
                                  rr_ui_text_init("Damage: ", 12, 0xffff4444),
                                  rr_ui_text_init(dmg, 12, 0xffffffff), NULL),
                              -1, 0),
            NULL),
        0x80000000);
    struct rr_ui_container_metadata *data = this->data;
    data->data = tooltip_data;

    if (id == rr_mob_id_pteranodon)
    {
        char *extra = malloc((sizeof *extra) * 8);
        rr_sprintf(extra, 5 * RR_MOB_RARITY_SCALING[rarity].health);
        rr_ui_container_add_element(
            this, rr_ui_set_justify(
                      rr_ui_h_container_init(
                          rr_ui_container_init(), 0, 0,
                          rr_ui_text_init("Shell health: ", 12, 0xff44ff44),
                          rr_ui_text_init(extra, 12, 0xffffffff), NULL),
                      -1, 0));
        extra = malloc((sizeof *extra) * 8);
        rr_sprintf(extra, 10 * RR_MOB_RARITY_SCALING[rarity].damage);
        rr_ui_container_add_element(
            this, rr_ui_set_justify(
                      rr_ui_h_container_init(
                          rr_ui_container_init(), 0, 0,
                          rr_ui_text_init("Shell damage: ", 12, 0xffff4444),
                          rr_ui_text_init(extra, 12, 0xffffffff), NULL),
                      -1, 0));
    }
    else if (id == rr_mob_id_edmontosaurus)
    {
        char *extra = malloc((sizeof *extra) * 8);
        rr_sprintf(extra, 10 * RR_MOB_RARITY_SCALING[rarity].damage);
        rr_ui_container_add_element(
            this, rr_ui_set_justify(
                      rr_ui_h_container_init(
                          rr_ui_container_init(), 0, 0,
                          rr_ui_text_init("Damage reduction: ", 12, 0xff666666),
                          rr_ui_text_init(extra, 12, 0xffffffff), NULL),
                      -1, 0));
    }
    add_spawn_lines(this, id, rarity);
    rr_ui_container_add_element(this, rr_ui_static_space_init(10));
    if (id == rr_mob_id_snail)
        add_snail_drops(this, rarity);
    for (uint8_t i = 0; i < 4; ++i)
    {
        if (RR_MOB_DATA[id].loot[i].id == 0)
            break;
        uint8_t p_id = RR_MOB_DATA[id].loot[i].id;
        float seed = RR_MOB_DATA[id].loot[i].seed;
        struct rr_ui_element *temp =
            rr_ui_h_container_init(rr_ui_container_init(), 0, 10, NULL);
        uint64_t cap = rarity >= rr_rarity_id_exotic ? rarity - 1 : rarity;
        uint8_t min_rar = RR_PETAL_DATA[p_id].min_rarity;
        // a Divine mob: an Ancient with this chance, instead of the usual roll
        double const ancient =
            rarity == rr_rarity_id_divine ? rr_divine_ancient_drop_chance(seed) : 0;
        for (uint8_t r = min_rar + 1; r <= cap + 1; ++r)
        {

            double end = r == cap + 1 ? 1 : RR_DROP_RARITY_COEFFICIENTS[r];
            double start = RR_DROP_RARITY_COEFFICIENTS[r - 1];
            if (cap < min_rar)
                end = 1;
            float chance = pow(1 - (1 - end) * seed,
                               RR_MOB_LOOT_RARITY_COEFFICIENTS[rarity]) -
                           pow(1 - (1 - start) * seed,
                               RR_MOB_LOOT_RARITY_COEFFICIENTS[rarity]);
            // (a Divine mob's cap is Ancient, and its usual roll never gets there)
            if (ancient > 0 && r - 1 == rr_rarity_id_ancient)
                chance = ancient;
            else
                chance *= 1 - ancient;
            if (chance * 100 < 0.001)
                continue;
            char *d = malloc((sizeof *d) * 16);
            float pct = 100 * chance;
            if (pct > 1)
                sprintf(d, "%.1f%%", pct);
            else if (pct > 0.1)
                sprintf(d, "%.2f%%", pct);
            else
                sprintf(d, "%.3f%%", pct);
            rr_ui_container_add_element(
                temp, rr_ui_v_container_init(
                          rr_ui_container_init(), 0, 5,
                          tooltip_petal_icon_init(p_id, r - 1),
                          rr_ui_text_init(d, 11, 0xffffffff), NULL));
        }
        rr_ui_h_container_set(temp);
        temp->width = temp->abs_width;
        temp->height = temp->abs_height;
        rr_ui_container_add_element(this, rr_ui_set_justify(temp, -1, -1));
    }
    rr_ui_set_justify(this, -1, -1);
    rr_ui_v_container_set(this);
    return this;
}