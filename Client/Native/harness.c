// Draws frames of the game to PNG files, with no window and no network: a way to see the native
// build on the Mac. harness <out dir> <frames> <width> <height> [click x y]...
#include <Client/Native/Host.h>

#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <execinfo.h>
#include <signal.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

static char storage[64][2][8192];
static int storage_count = 0;

static uint32_t h_storage_get(void *u, char const *key, char *out, uint32_t max)
{
    for (int i = 0; i < storage_count; ++i)
        if (strcmp(storage[i][0], key) == 0)
        {
            uint32_t len = (uint32_t)strlen(storage[i][1]);
            if (len > max)
                len = max;
            memcpy(out, storage[i][1], len);
            return len;
        }
    return 0;
}

static void h_storage_set(void *u, char const *key, char const *value)
{
    for (int i = 0; i < storage_count; ++i)
        if (strcmp(storage[i][0], key) == 0)
        {
            snprintf(storage[i][1], sizeof storage[i][1], "%s", value);
            return;
        }
    if (storage_count < 64)
    {
        snprintf(storage[storage_count][0], 8192, "%s", key);
        snprintf(storage[storage_count][1], 8192, "%s", value);
        ++storage_count;
    }
}

static void h_socket_open(void *u, char const *url) { printf("socket_open %s\n", url); }
static void h_auth_start(void *u) { printf("auth_start\n"); }
static void h_open_page(void *u, char const *url) { printf("open_page %s\n", url); }
static void h_text_create(void *u, char const *name, uint32_t limit) {}
static uint8_t h_has_focus(void *u, char const *name) { return 0; }

static void save_png(void *image, char const *path)
{
    CFStringRef string = CFStringCreateWithCString(NULL, path, kCFStringEncodingUTF8);
    CFURLRef url = CFURLCreateWithFileSystemPath(NULL, string, kCFURLPOSIXPathStyle, false);
    CGImageDestinationRef destination = CGImageDestinationCreateWithURL(url, CFSTR("public.png"), 1, NULL);
    CGImageDestinationAddImage(destination, (CGImageRef)image, NULL);
    CGImageDestinationFinalize(destination);
    CFRelease(destination);
    CFRelease(url);
    CFRelease(string);
}

static void on_crash(int sig)
{
    void *frames[40];
    int n = backtrace(frames, 40);
    backtrace_symbols_fd(frames, n, 2);
    _exit(1);
}

int main(int argc, char **argv)
{
    signal(SIGSEGV, on_crash);
    signal(SIGBUS, on_crash);
    setvbuf(stdout, NULL, _IONBF, 0);
    char const *dir = argc > 1 ? argv[1] : ".";
    int frames = argc > 2 ? atoi(argv[2]) : 5;
    uint32_t width = argc > 3 ? (uint32_t)atoi(argv[3]) : 1280;
    uint32_t height = argc > 4 ? (uint32_t)atoi(argv[4]) : 720;
    struct rr_host host;
    memset(&host, 0, sizeof host);
    host.storage_get = h_storage_get;
    host.storage_set = h_storage_set;
    host.socket_open = h_socket_open;
    host.auth_start = h_auth_start;
    host.open_page = h_open_page;
    host.text_create = h_text_create;
    host.text_has_focus = h_has_focus;
    char font[512];
    snprintf(font, sizeof font, "%s/../public/fonts/Ubuntu-Bold.ttf", getenv("RR_CLIENT_DIR") ? getenv("RR_CLIENT_DIR") : ".");
    rr_native_set_font(font);
    puts("init...");
    rr_native_init(&host);
    puts("init done");
    for (int i = 0; i < frames; ++i)
    {
        printf("frame %d\n", i);
        void *image = rr_native_frame(1.0f / 60, width, height, 1);
        if (i == 2)
            rr_native_auth_response(200, "11111111-1111-4111-8111-111111111111", "x", "tester");
        if (image != NULL && (i == frames - 1 || i == 3))
        {
            char path[1024];
            snprintf(path, sizeof path, "%s/frame-%d.png", dir, i);
            save_png(image, path);
            printf("wrote %s\n", path);
        }
        if (image != NULL)
            CGImageRelease((CGImageRef)image);
    }
    return 0;
}
