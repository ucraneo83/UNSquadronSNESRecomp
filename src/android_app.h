#pragma once
#include <stdint.h>
#include "desktop/sdl_compat.h"

void AndroidApp_Frame(void);
void AndroidApp_Ended(void);
void AndroidApp_MenuOpen(void);
const uint32_t *AndroidApp_MenuPanel(int *w, int *h);
