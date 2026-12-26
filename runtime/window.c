#include "window.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "controls.h"
#include "gpu/gpu.h"
#include "gpu/timing.h"
#include "menu_pointer.h"
#include "packs.h"
#include "recomp_exit_hook.h"
#include "saves.h"
#include "settings.h"

enum { GUEST_STACK = 64 << 20 };

static int (*game_start)(void);
static SDL_Window *window;
static Uint32 frame_event, end_event;
static SDL_AtomicInt frame_waiting;
static int frames;
static const char *packs_folder;
/* What the title bar says for a moment in place of the frame rate. */
static char notice[160];
static Uint64 notice_until;

/* The part of the window that the picture of 4:3 fills. */
static SDL_Rect picture_area(int width, int height)
{
    int fit_width = SDL_min(width, height * 4 / 3);
    int fit_height = SDL_min(height, width * 3 / 4);

    return (SDL_Rect){ (width - fit_width) / 2, (height - fit_height) / 2, fit_width, fit_height };
}

/* What no camera housing covers of a window with this many pixels. */
static SDL_Rect free_area(int width, int height)
{
    const float density = window ? SDL_GetWindowPixelDensity(window) : 0.0f;
    SDL_Rect safe;
    int w, h;

    if (density <= 0.0f || !SDL_GetWindowSafeArea(window, &safe) || !SDL_GetWindowSize(window, &w, &h)
        || (safe.w == w && safe.h == h))
        return (SDL_Rect){ 0, 0, width, height };
    return (SDL_Rect){ (int)((float)safe.x * density), (int)((float)safe.y * density),
                       SDL_min(width, (int)((float)safe.w * density)), SDL_min(height, (int)((float)safe.h * density)) };
}

/* Without a mode of its own SDL makes a borderless window of the size of the screen. */
static void use_display(DisplayKind kind)
{
    static DisplayKind now = DISPLAY_WINDOW;
    const SDL_DisplayMode *desktop = SDL_GetDesktopDisplayMode(SDL_GetDisplayForWindow(window));
    SDL_DisplayMode mode;
    bool own;

    if (kind == now)
        return;
    now = kind;
    own = kind == DISPLAY_FULLSCREEN && desktop
          && SDL_GetClosestFullscreenDisplayMode(desktop->displayID, desktop->w, desktop->h, desktop->refresh_rate,
                                                 true, &mode);
    if (!SDL_SetWindowFullscreenMode(window, own ? &mode : NULL)
        || !SDL_SetWindowFullscreen(window, kind != DISPLAY_WINDOW))
        fprintf(stderr, "[WINDOW] %s\n", SDL_GetError());
}

/* Between the window and what covered the screen last. */
static void switch_display(void)
{
    static int last = DISPLAY_BORDERLESS;
    const int now = setting(SETTING_FULLSCREEN);

    if (now != DISPLAY_WINDOW)
        last = now;
    setting_change(SETTING_FULLSCREEN, now == DISPLAY_WINDOW ? last : DISPLAY_WINDOW);
}

/* Of a new window, and what tests without one draw for. */
static void start_size(int *width, int *height)
{
    *height = 480 * setting(SETTING_WINDOW_SIZE);
    *width = *height * 4 / 3;
}

/* Off takes the mode without waiting that the system has, immediate before mailbox. */
static void use_vsync(void)
{
    static int applied = -1;
    const int vsync = setting(SETTING_VSYNC);
    SDL_GPUPresentMode mode = SDL_GPU_PRESENTMODE_VSYNC;

    if (!window || vsync == applied)
        return;
    applied = vsync;
    if (!vsync) {
        if (SDL_WindowSupportsGPUPresentMode(gpu_device(), window, SDL_GPU_PRESENTMODE_IMMEDIATE))
            mode = SDL_GPU_PRESENTMODE_IMMEDIATE;
        else if (SDL_WindowSupportsGPUPresentMode(gpu_device(), window, SDL_GPU_PRESENTMODE_MAILBOX))
            mode = SDL_GPU_PRESENTMODE_MAILBOX;
        else
            fprintf(stderr, "[WINDOW] VSync stays on: the system shows pictures only with it\n");
    }
    if (!SDL_SetGPUSwapchainParameters(gpu_device(), window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, mode))
        fprintf(stderr, "[WINDOW] %s\n", SDL_GetError());
}

