/* Test only: a pretend SDL gamepad that follows PAD_SCRIPT. Lines: down B | up B | axis N V | wait N | log TEXT | shot NAME | gone | plug */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static SDL_Joystick *pt_pad, *pt_p[2]; static SDL_JoystickID pt_i[2]; static SDL_JoystickID pt_id; static FILE *pt_f; static int pt_wait, pt_init; static const uint32_t *pt_px; static int pt_w, pt_h;
static const char *const pt_n[15] = { "south","east","west","north","back","guide","start","l3","r3","l1","r1","up","down","left","right" };
static void pt_plug(void) {
    SDL_VirtualJoystickDesc d; SDL_INIT_INTERFACE(&d);
    d.type = SDL_JOYSTICK_TYPE_GAMEPAD; d.naxes = SDL_GAMEPAD_AXIS_COUNT; d.nbuttons = 15; d.name = "test pad";
    pt_id = SDL_AttachVirtualJoystick(&d); pt_pad = pt_id ? SDL_OpenJoystick(pt_id) : NULL;
    SDL_SetJoystickVirtualAxis(pt_pad, 4, -32768); SDL_SetJoystickVirtualAxis(pt_pad, 5, -32768);
    printf("PT pad %s\n", pt_pad ? "plugged" : "FAILED");
}
/* "later MS down|up B": from a timer, for the panels that have a loop of their own */
static struct { int k, dn; } pt_l[64]; static int pt_ln; static FILE *pt_hf;
static Uint32 SDLCALL pt_fire(void *u, SDL_TimerID id, Uint32 iv) { (void)id; (void)iv; int i = (int)(intptr_t)u;
    if (pt_l[i].k == 15) { SDL_Event e = { 0 }; e.type = SDL_EVENT_KEY_DOWN; e.key.key = SDLK_RETURN; e.key.scancode = SDL_SCANCODE_RETURN; e.key.down = true; SDL_PushEvent(&e); return 0; }
    SDL_SetJoystickVirtualButton(pt_pad, pt_l[i].k, pt_l[i].dn); return 0; }
static void PtTick(void) {
    if (!Qm_IsOpen() && getenv("PAD_HASH")) {      /* one line a frame: the whole work memory and the buttons */
        static unsigned fr; FILE *hf = pt_hf; if (!hf) hf = pt_hf = fopen(getenv("PAD_HASH"), "w");
        uint64_t h = 1469598103934665603ull; for (int i = 0; i < 0x20000; i++) h = (h ^ g_ram[i]) * 1099511628211ull;
        fprintf(hf, "%u %016llx %04x %02x%02x\n", fr++, (unsigned long long)h, RtlGetPadState(0), g_ram[0x1011], g_ram[0x1014]); fflush(hf);
    }
    if (!pt_init) { pt_init = 1; const char *p = getenv("PAD_SCRIPT"); pt_f = p ? fopen(p, "r") : NULL; if (pt_f) pt_plug(); }
    if (!pt_f || (pt_wait && pt_wait--)) return;
    char l[200], a[64]; int n, v;
    while (fgets(l, sizeof l, pt_f)) {
        if (l[0] == '#' || l[0] == '\n') continue;
        if (sscanf(l, "wait %d", &n) == 1) { pt_wait = n; return; }
        if (sscanf(l, "axis %d %d", &n, &v) == 2) { SDL_SetJoystickVirtualAxis(pt_pad, n, (Sint16)v); continue; }
        if (!strncmp(l, "gone", 4)) { SDL_CloseJoystick(pt_pad); SDL_DetachVirtualJoystick(pt_id); pt_pad = NULL; continue; }
        if (!strncmp(l, "plug2", 5)) { pt_p[0] = pt_pad; pt_i[0] = pt_id; pt_plug(); pt_p[1] = pt_pad; pt_i[1] = pt_id; continue; }
        if (sscanf(l, "use %d", &n) == 1) { pt_pad = pt_p[n - 1]; pt_id = pt_i[n - 1]; continue; }
        if (!strncmp(l, "plug", 4)) { pt_plug(); continue; }
        if (!strncmp(l, "log ", 4)) { l[strcspn(l, "\n")] = 0; printf("PT %-44s pad=%04x menu=%d\n", l + 4, RtlGetPadState(0), Qm_IsOpen()); fflush(stdout); continue; }
        if (sscanf(l, "shot %60s", a) == 1) {
            char p[300]; snprintf(p, sizeof p, "%s/%s.ppm", getenv("PAD_OUT"), a); FILE *f = fopen(p, "wb");
            if (f && pt_px) { fprintf(f, "P6\n%d %d\n255\n", pt_w, pt_h); for (int i = 0; i < pt_w * pt_h; i++) { fputc(pt_px[i] >> 16, f); fputc(pt_px[i] >> 8, f); fputc(pt_px[i], f); } }
            if (f) fclose(f); continue;
        }
        if (!strncmp(l, "mark", 4)) { if (pt_hf) fprintf(pt_hf, "%s", l); continue; }
        if (sscanf(l, "later %d %60s", &v, a) == 2 && pt_ln < 64) {
            char b[64]; int q = 0; sscanf(l, "%*s %*d %*s %60s", b); while (q < 15 && strcmp(pt_n[q], b)) q++;
            pt_l[pt_ln].k = q; pt_l[pt_ln].dn = !strcmp(a, "down"); SDL_AddTimer(v, pt_fire, (void *)(intptr_t)pt_ln++); continue;
        }
        int dn = !strncmp(l, "down ", 5), k = 0; sscanf(l, "%*s %60s", a);
        while (k < 15 && strcmp(pt_n[k], a)) k++;
        if (k == 15) { printf("PT bad line %s", l); continue; }
        SDL_SetJoystickVirtualButton(pt_pad, k, dn);
    }
    fclose(pt_f); pt_f = NULL; printf("PT end\n"); fflush(stdout); snesrecomp_request_exit();
}
static const uint32_t *PtPanel(int *w, int *h) { PtTick(); const uint32_t *p = Qm_Panel(w, h); pt_px = p; pt_w = *w; pt_h = *h; return p; }
