/*
 * U.N. Squadron on Android: what the app around the game (android/) needs from the C side.
 *
 *  - touch buttons reach the game through the framework's own snesrecomp_android_input();
 *  - while the settings menu is open the same buttons move in it;
 *  - when the app goes to the background the moment is saved, because Android may end a background app at any
 *    time without telling it; the next start continues there (--resume-state).
 */
#ifdef __ANDROID__

#include "android_app.h"

#include <jni.h>
#include <stdbool.h>
#include <unistd.h>

#include "common_rtl.h"
#include "desktop/android_host.h"
#include "quintet_menu.h"
#include "snes_overlay_draw.h"

#define RESUME_FILE "saves/android_resume.sav"

static uint32_t s_seen;      /* buttons at the menu's last look */
static bool s_away;          /* in the background */
static bool s_closing;       /* Android ends the app for good; nothing after this makes it "in front" again */

static void MenuKey(SDL_Keycode key)
{
    SDL_Event e = { 0 };
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.key = key;
    e.key.down = true;
    Qm_Event(&e, -1);
}

/* On the game's thread, once for every picture of the open menu. */
const uint32_t *AndroidApp_MenuPanel(int *w, int *h)
{
    static const struct { uint32_t bit; SDL_Keycode key; } map[] = {
        { SNES_PAD_UP, SDLK_UP }, { SNES_PAD_DOWN, SDLK_DOWN }, { SNES_PAD_LEFT, SDLK_LEFT },
        { SNES_PAD_RIGHT, SDLK_RIGHT }, { SNES_PAD_B, SDLK_RETURN }, { SNES_PAD_A, SDLK_ESCAPE },
    };
    const uint32_t now = snesrecomp_android_buttons(), pressed = now & ~s_seen;
    s_seen = now;
    for (unsigned i = 0; i < sizeof map / sizeof map[0]; i++)
        if ((pressed & map[i].bit) && Qm_IsOpen()) MenuKey(map[i].key);
    return Qm_Panel(w, h);
}

void AndroidApp_MenuOpen(void)
{
    s_seen = ~0u;            /* what is held now does not count until it is let go */
    Qm_Open();
}

/* SDL calls this on the game's thread, between two frames, before it stops the app's loop. */
static bool SDLCALL Watch(void *ud, SDL_Event *e)
{
    (void)ud;
    if (e->type == SDL_EVENT_WILL_ENTER_BACKGROUND) {
        s_away = true;
        RtlWriteSram();
        RtlSaveSnapshot(RESUME_FILE);
    } else if (e->type == SDL_EVENT_TERMINATING) {
        s_away = s_closing = true;
    } else if (e->type == SDL_EVENT_DID_ENTER_FOREGROUND && !s_closing) {
        s_away = false;
    }
    return true;
}

void AndroidApp_Frame(void)
{
    static bool ready;
    if (!ready) ready = SDL_AddEventWatch(Watch, NULL);
}

/* QUIT GAME: the next start is a fresh one. An app swiped away also ends here, but from the background: then the
 * saved moment stays. */
void AndroidApp_Ended(void)
{
    if (!s_away) unlink(RESUME_FILE);
}

/* From here on: Android's own thread. */

JNIEXPORT void JNICALL Java_recomp_unsquadron_GameActivity_nativeButtons(JNIEnv *env, jclass cls, jint bits)
{
    (void)env; (void)cls;
    snesrecomp_android_input((uint32_t)bits);
}

JNIEXPORT void JNICALL Java_recomp_unsquadron_GameActivity_nativeMenu(JNIEnv *env, jclass cls)
{
    (void)env; (void)cls;
    SDL_Event e = { 0 };
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.key = Qm_IsOpen() ? SDLK_ESCAPE : SDLK_INSERT;
    e.key.scancode = Qm_IsOpen() ? SDL_SCANCODE_ESCAPE : SDL_SCANCODE_INSERT;
    e.key.down = true;
    SDL_PushEvent(&e);
    e.type = SDL_EVENT_KEY_UP;
    e.key.down = false;
    SDL_PushEvent(&e);
}

#endif
