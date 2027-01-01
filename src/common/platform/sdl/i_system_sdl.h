/*
** i_system_sdl.h
**
** Shared SDL3 host/system helpers used by Windows and POSIX backends.
**
**---------------------------------------------------------------------------
**
** Copyright 2025-2026 UZDoom Maintainers and Contributors
**
** SPDX-License-Identifier: GPL-3.0-or-later
**
**---------------------------------------------------------------------------
**
*/

#pragma once

#include <cstdint>
#include <functional>

#include "zstring.h"

bool SDL_I_Init();
FString SDL_I_GetBasePath();
void SDL_I_BufferPrint(const char *cp);
void SDL_I_ShowErrorWindow(const char *errortext);
bool SDL_I_CheckForRestart();
void SDL_I_WriteBufferedLog(std::function<bool(const void *data, uint32_t size, uint32_t &written)> writeFile);
