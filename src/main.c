/*
 * U.N. Squadron — desktop host shim.
 *
 * Identity and hooks, nothing else. The host itself is the framework's
 * (snesrecomp/runner/src/desktop/host_main.h): the pre-boot launcher, ROM
 * resolution and digest checks, config.ini and keybinds.ini, the window and
 * the SDL / OpenGL presenters, audio, gamepads, the in-game save-state
 * browser and rewind filmstrip, the OSD, the pacing clock, crash handlers and
 * the post-mortem report, mod packages, Generate & rebuild, and the netplay
 * barrier when the project is built with it. A fix there reaches this
 * project on a submodule pull; nothing in this file needs to change for it.
 *
 * This file used to BE the host -- a ~700-line copy made at scaffold time --
 * so every project scaffolded before a fix kept the bug. Two ports of the
 * same game, a week apart, had different hosts.
 *
 * Nothing here ever ships a ROM. The player supplies one; the host makes
 * that easy (launcher, then positional argument, then a copy beside the
 * executable, then the rom.cfg cache, then a file picker) and checks what it
 * is handed against the digests in rom_identity.txt.
 *
 * Grow this file only with what is specific to THIS title: a custom
 * presenter (prepare_frame / draw_frame), an SPC player, a pacing rule
 * (keep_pacing_debt), a Mods provider. See SnesDesktopHostGame for the
 * complete list of hooks and what each is for.
 */

#include "game_host.h"
#include "quintet_menu.h"
#ifdef __ANDROID__
#include "android_app.h"
#endif
#include "game_rtl.h"
#include "common_rtl.h"
#include "host_api.h"
#include "snes_overlay_draw.h"
#include "snesrecomp_rom_identity.h"  /* generated from rom_identity.txt */

#ifndef __ANDROID__
#define SDL_MAIN_HANDLED 1
#endif
#include "desktop/sdl_compat.h"
#ifdef __ANDROID__
/* SDLActivity loads libmain.so and dlsyms its SDL_main. */
#define main SDL_main
#endif

#ifndef SNES_GAME_VERSION
#define SNES_GAME_VERSION "dev"
#endif

extern const QmGame kMenuGame;

/* Many small controllers have no stick to click, so Select + L3 is not enough: Select and Start held for a second
 * open the settings too. Read after remapping, so it follows the player's own buttons. */
static void MenuHold(void)
{
    static int held;
    const uint32_t both = SNES_PAD_SELECT | SNES_PAD_START;
    if ((RtlGetPadState(0) & both) != both) held = 0;
    else if (++held == 60) snesrecomp_open_game_menu();
}

static void MenuFrame(const SnesDesktopHostFrameStats *stats)
{
    (void)stats;
    Qm_Frame();
    MenuHold();
#ifdef __ANDROID__
    AndroidApp_Frame();
#endif
}

SnesDesktopHostGame g_game_host = {
    .display_name        = "U.N. Squadron",
    .window_title        = "U.N. Squadron",
    .region              = SNESRECOMP_ROM_REGION,
    .rom_file            = SNESRECOMP_ROM_FILE,
    .expected_sha256_hex = SNESRECOMP_ROM_EXPECTED_SHA256,
    .expected_crc32_hex  = SNESRECOMP_ROM_EXPECTED_CRC32,
    .game_id             = SNESRECOMP_ROM_GAME_ID,
    .build_version       = SNES_GAME_VERSION,
    .game_info           = &kGameInfo,
    .num_players         = 1,
    /* Battery-backed SRAM shows the launcher's SAVES panel. Leave NULL for a
     * title without one. The path is exe-relative. */
    .sram_path           = "saves/save.srm",
    .on_reset            = ReducedFlashingForget,
    /* The settings menu: Select + L3, Select + Start held, Escape or Insert. */
    .after_run_frame     = MenuFrame,
    .menu_hotkey         = SDLK_INSERT,
#ifdef __ANDROID__
    .menu_open           = AndroidApp_MenuOpen,
    .menu_panel          = AndroidApp_MenuPanel,
#else
    .menu_open           = Qm_Open,
    .menu_panel          = Qm_Panel,
#endif
    .menu_is_open        = Qm_IsOpen,
    .menu_event          = Qm_Event,
};

#ifndef __ANDROID__
#undef main   /* desktop: keep plain main() even if SDL_main.h remapped it */
#endif
int main(int argc, char **argv)
{
    Qm_Install(&kMenuGame);
    const int result = snesrecomp_desktop_main(&g_game_host, argc, argv);
#ifdef __ANDROID__
    AndroidApp_Ended();
#endif
    return result;
}
