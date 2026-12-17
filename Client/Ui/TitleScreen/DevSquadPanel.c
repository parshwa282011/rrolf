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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Client/Game.h>
#include <Client/InputData.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Ui/Engine.h>

#include <Shared/Utilities.h>
#include <Shared/pb.h>

// A dev account's toggles start on. In a PDEV build anybody who knows the PIN
// has them, and they all start off: "No grid influence" alone stops mobs from
// spawning around you
#ifdef PDEV
#define DEV_TOGGLE_DEFAULT 0
#else
#define DEV_TOGGLE_DEFAULT 1
#endif

static uint8_t dev_squad_panel_container_should_show(struct rr_ui_element *this,
                                                     struct rr_game *game)
{
    if (game->menu_open == rr_game_menu_dev_squad_panel && game->socket_ready &&
        (!game->cache.hide_ui || !game->simulation_ready))
    {
        if (game->is_dev || game->squad_directory.count > 0)
            return 1;
        for (uint32_t i = 0; i < RR_SQUAD_COUNT; ++i)
            for (uint32_t j = 0; j < RR_SQUAD_MEMBER_COUNT; ++j)
                if (game->other_squads[i].squad_members[j].in_use)
                    return 1;
    }
    if (game->menu_open == rr_game_menu_dev_squad_panel)
        game->menu_open = 0;
    return 0;
}

static uint8_t dev_squad_panel_button_should_show(struct rr_ui_element *this,
                                                  struct rr_game *game)
{
    if (game->socket_ready && (!game->cache.hide_ui || !game->simulation_ready))
    {
        if (game->is_dev || game->squad_directory.count > 0)
            return 1;
        for (uint32_t i = 0; i < RR_SQUAD_COUNT; ++i)
            for (uint32_t j = 0; j < RR_SQUAD_MEMBER_COUNT; ++j)
                if (game->other_squads[i].squad_members[j].in_use)
                    return 1;
    }
    return 0;
}

// ---- the squads of the other game servers, one line each

static uint8_t directory_should_show(struct rr_ui_element *this,
                                     struct rr_game *game)
{
    return game->squad_directory.count > 0;
}

static uint8_t directory_line_should_show(struct rr_ui_element *this,
                                          struct rr_game *game)
{
    struct rr_ui_text_metadata *data = this->data;
    return data->text[0] != 0;
}

static uint8_t directory_more_should_show(struct rr_ui_element *this,
                                          struct rr_game *game)
{
    return game->squad_directory.count > RR_SQUAD_DIRECTORY_LINES;
}

static struct rr_ui_element *directory_init(struct rr_game *game)
{
    struct rr_ui_element *this = rr_ui_v_container_init(
        rr_ui_container_init(), 0, 4,
        rr_ui_set_justify(rr_ui_text_init("Other servers", 18, 0xffffffff), -1,
                          -1),
        NULL);
    for (uint32_t i = 0; i < RR_SQUAD_DIRECTORY_LINES; ++i)
    {
        struct rr_ui_element *line =
            rr_ui_text_init(game->squad_directory.lines[i], 14, 0xffffffff);
        line->should_show = directory_line_should_show;
        rr_ui_container_add_element(this, rr_ui_set_justify(line, -1, -1));
    }
    struct rr_ui_element *more =
        rr_ui_text_init("and more, hidden", 14, 0xffbbbbbb);
    more->should_show = directory_more_should_show;
    rr_ui_container_add_element(this, rr_ui_set_justify(more, -1, -1));
    this->should_show = directory_should_show;
    return this;
}

#ifndef PDEV
static uint8_t dev_tools_should_show(struct rr_ui_element *this, struct rr_game *game)
{
    return game->is_dev;
}
#endif

static void dev_squad_panel_container_animate(struct rr_ui_element *this,
                                              struct rr_game *game)
{
    this->width = this->abs_width;
    this->height = this->abs_height;
    rr_renderer_translate(
        game->renderer, -(this->x + this->abs_width / 2) * 2 * this->animation,
        0);
}

