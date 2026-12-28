// SONIC ROBO BLAST 2
//-----------------------------------------------------------------------------
// Copyright (C) 2026 by Sonic Team Junior.
//
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//-----------------------------------------------------------------------------
/// \file
/// \brief iOS platform helpers (filesystem paths and logical screen size).

#include "SDL.h"
#include "i_ios.h"
#include "../../doomtype.h"

#include <stdlib.h>
#include <string.h>

static char ios_homedir[1024];
static char ios_resourcesdir[1024];
static boolean ios_homedir_ready = false;
static boolean ios_resourcesdir_ready = false;

static void I_IOSStripTrailingSlashes(char *path)
{
	size_t len = strlen(path);

	while (len > 1 && path[len - 1] == '/')
		path[--len] = '\0';
}

const char *I_IOSGetHomeDir(void)
{
	if (!ios_homedir_ready)
	{
		char *pref;

		ios_homedir_ready = true;
		ios_homedir[0] = '\0';

		// Application Support is backed up and is not purged by the system.
		// SDL creates the directory tree for us.
		pref = SDL_GetPrefPath("SRB2", "SonicRoboBlast2");
		if (pref != NULL)
		{
			if (strlen(pref) < sizeof(ios_homedir))
			{
				strcpy(ios_homedir, pref);
				I_IOSStripTrailingSlashes(ios_homedir);
			}
			SDL_free(pref);
		}

		// Last-resort fallback: the app container's home directory.
		if (ios_homedir[0] == '\0')
		{
			const char *envhome = getenv("HOME");
			if (envhome != NULL && strlen(envhome) < sizeof(ios_homedir))
			{
				strcpy(ios_homedir, envhome);
				I_IOSStripTrailingSlashes(ios_homedir);
			}
		}
	}

	return (ios_homedir[0] != '\0') ? ios_homedir : NULL;
}

const char *I_IOSGetResourcesDir(void)
{
	if (!ios_resourcesdir_ready)
	{
		char *base;

		ios_resourcesdir_ready = true;
		ios_resourcesdir[0] = '\0';

		// On iOS the bundle has a flat layout, so the resource directory is
		// the .app directory itself (this is where srb2.pk3 and the other
		// game data files are copied by the build).
		base = SDL_GetBasePath();
		if (base != NULL)
		{
			if (strlen(base) < sizeof(ios_resourcesdir))
			{
				strcpy(ios_resourcesdir, base);
				I_IOSStripTrailingSlashes(ios_resourcesdir);
			}
			SDL_free(base);
		}
	}

	return (ios_resourcesdir[0] != '\0') ? ios_resourcesdir : NULL;
}

void I_IOSGetLogicalScreenSize(int display_width, int display_height, int *width, int *height)
{
	// SRB2 draws its 320x200 base UI and intro art at an integer scale
	// (vid.dup) centered in the framebuffer. Only an exact multiple of
	// 320x200 fills the framebuffer. 960x600 is 3x the base screen, so the
	// whole frame is used; the iOS present path then stretches this frame
	// to the full display.
	(void)display_width;
	(void)display_height;

	if (width != NULL)
		*width = 960;
	if (height != NULL)
		*height = 600;
}
