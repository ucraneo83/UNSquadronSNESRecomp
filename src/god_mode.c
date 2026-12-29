/* Testing mode: God mode, on the settings menu (GAME OPTIONS). Off by default.
 *
 * The plane has a short "cannot be hit" timer in work RAM ($1032), which the game sets after it recovers from a hit:
 * while it runs, the plane routine at 04:E241 keeps the plane out of the collision check. God mode holds that timer
 * up. This is the same effect as the switch the developers left at 04:E24F (off in the released game). Every hit,
 * and so every way to lose the plane, goes through 04:E1B6, which is then never reached.
 *
 * Nothing in the ROM is changed. While the option is off, this file writes nothing. */
#include "game_rtl.h"
#include "god_mode.h"
#include "quintet_menu.h"
#include <string.h>

extern uint8_t g_ram[0x20000];   /* work RAM */

static int s_on;

int GodMode_Get(void *ud) { (void)ud; return s_on; }
void GodMode_Set(void *ud, int on) { (void)ud; s_on = on != 0; Qm_Save(); }

int GodMode_IniKey(const char *key, int value) {
    if (strcmp(key, "godmode") != 0) return 0;
    s_on = value != 0;
    return 1;
}
void GodMode_IniWrite(FILE *f) { fprintf(f, "godmode=%d\n", s_on); }

/* Before each frame. $1000: the plane object (bit 7: in use), $1001-$1003: the routine that moves it, 04:DExx-E1xx
 * while it flies; $1030: 0 normal, 2 damaged, 4 just hit. Shops and scenes use the same memory for other things. */
void GodMode_BeforeFrame(void) {
    if (!s_on || !(g_ram[0x1000] & 0x80) || g_ram[0x1003] != 0x04) return;
    if (g_ram[0x1002] < 0xDE || g_ram[0x1002] > 0xE1) return;
    if (g_ram[0x1032] < 2) g_ram[0x1032] = 2;
}
