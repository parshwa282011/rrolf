// The native build: the entry points the app calls (Host.h) and what the web build's JavaScript
// does for the game: starting it, the frame loop, the input events. See Host.h.
#include <Client/Native/Host.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <Client/Game.h>
#include <Client/InputData.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Simulation.h>
#include <Client/Socket.h>
#include <Shared/Bitset.h>

// the web build's key / mouse / touch handlers (Main.c), and the game loop of one frame
void rr_key_event(struct rr_game *, uint8_t type, uint32_t which, uint32_t key,
                  uint8_t repeat, uint8_t trusted);
void rr_mouse_event(struct rr_game *, float x, float y, uint8_t state,
                    uint8_t button, uint8_t trusted);
void rr_touch_event(struct rr_game *, float x, float y, uint8_t state,
                    uint8_t identifier, uint8_t trusted);
void rr_renderer_main_loop(struct rr_game *, float delta, float width,
                           float height, float device_pixel_ratio);
void rr_main_loop(struct rr_game *);
void rr_renderer_set_dimensions(struct rr_renderer *, float, float);
void rr_renderer_clear(struct rr_renderer *);
void *rr_renderer_copy_image(struct rr_renderer *);
void rr_renderer_register_font(char const *path);
void rr_auth_on_response(int status, char *uuid, char *pl_p, char *username);
void rr_changelog_native(char const *text, uint32_t length, uint8_t ok);
void rr_websocket_native_event(uint8_t type, uint8_t const *data, uint32_t length);

struct rr_host const *rr_host_table = NULL;

static struct rr_game game;
static struct rr_renderer renderer;
static struct rr_input_data input_data;
static uint8_t started = 0;
static uint32_t bitmap_width = 0;
static uint32_t bitmap_height = 0;

void rr_native_set_font(char const *path) { rr_renderer_register_font(path); }

void rr_native_init(struct rr_host const *host)
{
    if (started)
        return;
    started = 1;
    rr_host_table = host;
    // (the same as main() in Main.c)
    struct rr_simulation *simulation = malloc(sizeof *simulation);
    struct rr_simulation *deletion_simulation =
        malloc(sizeof *deletion_simulation);
    rr_main_loop(&game);
    rr_renderer_init(&renderer);
    rr_game_init(&game);
    rr_input_data_init(&input_data);
    rr_simulation_init(simulation);
    rr_simulation_init(deletion_simulation);
    game.renderer = &renderer;
    game.input_data = &input_data;
    game.simulation = simulation;
    game.deletion_simulation = deletion_simulation;
    rr_game_tick(&game, 1);
}

void *rr_native_frame(float delta, uint32_t width, uint32_t height, float scale)
{
    if (!started || width == 0 || height == 0)
        return NULL;
    if (delta > 0.5f)
        delta = 0.5f;
    if (width != bitmap_width || height != bitmap_height)
    {
        bitmap_width = width;
        bitmap_height = height;
        rr_renderer_set_dimensions(&renderer, width, height);
    }
    rr_renderer_clear(&renderer);
    // the web build resets the canvas every frame: nothing is left of the last one
    rr_renderer_set_transform(&renderer, 1, 0, 0, 0, 1, 0);
    rr_renderer_main_loop(&game, delta, width, height, scale);
    return rr_renderer_copy_image(&renderer);
}

void rr_native_touch(float x, float y, uint8_t state, uint8_t identifier)
{
    if (!started)
        return;
    // like the page: the first finger is the mouse
    if (identifier == 0 || state == 1)
        rr_mouse_event(&game, x, y, state, 0, 1);
    rr_touch_event(&game, x, y, state == 0 ? 0 : 1, identifier, 1);
}

void rr_native_key(uint8_t down, uint32_t which, uint32_t character)
{
    if (!started)
        return;
    rr_key_event(&game, down ? 1 : 0, which, character, 0, 1);
}

void rr_native_socket_event(uint8_t type, uint8_t const *data, uint32_t length)
{
    if (!started)
        return;
    rr_websocket_native_event(type, data, length);
}

void rr_native_auth_response(int status, char const *uuid, char const *pl_p,
                             char const *username)
{
    char u[128], p[512], n[128];
    snprintf(u, sizeof u, "%s", uuid ? uuid : "");
    snprintf(p, sizeof p, "%s", pl_p ? pl_p : "");
    snprintf(n, sizeof n, "%s", username ? username : "");
    rr_auth_on_response(status, u, p, n);
}

void rr_native_changelog(char const *text, uint32_t length, uint8_t ok)
{
    rr_changelog_native(text, length, ok);
}

// the game asks the app for the changelog (Ui/TitleScreen/Changelog.c)
void rr_native_request_changelog(void)
{
    if (rr_host_table != NULL && rr_host_table->changelog_request != NULL)
        rr_host_table->changelog_request(rr_host_table->user);
}
