#include "options.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "disc.h"
#include "gpu/texture_packs.h"
#include "library_host.h"
#include "settings.h"

static void set_default(const char *name, const char *value)
{
    if (getenv(name))
        return;
#ifdef _WIN32
    _putenv_s(name, value);
#else
    setenv(name, value, 0);
#endif
}

/* No apostrophe: it breaks quoting in every shell. Linux writes folder names small and without spaces. */
static void use_default_user_dir(Options *o)
{
#ifdef _WIN32
    const char *base = getenv("LOCALAPPDATA");
    snprintf(o->user_dir, sizeof o->user_dir, "%s\\Heros Tail Recompiled", base ? base : ".");
#elif defined(__APPLE__)
    const char *base = getenv("HOME");
    snprintf(o->user_dir, sizeof o->user_dir, "%s/Library/Application Support/Heros Tail Recompiled", base ? base : ".");
#else
    const char *data = getenv("XDG_DATA_HOME");
    const char *home = getenv("HOME");
    if (data && *data)
        snprintf(o->user_dir, sizeof o->user_dir, "%s/heros-tail-recompiled", data);
    else
        snprintf(o->user_dir, sizeof o->user_dir, "%s/.local/share/heros-tail-recompiled", home ? home : ".");
#endif
}

static void usage(const char *program)
{
    printf("Usage: %s --game DIR [options]\n\n"
           "  --prepare        prepare the disc image or unpacked disc of --game without a\n"
           "                   window, or the last one again without --game\n"
           "  --play           play the prepared disc, with the launcher's log\n"
           "  --home DIR       the launcher's discs and translated code (the folder of --user-dir)\n"
           "  --game DIR       unpacked disc, the folder with default.xbe\n"
           "  --library FILE   the translated code of that disc (gen/<version>/game" LIBRARY_SUFFIX ")\n"
           "  --user-dir DIR   saved games, settings and cache\n"
           "  --headless       no window\n"
           "  --mute           no sound\n"
           "  --gpu NAME       vulkan, direct3d12 or metal; the best there is when left out\n"
           "  --software       draw on the CPU with the toolkit's renderer, slow\n"
           "  --shots DIR      save the picture to DIR once a second\n"
           "  --dump-threads N print every thread's calls every N seconds\n"
           "  --save-textures  write every texture of the disc to \"Textures of the game\" in the\n"
           "                   user folder and end\n"
           "  --texture-pack NAME  draw the pictures of this folder in \"Texture packs\"\n"
           "  --test-library FILE  run the library tools/translator.py makes to check a package\n"
           "  --help           this text\n\n"
           "Settings, kept in settings.ini in the user folder; here for this run only:\n"
           "  --window-size N  1 to 8 times 640x480\n"
           "  --fullscreen N   1 for a borderless window as large as the screen, 2 for\n"
           "                   full screen; F11 switches\n"
           "  --render-scale N pictures are drawn N times larger than on the Xbox, 1 to 8,\n"
           "                   0 for as large as the window\n"
           "  --anti-aliasing N  smooth edges with 2, 4 or 8 samples a pixel, 1 is off\n"
           "  --anisotropy N   textures stay sharp at an angle, 2 to 16, 1 is off\n"
           "  --texture-packs N  0 none, 1 all; F9 switches\n"
           "  --write-textures N  1 writes the textures the game draws to \"Textures of the game\"\n"
           "  --vsync N        0 shows a picture at once, which can tear\n"
           "  --sound-mode N   1 stereo, 2 surround 5.1, 3 Pro Logic II, 4 mono; 0 gives\n"
           "                   surround to a device with six channels or more and to\n"
           "                   headphones with Windows' spatial sound\n"
           "  --graphics N     0 for the best there is, 1 for Vulkan, 2 for DirectX 12\n"
           "  --button-pictures N  1 Xbox, 2 PlayStation, 3 GameCube, 4 keys, 5 Xbox One and\n"
           "                   Series, 6 Xbox 360, 7 Switch, 8 PS4, 9 PS5; 0 is\n"
           "                   what is in use\n"
           "  --shoulder-buttons N  1 has the game's L and R on LB and RB (L1 and R1), 0 on\n"
           "                   the triggers as on the Xbox\n"
           "  --mouse-camera N 0 leaves the camera to the game\n"
           "  --mouse-speed N  percent, 10 to 400\n"
           "  --mouse-invert N 1 looks down when the mouse moves away\n"
           "  --camera-return N  seconds until the game turns the camera again, 0 is never\n"
           "  --charge-camera N  0 keeps the mouse from turning the camera during a charge\n"
           "  --skip-intro N   1 goes straight to the title, without logos and legal text\n"
           "  --frame-rate N   60 to 1000 frames a second, 1000 is without a limit; 0 is the\n"
           "                   disc's 50 or 60\n"
           "  --language N     1 English, 2 German, 3 French, 4 Spanish, 5 Italian, 6 Dutch, for\n"
           "                   the European disc; 0 is the computer's\n"
           "  --log-level N    what the launcher's log keeps: 1 trace, 2 debug, 3 info, 4 warn,\n"
           "                   5 error\n",
           program);
}

