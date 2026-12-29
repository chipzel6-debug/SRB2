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
/// The left stick moves the player with analog speed, and a hidden touch area
/// on the right side (below the pause button) turns and tilts the camera with
/// analog speed. Only the left stick is drawn; the camera touch area is
/// invisible but works the same way. The left stick moves relative to the
/// camera and never turns the camera by itself.
///
/// Action buttons cover the common game controls: Jump, Spin, Fire, Fire
/// Normal, Toss Flag, Strafe Left/Right, Next/Previous Weapon, Custom Actions
/// 1-3, First/Third Person view, Reset Camera, and Start. They do not cover
/// the ten weapon slot keys, Center View, Talk, Team, Scores, Console, or
/// Viewpoint next/previous. In menus the sticks send arrow keys, Jump confirms,
/// and Start opens the menu; the other action buttons are ignored.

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
	// Main ability button (Custom Action 1).
	float ability_x, ability_y, ability_r, ability_hit_r;
	// Small utility buttons: two rows of three at the top left, two at the
	// top right next to the pause button.
	float small_r, small_hit_r;
	float toss_x, toss_y;
	float normal_x, normal_y;
	float custom2_x, custom2_y;
	float custom3_x, custom3_y;
	float wpn_prev_x, wpn_prev_y;
	float wpn_next_x, wpn_next_y;
	float view_x, view_y;
	float cam_reset_x, cam_reset_y;
} i_touch_layout_t;

/** Fills layout with the overlay geometry for a width x height logical screen.
  */
void I_TouchGetLayout(int width, int height, i_touch_layout_t *layout);

void I_TouchInit(void);
void I_TouchShutdown(void);

/** Tells the overlay whether the game is in active gameplay, and whether
  * gameplay uses camera-relative twin-stick movement (analog is nonzero).
  *
  * In gameplay the left stick reports analog movement through
  * I_TouchGetMoveAxes() and the right camera touch area reports analog turning
  * and tilting through I_TouchGetCamAxes(). In menus, both touch areas send
  * arrow keys and both axis getters return zero. Changing either mode drops
  * any held stick so a stick cannot carry into another mode.
  */
void I_TouchSetGameplay(int gameplay, int analog);

/** Returns the left stick as analog axes in the JOYAXISRANGE convention
  * (-1023 to 1023): x is positive to the right (strafe right in twin-stick
  * mode) and y is positive down (backward). Values are zero in menus.
  */
void I_TouchGetMoveAxes(int *xaxis, int *yaxis);

/** Returns the camera stick as analog axes (-1023 to 1023): x is positive to
  * the right (turn right) and y is positive down (look down). Values are zero
  * in menus. In Twin Stick gameplay, G_BuildTiccmd() uses the y axis for
  * looking and P_MoveChaseCamera() scales the camera turn speed by the x axis;
  * in the other play styles G_BuildTiccmd() turns the player with it.
  */
void I_TouchGetCamAxes(int *xaxis, int *yaxis);

/** Returns nonzero when gameplay is active in twin-stick (analog) mode, where
  * the left stick strafes relative to the camera. Returns zero in digital
  * gameplay (2D levels or a play style without analog), where the game maps
  * the left stick's x axis to turning, and in menus.
  */
int I_TouchGameplayIsAnalog(void);

/** Converts a non-negative analog axis value (0 to 1023, clamped) to a fixed
  * fraction from 0 to FRACUNIT. Used to scale camera turn speed on iOS.
  */
int I_TouchAxisFraction(int axis);

/** Releases every key held by the touch overlay and centers both sticks.
  * Useful when the app loses focus, because the matching SDL_FINGERUP events
  * may never arrive.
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
