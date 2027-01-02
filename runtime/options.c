#include "options.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "disc.h"
#include "folders.h"
#include "gpu/texture_packs.h"
#include "library_host.h"
#include "profiles.h"
#include "settings.h"
#include "style.h"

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

static void usage(const char *program)
{
    printf("Usage: %s [options]\n\n"
           "Without --game the launcher opens.\n\n"
           "  --prepare        prepare the disc image or unpacked disc of --game without a\n"
           "                   window, or the last one again without --game\n"
           "  --play           play the prepared disc, with the launcher's log\n"
           "  --home DIR       the launcher's discs and translated code (the folder of --user-dir)\n"
           "  --game DIR       unpacked disc, the folder with default.xbe\n"
           "  --library FILE   the translated code of that disc (gen/<version>/game" LIBRARY_SUFFIX ")\n"
           "  --user-dir DIR   saved games, settings and cache; the folder \"" PORTABLE "\" beside the\n"
           "                   program when there is one\n"
           "  --headless       no window\n"
           "  --mute           no sound\n"
           "  --gpu NAME       vulkan, direct3d12 or metal; the best there is when left out\n"
           "  --software       draw on the CPU with the toolkit's renderer, slow\n"
           "  --shots DIR      save the picture to DIR once a second\n"
           "  --dump-threads N print every thread's calls every N seconds\n"
           "  --save-textures  write every texture of the disc to \"Textures of the game\" in the\n"
           "                   user folder and end\n"
           "  --make-shaders   make all shaders for these settings, so that the driver has them\n"
           "  --measure SCREEN find out what graphics this computer can do for a screen such as\n"
           "                   2560x1440@60, for the profile \"automatic\", and end\n"
           "  --texture-pack NAME  draw the pictures of this folder in \"Texture packs\"\n"
           "  --test-library FILE  run the library tools/translator.py makes to check a package\n"
           "  --help           this text\n\n"
           "Settings, kept in settings.ini in the user folder; here for this run only:\n"
           "  --window-size N  1 to 8 times 640x480\n"
           "  --fullscreen N   1 for a borderless window as large as the screen, 2 for\n"
           "                   full screen; F11 switches\n"
           "  --widescreen N   1 fills a window wider than 4:3 and shows more of the world\n"
           "  --profile N      0 original, 1 automatic, 2 low, 3 medium, 4 high, 5 ultra, 6 epic:\n"
           "                   the next three together\n"
           "  --rate-display N 1 shows the frame rate at the upper left, 2 how long the frames took too;\n"
           "                   F3 switches\n"
           "  --steady N       0 keeps automatic graphics from going down when it stutters\n"
           "  --style N        0 as on the disc, 1 Awakened, 2 the player's own mix; F10 switches\n"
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
           "  --music-volume N, --effects-volume N  the game's own volumes, 0 to 100\n"
           "  --graphics N     0 for the best there is, 1 for Vulkan, 2 for DirectX 12\n"
           "  --button-pictures N  1 Xbox, 2 PlayStation, 3 GameCube, 4 keys, 5 Xbox One and\n"
           "                   Series, 6 Xbox 360, 7 Switch, 8 PS4, 9 PS5; 0 is\n"
           "                   what is in use\n"
           "  --button-style N 1 draws buttons and keys as on the disc, 0 as plain signs\n"
           "  --shoulder-buttons N  1 has the game's L and R on LB and RB (L1 and R1), 0 on\n"
           "                   the triggers as on the Xbox\n"
           "  --mouse-camera N 0 leaves the camera to the game\n"
           "  --mouse-speed N  percent, 10 to 400\n"
           "  --mouse-invert N 1 looks down when the mouse moves away\n"
           "  --stick-invert N 1 turns the camera the other way with the right stick\n"
           "  --touchpad-left N, --touchpad-right N  1 turns the camera with a touchpad of a Steam\n"
           "                   Controller, 2 makes a D-pad of it, 0 is off\n"
           "  --touchpad-speed N, --touchpad-aim-speed N  percent, 10 to 400\n"
           "  --touchpad-invert-x N, --touchpad-invert-y N  1 turns the camera the other way with it\n"
           "  --vibration N    0 keeps the controller still\n"
           "  --active-camera N  1 lets the camera go behind the figure while it walks too\n"
           "  --first-person-invert N, --byrd-invert N, --sparx-invert N  1 changes over up and\n"
           "                   down through a figure's eyes, as Sgt. Byrd and as Sparx\n"
           "  --camera-return N  seconds until the game turns the camera again, 0 is never\n"
           "  --charge-camera N  0 keeps the mouse from turning the camera during a charge\n"
           "  --volume-percent N  0 shows the volumes in the game's options as bars alone\n"
           "  --wide-menus N   1 lets the atlas and the shop use a wide picture (experimental)\n"
           "  --smooth-menus N 0 leaves the edges of small pictures and letters as blocks when they\n"
           "                   are drawn larger\n"
           "  --repair-textures N  0 draws the textures scrambled that the original does, and the\n"
           "                   rectangle inside its boxes\n"
           "  --skip-scenes N  0 takes away that holding B skips films and scenes\n"
           "  --collect-gems N a cheat: 1 lets every gem around fly to the figure by itself\n"
           "  --skip-intro N   1 goes straight to the title, without logos and legal text\n"
           "  --continuous-breath N  0 lets Spyro inhale while the button is held, as in the original\n"
           "  --frame-rate N   60 to 1000 frames a second, 1000 is without a limit; 0 is the\n"
           "                   disc's 50 or 60\n"
           "  --language N     1 English, 2 German, 3 French, 4 Spanish, 5 Italian, 6 Dutch, for\n"
           "                   the European disc; 0 is the computer's\n"
           "  --updates N      where the launcher of a package looks for new versions: 1 nowhere, 2 stable,\n"
           "                   3 nightly; 0 is where the package came from\n"
           "  --discord N      0 keeps the game off the player's Discord profile\n"
           "  --log-level N    what the launcher's log keeps: 1 trace, 2 debug, 3 info, 4 warn,\n"
           "                   5 error\n",
           program);
}

