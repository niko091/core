/*
 *	MetaCall Library by Parra Studios
 *	A library for providing a foreign function interface calls.
 *
 *	Copyright (C) 2016 - 2026 Vicente Eduardo Ferrer Garcia <vic798@gmail.com>
 *
 *	Licensed under the Apache License, Version 2.0 (the "License");
 *	you may not use this file except in compliance with the License.
 *	You may obtain a copy of the License at
 *
 *		http://www.apache.org/licenses/LICENSE-2.0
 *
 *	Unless required by applicable law or agreed to in writing, software
 *	distributed under the License is distributed on an "AS IS" BASIS,
 *	WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *	See the License for the specific language governing permissions and
 *	limitations under the License.
 *
 */

#pragma managed(push, off)

#ifndef WIN32_LEAN_AND_MEAN
	#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>

#include <delayimp.h>
#include <stdio.h>
#include <string.h>

static const char node_library_name[] = NODEJS_LIBRARY_NAME;

static void log_lookup(const char *stage, HMODULE module, const DelayLoadInfo *info)
{
	DWORD saved = GetLastError();
	char path[MAX_PATH + 1] = {};
	if (!module || !GetModuleFileNameA(module, path, MAX_PATH))
	{
		path[0] = '?';
	}
	fprintf(stderr, "[node-delay] %s dll=%s target=%s handle=%p", stage, info->szDll, path, (void *)module);
	if (info->dlp.fImportByName)
	{
		fprintf(stderr, " symbol=%s", info->dlp.szProcName);
	}
	else
	{
		fprintf(stderr, " ordinal=%lu", (unsigned long)info->dlp.dwOrdinal);
	}
	fprintf(stderr, " error=%lu\n", (unsigned long)info->dwLastError);
	fflush(stderr);
	SetLastError(saved);
}

static FARPROC WINAPI lookup_failure(unsigned int event, DelayLoadInfo *info)
{
	if (event == dliFailGetProc)
	{
		log_lookup("failure", info->hmodCur, info);
	}
	return NULL;
}

decltype(__pfnDliFailureHook2) __pfnDliFailureHook2 = lookup_failure;

static FARPROC WINAPI load_exe_hook(unsigned int event, DelayLoadInfo *info)
{
	HMODULE m;

	if (event != dliNotePreLoadLibrary)
	{
		return NULL;
	}

	if (_stricmp(info->szDll, node_library_name) != 0)
	{
		return NULL;
	}

	m = GetModuleHandle(NULL);
	log_lookup("preload", m, info);
	return (FARPROC)m;
}

decltype(__pfnDliNotifyHook2) __pfnDliNotifyHook2 = load_exe_hook;

#pragma managed(pop)
