// DOM.h for the native build: the text boxes, the clipboard, the pages and the screen, all
// answered by the app (Host.h)
#include <Client/DOM.h>

#include <stdio.h>
#include <string.h>

#include <Client/Native/Host.h>

extern struct rr_host const *rr_host_table;

#define HOST (rr_host_table)
#define CALL(fn, ...)                                                          \
    do                                                                         \
    {                                                                          \
        if (HOST != NULL && HOST->fn != NULL)                                  \
            HOST->fn(HOST->user, ##__VA_ARGS__);                               \
    } while (0)

void rr_dom_create_text_element(char const *name, uint32_t text_limit)
{
    CALL(text_create, name, text_limit);
}

void rr_dom_set_password(char const *name) { CALL(text_mode, name, 1); }
void rr_dom_set_numeric(char const *name) { CALL(text_mode, name, 2); }
void rr_dom_element_show(char const *name) { CALL(text_show, name); }
void rr_dom_element_hide(char const *name) { CALL(text_hide, name); }

void rr_dom_element_update_position(char const *name, float x, float y, float w,
                                    float h)
{
    CALL(text_position, name, x, y, w, h);
}

void rr_dom_retrieve_text(char const *name, char *out, uint32_t max_len)
{
    out[0] = 0;
    CALL(text_get, name, out, max_len);
}

void rr_dom_set_text(char const *name, char *text) { CALL(text_set, name, text); }
void rr_dom_focus(char const *name) { CALL(text_focus, name); }
void rr_dom_blur(char const *name) { CALL(text_blur, name); }

uint8_t rr_dom_has_focus(char const *name)
{
    if (HOST != NULL && HOST->text_has_focus != NULL)
        return HOST->text_has_focus(HOST->user, name);
    return 0;
}

uint8_t rr_is_text_input_focused()
{
    return rr_dom_has_focus("_0x4346") || rr_dom_has_focus("_0x4347") ||
           rr_dom_has_focus("_0x4348") || rr_dom_has_focus("_0x4349") ||
           rr_dom_has_focus("_0x434a") || rr_dom_has_focus("_0x434b") ||
           rr_dom_has_focus("_0x434c") || rr_dom_has_focus("_0x434d") ||
           rr_dom_has_focus("_0x434e") || rr_dom_has_focus("_0x434f") ||
           rr_dom_has_focus("_0x4523");
}

void rr_copy_string(char const *str) { CALL(copy, str); }
void rr_page_reload(uint8_t no_cache) { (void)no_cache; }

uint8_t rr_dom_in_app() { return 1; }
uint8_t rr_dom_test_mobile() { return 1; }

float rr_dom_safe_inset(uint8_t axis)
{
    float v = 0;
    if (HOST != NULL && HOST->safe_inset != NULL)
        v = HOST->safe_inset(HOST->user, axis);
    return v < 0 ? 0 : v > 48 ? 48 : v;
}

void rr_page_open(char const *name, uint8_t redirect)
{
    (void)redirect;
    CALL(open_page, name);
}

void rr_dom_set_cursor(uint8_t cursor) { (void)cursor; }

// the game servers are at <name>-game.parshwa.blog, behind the same Cloudflare as the site
void rr_dom_get_socket_url(uint16_t port, char const *suffix, char *out)
{
    (void)port;
    snprintf(out, 128, "wss://%s-game.parshwa.blog", suffix);
}

void rr_dom_request_fullscreen() {}
void rr_dom_exit_fullscreen() {}
uint8_t rr_dom_fullscreen_enabled() { return 1; }
