#pragma once
#include "doomtypes.h" // quotes = look next to this file first; <> = system paths only

extern byte *screen; //external buffer that others can draw to
void I_InitGraphics();
void I_ShutdownGraphics();
void I_FinishUpdate();
void I_SetPalette(byte *pal);
bool I_PollEvents();