static void dev_squad_panel_toggle_button_on_render(struct rr_ui_element *this,
                                                    struct rr_game *game)
{
    struct rr_renderer *renderer = game->renderer;
    if (game->focused == this)
        renderer->state.filter.amount = 0.2;
    rr_renderer_scale(renderer, renderer->scale);
    rr_renderer_set_fill(renderer, this->fill);
    renderer->state.filter.amount += 0.2;
    rr_renderer_begin_path(renderer);
    rr_renderer_round_rect(renderer, -this->abs_width / 2,
                           -this->abs_height / 2, this->abs_width,
                           this->abs_height, 6);
    rr_renderer_fill(renderer);
    rr_renderer_scale(renderer, 0.15);
    rr_renderer_translate(renderer, -100.00, -84.00);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 40.77, 1.58);
    rr_renderer_bezier_curve_to(renderer, 12.74, 11.58, 16.20, 51.19, 45.64, 57.32);
    rr_renderer_bezier_curve_to(renderer, 56.48, 59.58, 71.85, 50.99, 76.38, 40.14);
    rr_renderer_bezier_curve_to(renderer, 85.72, 17.79, 63.32, -6.47, 40.77, 1.58);
    rr_renderer_move_to(renderer, 137.04, 3.80);
    rr_renderer_bezier_curve_to(renderer, 113.70, 16.07, 117.62, 49.75, 143.19, 56.64);
    rr_renderer_bezier_curve_to(renderer, 155.32, 59.91, 169.86, 53.40, 175.24, 42.30);
    rr_renderer_bezier_curve_to(renderer, 187.77, 16.42, 162.15, -9.40, 137.04, 3.80);
    rr_renderer_move_to(renderer, 90.00, 42.00);
    rr_renderer_bezier_curve_to(renderer, 82.08, 44.80, 74.50, 53.07, 72.28, 61.35);
    rr_renderer_bezier_curve_to(renderer, 64.68, 89.55, 99.54, 109.74, 120.18, 89.10);
    rr_renderer_bezier_curve_to(renderer, 142.02, 67.26, 119.21, 31.67, 90.00, 42.00);
    rr_renderer_move_to(renderer, 18.25, 62.37);
    rr_renderer_bezier_curve_to(renderer, 5.77, 73.64, 0.00, 87.98, 0.00, 107.72);
    rr_renderer_bezier_curve_to(renderer, 0.00, 122.18, 4.60, 124.72, 37.13, 128.17);
    rr_renderer_line_to(renderer, 45.80, 129.09);
    rr_renderer_line_to(renderer, 48.17, 122.14);
    rr_renderer_bezier_curve_to(renderer, 51.42, 112.60, 58.89, 102.16, 66.64, 96.32);
    rr_renderer_line_to(renderer, 73.10, 91.44);
    rr_renderer_line_to(renderer, 69.52, 84.20);
    rr_renderer_bezier_curve_to(renderer, 67.06, 79.24, 65.93, 74.26, 65.93, 68.40);
    rr_renderer_bezier_curve_to(renderer, 65.93, 59.92, 65.90, 59.86, 62.10, 61.30);
    rr_renderer_bezier_curve_to(renderer, 55.37, 63.86, 41.17, 63.03, 34.62, 59.69);
    rr_renderer_bezier_curve_to(renderer, 26.52, 55.56, 25.62, 55.71, 18.25, 62.37);
    rr_renderer_move_to(renderer, 164.62, 59.87);
    rr_renderer_bezier_curve_to(renderer, 158.74, 63.02, 144.46, 63.80, 137.95, 61.32);
    rr_renderer_bezier_curve_to(renderer, 134.18, 59.89, 134.15, 59.94, 134.15, 68.97);
    rr_renderer_bezier_curve_to(renderer, 134.15, 75.72, 133.20, 79.78, 130.45, 84.69);
    rr_renderer_line_to(renderer, 126.75, 91.32);
    rr_renderer_line_to(renderer, 132.55, 95.45);
    rr_renderer_bezier_curve_to(renderer, 140.10, 100.83, 148.51, 112.38, 151.67, 121.74);
    rr_renderer_line_to(renderer, 154.18, 129.18);
    rr_renderer_line_to(renderer, 163.63, 128.18);
    rr_renderer_bezier_curve_to(renderer, 195.66, 124.79, 200.00, 122.24, 200.00, 106.79);
    rr_renderer_bezier_curve_to(renderer, 200.00, 76.28, 181.00, 51.09, 164.62, 59.87);
    rr_renderer_move_to(renderer, 71.14, 99.77);
    rr_renderer_bezier_curve_to(renderer, 57.59, 109.76, 51.86, 122.06, 51.07, 142.90);
    rr_renderer_line_to(renderer, 50.45, 159.18);
    rr_renderer_line_to(renderer, 55.78, 161.71);
    rr_renderer_bezier_curve_to(renderer, 74.25, 170.48, 125.66, 170.52, 144.06, 161.79);
    rr_renderer_line_to(renderer, 149.23, 159.34);
    rr_renderer_line_to(renderer, 149.23, 145.72);
    rr_renderer_bezier_curve_to(renderer, 149.23, 124.79, 142.76, 109.99, 129.28, 100.08);
    rr_renderer_line_to(renderer, 123.10, 95.53);
    rr_renderer_line_to(renderer, 115.49, 99.30);
    rr_renderer_bezier_curve_to(renderer, 105.43, 104.27, 94.52, 104.25, 84.38, 99.23);
    rr_renderer_line_to(renderer, 76.90, 95.53);
    rr_renderer_line_to(renderer, 71.14, 99.77);
    rr_renderer_fill(renderer);
}

