/*
** i_system_osx.mm
**
** macOS-specific bundle path and OS version detection helpers
**
**---------------------------------------------------------------------------
**
** Copyright 2012-2018 Alexey Lysiuk
** Copyright 2017-2025 GZDoom Maintainers and Contributors
** Copyright 2025-2026 UZDoom Maintainers and Contributors
**
** SPDX-License-Identifier: GPL-3.0-or-later
**
**---------------------------------------------------------------------------
**
** Code written prior to 2026 is also licensed under:
**
** SPDX-License-Identifier: BSD-3-Clause
**
**---------------------------------------------------------------------------
**
*/

#import <Foundation/Foundation.h>

#include <sys/sysctl.h>

#include "c_cvars.h"
#include "zstring.h"

DEPR_CVAR(Bool, vid_nativefullscreen, true, "");
DEPR_CVAR(Bool, vid_autoswitch, true, "");
DEPR_CVAR(Bool, mvk_debug, false, "");
DEPR_CVAR(Bool, joy_axespolling, true, "");
DEPR_CVAR(Bool, allow_set_mouse_pos, false, "");

FString Mac_GetProgDir()
{
	@autoreleasepool
	{
		NSString* exePath = [[NSBundle mainBundle] executablePath];
		NSString* resourcePath = [[NSBundle mainBundle] resourcePath];
		FString result;

		// Check if Resources directory exists and contains our PK3 files.
		// If so, use Resources as progdir (following macOS app bundle conventions).
		// Otherwise fall back to the MacOS directory (for development builds).
		if (resourcePath != nil)
		{
			NSString* basewadPath = [resourcePath stringByAppendingPathComponent:@"uzdoom.pk3"];
			if ([[NSFileManager defaultManager] fileExistsAtPath:basewadPath])
			{
				result = [resourcePath UTF8String];
			}
			else if (exePath != nil)
			{
				result = [[exePath stringByDeletingLastPathComponent] UTF8String];
			}
		}
		else if (exePath != nil)
		{
			result = [[exePath stringByDeletingLastPathComponent] UTF8String];
		}

		if (result.IsNotEmpty())
		{
			result += "/";
		}

		return result;
	}
}

FString Mac_DetectOS(FString& sys_ostype)
{
	@autoreleasepool
	{
		const NSOperatingSystemVersion version = [[NSProcessInfo processInfo] operatingSystemVersion];

		const char* name = "Unknown version";

		switch (version.majorVersion)
		{
		case 10:
			switch (version.minorVersion)
			{
				case 12: name = "Sierra";      break;
				case 13: name = "High Sierra"; break;
				case 14: name = "Mojave";      break;
				case 15: name = "Catalina";    break;
				case 16: name = "Big Sur";     break;
			}
			break;
		case 11: name = "Big Sur";             break;
		case 12: name = "Monterey";            break;
		case 13: name = "Ventura";             break;
		case 14: name = "Sonoma";              break;
		case 15: name = "Sequoia";             break;
		case 26: name = "Tahoe";               break;
		case 27: name = "Golden Gate";         break;
		}

		char release[16] = "unknown";
		size_t size = sizeof release - 1;
		sysctlbyname("kern.osversion", release, &size, nullptr, 0);

		char model[64] = "Unknown Mac model";
		size = sizeof model - 1;
		sysctlbyname("hw.model", model, &size, nullptr, 0);

		const char* const architecture =
#ifdef __x86_64__
			"64-bit Intel";
#elif defined __aarch64__
			"64-bit ARM";
#else
			"Unknown";
#endif

		FString nicename = FStringf("%s running macOS %s %d.%d.%d (%s) %s", model, name,
			int(version.majorVersion), int(version.minorVersion), int(version.patchVersion),
			release, architecture);

		sys_ostype.Format("macOS %d.%d %s", int(version.majorVersion), int(version.minorVersion), name);

		return nicename;
	}
}
