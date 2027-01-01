/*
** i_system.h
**
** Timers, pre-console output, IWAD selection, and misc system routines.
**
**---------------------------------------------------------------------------
**
** Copyright 1998-2016 Marisa Heit
** Copyright 2007-2012 Skulltag Development Team
** Copyright 2007-2016 Zandronum Development Team
** Copyright 2017-2025 GZDoom Maintainers and Contributors
** Copyright 2025-2026 UZDoom Maintainers and Contributors
**
** SPDX-License-Identifier: GPL-3.0-or-later
**
**---------------------------------------------------------------------------
**
** Code written prior to 2026 is also licensed under:
**
** SPDX-License-Identifier: LicenseRef-Almost-Sleepycat
**
**---------------------------------------------------------------------------
**
*/

#ifndef __I_SYSTEM__
#define __I_SYSTEM__

#include <thread>

#ifdef _WIN32
#include "basics.h"
#else
#include <algorithm>
#include <ctype.h>
#include <dirent.h>

#if defined(__sun) || defined(__sun__) || defined(__SRV4) || defined(__srv4__)
#define __solaris__ 1
#endif

#ifndef SHARE_DIR
#ifdef __HAIKU__
#define SHARE_DIR "/boot/system/data"
#else
#define SHARE_DIR "/usr/share"
#endif
#endif
#endif

#include "tarray.h"
#include "zstring.h"
#ifdef _WIN32
#include "utf8.h"
#endif

struct WadStuff;
struct FStartupSelectionInfo;
class FGameTexture;

// [RH] Detects the OS the game is running under.
FString I_DetectOS (void);

// Called by DoomMain.
void CalculateCPUSpeed (void);

// Return a seed value for the RNG.
unsigned int I_MakeRNGSeed();

void I_StartFrame (void);
void I_StartTic (void);

// Set the mouse cursor. The texture must be 32x32.
bool I_SetCursor(FGameTexture *cursor);

// Print a console string
void I_PrintStr (const char *cp);

// Set the title string of the startup window
void I_SetIWADInfo ();

// Pick from multiple IWADs to use
bool HoldingQueryKey(const char* key);
bool I_PickIWad(bool showwin, FStartupSelectionInfo& info);

// The ini could not be saved at exit
bool I_WriteIniFailed (const char* filename);

// [RH] Checks for Steam's install path, so we can scan its
// directories for IWADs if the user purchased any through Steam.
FString I_GetSteamPath();

// [GZ] Same deal for GOG paths
TArray<FString> I_GetGogPaths();

// Again for the Bethesda.net Launcher path
TArray<FString> I_GetBethesdaPath();

void I_OpenShellFolder(const char*);
FString I_GetCWD();
bool I_ChDir(const char* path);

#ifdef _WIN32
// Wrapper for GetLongPathName
FString I_GetLongPathName(const FString &shortpath);

// Mirror WIN32_FIND_DATAA in <winbase.h>
#ifndef MAX_PATH
#define MAX_PATH 260
#endif
#ifndef PATH_MAX
#define PATH_MAX 260
#endif

int I_GetNumaNodeCount();
int I_GetNumaNodeThreadCount(int numaNode);
void I_SetThreadNumaNode(std::thread &thread, int numaNode);
#else
inline int I_GetNumaNodeCount() { return 1; }
inline int I_GetNumaNodeThreadCount(int numaNode) { return std::max<int>(std::thread::hardware_concurrency(), 1); }
inline void I_SetThreadNumaNode(std::thread &thread, int numaNode) { }
#endif

#endif
