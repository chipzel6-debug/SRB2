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
/// \brief iOS UIKit window fitting helper.

#ifndef I_IOS_UIKIT_H
#define I_IOS_UIKIT_H

#include "SDL.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Makes the SDL window and its root view fill the display in landscape.
  * SRB2 is landscape-only. Call this after the SDL window exists and when it
  * is resized or shown.
  */
void I_IOSFitWindowToDisplay(SDL_Window *window);

#ifdef __cplusplus
}
#endif

#endif // I_IOS_UIKIT_H
