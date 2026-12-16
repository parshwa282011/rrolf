// The native build of the game (iOS first). The game code is the same C as the web build; what the
// browser gave it (the canvas, the websocket, localStorage, the text boxes, the login page) the app
// gives it here, through this table. The app is written in Swift (see phones/ios once it is back):
// it fills in `struct rr_host`, calls rr_native_init once, then rr_native_frame for every frame
// and the rr_native_* calls below for what happens (touches, keys, the socket, the login).
//
// Everything is called on the main thread. Strings are UTF-8, valid only during the call.
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

    struct rr_host
    {
        void *user;

        // ---- the websocket to the game server (one at a time). The app answers with
        // rr_native_socket_event: 0 opened, 1 closed (length: the close code), 2 data
        void (*socket_open)(void *user, char const *url);
        void (*socket_close)(void *user);
        void (*socket_send)(void *user, uint8_t const *data, uint32_t length);

        // ---- what localStorage is on the web: text by key. get returns the length (0: nothing)
        uint32_t (*storage_get)(void *user, char const *key, char *out, uint32_t max);
        void (*storage_set)(void *user, char const *key, char const *value);

        // ---- the text boxes of the game (names are made up by the game). Position: the middle,
        // width and height, in pixels of the game's bitmap
        void (*text_create)(void *user, char const *name, uint32_t limit);
        void (*text_mode)(void *user, char const *name, uint8_t mode); // 0 text, 1 password, 2 digits
        void (*text_show)(void *user, char const *name);
        void (*text_hide)(void *user, char const *name);
        void (*text_position)(void *user, char const *name, float x, float y,
                              float w, float h);
        void (*text_get)(void *user, char const *name, char *out, uint32_t max);
        void (*text_set)(void *user, char const *name, char const *text);
        void (*text_focus)(void *user, char const *name);
        void (*text_blur)(void *user, char const *name);
        uint8_t (*text_has_focus)(void *user, char const *name);

        // ---- the phone
        void (*copy)(void *user, char const *text);
        // a page of the site (a path like "/leaderboard", or a full address)
        void (*open_page)(void *user, char const *url);
        // the space the screen takes away at the sides (axis 0) or top and bottom (axis 1), in points
        float (*safe_inset)(void *user, uint8_t axis);

        // ---- the account. The app logs the player in (the login page of the site, in a web view
        // or a system sheet) and answers rr_native_auth_response; the account page and the
        // log out are the app's too
        void (*auth_start)(void *user);
        void (*auth_account)(void *user);
        void (*auth_logout)(void *user);

        // ---- the changelog text of the site; answered with rr_native_changelog
        void (*changelog_request)(void *user);
    };

    // path of Ubuntu-Bold.ttf (Client/public/fonts), the font of the game
    void rr_native_set_font(char const *path);
    void rr_native_init(struct rr_host const *host);

    // draws one frame of `delta` seconds into a bitmap of width x height pixels (the screen's size
    // in pixels, `scale` is pixels per point). Returns the picture (a CGImageRef; the caller
    // releases it) or NULL
    void *rr_native_frame(float delta, uint32_t width, uint32_t height,
                          float scale);

    // input, in pixels of the bitmap. state: 1 down, 2 moved, 0 up
    void rr_native_touch(float x, float y, uint8_t state, uint8_t identifier);
    void rr_native_key(uint8_t down, uint32_t which, uint32_t character);

    void rr_native_socket_event(uint8_t type, uint8_t const *data,
                                uint32_t length);
    // status: the answer of the master to the stored login (200...), "" for what is missing
    void rr_native_auth_response(int status, char const *uuid, char const *pl_p,
                                 char const *username);
    void rr_native_changelog(char const *text, uint32_t length, uint8_t ok);

#ifdef __cplusplus
}
#endif