static void dev_squad_panel_toggle_button_on_event(struct rr_ui_element *this,
                                                   struct rr_game *game)
{
    if (game->input_data->mouse_buttons_up_this_tick & 1)
    {
        if (game->pressed != this)
            return;
        if (game->menu_open == rr_game_menu_dev_squad_panel)
            game->menu_open = rr_game_menu_none;
        else
            game->menu_open = rr_game_menu_dev_squad_panel;
    }
    rr_ui_render_tooltip_below(this, game->squads_tooltip, game);
    game->cursor = rr_game_cursor_pointer;
}

struct rr_ui_element *rr_ui_dev_panel_toggle_button_init()
{
    struct rr_ui_element *this = rr_ui_element_init();
    rr_ui_set_background(this, 0x80888888);
    this->abs_width = this->abs_height = this->width = this->height = 40;
    this->should_show = dev_squad_panel_button_should_show;
    this->on_event = dev_squad_panel_toggle_button_on_event;
    this->on_render = dev_squad_panel_toggle_button_on_render;
    return this;
}

static void summon_mob_button_on_event(struct rr_ui_element *this,
                                       struct rr_game *game)
{
    struct rr_ui_labeled_button_metadata *data = this->data;
    if (game->simulation_ready)
    {
        if (game->input_data->mouse_buttons_up_this_tick & 1)
        {
            uint8_t max_id = rr_mob_id_max;
            uint8_t id = game->dev_cheats.summon_mob_id * max_id;
            if (id == max_id)
                id = rand() % max_id;
            uint8_t rarity = game->dev_cheats.summon_mob_rarity * rr_rarity_id_max;
            if (rarity == rr_rarity_id_max)
                rarity = rand() % RR_GALLERY_RARITY_COUNT; // (Divine only on purpose)
            struct proto_bug encoder;
            rr_dev_cheat_begin(game, &encoder, rr_dev_cheat_summon_mob);
            proto_bug_write_uint8(&encoder, id, "id");
            proto_bug_write_uint8(&encoder, rarity, "rarity");
            proto_bug_write_uint8(&encoder, 1, "count");
            proto_bug_write_uint8(&encoder, 1, "no drop");
            proto_bug_write_uint8(&encoder, game->dev_cheats.boss, "boss");
            rr_websocket_send(&game->socket, encoder.current - encoder.start);
        }
        game->cursor = rr_game_cursor_pointer;
        data->clickable = 1;
    }
    else
        data->clickable = 0;
}

