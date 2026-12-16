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

struct rr_renderer flower_icon;

static void rr_renderer_flower_icon_draw(struct rr_renderer_filter filter)
{
    rr_renderer_set_dimensions(&flower_icon, 54, 54);
    rr_renderer_set_transform(&flower_icon, 1, 0, 0, 0, 1, 0);
    rr_renderer_translate(&flower_icon, 27, 27);
    flower_icon.state.filter = filter;
    struct rr_renderer *renderer = &flower_icon;
    rr_renderer_set_stroke(renderer, 0xffffffff);
    rr_renderer_set_fill(renderer, 0xffffffff);
    rr_renderer_set_line_width(renderer, 3);
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, 0, 0, 25);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_set_global_composite_operation(renderer, 1);
    rr_renderer_set_line_width(renderer, 1);
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, -7, -5, 3, 6);
    rr_renderer_move_to(renderer, 7, -5);
    rr_renderer_ellipse(renderer, 7, -5, 3, 6);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
    rr_renderer_context_state_free(renderer, &state);
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, -7, -5, 3, 6);
    rr_renderer_ellipse(renderer, 7, -5, 3, 6);
    rr_renderer_clip(renderer);
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, -7 + cosf(-1) * 2, -5 + sinf(-1) * 4, 3);
    rr_renderer_arc(renderer, 7 + cosf(-1) * 2, -5 + sinf(-1) * 4, 3);
    rr_renderer_fill(renderer);
    rr_renderer_context_state_free(renderer, &state);
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_set_global_composite_operation(renderer, 1);
    rr_renderer_set_line_width(renderer, 1.5);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -6, 10);
    rr_renderer_quadratic_curve_to(renderer, 0, 15, 6, 10);
    rr_renderer_stroke(renderer);
    rr_renderer_context_state_free(renderer, &state);
}

static uint8_t gardn_button_should_show(struct rr_ui_element *this,
                                         struct rr_game *game)
{
    //Sadly crazygames doesn't alow this :(
    return !game->simulation_ready && !rr_platform_on_crazygames();
}

static void gardn_toggle_button_on_render(struct rr_ui_element *this,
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
    rr_renderer_scale(renderer, 0.6);
    rr_renderer_flower_icon_draw(renderer->state.filter);
    rr_renderer_draw_image(renderer, &flower_icon);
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

static void gardn_toggle_button_on_event(struct rr_ui_element *this,
                                          struct rr_game *game)
{
    if (game->input_data->mouse_buttons_up_this_tick & 1)
    {
        if (game->pressed != this)
            return;
        open_gardn();
    }
    rr_ui_render_tooltip_below(this, game->gardn_tooltip, game);
    game->cursor = rr_game_cursor_pointer;
}

struct rr_ui_element *rr_ui_gardn_toggle_button_init()
{
    rr_renderer_init(&flower_icon);
    struct rr_ui_element *this = rr_ui_element_init();
    rr_ui_set_background(this, 0x80888888);
    this->abs_width = this->abs_height = this->width = this->height = 40;
    this->on_event = gardn_toggle_button_on_event;
    this->on_render = gardn_toggle_button_on_render;
    this->should_show = gardn_button_should_show;
    return this;
}

// The leaderboard and stats pages of this site (scripts/common/edge.js serves
// them). They open in a new tab; they need no login, the stats page shows the
// logged in player on its own.
static void page_button_on_event(struct rr_ui_element *this,
                                 struct rr_game *game, char const *url)
{
    struct rr_ui_labeled_button_metadata *data = this->data;
    if (game->input_data->mouse_buttons_up_this_tick & 1 && game->pressed == this)
        rr_page_open(url, 0);
    game->cursor = rr_game_cursor_pointer;
    data->clickable = 1;
}

static void leaderboard_button_on_event(struct rr_ui_element *this,
                                        struct rr_game *game)
{
    page_button_on_event(this, game, "/leaderboard");
}

static void stats_button_on_event(struct rr_ui_element *this,
                                  struct rr_game *game)
{
    page_button_on_event(this, game, "/status");
}

struct rr_ui_element *rr_ui_leaderboard_page_button_init()
{
    struct rr_ui_element *this = rr_ui_labeled_button_init("Leaderboard", 30, NULL);
    this->on_event = leaderboard_button_on_event;
    this->should_show = gardn_button_should_show;
    rr_ui_set_background(this, 0xff3fbf6f);
    return this;
}

struct rr_ui_element *rr_ui_stats_page_button_init()
{
    struct rr_ui_element *this = rr_ui_labeled_button_init("Stats", 30, NULL);
    this->on_event = stats_button_on_event;
    this->should_show = gardn_button_should_show;
    rr_ui_set_background(this, 0xff4a8cf0);
    return this;
}

// The game this one is forked from (the buttons are on the title screen, next to the
// leaderboard and stats pages)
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
