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
#include <string.h>

#include <Client/DOM.h>
#include <Client/Game.h>
#include <Client/InputData.h>
#include <Client/Platform.h>
#include <Client/Storage.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Ui/Engine.h>

#ifdef EMSCRIPTEN
#include <emscripten.h>
#endif

#include <Shared/Utilities.h>

static uint8_t gardn_button_should_show(struct rr_ui_element *this,
                                         struct rr_game *game)
{
    //Sadly crazygames doesn't alow this :(
    return !game->simulation_ready && !rr_platform_on_crazygames();
}

// On this site, not another: gardn reads the login the rrolf page saved in this
// origin's localStorage. A browser that does not share it between the two pages
// (tracking prevention, a private window) would leave gardn anonymous, so the login
// also goes in the address, after the #, which no server sees: gardn's page keeps it
// in memory and removes it from the address at once (gardn/Client/public/index.html)
static void open_gardn()
{
#ifdef EMSCRIPTEN
    EM_ASM({
        let url = "/gardn/";
        try
        {
            const u = window.localStorage["uuid"];
            const p = window.localStorage["PL-P"];
            if (u && p)
                url += "#uuid=" + encodeURIComponent(u) + "&plp=" + encodeURIComponent(p);
        }
        catch (e)
        {
        }
        try
        {
            const w = window.open(url, "_blank");
            if (w)
                w.focus();
        }
        catch (e)
        {
        }
    });
#else
    rr_page_open("/gardn/", 0);
#endif
}

static void gardn_button_on_event(struct rr_ui_element *this,
                                  struct rr_game *game)
{
    struct rr_ui_labeled_button_metadata *data = this->data;
    if (game->input_data->mouse_buttons_up_this_tick & 1 && game->pressed == this)
        open_gardn();
    game->cursor = rr_game_cursor_pointer;
    data->clickable = 1;
}

struct rr_ui_element *rr_ui_gardn_toggle_button_init()
{
    struct rr_ui_element *this = rr_ui_labeled_button_init("Gardn", 30, NULL);
    this->on_event = gardn_button_on_event;
    this->should_show = gardn_button_should_show;
    rr_ui_set_background(this, 0xff1ea761);
    return this;
}

// The leaderboard and stats pages of this site (scripts/common/edge.js serves
// them). They open in a new tab; they need no login, the stats page shows the
// logged in player on its own. Both are icon buttons on the top left, after the
// account button (Game.c)
static void icon_button_background(struct rr_ui_element *this,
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
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_set_stroke(renderer, 0xffffffff);
}

// a trophy
static void leaderboard_button_on_render(struct rr_ui_element *this,
                                         struct rr_game *game)
{
    struct rr_renderer *renderer = game->renderer;
    icon_button_background(this, game);
    // the cup
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -9, -12);
    rr_renderer_line_to(renderer, 9, -12);
    rr_renderer_bezier_curve_to(renderer, 9, -1, 5, 3, 0, 3);
    rr_renderer_bezier_curve_to(renderer, -5, 3, -9, -1, -9, -12);
    rr_renderer_fill(renderer);
    // the handles
    rr_renderer_set_line_width(renderer, 2.5);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -9, -9);
    rr_renderer_quadratic_curve_to(renderer, -16, -9, -13, -3);
    rr_renderer_quadratic_curve_to(renderer, -11, 0, -6, 0);
    rr_renderer_move_to(renderer, 9, -9);
    rr_renderer_quadratic_curve_to(renderer, 16, -9, 13, -3);
    rr_renderer_quadratic_curve_to(renderer, 11, 0, 6, 0);
    rr_renderer_stroke(renderer);
    // the stem and the base (rr_renderer_round_rect starts a path of its own,
    // so every shape is filled on its own)
    rr_renderer_begin_path(renderer);
    rr_renderer_rect(renderer, -2, 2, 4, 7);
    rr_renderer_fill(renderer);
    rr_renderer_round_rect(renderer, -8, 8, 16, 5, 1.5);
    rr_renderer_fill(renderer);
}

// a bar chart
static void stats_button_on_render(struct rr_ui_element *this,
                                   struct rr_game *game)
{
    struct rr_renderer *renderer = game->renderer;
    icon_button_background(this, game);
    // rr_renderer_round_rect starts a path of its own: one fill a bar
    rr_renderer_round_rect(renderer, -12, 1, 6, 11, 1.5);
    rr_renderer_fill(renderer);
    rr_renderer_round_rect(renderer, -3, -12, 6, 24, 1.5);
    rr_renderer_fill(renderer);
    rr_renderer_round_rect(renderer, 6, -5, 6, 17, 1.5);
    rr_renderer_fill(renderer);
}