static void kill_mobs_button_on_event(struct rr_ui_element *this,
                                      struct rr_game *game)
{
    struct rr_ui_labeled_button_metadata *data = this->data;
    if (game->simulation_ready)
    {
        if (game->input_data->mouse_buttons_up_this_tick & 1)
        {
            struct proto_bug encoder;
            rr_dev_cheat_begin(game, &encoder, rr_dev_cheat_kill_mobs);
            rr_websocket_send(&game->socket, encoder.current - encoder.start);
        }
        game->cursor = rr_game_cursor_pointer;
        data->clickable = 1;
    }
    else
        data->clickable = 0;
}

// Starts a snail of the rarity of the summon slider. It only exists in the
// Garden, so the button only works there, and pressing it again starts another
// snail (up to RR_SNAIL_MAX_RUNS - 1 extra ones at once)
static void snail_run_button_on_event(struct rr_ui_element *this,
                                      struct rr_game *game)
{
    struct rr_ui_labeled_button_metadata *data = this->data;
    if (game->simulation_ready && game->selected_biome == rr_biome_id_garden)
    {
        if (game->input_data->mouse_buttons_up_this_tick & 1)
        {
            uint8_t rarity = game->dev_cheats.summon_mob_rarity * rr_rarity_id_max;
            if (rarity == rr_rarity_id_max)
                rarity = rand() % RR_GALLERY_RARITY_COUNT; // (Divine only on purpose)
            struct proto_bug encoder;
            rr_dev_cheat_begin(game, &encoder, rr_dev_cheat_snail_run);
            proto_bug_write_uint8(&encoder, rarity, "snail rarity");
            rr_websocket_send(&game->socket, encoder.current - encoder.start);
        }
        game->cursor = rr_game_cursor_pointer;
        data->clickable = 1;
    }
    else
        data->clickable = 0;
}

// grey outside the Garden
static void snail_run_button_animate(struct rr_ui_element *this,
                                     struct rr_game *game)
{
    rr_ui_default_animate(this, game);
    if (!game->simulation_ready || game->selected_biome != rr_biome_id_garden)
        rr_ui_set_background(this, 0x80999999);
    else
        rr_ui_set_background(this, 0x80ffffff);
}

static void summon_mob_button_animate(struct rr_ui_element *this,
                                      struct rr_game *game)
{
    rr_ui_default_animate(this, game);
    struct rr_ui_labeled_button_metadata *data = this->data;
    if (!game->simulation_ready)
        rr_ui_set_background(this, 0x80999999);
    else
        rr_ui_set_background(this, 0x80ffffff);
}

static void kill_mobs_button_animate(struct rr_ui_element *this,
                                     struct rr_game *game)
{
    rr_ui_default_animate(this, game);
    struct rr_ui_labeled_button_metadata *data = this->data;
    if (!game->simulation_ready)
        rr_ui_set_background(this, 0x80999999);
    else
        rr_ui_set_background(this, 0x80ffffff);
}

static void summon_mob_id_slider_animate(struct rr_ui_element *this,
                                         struct rr_game *game)
{
    uint8_t max_id = rr_mob_id_max;
    uint8_t id = game->dev_cheats.summon_mob_id * max_id;
    static char name[32];
    strcpy(name, id == max_id ? "Random" : RR_MOB_NAMES[id]);
    sprintf(game->dev_cheats.summon_mob_id_text, "%u (%s)", id, name);
}

