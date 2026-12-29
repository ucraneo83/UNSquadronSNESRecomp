/* Testing mode: God mode. See god_mode.c. */
#pragma once
#include <stdint.h>
#include <stdio.h>
void GodMode_BeforeFrame(void);
int  GodMode_Get(void *ud);
void GodMode_Set(void *ud, int on);
int  GodMode_IniKey(const char *key, int value);
void GodMode_IniWrite(FILE *f);