/* The runtime reads its switches from the environment. A variable the player
 * or a test already set wins over the defaults here. */
static void apply_runtime_defaults(const Options *o)
{
    /* The game links the XDK's own Direct3D, DirectSound and XAPI, so the
     * GPU, the APU and the USB host have to answer at register level. */
    set_default("RECOMP_PB_EXEC", "1");
    set_default("RECOMP_PB_WALK", "dma");
    /* The GPU waits for the next picture of the screen after each frame. */
    set_default("RECOMP_FLIP_PACING", "1");
    /* Direct3D asks to be woken through software methods, which interrupt. */
    set_default("RECOMP_PGRAPH_TRAP", "1");
    set_default("RECOMP_VBLANK", "paced");
    set_default("RECOMP_AC97_READY", "1");
    set_default("RECOMP_USB", "1");
    /* As the console's kernel does. Otherwise a block of the game's gets the same physical address as the
     * program's own data, and the sound chip plays that block instead of the buffers there. */
    set_default("RECOMP_CONTIG_AVOID_IMAGE", "1");
    /* The XDK's multimedia timer builds its wake-up event by hand. */
    set_default("RECOMP_TITLE_KEVENTS", "1");
#ifdef __linux__
    /* Linux maps top-down, so the window at 0x80000000 is often taken already:
     * all 4 GB of the guest are reserved at once. */
    set_default("RECOMP_EXT_VMA", "1");
#endif
    if (o->headless)
        set_default("RECOMP_HEADLESS", "1");
    if (o->mute)
        set_default("RECOMP_MUTE", "1");
}

/* --render-scale 3 and the like. */
static int override(const char *arg, const char *value)
{
    const int id = value && !strncmp(arg, "--", 2) ? settings_find(arg + 2) : -1;
    char *end;
    long number;

    if (id < 0)
        return 0;
    number = strtol(value, &end, 10);
    if (end == value || *end || !setting_allows(id, (int)number))
        return 0;
    setting_override(id, (int)number);
    return 1;
}

void options_use_disc(Options *o)
{
    set_default("RECOMP_VBLANK_HZ", disc->refresh == 50 ? "50" : "60");
    if (!o->library[0])
        snprintf(o->library, sizeof o->library, "gen/%s/game" LIBRARY_SUFFIX, disc->name);
}

void options_use_software(void)
{
    char size[12];

    /* The toolkit's window. --shots saves what it holds, so --headless only hides it. */
    set_default("RECOMP_FB_WINDOW", "1");
    snprintf(size, sizeof size, "%d", setting(SETTING_WINDOW_SIZE));
    set_default("RECOMP_WINDOW_SCALE", size);
}