static void summon_mob_rarity_slider_animate(struct rr_ui_element *this,
                                             struct rr_game *game)
{
    uint8_t rarity = game->dev_cheats.summon_mob_rarity * rr_rarity_id_max;
    static char name[16];
    strcpy(name, rarity == rr_rarity_id_max ? "Random" : RR_RARITY_NAMES[rarity]);
    sprintf(game->dev_cheats.summon_mob_rarity_text, "%u (%s)", rarity, name);
}

static struct rr_ui_element *snail_run_button_init()
{
    struct rr_ui_element *element =
        rr_ui_labeled_button_init("Snail Run (Garden only)", 30, 0);
    element->on_event = snail_run_button_on_event;
    element->animate = snail_run_button_animate;
    return element;
}

static struct rr_ui_element *summon_mob_button_init()
{
    struct rr_ui_element *element = rr_ui_labeled_button_init("Summon Mob", 30, 0);
    element->on_event = summon_mob_button_on_event;
    element->animate = summon_mob_button_animate;
    return element;
}

static struct rr_ui_element *summon_mob_id_slider_init(struct rr_game *game)
{
    struct rr_ui_element *element =
        rr_ui_v_container_init(
            rr_ui_container_init(), 0, 0,
            rr_ui_h_container_init(
                rr_ui_container_init(), 0, 5,
                rr_ui_text_init("ID:", 16, 0xffffffff),
                rr_ui_h_slider_init(155, 20, &game->dev_cheats.summon_mob_id, 1),
                NULL),
            rr_ui_text_init(game->dev_cheats.summon_mob_id_text, 16, 0xffffffff),
            NULL);
    game->dev_cheats.summon_mob_id = 1;
    element->animate = summon_mob_id_slider_animate;
    return element;
}

static struct rr_ui_element *summon_mob_rarity_slider_init(struct rr_game *game)
{
    struct rr_ui_element *element =
        rr_ui_v_container_init(
            rr_ui_container_init(), 0, 0,
            rr_ui_h_container_init(
                rr_ui_container_init(), 0, 5,
                rr_ui_text_init("Rarity:", 16, 0xffffffff),
                rr_ui_h_slider_init(100, 20, &game->dev_cheats.summon_mob_rarity, 1),
                NULL),
            rr_ui_text_init(game->dev_cheats.summon_mob_rarity_text, 16, 0xffffffff),
            NULL);
    game->dev_cheats.summon_mob_rarity = (float)rr_rarity_id_ancient / rr_rarity_id_max;
    element->animate = summon_mob_rarity_slider_animate;
    return element;
}

static struct rr_ui_element *kill_mobs_button_init()
{
    struct rr_ui_element *element = rr_ui_labeled_button_init("Kill Mobs", 30, 0);
    element->on_event = kill_mobs_button_on_event;
    element->animate = kill_mobs_button_animate;
    return element;
}

static struct rr_ui_element *boss_toggle_init(struct rr_game *game)
{
    struct rr_ui_element *element =
        rr_ui_h_container_init(
            rr_ui_container_init(), 0, 10,
            rr_ui_toggle_box_init(&game->dev_cheats.boss),
            rr_ui_text_init("Summon as BOSS", 16, 0xffff6a5a), NULL);
    game->dev_cheats.boss = 0;
    return element;
}

static struct rr_ui_element *invisible_toggle_init(struct rr_game *game)
{
    struct rr_ui_element *element =
        rr_ui_h_container_init(
            rr_ui_container_init(), 0, 10,
            rr_ui_toggle_box_init(&game->dev_cheats.invisible),
            rr_ui_text_init("Invisible", 16, 0xffffffff), NULL);
    game->dev_cheats.invisible = DEV_TOGGLE_DEFAULT;
    return element;
}

