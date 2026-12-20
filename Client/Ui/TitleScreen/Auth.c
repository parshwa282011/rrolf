// Copyright (C) 2024  Paul Johnson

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

// The "Signing you in..." cover over the title screen while the stored login is
// checked (Client/Auth.c). Logging in itself is the page
// Client/public/login.html.

#include <Client/Ui/Ui.h>

#include <stdio.h>
#include <string.h>

#include <Client/Auth.h>
#include <Client/Game.h>
#include <Client/InputData.h>
#include <Client/Ui/Engine.h>

static uint8_t overlay_visible(struct rr_ui_element *this, struct rr_game *game)
{
    return game->auth.screen != rr_auth_screen_none;
}

static void message_text(struct rr_ui_element *this, struct rr_game *game)
{
    struct rr_ui_dynamic_text_metadata *data = this->data;
    data->text = game->auth.message;
}

struct rr_ui_element *rr_ui_auth_container_init(struct rr_game *game)
{
    struct rr_ui_element *panel = rr_ui_set_background(
        rr_ui_pad(rr_ui_v_container_init(
                      rr_ui_container_init(), 10, 8,
                      rr_ui_text_init("Signing you in...", 22, 0xffffffff),
                      rr_ui_dynamic_text_init(14, 0xffffe066, message_text),
                      NULL),
                  18),
        0xe0202020);
    struct rr_ui_element *this = rr_ui_set_justify(panel, 0, 0);
    this->should_show = overlay_visible;
    this->animate = rr_ui_instant_hide_animate;
    return this;
}

// The warning for a guest (nobody logged in in this browser, Client/Auth.c): the
// progress lives only as long as this tab, and a button to the log in page
static uint8_t guest_should_show(struct rr_ui_element *this, struct rr_game *game)
{
    return game->auth.guest && !game->simulation_ready;
}

static void guest_login_on_event(struct rr_ui_element *this, struct rr_game *game)
{
    struct rr_ui_labeled_button_metadata *data = this->data;
    if (game->input_data->mouse_buttons_up_this_tick & 1 && game->pressed == this)
        rr_auth_login(game);
    game->cursor = rr_game_cursor_pointer;
    data->clickable = 1;
}

struct rr_ui_element *rr_ui_guest_notice_init(struct rr_game *game)
{
    struct rr_ui_element *button =
        rr_ui_labeled_button_init("Log in to save", 26, NULL);
    button->on_event = guest_login_on_event;
    rr_ui_set_background(button, 0xff1dd129);
    struct rr_ui_element *this = rr_ui_h_container_init(
        rr_ui_container_init(), 0, 12,
        rr_ui_v_container_init(
            rr_ui_container_init(), 0, 4,
            rr_ui_text_init("Playing as a guest: nothing is saved.", 18, 0xffffe066),
            rr_ui_text_init("Your progress is lost when this tab closes.", 14, 0xffffffff),
            NULL),
        button, NULL);
    this->should_show = guest_should_show;
    return this;
}