static void page_icon_button_on_event(struct rr_ui_element *this,
                                      struct rr_game *game, char const *url,
                                      struct rr_ui_element *tooltip)
{
    if (game->input_data->mouse_buttons_up_this_tick & 1)
    {
        if (game->pressed != this)
            return;
        rr_page_open(url, 0);
    }
    rr_ui_render_tooltip_below(this, tooltip, game);
    game->cursor = rr_game_cursor_pointer;
}

static void leaderboard_button_on_event(struct rr_ui_element *this,
                                        struct rr_game *game)
{
    page_icon_button_on_event(this, game, "/leaderboard",
                              game->leaderboard_tooltip);
}

static void stats_button_on_event(struct rr_ui_element *this,
                                  struct rr_game *game)
{
    page_icon_button_on_event(this, game, "/status", game->stats_tooltip);
}

static struct rr_ui_element *icon_button_init(
    void (*on_event)(struct rr_ui_element *, struct rr_game *),
    void (*on_render)(struct rr_ui_element *, struct rr_game *))
{
    struct rr_ui_element *this = rr_ui_element_init();
    rr_ui_set_background(this, 0x80888888);
    this->abs_width = this->abs_height = this->width = this->height = 40;
    this->on_event = on_event;
    this->on_render = on_render;
    // hidden on CrazyGames like the other links to this site
    this->should_show = gardn_button_should_show;
    return this;
}

struct rr_ui_element *rr_ui_leaderboard_page_button_init()
{
    return icon_button_init(leaderboard_button_on_event,
                            leaderboard_button_on_render);
}

struct rr_ui_element *rr_ui_stats_page_button_init()
{
    return icon_button_init(stats_button_on_event, stats_button_on_render);
}

// a labeled button opens a page the same way
static void page_button_on_event(struct rr_ui_element *this,
                                 struct rr_game *game, char const *url)
{
    struct rr_ui_labeled_button_metadata *data = this->data;
    if (game->input_data->mouse_buttons_up_this_tick & 1 && game->pressed == this)
        rr_page_open(url, 0);
    game->cursor = rr_game_cursor_pointer;
    data->clickable = 1;
}

// The game this one is forked from (on the title screen, top right)
static void forked_button_on_event(struct rr_ui_element *this,
                                   struct rr_game *game)
{
    page_button_on_event(this, game, "https://rysteria.pro");
}

struct rr_ui_element *rr_ui_forked_from_button_init()
{
    struct rr_ui_element *this =
        rr_ui_labeled_button_init("Forked from Rysteria", 30, NULL);
    this->on_event = forked_button_on_event;
    this->should_show = gardn_button_should_show;
    rr_ui_set_background(this, 0xff6b4fc4);
    return this;
}

// The dev hacks switch (developer accounts only, accounts.is_dev). It is only on the main
// menu: the setting is sent when the game connects, so a change connects again, and in
// the game it cannot change. With it off a developer account plays like anybody else:
// its own petals, saved as usual, no dev skin and no tools. With it on: the dev skin, the
// dev inventory and every tool, and nothing is saved
static char dev_hacks_label[24] = "Dev hacks: OFF";

static uint8_t dev_hacks_should_show(struct rr_ui_element *this,
                                     struct rr_game *game)
{
    strcpy(dev_hacks_label, game->dev_flag ? "Dev hacks: ON" : "Dev hacks: OFF");
    rr_ui_set_background(this, game->dev_flag ? 0xff9d7bf0 : 0xff666666);
    return game->dev_account && game->socket_ready && !game->simulation_ready;
}

static void dev_hacks_on_event(struct rr_ui_element *this, struct rr_game *game)
{
    struct rr_ui_labeled_button_metadata *data = this->data;
    if (game->input_data->mouse_buttons_up_this_tick & 1 &&
        game->pressed == this)
    {
        game->dev_flag = !game->dev_flag;
        rr_game_cache_data(game);
        rr_game_connect_socket(game);
        return;
    }
    game->cursor = rr_game_cursor_pointer;
    data->clickable = 1;
}

struct rr_ui_element *rr_ui_dev_hacks_button_init()
{
    struct rr_ui_element *this =
        rr_ui_labeled_button_init(dev_hacks_label, 30, NULL);
    this->on_event = dev_hacks_on_event;
    this->should_show = dev_hacks_should_show;
    return this;
}