static struct rr_ui_element *invulnerable_toggle_init(struct rr_game *game)
{
    struct rr_ui_element *element =
        rr_ui_h_container_init(
            rr_ui_container_init(), 0, 10,
            rr_ui_toggle_box_init(&game->dev_cheats.invulnerable),
            rr_ui_text_init("Invulnerable", 16, 0xffffffff), NULL);
    game->dev_cheats.invulnerable = DEV_TOGGLE_DEFAULT;
    return element;
}

static struct rr_ui_element *no_aggro_toggle_init(struct rr_game *game)
{
    struct rr_ui_element *element =
        rr_ui_h_container_init(
            rr_ui_container_init(), 0, 10,
            rr_ui_toggle_box_init(&game->dev_cheats.no_aggro),
            rr_ui_text_init("No aggro", 16, 0xffffffff), NULL);
    game->dev_cheats.no_aggro = DEV_TOGGLE_DEFAULT;
    return element;
}

static struct rr_ui_element *no_wall_collision_toggle_init(struct rr_game *game)
{
    struct rr_ui_element *element =
        rr_ui_h_container_init(
            rr_ui_container_init(), 0, 10,
            rr_ui_toggle_box_init(&game->dev_cheats.no_wall_collision),
            rr_ui_text_init("No wall collision", 16, 0xffffffff), NULL);
    game->dev_cheats.no_wall_collision = DEV_TOGGLE_DEFAULT;
    return element;
}

static struct rr_ui_element *no_collision_toggle_init(struct rr_game *game)
{
    struct rr_ui_element *element =
        rr_ui_h_container_init(
            rr_ui_container_init(), 0, 10,
            rr_ui_toggle_box_init(&game->dev_cheats.no_collision),
            rr_ui_text_init("No collision", 16, 0xffffffff), NULL);
    game->dev_cheats.no_collision = DEV_TOGGLE_DEFAULT;
    return element;
}

static struct rr_ui_element *no_grid_influence_toggle_init(struct rr_game *game)
{
    struct rr_ui_element *element =
        rr_ui_h_container_init(
            rr_ui_container_init(), 0, 10,
            rr_ui_toggle_box_init(&game->dev_cheats.no_grid_influence),
            rr_ui_text_init("No grid influence", 16, 0xffffffff), NULL);
    game->dev_cheats.no_grid_influence = DEV_TOGGLE_DEFAULT;
    return element;
}

static struct rr_ui_element *speed_slider_init(struct rr_game *game)
{
    struct rr_ui_element *element =
        rr_ui_h_container_init(
            rr_ui_container_init(), 0, 5,
            rr_ui_text_init("Speed:", 16, 0xffffffff),
            rr_ui_h_slider_init(150, 20, &game->dev_cheats.speed_percent, 1),
            NULL);
    game->dev_cheats.speed_percent = 0;
    return element;
}

static struct rr_ui_element *fov_slider_init(struct rr_game *game)
{
    struct rr_ui_element *element =
        rr_ui_h_container_init(
            rr_ui_container_init(), 0, 5,
            rr_ui_text_init("FOV:", 16, 0xffffffff),
            rr_ui_h_slider_init(150, 20, &game->dev_cheats.fov_percent, 1),
            NULL);
    game->dev_cheats.fov_percent = 0;
    return element;
}

static uint8_t squad_toggle_buttons_should_show(struct rr_ui_element *this,
                                                struct rr_game *game)
{
    struct rr_ui_container_metadata *data = this->data;
    struct rr_game_squad *squad = data->data;
    return game->joined_squad && game->squad.squad_index == squad->squad_index;
}

static uint8_t dev_tools_squad_should_show(struct rr_ui_element *this,
                                           struct rr_game *game)
{
    struct rr_ui_container_metadata *data = this->data;
    struct rr_ui_element *squad_container = data->data;
    return squad_container->should_show(squad_container, game);
}

