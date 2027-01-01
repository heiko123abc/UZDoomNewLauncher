/*
** i_system.cpp
**
** Crossplatform system routines using SDL3
**
**---------------------------------------------------------------------------
**
** Copyright 1998-2016 Marisa Heit
** Copyright 2011-2020 Christoph Oelckers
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

#include <SDL3/SDL.h>

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "utf8.h"
#endif

#include "c_cvars.h"
#include "cmdlib.h"
#include "i_net.h"
#include "i_system.h"
#include "i_system_sdl.h"
#include "printf.h"
#include "st_start.h"
#include "stringtable.h"
#include "version.h"
#include "widgets/errorwindow.h"
#include "widgets/launcherwindow.h"

EXTERN_CVAR(Bool, longsavemessages)
extern FStartupScreen *StartWindow;

CVAR(String, queryiwad_key, "shift", CVAR_GLOBALCONFIG | CVAR_ARCHIVE);

static char BackendBuffer[32] = "SDL";
extern const char * const BACKEND = BackendBuffer;

static TArray<FString> g_BufferedConsoleLog;
static bool g_QueueRestart = false;

bool SDL_I_Init()
{
	SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_IDENTIFIER_STRING, APPID);
	if (!SDL_Init(0))
	{
		return false;
	}

	const int sdlVer = SDL_GetVersion();
	snprintf(BackendBuffer, sizeof(BackendBuffer), "SDL (%d.%d.%d)",
		SDL_VERSIONNUM_MAJOR(sdlVer), SDL_VERSIONNUM_MINOR(sdlVer), SDL_VERSIONNUM_MICRO(sdlVer));
	return true;
}

FString SDL_I_GetBasePath()
{
	const char *basepath = SDL_GetBasePath();
	if (basepath == nullptr)
	{
		return FString();
	}

	FString dir = basepath;
	FixPathSeperator(dir);
	return dir;
}

void SDL_I_BufferPrint(const char *cp)
{
	g_BufferedConsoleLog.Push(cp);
}

void SDL_I_ShowErrorWindow(const char *errortext)
{
	if (StartWindow)
	{
		I_NetDone();
	}

	size_t totalsize = 0;
	for (const FString &line : g_BufferedConsoleLog)
		totalsize += line.Len();

	std::string alltext;
	alltext.reserve(totalsize);
	for (const FString &line : g_BufferedConsoleLog)
		alltext.append(line.GetChars(), line.Len());

	g_QueueRestart = ErrorWindow::ExecModal(errortext, alltext);
}

bool SDL_I_CheckForRestart()
{
	bool ret = g_QueueRestart;
	g_QueueRestart = false;
	return ret;
}

void SDL_I_WriteBufferedLog(std::function<bool(const void *data, uint32_t size, uint32_t &written)> writeFile)
{
	uint32_t wrote = 0;
	for (const FString &line : g_BufferedConsoleLog)
	{
		writeFile(line.GetChars(), static_cast<uint32_t>(line.Len()), wrote);
	}
}

bool I_PickIWad(bool showwin, FStartupSelectionInfo &info)
{
	if (!showwin)
	{
		return true;
	}

	return LauncherWindow::ExecModal(info);
}

bool I_WriteIniFailed(const char *filename)
{
	FString sysErr;
#ifdef _WIN32
	WCHAR *lpMsgBuf = nullptr;
	FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER |
					FORMAT_MESSAGE_FROM_SYSTEM |
					FORMAT_MESSAGE_IGNORE_INSERTS,
		NULL,
		GetLastError(),
		MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
		(LPWSTR)&lpMsgBuf,
		0,
		NULL
	);
	sysErr = lpMsgBuf ? FString(lpMsgBuf) : FString("Unknown error");
	LocalFree(lpMsgBuf);
#else
	sysErr = strerror(errno);
#endif

	FString errortext;
	errortext.Format("The config file %s could not be written:\n%s", filename, sysErr.GetChars());

	const SDL_MessageBoxButtonData buttons[] =
	{
		{ SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 0, "Retry" },
		{ SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 1, "Cancel" },
	};
	const SDL_MessageBoxData messageboxdata =
	{
		SDL_MESSAGEBOX_WARNING,
		nullptr,
		GAMENAME " configuration not saved",
		errortext.GetChars(),
		static_cast<int>(SDL_arraysize(buttons)),
		buttons,
		nullptr
	};
	int buttonid = 1;
	return SDL_ShowMessageBox(&messageboxdata, &buttonid) && buttonid == 0;
}

FString I_GetCWD()
{
	std::error_code ec;
	std::filesystem::path cwd = std::filesystem::current_path(ec);
	if (ec)
	{
		return "";
	}
#ifdef _WIN32
	FString ret(cwd.wstring().c_str());
	FixPathSeperator(ret);
	return ret;
#else
	return FString(cwd.string().c_str());
#endif
}

bool I_ChDir(const char *path)
{
	std::error_code ec;
#ifdef _WIN32
	std::filesystem::current_path(WideString(path), ec);
#else
	std::filesystem::current_path(path, ec);
#endif
	return !ec;
}

void I_OpenShellFolder(const char *infolder)
{
	std::error_code ec;
#ifdef _WIN32
	std::filesystem::path p = std::filesystem::absolute(WideString(infolder), ec);
#else
	std::filesystem::path p = std::filesystem::absolute(infolder, ec);
#endif
	if (!ec && std::filesystem::is_directory(p, ec))
	{
		if (longsavemessages)
			Printf("Opening folder: %s\n", infolder);

#ifdef _WIN32
		FString fullpath(p.wstring().c_str());
		FixPathSeperator(fullpath);
#else
		FString fullpath(p.string().c_str());
#endif
		fullpath.Substitute("%", "%25");
		fullpath.Substitute(" ", "%20");
		fullpath.Substitute("#", "%23");

		FString url;
		if (fullpath.IndexOf("//") == 0)
			url = FString("file:") + fullpath;
		else if (fullpath.IndexOf("/") == 0)
			url = FString("file://") + fullpath;
		else
			url = FString("file:///") + fullpath;

		if (!SDL_OpenURL(url.GetChars()))
		{
			Printf("Unable to open folder '%s': %s\n", infolder, SDL_GetError());
		}
	}
	else
	{
		if (longsavemessages)
			Printf("Unable to open directory '%s'\n", infolder);
		else
			Printf("Unable to open requested directory\n");
	}
}

FString FStringTable::GetSystemLocale()
{
	int count = 0;
	if (SDL_Locale **locales = SDL_GetPreferredLocales(&count))
	{
		FString result;
		if (count > 0 && locales[0] && locales[0]->language)
		{
			result = locales[0]->language;
			if (locales[0]->country && locales[0]->country[0] != '\0')
			{
				result.AppendFormat("-%s", locales[0]->country);
			}
		}
		SDL_free(locales);
		if (result.IsNotEmpty())
			return result;
	}

	return "en-US";
}