/* Hands changed settings to the renderer, and the size of the window. */
static void use_settings(void)
{
    static int revision = -1, last_width, last_height;
    int width, height;
    SDL_Rect area;
    GpuPicture picture = {
        .scale = setting(SETTING_RENDER_SCALE), .samples = setting(SETTING_ANTI_ALIASING),
        .anisotropy = setting(SETTING_ANISOTROPY),
        .texture_packs = setting(SETTING_TEXTURE_PACKS), .write_textures = setting(SETTING_WRITE_TEXTURES)
    };

    start_size(&width, &height);
    if (window) {
        SDL_GetWindowSizeInPixels(window, &width, &height);
        area = free_area(width, height);
        width = area.w;
        height = area.h;
    }
    if (settings_revision() == revision && width == last_width && height == last_height)
        return;
    if (window && settings_revision() != revision) {
        use_display((DisplayKind)setting(SETTING_FULLSCREEN));
        use_vsync();
    }
    revision = settings_revision();
    last_width = width;
    last_height = height;
    if (!picture.scale) {
        area = picture_area(width, height);
        picture.scale = SDL_clamp(SDL_max((area.w + 639) / 640, (area.h + 479) / 480), 1, 8);
    }
    gpu_set_picture(&picture);
}

static void show_frame(void)
{
    SDL_GPUCommandBuffer *commands;
    SDL_GPUTexture *screen;
    Uint32 width, height;
    GpuFrame frame = { 0 };
    const uint64_t start = timing_start();

    frames += gpu_take_frame(&frame);
    if (!window || !frame.texture)
        return;
    commands = SDL_AcquireGPUCommandBuffer(gpu_device());
    if (!commands)
        return;
    if (SDL_WaitAndAcquireGPUSwapchainTexture(commands, window, &screen, &width, &height)
        && screen) {
        const SDL_Rect all = free_area((int)width, (int)height);
        const SDL_Rect area = picture_area(all.w, all.h);
        Uint32 level = 0;
        SDL_GPUBlitInfo info = {
            .destination = {
                .texture = screen, .x = (Uint32)(all.x + area.x), .y = (Uint32)(all.y + area.y),
                .w = (Uint32)area.w, .h = (Uint32)area.h
            },
            .load_op = SDL_GPU_LOADOP_CLEAR, .clear_color = { 0, 0, 0, 1 },
            .filter = SDL_GPU_FILTER_LINEAR
        };

        /* From more than twice the size pixels would be skipped. */
        while (level + 1 < frame.levels && frame.height >> (level + 1) >= (Uint32)area.h)
            level++;
        info.source = (SDL_GPUBlitRegion){
            .texture = frame.texture, .mip_level = level, .w = frame.width >> level, .h = frame.height >> level
        };
        SDL_BlitGPUTexture(commands, &info);
    }
    SDL_SubmitGPUCommandBuffer(commands);
    timing_moment(MOMENT_SHOWN, start);
}

#ifndef _WIN32
/* The toolkit's executor reports to its CPU picture's window, which is left
 * out here (patch 0006); the renderer shows the frames instead. */
void xbox_FramebufferWindowStart(void) {}
void xbox_FramebufferWindowSet(uint32_t va, uint32_t pitch) { (void)va; (void)pitch; }
void xbox_FramebufferWindowSetAA(uint32_t rows) { (void)rows; }
void xbox_FramebufferWindowPresent(uint32_t va, uint32_t pitch) { (void)va; (void)pitch; }
void xbox_FramebufferWindowSetTitle(const uint16_t *name, int length) { (void)name; (void)length; }
void xbox_FramebufferWindowFrameStats(uint32_t draws) { (void)draws; }
#endif

static void show_rate(void)
{
    static Uint64 since;
    Uint64 now = SDL_GetTicks();
    char title[80];

    if (!window || now - since < 1000)
        return;
    if (now < notice_until)
        return;
    SDL_snprintf(title, sizeof title, "Hero's Tail Recompiled - %.0f fps",
                 frames * 1000.0 / (double)(now - since));
    SDL_SetWindowTitle(window, title);
    since = now;
    frames = 0;
}

static void frame_ready(void)
{
    SDL_Event event = { .type = frame_event };

    if (!SDL_SetAtomicInt(&frame_waiting, 1))
        SDL_PushEvent(&event);
}

static int SDLCALL game_thread(void *unused)
{
    SDL_Event event = { .type = end_event };
    int status = game_start();

    (void)unused;
    SDL_PushEvent(&event);
    return status;
}

void window_close_game(void)
{
    saves_from_console(NULL);
    recomp_exit_hook_run("window");
    fflush(stdout);
    fflush(stderr);
#ifdef _WIN32
    /* The game's threads are still running, and an orderly exit can wait for
     * a lock one of them holds. */
    extern __declspec(dllimport) int __stdcall TerminateProcess(void *, unsigned);
    TerminateProcess((void *)-1, 0);
#else
    _Exit(0);
#endif
}

