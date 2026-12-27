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
/// \brief On-screen touch gamepad for iOS.

#ifndef I_TOUCH_H
#define I_TOUCH_H

#include "SDL.h"

/** Control positions and hit radii for the current logical screen size.
  * Exposed so tests can check the layout without copying its math.
  */
typedef struct
{
	float u;
	float dpad_x, dpad_y, dpad_r, dpad_hit_r;
	float jump_x, jump_y, jump_r, jump_hit_r;
	float spin_x, spin_y, spin_r, spin_hit_r;
	float fire_x, fire_y, fire_r, fire_hit_r;
	float strafe_l_x, strafe_l_y, strafe_r_x, strafe_r_y, strafe_r, strafe_hit_r;
	float start_x, start_y, start_r, start_hit_r;
} i_touch_layout_t;

/** Fills layout with the overlay geometry for a width x height logical screen.
  */
void I_TouchGetLayout(int width, int height, i_touch_layout_t *layout);

void I_TouchInit(void);
void I_TouchShutdown(void);

/** Releases every key held by the touch overlay. Useful when the app loses
  * focus, because the matching SDL_FINGERUP events may never arrive.
  */
void I_TouchReset(void);

/** Handles finger input. Coordinates are SDL-normalized (0..1) and are mapped
  * to the current logical screen size (width x height).
  */
void I_TouchHandleFingerDown(SDL_FingerID fingerId, float x, float y, int width, int height);
void I_TouchHandleFingerMotion(SDL_FingerID fingerId, float x, float y, int width, int height);
void I_TouchHandleFingerUp(SDL_FingerID fingerId, float x, float y, int width, int height);

/** Draws the touch overlay. Call after the game frame has been rendered and
  * before SDL_RenderPresent(). Coordinates are in the renderer's logical
  * coordinate space (width x height).
  */
void I_TouchRender(SDL_Renderer *renderer, int width, int height);

#endif // I_TOUCH_H