// the cheats: summon mobs, kill mobs, start a snail run, the toggles, speed and
// FOV. The dev panel below has them for dev accounts, and in a PDEV build the
// panel behind the + button (GivePetals.c) has them for anyone who knows the PIN
struct rr_ui_element *rr_ui_dev_tools_init(struct rr_game *game)
{
    return rr_ui_v_container_init(
        rr_ui_container_init(), 10, 10,
        rr_ui_h_container_init(
            rr_ui_container_init(), 0, 10,
            summon_mob_button_init(),
            summon_mob_id_slider_init(game),
            summon_mob_rarity_slider_init(game),
            NULL
        ),
        rr_ui_h_container_init(
            rr_ui_container_init(), 0, 10,
            kill_mobs_button_init(),
            snail_run_button_init(),
            NULL
        ),
        rr_ui_set_justify(boss_toggle_init(game), -1, -1),
        rr_ui_set_justify(invisible_toggle_init(game), -1, -1),
        rr_ui_set_justify(invulnerable_toggle_init(game), -1, -1),
        rr_ui_set_justify(no_aggro_toggle_init(game), -1, -1),
        rr_ui_set_justify(no_wall_collision_toggle_init(game), -1, -1),
        rr_ui_set_justify(no_collision_toggle_init(game), -1, -1),
        rr_ui_set_justify(no_grid_influence_toggle_init(game), -1, -1),
        rr_ui_set_justify(speed_slider_init(game), 1, 1),
        rr_ui_set_justify(fov_slider_init(game), 1, 1),
        NULL);
}

// ---- the players of the server: a developer gives or takes back temporary developer tools (the
// server keeps it in memory until the player leaves; a temporary developer cannot pass it on)

static struct rr_ui_element *dev_player_buttons[RR_DEV_PLAYER_ROWS];

static uint8_t dev_players_should_show(struct rr_ui_element *this,
                                       struct rr_game *game)
{
    return game->is_dev && !game->dev_temp;
}

static uint8_t dev_temp_note_should_show(struct rr_ui_element *this,
                                         struct rr_game *game)
{
    return game->dev_temp;
}

static uint8_t dev_player_row_should_show(struct rr_ui_element *this,
                                          struct rr_game *game)
{
    struct rr_ui_container_metadata *data = this->data;
    return (uintptr_t)data->data < game->dev_players.count;
}

static uint8_t dev_player_button_should_show(struct rr_ui_element *this,
                                             struct rr_game *game)
{
    for (uint32_t r = 0; r < game->dev_players.count; ++r)
        if (dev_player_buttons[r] == this)
            // not for yourself, nor for a developer for real
            return (game->dev_players.rows[r].flags & 3) == 0;
    return 0;
}

static void dev_player_button_on_event(struct rr_ui_element *this,
                                       struct rr_game *game)
{
    uint32_t r = 0;
    while (r < RR_DEV_PLAYER_ROWS && dev_player_buttons[r] != this)
        ++r;
    if (r >= game->dev_players.count)
        return;
    struct rr_ui_labeled_button_metadata *data = this->data;
    data->clickable = 1;
    game->cursor = rr_game_cursor_pointer;
    if (game->input_data->mouse_buttons_up_this_tick & 1)
    {
        struct proto_bug encoder;
        rr_dev_cheat_begin(game, &encoder, rr_dev_cheat_temp_dev);
        proto_bug_write_uint8(&encoder, game->dev_players.rows[r].client,
                              "target");
        proto_bug_write_uint8(&encoder,
                              game->dev_players.rows[r].flags & 4 ? 0 : 1, "on");
        rr_websocket_send(&game->socket, encoder.current - encoder.start);
        // (the list is asked for again at once: it shows what was done)
        game->dev_players.asked_us = 0;
    }
}