/* Looks for the packs again, so that a new folder needs no restart. */
static void next_pack(void)
{
    const char *name;
    int choice;

    packs_look(packs_folder);
    choice = packs_next();
    name = packs_name(choice);
    SDL_snprintf(notice, sizeof notice, "Hero's Tail Recompiled - %s%s",
                 packs_choices() == 1 ? "no texture packs" : name ? "texture pack: " : choice ? "all texture packs"
                 : "texture packs off", name ? name : "");
    fprintf(stderr, "[TEXTURES] F9: %s\n", strrchr(notice, '-') + 2);
    notice_until = SDL_GetTicks() + 4000;
    if (window)
        SDL_SetWindowTitle(window, notice);
}

/* From the window to the 640x480 of the game's screen. Tests without a window give those themselves. */
static void point(float x, float y)
{
    const float density = window ? SDL_GetWindowPixelDensity(window) : 1.0f;
    int width = 640, height = 480;
    SDL_Rect all, area;

    if (window)
        SDL_GetWindowSizeInPixels(window, &width, &height);
    all = free_area(width, height);
    area = picture_area(all.w, all.h);
    if (area.w && area.h)
        menu_pointer_moved((x * density - (float)(all.x + area.x)) * 640 / (float)area.w,
                           (y * density - (float)(all.y + area.y)) * 480 / (float)area.h);
}

static void handle(const SDL_Event *event)
{
    if (event->type == SDL_EVENT_MOUSE_MOTION)
        point(event->motion.x, event->motion.y);
    controls_event(event);
    switch (event->type) {
    case SDL_EVENT_QUIT:
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
        window_close_game();
        break;
    case SDL_EVENT_KEY_DOWN:
        if (!event->key.repeat && (event->key.key == SDLK_F11
                                   || (event->key.key == SDLK_RETURN && event->key.mod & SDL_KMOD_ALT)))
            switch_display();
        if (!event->key.repeat && event->key.key == SDLK_F9)
            next_pack();
        break;
    case SDL_EVENT_WINDOW_EXPOSED:
        show_frame();
        break;
    default:
        if (event->type == frame_event) {
            SDL_SetAtomicInt(&frame_waiting, 0);
            show_frame();
        }
        break;
    }
}

/* HT_WINDOW_AT=2560,0 for several games side by side. */
static void place_window(void)
{
    const char *at = getenv("HT_WINDOW_AT");
    int x, y;

    if (at && SDL_sscanf(at, "%d,%d", &x, &y) == 2)
        SDL_SetWindowPosition(window, x, y);
}

int window_run(int (*game)(void), int visible, const char *user_folder)
{
    int width, height;
    SDL_PropertiesID properties = SDL_CreateProperties();
    SDL_Thread *thread;
    SDL_Event event;
    int status = 1, running = 1;

    frame_event = SDL_RegisterEvents(2);
    end_event = frame_event + 1;
    if (visible) {
        start_size(&width, &height);
        window = SDL_CreateWindow("Hero's Tail Recompiled", width, height,
                                  SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY
                                  | (getenv("HT_HIDE_WINDOW") ? SDL_WINDOW_HIDDEN : 0));
        if (!window || !SDL_ClaimWindowForGPUDevice(gpu_device(), window)) {
            fprintf(stderr, "[WINDOW] %s\n", SDL_GetError());
            return 1;
        }
        place_window();
    }
    packs_folder = user_folder;
    packs_look(packs_folder);
    use_settings();
    controls_learn_keys();
    gpu_on_frame(frame_ready);
    game_start = game;
    SDL_SetPointerProperty(properties, SDL_PROP_THREAD_CREATE_ENTRY_FUNCTION_POINTER,
                           (void *)game_thread);
    SDL_SetStringProperty(properties, SDL_PROP_THREAD_CREATE_NAME_STRING, "game");
    SDL_SetNumberProperty(properties, SDL_PROP_THREAD_CREATE_STACKSIZE_NUMBER, GUEST_STACK);
    thread = SDL_CreateThreadWithProperties(properties);
    if (!thread) {
        fprintf(stderr, "[WINDOW] %s\n", SDL_GetError());
        return 1;
    }
    while (running) {
        if (SDL_WaitEventTimeout(&event, 200)) {
            if (event.type == end_event)
                running = 0;
            else
                handle(&event);
        }
        use_settings();
        if (window)
            controls_window(window);
        show_rate();
    }
    SDL_WaitThread(thread, &status);
    return status;
}