/* --name=value becomes --name value. */
static int split_arguments(int argc, char **argv, char **out, int room)
{
    int count = 0;

    for (int i = 0; i < argc && count + 1 < room; i++) {
        char *equals = i && !strncmp(argv[i], "--", 2) ? strchr(argv[i], '=') : NULL;

        out[count++] = argv[i];
        if (equals) {
            *equals = 0;
            out[count++] = equals + 1;
        }
    }
    return count;
}

/* The folders are the launcher's to name; everything else is for the game. */
static void pass_on(Options *o, char **from, int count)
{
    static const char *const ours[] = { "--play", "--prepare", "--game", "--library", "--home", "--user-dir" };

    for (size_t i = 0; i < sizeof ours / sizeof *ours; i++)
        if (!strcmp(from[0], ours[i]))
            return;
    for (int i = 0; i < count && o->passed_on_count < PASSED_ON; i++)
        o->passed_on[o->passed_on_count++] = from[i];
}

int options_parse(Options *o, int argc, char **argv)
{
    static char *split[256];

    memset(o, 0, sizeof *o);
    argc = split_arguments(argc, argv, split, sizeof split / sizeof *split);
    argv = split;

    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        const char *value = i + 1 < argc ? argv[i + 1] : NULL;
        const int first = i;

        if (!strcmp(arg, "--prepare")) {
            o->prepare = 1;
        } else if (!strcmp(arg, "--play")) {
            o->play = 1;
        } else if (!strcmp(arg, "--headless")) {
            o->headless = 1;
        } else if (!strcmp(arg, "--mute")) {
            o->mute = 1;
        } else if (!strcmp(arg, "--save-textures")) {
            o->save_textures = 1;
        } else if (!strcmp(arg, "--help")) {
            usage(argv[0]);
            return 0;
        } else if (value && !strcmp(arg, "--game")) {
            snprintf(o->game_dir, sizeof o->game_dir, "%s", value);
            i++;
        } else if (value && !strcmp(arg, "--library")) {
            snprintf(o->library, sizeof o->library, "%s", value);
            i++;
        } else if (value && !strcmp(arg, "--test-library")) {
            snprintf(o->test_library, sizeof o->test_library, "%s", value);
            return -1;
        } else if (value && !strcmp(arg, "--user-dir")) {
            snprintf(o->user_dir, sizeof o->user_dir, "%s", value);
            i++;
        } else if (value && !strcmp(arg, "--home")) {
            snprintf(o->home_dir, sizeof o->home_dir, "%s", value);
            i++;
        } else if (value && !strcmp(arg, "--dump-threads")) {
            o->dump_threads = atoi(value);
            i++;
        } else if (value && !strcmp(arg, "--shots")) {
            snprintf(o->shots_dir, sizeof o->shots_dir, "%s", value);
            i++;
        } else if (!strcmp(arg, "--software")) {
            o->software = 1;
        } else if (value && !strcmp(arg, "--texture-pack")) {
            setting_override(SETTING_TEXTURE_PACKS, texture_pack_key(value));
            i++;
        } else if (override(arg, value)) {
            i++;
        } else if (value && !strcmp(arg, "--gpu")) {
            snprintf(o->gpu, sizeof o->gpu, "%s", value);
            i++;
        } else {
            fprintf(stderr, "Unknown or incomplete option %s\n", arg);
            usage(argv[0]);
            return 2;
        }
        pass_on(o, argv + first, i - first + 1);
    }
    if (!o->game_dir[0] && !o->prepare && !o->play) {
        fprintf(stderr, "No disc named: --game work/<version>\n");
        return 2;
    }
    if (!o->user_dir[0])
        use_default_user_dir(o);
    if (!o->home_dir[0])
        snprintf(o->home_dir, sizeof o->home_dir, "%s", o->user_dir);
    /* The game gets these from the launcher's environment otherwise, where they would look like the
     * player's own. */
    if (!o->prepare && !o->play)
        apply_runtime_defaults(o);
    return -1;
}
