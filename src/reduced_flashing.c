/* Reduced flashing: on the launcher's Mods page and on the settings menu's ACCESSIBILITY page; off by default.
 *
 * It connects the launcher's own flash filter (recomp-ui,
 * recomp_flash_guard.h) to the finished picture. It changes pixels on their
 * way to the screen and nothing the game can see. While the option is off the
 * host has no draw_frame hook, so the picture takes the same path as before. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_host.h"
#include "mod_runtime.h"
#include "recomp_flash_guard.h"
#include "flash_flicker.h"
#include "recomp_launcher.h"
#include "quintet_menu.h"

extern int snes_frame_counter;

static RecompFlashGuard *s_guard;
static uint8_t *s_picture;       /* ordinary memory: the target may be a texture */
static size_t s_capacity;
static int s_frame = -1, s_width, s_height;

/* The filter never forgets the direction of the last big change in brightness, so a lasting cut long after an
 * opposite one was taken for a flash and faded for up to 35 frames (found by the MGS project). After 45 calm
 * frames it starts afresh; the calm picture is given to it again at once, so the next flash is still caught. */
enum { kCalmFrames = 45 };
static int s_calm;

/* The filter limits each step, not the whole swing, so slower flicker (3 to 10 flashes a second) stayed visible.
 * While the picture flickers it gets a much smaller step (flash_flicker.h, from Quintet Enhanced Recomp). */
static FlashFlicker s_flicker;
static int s_limit = kRecompFlashGuardStandard;

static int soften(uint8_t *picture, int width, int height, size_t row) {
    const int flicker = FlashFlicker_Frame(&s_flicker, picture, width, height, row);
    recomp_flash_guard_set_limit(s_guard, flicker && s_limit > kFlickerStep ? kFlickerStep : s_limit);
    if (recomp_flash_guard_apply(s_guard, picture, width, height, row)) {
        s_calm = 0;
        return 1;
    }
    if (++s_calm >= kCalmFrames) {
        s_calm = 0;
        recomp_flash_guard_reset(s_guard);
        (void)recomp_flash_guard_apply(s_guard, picture, width, height, row);
    }
    return 0;
}

static int draw_frame(uint8_t *dst, size_t pitch, const uint8_t *field,
                      int width, int height, double alpha) {
    const size_t row = (size_t)width * 4, bytes = row * (size_t)height;
    (void)alpha;
    if (!s_guard || !field || width != 256 || height <= 0) return 0;
    if (bytes > s_capacity) {
        uint8_t *grown = (uint8_t *)realloc(s_picture, bytes);
        if (!grown) return 0;
        s_picture = grown;
        s_capacity = bytes;
        s_frame = -1;
    }
    /* The host may ask for one frame more than once (pause, thumbnails). The
     * filter counts frames, so it must see each one once. */
    if (s_frame != snes_frame_counter || s_width != width || s_height != height) {
        memcpy(s_picture, field, bytes);
        soften(s_picture, width, height, row);
        s_frame = snes_frame_counter;
        s_width = width;
        s_height = height;
    }
    for (int y = 0; y < height; ++y)
        memcpy(dst + (size_t)y * pitch, s_picture + (size_t)y * row, row);
    return 1;
}

/* Reset, a loaded state: the picture before is not the one before this one. */
void ReducedFlashingForget(void) {
    recomp_flash_guard_reset(s_guard);
    memset(&s_flicker, 0, sizeof s_flicker);
    s_calm = 0;
    s_frame = -1;
}

static void disable(void) {
    g_game_host.draw_frame = NULL;
    ReducedFlashingForget();
}

static void activate(void) {
    char strength[16] = "";
    int limit = kRecompFlashGuardStandard;
    if (!s_guard) s_guard = recomp_flash_guard_create();
    if (!s_guard) {
        fprintf(stderr, "[reduced flashing] NOT active: out of memory\n");
        return;
    }
    if (snes_mod_runtime_feature_option_value_c("unsquadron.accessibility",
            "reduced-flashing", "strength", strength, sizeof strength) &&
        strcmp(strength, "maximum") == 0)
        limit = kRecompFlashGuardMaximum;
    s_limit = limit;
    ReducedFlashingForget();
    g_game_host.draw_frame = draw_frame;
    fprintf(stderr, "[reduced flashing] active, limit %d\n", limit);
}

/* The settings menu. One setting: it is kept where the Mods page keeps it, and takes effect at once. */
static const char kPackage[] = "unsquadron.accessibility", kFeature[] = "reduced-flashing";

static int is_on(void *ud) { (void)ud; return g_game_host.draw_frame != NULL; }
static void set_on(void *ud, int on) {
    const RecompLauncherCModProvider *mods = snes_mod_runtime_launcher_provider_c();
    (void)ud;
    if (!mods || !mods->feature_enable || !mods->feature_enable(mods->ctx, kPackage, kFeature, on))
        fprintf(stderr, "[reduced flashing] the choice could not be kept\n");
    else
        (void)snes_mod_runtime_save_preferences_c();
    if (on) activate(); else disable();
}
static int get_strength(void *ud) {
    char v[16] = "";
    (void)ud;
    (void)snes_mod_runtime_feature_option_value_c(kPackage, kFeature, "strength", v, sizeof v);
    return strcmp(v, "maximum") == 0;
}
static void set_strength(void *ud, int maximum) {
    const RecompLauncherCModProvider *mods = snes_mod_runtime_launcher_provider_c();
    if (mods && mods->feature_set_option &&
        mods->feature_set_option(mods->ctx, kPackage, kFeature, "strength", maximum ? "maximum" : "standard"))
        (void)snes_mod_runtime_save_preferences_c();
    if (is_on(ud)) activate();
}
static const char *const kStrength[2] = { "STANDARD", "MAXIMUM" };
static const QmItem kItems[] = {
    { .kind = kQm_Toggle, .label = "REDUCED FLASHING", .help = "SOFTENS FULL-SCREEN FLASHES", .get = is_on, .set = set_on },
    { .kind = kQm_Choice, .label = "STRENGTH", .help = "HOW MUCH THEY ARE SOFTENED", .get = get_strength, .set = set_strength,
      .choices = kStrength, .count = 2 },
};
/* Colours of the game's title screen; the stripes are ours. */
static const QmPalette kTitleScreen = {
    .bg = 0xFF000000u, .stripe = 0xFF0B0B12u, .row = 0xFF730000u, .edge = 0xFF0063C6u, .text = 0xFFF7F7F7u,
    .line = 0xFF848494u, .dim = 0xFFB5B5C6u, .title = 0xFFF7F752u, .selected = 0xFFF7F752u, .value = 0xFFD69400u,
    .on = 0xFF84E700u, .warn = 0xFFF7F752u, .shadow = 0xFF000000u,
};
const QmGame kMenuGame = { .ini = "menu.ini", .palette = &kTitleScreen, .access_items = kItems, .n_access_items = 2 };

SNES_MOD_CONSTRUCTOR(register_reduced_flashing) {
    (void)snes_mod_register_reset_callback(disable);
    (void)snes_mod_register_activation_plugin("unsquadron.reduced-flashing", activate);
}