static struct rr_ui_element *dev_players_init(struct rr_game *game)
{
    struct rr_ui_element *this = rr_ui_v_container_init(
        rr_ui_container_init(), 0, 4,
        rr_ui_set_justify(
            rr_ui_text_init("Players: temporary dev tools", 18, 0xffffffff), -1,
            -1),
        NULL);
    for (uint32_t r = 0; r < RR_DEV_PLAYER_ROWS; ++r)
    {
        // (the label of the widest answer, so the button is wide enough)
        strcpy(game->dev_players.rows[r].button, "Take back");
        struct rr_ui_element *button = rr_ui_labeled_button_init(
            game->dev_players.rows[r].button, 22, 0);
        button->on_event = dev_player_button_on_event;
        button->should_show = dev_player_button_should_show;
        dev_player_buttons[r] = button;
        struct rr_ui_element *row = rr_ui_h_container_init(
            rr_ui_container_init(), 0, 8,
            rr_ui_set_justify(
                rr_ui_text_init(game->dev_players.rows[r].name, 14, 0xffffffff),
                -1, 0),
            button, NULL);
        struct rr_ui_container_metadata *data = row->data;
        data->data = (void *)(uintptr_t)r;
        row->should_show = dev_player_row_should_show;
        rr_ui_container_add_element(this, rr_ui_set_justify(row, -1, -1));
    }
    memset(&game->dev_players, 0, sizeof game->dev_players);
    this->should_show = dev_players_should_show;
    return this;
}

static struct rr_ui_element *dev_temp_note_init()
{
    struct rr_ui_element *this = rr_ui_set_justify(
        rr_ui_text_init("You have temporary developer tools: until you leave. Nothing is saved.", 14, 0xffffe763),
        -1, -1);
    this->should_show = dev_temp_note_should_show;
    return this;
}

struct rr_ui_element *rr_ui_dev_panel_container_init(struct rr_game *game)
{
#ifdef PDEV
    // the cheats are in the panel behind the + button, which wants a PIN
    struct rr_ui_element *dev_tools = rr_ui_static_space_init(0);
#else
    struct rr_ui_element *dev_tools = rr_ui_dev_tools_init(game);
    dev_tools->should_show = dev_tools_should_show;
#endif
    struct rr_ui_element *inner = rr_ui_v_container_init(
        rr_ui_container_init(), 10, 10, NULL);
    rr_ui_container_add_element(inner, dev_temp_note_init());
    rr_ui_container_add_element(inner, dev_players_init(game));
    rr_ui_container_add_element(inner, directory_init(game));
    for (uint32_t i = 0; i < RR_SQUAD_COUNT; ++i)
    {
        struct rr_ui_element *squad_toggle_buttons =
            rr_ui_squad_toggle_buttons_container_init(game);
        struct rr_ui_container_metadata *data = squad_toggle_buttons->data;
        data->data = &game->other_squads[i];
        squad_toggle_buttons->should_show = squad_toggle_buttons_should_show;
        struct rr_ui_element *squad_container =
            rr_ui_squad_container_init(&game->other_squads[i]);
        struct rr_ui_element *this =
            rr_ui_v_container_init(rr_ui_container_init(), 0, 10,
                                   squad_toggle_buttons, squad_container, NULL);
        data = this->data;
        data->data = squad_container;
        this->should_show = dev_tools_squad_should_show;
        rr_ui_container_add_element(inner, this);
    }
    struct rr_ui_element *this =
        // clang-format off
    rr_ui_pad(
        rr_ui_set_background(
            rr_ui_v_pad(
                rr_ui_set_justify(
                    rr_ui_v_container_init(
                        rr_ui_container_init(), 10, 10,
                        rr_ui_text_init("Squads", 24, 0xffffffff),
                        dev_tools,
                        rr_ui_scroll_container_init(inner, 317),
                        NULL),
                    -1, -1),
                50),
            0x40ffffff),
        10);
    // clang-format on
    this->animate = dev_squad_panel_container_animate;
    this->should_show = dev_squad_panel_container_should_show;
    return this;
}