/* The runtime reads its switches from the environment. A variable the player
 * or a test already set wins over the defaults here. */
static void apply_runtime_defaults(const Options *o)
{
    char log[1100];

    /* The toolkit would write it into whatever folder is the current one. */
    snprintf(log, sizeof log, "%s/xbox_kernel.log", o->user_dir);
    set_default("XBOX_LOG_FILE", log);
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
    if (style_is_part(id))
        setting_override(SETTING_STYLE, STYLE_CUSTOM);
    if (id == SETTING_PROFILE)
        profile_override((Profile)number);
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
        } else if (!strcmp(arg, "--make-shaders")) {
            o->make_shaders = o->headless = o->mute = 1;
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
        } else if (value && !strcmp(arg, "--measure")) {
            snprintf(o->measure, sizeof o->measure, "%s", value);
            o->headless = o->mute = 1;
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
    /* An update starts the new version with the folders of the old one. */
    if (!o->user_dir[0] && getenv("HT_USER_DIR"))
        snprintf(o->user_dir, sizeof o->user_dir, "%s", getenv("HT_USER_DIR"));
    if (!o->home_dir[0] && getenv("HT_LAUNCHER_HOME"))
        snprintf(o->home_dir, sizeof o->home_dir, "%s", getenv("HT_LAUNCHER_HOME"));
    /* RecompLauncher keeps all of a game in a folder of its own. */
    if (!o->user_dir[0] && getenv("RECOMPLAUNCHER_DATA"))
        snprintf(o->user_dir, sizeof o->user_dir, "%s", getenv("RECOMPLAUNCHER_DATA"));
    if (!o->user_dir[0])
        player_folder(o->user_dir, sizeof o->user_dir);
    if (!o->home_dir[0])
        snprintf(o->home_dir, sizeof o->home_dir, "%s", o->user_dir);
    /* The game gets these from the launcher's environment otherwise, where they would look like the
     * player's own. */
    if (o->game_dir[0] && !o->prepare && !o->play)
        apply_runtime_defaults(o);
    return -1;
}
