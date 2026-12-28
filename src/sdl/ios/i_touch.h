// SONIC ROBO BLAST 2
//-----------------------------------------------------------------------------
// Copyright (C) 2026 by Sonic Team Junior.
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//-----------------------------------------------------------------------------
/// \file
/// \brief On-screen touch controls for iOS.
///
/// The left stick moves the player, and a hidden touch area on the right side
/// (below the pause button) turns the camera. Only the left stick is drawn;
/// the camera touch area is invisible but works the same way. The left stick
/// moves relative to the camera and never turns the camera by itself.

#ifndef I_TOUCH_H
#define I_TOUCH_H

#include "SDL.h"

/** Control positions and hit radii for the current logical screen size.
  * Exposed so tests can check the layout without copying its math.
  */
typedef struct
{
	float u;
	float move_x, move_y, move_r, move_hit_r;
	float cam_x, cam_y, cam_r, cam_hit_r;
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

/** Tells the overlay whether the game is in active gameplay, and whether
  * gameplay uses camera-relative twin-stick movement (analog is nonzero).
  *
  * In twin-stick gameplay the left stick moves and strafes the player and the
  * right camera touch area turns and tilts the camera. In other gameplay (2D
  * levels or a play style without analog) the left stick turns instead of
  * strafing, like the arrow keys. In menus, both touch areas send arrow keys.
  * Changing either mode drops any held stick so a stick cannot carry into
  * another mode.
  */
void I_TouchSetGameplay(int gameplay, int analog);

/** Releases every key held by the touch overlay. Useful when the app loses
  * focus, because the matching SDL_FINGERUP events may never arrive.
  */
void I_TouchReset(void);

/** Call once per frame before handling new input. Finishes short key pulses
  * such as the camera leveling pulse.
  */
void I_TouchUpdate(void);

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
