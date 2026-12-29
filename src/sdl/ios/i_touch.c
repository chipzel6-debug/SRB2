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
/// The overlay is drawn with SDL_RenderGeometry() and feeds the normal SRB2
/// input queue through D_PostEvent(). The sticks do not rely on a physical
/// joystick: in gameplay they report analog axes through I_TouchGetMoveAxes()
/// and I_TouchGetCamAxes(), which G_BuildTiccmd() mixes into movement and
/// looking, and P_MoveChaseCamera() uses to scale camera turn speed. In menus
/// the sticks send arrow keys.
///   Left stick  -> analog move/strafe in gameplay (arrow keys in menus)
///   Right area  -> invisible touch area below the pause button:
///                  analog turn and tilt in gameplay (arrow keys in menus)
///   A           -> JOY1 button 0 (jump in game, confirm in menus)
///   B           -> JOY1 button 2 (spin in game)
///   C           -> Right Ctrl (fire in game)
///   D           -> Z key (Custom Action 1/ability in game)
///   L / R       -> Q / E (strafe left/right in game)
///   TOSS        -> apostrophe (Toss Flag)
///   RING        -> Right Alt (Fire Normal)
///   C2 / C3     -> X / C keys (Custom Actions 2 and 3)
///   W< / W>     -> Mouse wheel down/up (previous/next weapon)
///   VIEW        -> V (first/third person toggle)
///   CAM         -> R (reset camera)
///   Start       -> Escape (pause/menu and back in menus)
///
/// In gameplay the iOS default play style is Old Analog: the left stick moves
/// relative to the camera and the player faces the way they move, while only
/// the right stick turns the camera.

#include "SDL.h"
#include "i_touch.h"

#include "../../doomdef.h"
#include "../../d_main.h"
#include "../../g_input.h"

#include <math.h>
#include <string.h>

#define TOUCH_MAX_FINGERS 10
#define TOUCH_CIRCLE_SEGMENTS 40

// Analog output range, matching JOYAXISRANGE in i_joy.h.
#define TOUCH_AXIS_RANGE 1023

// Stick dead zones as a fraction of the stick radius. A stick inside the dead
// zone reports zero; outside it the value grows smoothly to full at the rim.
#define TOUCH_MOVE_DEADZONE 0.18f
#define TOUCH_CAM_DEADZONE 0.16f

// Direction bits for the sticks
#define TOUCH_DIR_UP    0x01
#define TOUCH_DIR_DOWN  0x02
#define TOUCH_DIR_LEFT  0x04
#define TOUCH_DIR_RIGHT 0x08

typedef enum
{
	TOUCH_KIND_NONE = 0,
	TOUCH_KIND_MOVE,
	TOUCH_KIND_CAM,
	TOUCH_KIND_JUMP,
	TOUCH_KIND_SPIN,
	TOUCH_KIND_FIRE,
	TOUCH_KIND_STRAFE_LEFT,
	TOUCH_KIND_STRAFE_RIGHT,
	TOUCH_KIND_ABILITY,
	TOUCH_KIND_TOSS,
	TOUCH_KIND_RING,
	TOUCH_KIND_CUSTOM2,
	TOUCH_KIND_CUSTOM3,
	TOUCH_KIND_WPN_PREV,
	TOUCH_KIND_WPN_NEXT,
	TOUCH_KIND_VIEW,
	TOUCH_KIND_CAM_RESET,
	TOUCH_KIND_START
} touch_kind_t;

typedef enum
{
	TOUCH_KEY_UP = 0,
	TOUCH_KEY_DOWN,
	TOUCH_KEY_LEFT,
	TOUCH_KEY_RIGHT,
	TOUCH_KEY_JUMP,
	TOUCH_KEY_SPIN,
	TOUCH_KEY_FIRE,
	TOUCH_KEY_STRAFE_LEFT,
	TOUCH_KEY_STRAFE_RIGHT,
	TOUCH_KEY_ABILITY,
	TOUCH_KEY_TOSS,
	TOUCH_KEY_RING,
	TOUCH_KEY_CUSTOM2,
	TOUCH_KEY_CUSTOM3,
	TOUCH_KEY_WPN_PREV,
	TOUCH_KEY_WPN_NEXT,
	TOUCH_KEY_VIEW,
	TOUCH_KEY_CAM_RESET,
	TOUCH_KEY_START,
	TOUCH_KEY_COUNT
} touch_key_t;

typedef struct
{
	SDL_FingerID id;
	touch_kind_t kind;
	boolean active;
} touch_finger_t;

static touch_finger_t touch_fingers[TOUCH_MAX_FINGERS];
static boolean touch_key_down[TOUCH_KEY_COUNT];
static Uint8 touch_move_mask = 0;
static Uint8 touch_cam_mask = 0;
static float touch_move_x = 0.0f, touch_move_y = 0.0f;
static float touch_cam_x = 0.0f, touch_cam_y = 0.0f;
static boolean touch_gameplay = false;
static boolean touch_analog = false;

// Short End-key pulse that levels the camera after the camera stick is let go
// vertically. Three frames cover at least one game tic at 35 Hz.
#define TOUCH_CENTER_FRAMES 3
static boolean touch_center_down = false;
static int touch_center_frames = 0;
static void TouchEndCenterPulse(void);

static const INT32 touch_key_codes[TOUCH_KEY_COUNT] = {
	KEY_UPARROW,
	KEY_DOWNARROW,
	KEY_LEFTARROW,
	KEY_RIGHTARROW,
	KEY_JOY1 + 0,       // Jump
	KEY_JOY1 + 2,       // Spin
	KEY_RCTRL,          // Fire
	'q',                // Strafe left
	'e',                // Strafe right
	'z',                // Custom Action 1 (ability)
	'\'',               // Toss Flag
	KEY_RALT,           // Fire Normal
	'x',                // Custom Action 2
	'c',                // Custom Action 3
	KEY_MOUSEWHEELDOWN, // Previous weapon
	KEY_MOUSEWHEELUP,   // Next weapon
	'v',                // First/third person toggle
	'r',                // Reset camera
	KEY_ESCAPE          // Start
};

int I_TouchAxisFraction(int axis)
{
	if (axis <= 0)
		return 0;
	if (axis >= TOUCH_AXIS_RANGE)
		return FRACUNIT;
	return (int)(((INT64)axis * FRACUNIT) / TOUCH_AXIS_RANGE);
}

static SDL_Color TouchColor(Uint8 r, Uint8 g, Uint8 b, Uint8 a)
{
	SDL_Color c;
	c.r = r;
	c.g = g;
	c.b = b;
	c.a = a;
	return c;
}

static void TouchPostKey(int key, boolean down)
{
	event_t ev;

	memset(&ev, 0, sizeof(ev));
	ev.type = down ? ev_keydown : ev_keyup;
	ev.key = key;
	ev.repeated = false;
	D_PostEvent(&ev);
}

/* Work out which keys should be held from the fingers and both sticks, then
 * send only the changes. Several sources can hold the same key; the key is
 * released only when all of them let go.
 *
 * In gameplay the sticks do not send keys: they report analog axes, so the
 * arrows are only used in menus. The camera release pulse sends End through
 * TouchCameraMaskChanged() instead. */
static void TouchSyncKeys(void)
{
	boolean want[TOUCH_KEY_COUNT];
	int i;

	memset(want, 0, sizeof(want));

	for (i = 0; i < TOUCH_MAX_FINGERS; i++)
	{
		if (!touch_fingers[i].active)
			continue;

		switch (touch_fingers[i].kind)
		{
			case TOUCH_KIND_JUMP:
				want[TOUCH_KEY_JUMP] = true;
				break;
			case TOUCH_KIND_SPIN:
				if (touch_gameplay)
					want[TOUCH_KEY_SPIN] = true;
				break;
			case TOUCH_KIND_FIRE:
				if (touch_gameplay)
					want[TOUCH_KEY_FIRE] = true;
				break;
			case TOUCH_KIND_STRAFE_LEFT:
				if (touch_gameplay)
					want[TOUCH_KEY_STRAFE_LEFT] = true;
				break;
			case TOUCH_KIND_STRAFE_RIGHT:
				if (touch_gameplay)
					want[TOUCH_KEY_STRAFE_RIGHT] = true;
				break;
			case TOUCH_KIND_ABILITY:
				if (touch_gameplay)
					want[TOUCH_KEY_ABILITY] = true;
				break;
			case TOUCH_KIND_TOSS:
				if (touch_gameplay)
					want[TOUCH_KEY_TOSS] = true;
				break;
			case TOUCH_KIND_RING:
				if (touch_gameplay)
					want[TOUCH_KEY_RING] = true;
				break;
			case TOUCH_KIND_CUSTOM2:
				if (touch_gameplay)
					want[TOUCH_KEY_CUSTOM2] = true;
				break;
			case TOUCH_KIND_CUSTOM3:
				if (touch_gameplay)
					want[TOUCH_KEY_CUSTOM3] = true;
				break;
			case TOUCH_KIND_WPN_PREV:
				if (touch_gameplay)
					want[TOUCH_KEY_WPN_PREV] = true;
				break;
			case TOUCH_KIND_WPN_NEXT:
				if (touch_gameplay)
					want[TOUCH_KEY_WPN_NEXT] = true;
				break;
			case TOUCH_KIND_VIEW:
				if (touch_gameplay)
					want[TOUCH_KEY_VIEW] = true;
				break;
			case TOUCH_KIND_CAM_RESET:
				if (touch_gameplay)
					want[TOUCH_KEY_CAM_RESET] = true;
				break;
			case TOUCH_KIND_START:
				want[TOUCH_KEY_START] = true;
				break;
			default:
				break;
		}
	}

	if (!touch_gameplay)
	{
		if (touch_move_mask & TOUCH_DIR_UP)
			want[TOUCH_KEY_UP] = true;
		if (touch_move_mask & TOUCH_DIR_DOWN)
			want[TOUCH_KEY_DOWN] = true;
		if (touch_move_mask & TOUCH_DIR_LEFT)
			want[TOUCH_KEY_LEFT] = true;
		if (touch_move_mask & TOUCH_DIR_RIGHT)
			want[TOUCH_KEY_RIGHT] = true;

		if (touch_cam_mask & TOUCH_DIR_LEFT)
			want[TOUCH_KEY_LEFT] = true;
		if (touch_cam_mask & TOUCH_DIR_RIGHT)
			want[TOUCH_KEY_RIGHT] = true;
		if (touch_cam_mask & TOUCH_DIR_UP)
			want[TOUCH_KEY_UP] = true;
		if (touch_cam_mask & TOUCH_DIR_DOWN)
			want[TOUCH_KEY_DOWN] = true;
	}

	for (i = 0; i < TOUCH_KEY_COUNT; i++)
	{
		if (touch_key_down[i] != want[i])
		{
			touch_key_down[i] = want[i];
			TouchPostKey(touch_key_codes[i], want[i]);
		}
	}
}

static void TouchLayout(int width, int height, i_touch_layout_t *l)
{
	float w = (float)((width > 0) ? width : 640);
	float h = (float)((height > 0) ? height : 480);
	float u = h / 480.0f;
	float margin_x, margin_top, margin_bottom;

	if (u < 0.5f)
		u = 0.5f;

	// Keep the controls clear of rounded display corners and the home
	// indicator on notched iPhones.
	margin_x = 72.0f * u;
	margin_top = 36.0f * u;
	margin_bottom = 44.0f * u;

	l->u = u;

	// Left stick: move the player.
	l->move_r = 78.0f * u;
	l->move_x = margin_x + 80.0f * u;
	l->move_y = h - margin_bottom - 80.0f * u;

	// The right-hand cluster sits high enough that its labels stay above the
	// bottom safe margin.
	l->jump_r = 48.0f * u;
	l->jump_x = w - margin_x - 50.0f * u;
	l->jump_y = h - margin_bottom - 70.0f * u;

	l->spin_r = 40.0f * u;
	l->spin_x = w - margin_x - 148.0f * u;
	l->spin_y = h - margin_bottom - 134.0f * u;

	// Fire sits below and to the left of Spin, forming an arc with Jump.
	l->fire_r = 38.0f * u;
	l->fire_x = w - margin_x - 240.0f * u;
	l->fire_y = h - margin_bottom - 66.0f * u;

	// Main ability button (Custom Action 1) sits above and left of Spin,
	// inside the arc of the other action buttons.
	l->ability_r = 36.0f * u;
	l->ability_x = w - margin_x - 244.0f * u;
	l->ability_y = h - margin_bottom - 186.0f * u;

	// Strafe buttons sit above the left stick, like shoulder buttons.
	l->strafe_r = 30.0f * u;
	l->strafe_l_x = l->move_x - 50.0f * u;
	l->strafe_r_x = l->move_x + 50.0f * u;
	l->strafe_l_y = l->strafe_r_y = l->move_y - 146.0f * u;

	l->start_r = 23.0f * u;
	l->start_x = w - margin_x - 26.0f * u;
	l->start_y = margin_top + 26.0f * u;
	l->start_hit_r = l->start_r * 1.45f;

	// Camera stick: right side of the screen, close to and below the pause
	// button. The hit areas keep a small gap.
	l->cam_r = 54.0f * u;
	l->cam_x = l->start_x;
	l->cam_hit_r = l->cam_r * 1.3f;
	l->cam_y = l->start_y + l->start_hit_r + 10.0f * u + l->cam_hit_r;

	// Small utility buttons: two rows of three in the top-left corner, well
	// above the strafe buttons, plus two next to the pause button.
	l->small_r = 24.0f * u;
	l->small_hit_r = 30.0f * u;

	l->toss_x = margin_x + 38.0f * u;
	l->toss_y = margin_top + 26.0f * u;
	l->normal_x = l->toss_x + 66.0f * u;
	l->normal_y = l->toss_y;
	l->custom2_x = l->toss_x + 132.0f * u;
	l->custom2_y = l->toss_y;

	l->wpn_prev_x = l->toss_x;
	l->wpn_prev_y = l->toss_y + 74.0f * u;
	l->wpn_next_x = l->normal_x;
	l->wpn_next_y = l->wpn_prev_y;
	l->custom3_x = l->custom2_x;
	l->custom3_y = l->wpn_prev_y;

	// Next to the pause button, with a small gap between the hit areas.
	l->view_x = l->start_x - l->start_hit_r - 6.0f * u - l->small_hit_r;
	l->view_y = l->start_y;
	l->cam_reset_x = l->view_x - (l->small_hit_r * 2.0f + 6.0f * u);
	l->cam_reset_y = l->start_y;

	// Generous touch targets, kept apart so no two controls overlap.
	l->move_hit_r = l->move_r * 1.35f;
	l->jump_hit_r = l->jump_r * 1.22f;
	l->spin_hit_r = l->spin_r * 1.3f;
	l->fire_hit_r = l->fire_r * 1.25f;
	l->ability_hit_r = l->ability_r * 1.28f;
	l->strafe_hit_r = l->strafe_r * 1.25f;
}

void I_TouchGetLayout(int width, int height, i_touch_layout_t *layout)
{
	if (layout != NULL)
		TouchLayout(width, height, layout);
}

/* Read a stick from a finger position. The returned axes are scaled so they
 * grow smoothly from zero at the dead zone edge to one at the rim and stay at
 * one outside the rim. The mask is the 8-way direction of the stick, used for
 * menu arrow keys and for drawing. */
static void TouchStickUpdate(float px, float py, float cx, float cy, float radius, float deadzone,
	float *out_x, float *out_y, Uint8 *out_mask)
{
	float dx = (px - cx) / radius;
	float dy = (py - cy) / radius;
	float len = sqrtf(dx * dx + dy * dy);
	float ux, uy, mag, ax, ay;
	Uint8 mask;

	if (len <= deadzone)
	{
		*out_x = 0.0f;
		*out_y = 0.0f;
		*out_mask = 0;
		return;
	}

	ux = dx / len;
	uy = dy / len;

	if (len >= 1.0f)
		mag = 1.0f;
	else
		mag = (len - deadzone) / (1.0f - deadzone);

	*out_x = ux * mag;
	*out_y = uy * mag;

	// 8-way direction with 22.5 degree sectors.
	ax = fabsf(ux);
	ay = fabsf(uy);
	if (ay > ax * 2.41421356f)
		mask = (uy < 0.0f) ? TOUCH_DIR_UP : TOUCH_DIR_DOWN;
	else if (ax > ay * 2.41421356f)
		mask = (ux < 0.0f) ? TOUCH_DIR_LEFT : TOUCH_DIR_RIGHT;
	else
	{
		mask = (ux < 0.0f) ? TOUCH_DIR_LEFT : TOUCH_DIR_RIGHT;
		mask |= (uy < 0.0f) ? TOUCH_DIR_UP : TOUCH_DIR_DOWN;
	}
	*out_mask = mask;
}

static boolean TouchHit(float px, float py, float cx, float cy, float radius)
{
	float dx = px - cx;
	float dy = py - cy;

	return (dx * dx + dy * dy) <= (radius * radius);
}

static touch_finger_t *TouchFindFinger(SDL_FingerID id)
{
	int i;

	for (i = 0; i < TOUCH_MAX_FINGERS; i++)
	{
		if (touch_fingers[i].active && touch_fingers[i].id == id)
			return &touch_fingers[i];
	}

	return NULL;
}

static touch_finger_t *TouchAllocFinger(SDL_FingerID id)
{
	touch_finger_t *slot = NULL;
	int i;

	for (i = 0; i < TOUCH_MAX_FINGERS; i++)
	{
		if (touch_fingers[i].active && touch_fingers[i].id == id)
			return &touch_fingers[i];
		if (slot == NULL && !touch_fingers[i].active)
			slot = &touch_fingers[i];
	}

	if (slot != NULL)
	{
		memset(slot, 0, sizeof(*slot));
		slot->id = id;
		slot->active = true;
		slot->kind = TOUCH_KIND_NONE;
	}

	return slot;
}

static boolean TouchKindActive(touch_kind_t kind)
{
	int i;

	for (i = 0; i < TOUCH_MAX_FINGERS; i++)
	{
		if (touch_fingers[i].active && touch_fingers[i].kind == kind)
			return true;
	}

	return false;
}

static void TouchPressButton(touch_finger_t *finger, touch_kind_t kind)
{
	if (TouchKindActive(kind))
	{
		// Another finger already holds this button. Keep this finger
		// tracked (so its finger-up is harmless) but give it no control.
		finger->kind = TOUCH_KIND_NONE;
		return;
	}

	finger->kind = kind;
	TouchSyncKeys();
}

static void TouchStartCenterPulse(void)
{
	if (!touch_center_down)
	{
		touch_center_down = true;
		TouchPostKey(KEY_END, true);
	}
	touch_center_frames = TOUCH_CENTER_FRAMES;
}

static void TouchEndCenterPulse(void)
{
	if (touch_center_down)
	{
		touch_center_down = false;
		TouchPostKey(KEY_END, false);
	}
	touch_center_frames = 0;
}

/* The camera stick's vertical tilt lasts only while the stick is pushed up or
 * down. Letting go levels the camera with a short Center View pulse; the
 * horizontal direction stays where the player turned it. */
static void TouchCameraMaskChanged(Uint8 old_mask)
{
	Uint8 vertical = TOUCH_DIR_UP | TOUCH_DIR_DOWN;

	if (!touch_gameplay)
	{
		TouchEndCenterPulse();
		return;
	}

	if ((touch_cam_mask & vertical) && !(old_mask & vertical))
		TouchEndCenterPulse();
	else if (!(touch_cam_mask & vertical) && (old_mask & vertical))
		TouchStartCenterPulse();
}

static int TouchFloatToAxis(float v)
{
	int axis;

	if (v > 1.0f)
		v = 1.0f;
	else if (v < -1.0f)
		v = -1.0f;

	axis = (int)(v * (float)TOUCH_AXIS_RANGE + (v >= 0.0f ? 0.5f : -0.5f));
	if (axis > TOUCH_AXIS_RANGE)
		axis = TOUCH_AXIS_RANGE;
	else if (axis < -TOUCH_AXIS_RANGE)
		axis = -TOUCH_AXIS_RANGE;
	return axis;
}

void I_TouchGetMoveAxes(int *xaxis, int *yaxis)
{
	int x = 0, y = 0;

	if (touch_gameplay)
	{
		x = TouchFloatToAxis(touch_move_x);
		y = TouchFloatToAxis(touch_move_y);
	}

	if (xaxis != NULL)
		*xaxis = x;
	if (yaxis != NULL)
		*yaxis = y;
}

void I_TouchGetCamAxes(int *xaxis, int *yaxis)
{
	int x = 0, y = 0;

	if (touch_gameplay)
	{
		x = TouchFloatToAxis(touch_cam_x);
		y = TouchFloatToAxis(touch_cam_y);
	}

	if (xaxis != NULL)
		*xaxis = x;
	if (yaxis != NULL)
		*yaxis = y;
}

int I_TouchGameplayIsAnalog(void)
{
	return (touch_gameplay && touch_analog) ? 1 : 0;
}

void I_TouchUpdate(void)
{
	if (touch_center_down && --touch_center_frames <= 0)
		TouchEndCenterPulse();
}

void I_TouchInit(void)
{
	memset(touch_fingers, 0, sizeof(touch_fingers));
	memset(touch_key_down, 0, sizeof(touch_key_down));
	touch_move_mask = 0;
	touch_cam_mask = 0;
	touch_move_x = touch_move_y = 0.0f;
	touch_cam_x = touch_cam_y = 0.0f;
	touch_gameplay = false;
	touch_analog = false;
	touch_center_down = false;
	touch_center_frames = 0;
}

void I_TouchShutdown(void)
{
	I_TouchInit();
}

void I_TouchSetGameplay(int gameplay, int analog)
{
	boolean active = gameplay ? true : false;
	boolean analog_active = (active && analog) ? true : false;
	int i;

	if (touch_gameplay == active && touch_analog == analog_active)
		return;

	touch_gameplay = active;
	touch_analog = analog_active;

	// Drop both sticks so a held stick does not turn into a different action
	// when the game mode changes.
	for (i = 0; i < TOUCH_MAX_FINGERS; i++)
	{
		if (touch_fingers[i].active
			&& (touch_fingers[i].kind == TOUCH_KIND_MOVE || touch_fingers[i].kind == TOUCH_KIND_CAM))
			touch_fingers[i].kind = TOUCH_KIND_NONE;
	}
	touch_move_mask = 0;
	touch_cam_mask = 0;
	touch_move_x = touch_move_y = 0.0f;
	touch_cam_x = touch_cam_y = 0.0f;
	TouchEndCenterPulse();
	TouchSyncKeys();
}

void I_TouchReset(void)
{
	int i;

	for (i = 0; i < TOUCH_MAX_FINGERS; i++)
	{
		touch_fingers[i].active = false;
		touch_fingers[i].kind = TOUCH_KIND_NONE;
	}

	touch_move_mask = 0;
	touch_cam_mask = 0;
	touch_move_x = touch_move_y = 0.0f;
	touch_cam_x = touch_cam_y = 0.0f;
	TouchEndCenterPulse();
	TouchSyncKeys();
}

void I_TouchHandleFingerDown(SDL_FingerID fingerId, float x, float y, int width, int height)
{
	touch_finger_t *finger;
	i_touch_layout_t l;
	float px, py;

	if (width <= 0 || height <= 0)
		return;

	TouchLayout(width, height, &l);
	px = x * (float)width;
	py = y * (float)height;

	finger = TouchAllocFinger(fingerId);
	if (finger == NULL)
		return;

	if (TouchHit(px, py, l.start_x, l.start_y, l.start_hit_r))
		TouchPressButton(finger, TOUCH_KIND_START);
	else if (TouchHit(px, py, l.jump_x, l.jump_y, l.jump_hit_r))
		TouchPressButton(finger, TOUCH_KIND_JUMP);
	else if (TouchHit(px, py, l.spin_x, l.spin_y, l.spin_hit_r))
		TouchPressButton(finger, TOUCH_KIND_SPIN);
	else if (TouchHit(px, py, l.fire_x, l.fire_y, l.fire_hit_r))
		TouchPressButton(finger, TOUCH_KIND_FIRE);
	else if (touch_gameplay && TouchHit(px, py, l.ability_x, l.ability_y, l.ability_hit_r))
		TouchPressButton(finger, TOUCH_KIND_ABILITY);
	else if (touch_gameplay && TouchHit(px, py, l.strafe_l_x, l.strafe_l_y, l.strafe_hit_r))
		TouchPressButton(finger, TOUCH_KIND_STRAFE_LEFT);
	else if (touch_gameplay && TouchHit(px, py, l.strafe_r_x, l.strafe_r_y, l.strafe_hit_r))
		TouchPressButton(finger, TOUCH_KIND_STRAFE_RIGHT);
	else if (touch_gameplay && TouchHit(px, py, l.toss_x, l.toss_y, l.small_hit_r))
		TouchPressButton(finger, TOUCH_KIND_TOSS);
	else if (touch_gameplay && TouchHit(px, py, l.normal_x, l.normal_y, l.small_hit_r))
		TouchPressButton(finger, TOUCH_KIND_RING);
	else if (touch_gameplay && TouchHit(px, py, l.custom2_x, l.custom2_y, l.small_hit_r))
		TouchPressButton(finger, TOUCH_KIND_CUSTOM2);
	else if (touch_gameplay && TouchHit(px, py, l.custom3_x, l.custom3_y, l.small_hit_r))
		TouchPressButton(finger, TOUCH_KIND_CUSTOM3);
	else if (touch_gameplay && TouchHit(px, py, l.wpn_prev_x, l.wpn_prev_y, l.small_hit_r))
		TouchPressButton(finger, TOUCH_KIND_WPN_PREV);
	else if (touch_gameplay && TouchHit(px, py, l.wpn_next_x, l.wpn_next_y, l.small_hit_r))
		TouchPressButton(finger, TOUCH_KIND_WPN_NEXT);
	else if (touch_gameplay && TouchHit(px, py, l.view_x, l.view_y, l.small_hit_r))
		TouchPressButton(finger, TOUCH_KIND_VIEW);
	else if (touch_gameplay && TouchHit(px, py, l.cam_reset_x, l.cam_reset_y, l.small_hit_r))
		TouchPressButton(finger, TOUCH_KIND_CAM_RESET);
	else if (TouchHit(px, py, l.cam_x, l.cam_y, l.cam_hit_r))
	{
		if (TouchKindActive(TOUCH_KIND_CAM))
			finger->kind = TOUCH_KIND_NONE;
		else
		{
			Uint8 old_mask = touch_cam_mask;
			finger->kind = TOUCH_KIND_CAM;
			TouchStickUpdate(px, py, l.cam_x, l.cam_y, l.cam_r, TOUCH_CAM_DEADZONE,
				&touch_cam_x, &touch_cam_y, &touch_cam_mask);
			TouchCameraMaskChanged(old_mask);
			TouchSyncKeys();
		}
	}
	else if (TouchHit(px, py, l.move_x, l.move_y, l.move_hit_r))
	{
		if (TouchKindActive(TOUCH_KIND_MOVE))
			finger->kind = TOUCH_KIND_NONE;
		else
		{
			finger->kind = TOUCH_KIND_MOVE;
			TouchStickUpdate(px, py, l.move_x, l.move_y, l.move_r, TOUCH_MOVE_DEADZONE,
				&touch_move_x, &touch_move_y, &touch_move_mask);
			TouchSyncKeys();
		}
	}
	else
		finger->kind = TOUCH_KIND_NONE;
}

void I_TouchHandleFingerMotion(SDL_FingerID fingerId, float x, float y, int width, int height)
{
	touch_finger_t *finger;
	i_touch_layout_t l;
	float px, py;

	if (width <= 0 || height <= 0)
		return;

	finger = TouchFindFinger(fingerId);
	if (finger == NULL || (finger->kind != TOUCH_KIND_MOVE && finger->kind != TOUCH_KIND_CAM))
		return;

	TouchLayout(width, height, &l);
	px = x * (float)width;
	py = y * (float)height;

	if (finger->kind == TOUCH_KIND_MOVE)
		TouchStickUpdate(px, py, l.move_x, l.move_y, l.move_r, TOUCH_MOVE_DEADZONE,
			&touch_move_x, &touch_move_y, &touch_move_mask);
	else
	{
		Uint8 old_mask = touch_cam_mask;
		TouchStickUpdate(px, py, l.cam_x, l.cam_y, l.cam_r, TOUCH_CAM_DEADZONE,
			&touch_cam_x, &touch_cam_y, &touch_cam_mask);
		TouchCameraMaskChanged(old_mask);
	}

	TouchSyncKeys();
}

void I_TouchHandleFingerUp(SDL_FingerID fingerId, float x, float y, int width, int height)
{
	touch_finger_t *finger;

	(void)x;
	(void)y;
	(void)width;
	(void)height;

	finger = TouchFindFinger(fingerId);
	if (finger == NULL)
		return;

	if (finger->kind == TOUCH_KIND_MOVE)
	{
		touch_move_x = touch_move_y = 0.0f;
		touch_move_mask = 0;
	}
	else if (finger->kind == TOUCH_KIND_CAM)
	{
		Uint8 old_mask = touch_cam_mask;
		touch_cam_x = touch_cam_y = 0.0f;
		touch_cam_mask = 0;
		TouchCameraMaskChanged(old_mask);
	}

	finger->active = false;
	finger->kind = TOUCH_KIND_NONE;
	TouchSyncKeys();
}

/* ------------------------------------------------------------------------- */
/* Rendering                                                                 */
/* ------------------------------------------------------------------------- */

static SDL_Vertex TouchVertex(float x, float y, SDL_Color color)
{
	SDL_Vertex v;

	v.position.x = x;
	v.position.y = y;
	v.color = color;
	v.tex_coord.x = 0.0f;
	v.tex_coord.y = 0.0f;
	return v;
}

static void TouchDrawCircle(SDL_Renderer *renderer, float cx, float cy, float radius, SDL_Color color)
{
	SDL_Vertex verts[TOUCH_CIRCLE_SEGMENTS * 3];
	int i;

	for (i = 0; i < TOUCH_CIRCLE_SEGMENTS; i++)
	{
		float a0 = (float)i * (2.0f * 3.14159265f / (float)TOUCH_CIRCLE_SEGMENTS);
		float a1 = (float)(i + 1) * (2.0f * 3.14159265f / (float)TOUCH_CIRCLE_SEGMENTS);

		verts[i * 3 + 0] = TouchVertex(cx, cy, color);
		verts[i * 3 + 1] = TouchVertex(cx + cosf(a0) * radius, cy + sinf(a0) * radius, color);
		verts[i * 3 + 2] = TouchVertex(cx + cosf(a1) * radius, cy + sinf(a1) * radius, color);
	}

	SDL_RenderGeometry(renderer, NULL, verts, TOUCH_CIRCLE_SEGMENTS * 3, NULL, 0);
}

static void TouchDrawRing(SDL_Renderer *renderer, float cx, float cy, float outer, float inner, SDL_Color color)
{
	SDL_Vertex verts[TOUCH_CIRCLE_SEGMENTS * 6];
	int i;

	for (i = 0; i < TOUCH_CIRCLE_SEGMENTS; i++)
	{
		float a0 = (float)i * (2.0f * 3.14159265f / (float)TOUCH_CIRCLE_SEGMENTS);
		float a1 = (float)(i + 1) * (2.0f * 3.14159265f / (float)TOUCH_CIRCLE_SEGMENTS);
		float c0 = cosf(a0), s0 = sinf(a0);
		float c1 = cosf(a1), s1 = sinf(a1);
		SDL_Vertex o0 = TouchVertex(cx + c0 * outer, cy + s0 * outer, color);
		SDL_Vertex o1 = TouchVertex(cx + c1 * outer, cy + s1 * outer, color);
		SDL_Vertex i0 = TouchVertex(cx + c0 * inner, cy + s0 * inner, color);
		SDL_Vertex i1 = TouchVertex(cx + c1 * inner, cy + s1 * inner, color);

		verts[i * 6 + 0] = o0;
		verts[i * 6 + 1] = o1;
		verts[i * 6 + 2] = i0;
		verts[i * 6 + 3] = o1;
		verts[i * 6 + 4] = i1;
		verts[i * 6 + 5] = i0;
	}

	SDL_RenderGeometry(renderer, NULL, verts, TOUCH_CIRCLE_SEGMENTS * 6, NULL, 0);
}

static void TouchDrawTriangle(SDL_Renderer *renderer, float x0, float y0, float x1, float y1, float x2, float y2, SDL_Color color)
{
	SDL_Vertex verts[3];

	verts[0] = TouchVertex(x0, y0, color);
	verts[1] = TouchVertex(x1, y1, color);
	verts[2] = TouchVertex(x2, y2, color);
	SDL_RenderGeometry(renderer, NULL, verts, 3, NULL, 0);
}

static void TouchDrawQuad(SDL_Renderer *renderer, float x0, float y0, float x1, float y1, SDL_Color color)
{
	SDL_Vertex verts[6];

	verts[0] = TouchVertex(x0, y0, color);
	verts[1] = TouchVertex(x1, y0, color);
	verts[2] = TouchVertex(x0, y1, color);
	verts[3] = TouchVertex(x1, y0, color);
	verts[4] = TouchVertex(x1, y1, color);
	verts[5] = TouchVertex(x0, y1, color);
	SDL_RenderGeometry(renderer, NULL, verts, 6, NULL, 0);
}

// 5x7 bitmap glyphs, one bit per column, MSB on the left.
typedef struct
{
	char ch;
	Uint8 rows[7];
} touch_glyph_t;

static const touch_glyph_t touch_glyphs[] = {
	{ 'A', { 0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } },
	{ 'B', { 0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E } },
	{ 'C', { 0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E } },
	{ 'D', { 0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E } },
	{ 'E', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F } },
	{ 'F', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10 } },
	{ 'G', { 0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0E } },
	{ 'I', { 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x1F } },
	{ 'J', { 0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C } },
	{ 'L', { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F } },
	{ 'M', { 0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11 } },
	{ 'N', { 0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11 } },
	{ 'O', { 0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } },
	{ 'P', { 0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10 } },
	{ 'R', { 0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11 } },
	{ 'S', { 0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E } },
	{ 'T', { 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 } },
	{ 'U', { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } },
	{ 'V', { 0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04 } },
	{ 'W', { 0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A } },
	{ 'X', { 0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11 } },
	{ 'Y', { 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04 } },
	{ '2', { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F } },
	{ '3', { 0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E } },
	{ '<', { 0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02 } },
	{ '>', { 0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08 } }
};

static const touch_glyph_t *TouchFindGlyph(char ch)
{
	size_t i;

	for (i = 0; i < sizeof(touch_glyphs) / sizeof(touch_glyphs[0]); i++)
	{
		if (touch_glyphs[i].ch == ch)
			return &touch_glyphs[i];
	}

	return NULL;
}

static float TouchTextWidth(const char *text, float pixel)
{
	size_t len = strlen(text);

	if (len == 0)
		return 0.0f;

	return ((float)len * 6.0f - 1.0f) * pixel;
}

static void TouchDrawGlyphs(SDL_Renderer *renderer, const char *text, float left, float top, float pixel, SDL_Color color)
{
	float x = left;
	size_t n;

	for (n = 0; text[n] != '\0'; n++)
	{
		const touch_glyph_t *glyph = TouchFindGlyph(text[n]);

		if (glyph != NULL)
		{
			int row;

			for (row = 0; row < 7; row++)
			{
				int col;

				for (col = 0; col < 5; col++)
				{
					if (glyph->rows[row] & (1 << (4 - col)))
					{
						float px0 = x + (float)col * pixel;
						float py0 = top + (float)row * pixel;
						TouchDrawQuad(renderer, px0, py0, px0 + pixel, py0 + pixel, color);
					}
				}
			}
		}

		x += 6.0f * pixel;
	}
}

static void TouchDrawText(SDL_Renderer *renderer, const char *text, float center_x, float top, float pixel, SDL_Color color, float shadow)
{
	float left = center_x - TouchTextWidth(text, pixel) * 0.5f;
	SDL_Color shadow_color = TouchColor(0, 0, 8, 170);

	TouchDrawGlyphs(renderer, text, left + shadow, top + shadow, pixel, shadow_color);
	TouchDrawGlyphs(renderer, text, left, top, pixel, color);
}

/* One visible joystick: base plate, direction arrows and a thumb knob. The
 * knob follows the analog stick when it is deflected, or the 8-way direction
 * in menus. */
static void TouchDrawStick(SDL_Renderer *renderer, float cx, float cy, float r, float u, float ax, float ay, Uint8 mask)
{
	float dx = 0.0f, dy = 0.0f;
	float knob_r = r * 0.282f;
	float ring_w = r * 0.045f;
	float knob_ring_w = r * 0.038f;
	float arrow_offset = r * 0.641f;
	float arrow_len = r * 0.154f;
	float arrow_half = r * 0.167f;
	float knob_x, knob_y;
	boolean active = (ax != 0.0f || ay != 0.0f || mask != 0);
	SDL_Color arrow_off = TouchColor(205, 228, 255, 155);
	SDL_Color arrow_on = TouchColor(255, 255, 255, 255);
	SDL_Color knob_color;
	SDL_Color knob_ring;

	// Base plate
	TouchDrawCircle(renderer, cx + 2.0f * u, cy + 3.0f * u, r, TouchColor(0, 2, 12, 95));
	TouchDrawCircle(renderer, cx, cy, r, TouchColor(8, 18, 40, 125));
	TouchDrawRing(renderer, cx, cy, r, r - ring_w, TouchColor(195, 222, 255, 185));
	TouchDrawCircle(renderer, cx, cy, r * 0.30f, TouchColor(0, 4, 16, 70));

	// Direction arrows
	TouchDrawTriangle(renderer, cx, cy - arrow_offset - arrow_len, cx - arrow_half, cy - arrow_offset + arrow_len * 0.8f, cx + arrow_half, cy - arrow_offset + arrow_len * 0.8f, (mask & TOUCH_DIR_UP) ? arrow_on : arrow_off);
	TouchDrawTriangle(renderer, cx, cy + arrow_offset + arrow_len, cx - arrow_half, cy + arrow_offset - arrow_len * 0.8f, cx + arrow_half, cy + arrow_offset - arrow_len * 0.8f, (mask & TOUCH_DIR_DOWN) ? arrow_on : arrow_off);
	TouchDrawTriangle(renderer, cx - arrow_offset - arrow_len, cy, cx - arrow_offset + arrow_len * 0.8f, cy - arrow_half, cx - arrow_offset + arrow_len * 0.8f, cy + arrow_half, (mask & TOUCH_DIR_LEFT) ? arrow_on : arrow_off);
	TouchDrawTriangle(renderer, cx + arrow_offset + arrow_len, cy, cx + arrow_offset - arrow_len * 0.8f, cy - arrow_half, cx + arrow_offset - arrow_len * 0.8f, cy + arrow_half, (mask & TOUCH_DIR_RIGHT) ? arrow_on : arrow_off);

	// Thumb knob
	if (ax != 0.0f || ay != 0.0f)
	{
		dx = ax;
		dy = ay;
		knob_x = cx + dx * r * 0.55f;
		knob_y = cy + dy * r * 0.55f;
	}
	else
	{
		dx = (mask & TOUCH_DIR_RIGHT ? 1.0f : 0.0f) - (mask & TOUCH_DIR_LEFT ? 1.0f : 0.0f);
		dy = (mask & TOUCH_DIR_DOWN ? 1.0f : 0.0f) - (mask & TOUCH_DIR_UP ? 1.0f : 0.0f);
		if (dx != 0.0f && dy != 0.0f)
		{
			dx *= 0.70710678f;
			dy *= 0.70710678f;
		}
		knob_x = cx + dx * r * 0.487f;
		knob_y = cy + dy * r * 0.487f;
	}

	if (active)
	{
		knob_color = TouchColor(58, 150, 255, 240);
		knob_ring = TouchColor(255, 255, 255, 245);
	}
	else
	{
		knob_color = TouchColor(48, 66, 102, 220);
		knob_ring = TouchColor(205, 228, 255, 195);
	}
	TouchDrawCircle(renderer, knob_x + 1.5f * u, knob_y + 2.5f * u, knob_r, TouchColor(0, 2, 12, 95));
	TouchDrawCircle(renderer, knob_x, knob_y, knob_r, knob_color);
	TouchDrawRing(renderer, knob_x, knob_y, knob_r, knob_r - knob_ring_w, knob_ring);
}

static void TouchDrawButton(SDL_Renderer *renderer, float cx, float cy, float radius, float u, boolean pressed, const char *big_label, const char *small_label)
{
	SDL_Color disc = pressed ? TouchColor(45, 132, 255, 230) : TouchColor(10, 22, 46, 145);
	SDL_Color ring = pressed ? TouchColor(255, 255, 255, 245) : TouchColor(205, 228, 255, 195);
	SDL_Color label = TouchColor(255, 255, 255, 240);
	float big_pixel = 3.0f * u;

	TouchDrawCircle(renderer, cx + 2.0f * u, cy + 3.0f * u, radius, TouchColor(0, 2, 12, 95));
	TouchDrawCircle(renderer, cx, cy, radius, disc);
	TouchDrawRing(renderer, cx, cy, radius, radius - 3.5f * u, ring);

	if (big_label != NULL)
	{
		float top = cy - 3.5f * big_pixel - 1.0f * u;
		TouchDrawText(renderer, big_label, cx, top, big_pixel, label, 1.2f * u);
	}

	if (small_label != NULL)
	{
		float small_pixel = 1.75f * u;
		// Keep the label under the disc, well inside the screen.
		float top = cy + radius + 7.0f * u;
		TouchDrawText(renderer, small_label, cx, top, small_pixel, TouchColor(225, 240, 255, 225), 1.0f * u);
	}
}

/* A compact button for the smaller utility controls. The label text is
 * centered inside the disc and sized to fit, with a small caption below. */
static void TouchDrawSmallButton(SDL_Renderer *renderer, float cx, float cy, float radius, float u, boolean pressed, const char *label, const char *caption)
{
	SDL_Color disc = pressed ? TouchColor(45, 132, 255, 230) : TouchColor(10, 22, 46, 145);
	SDL_Color ring = pressed ? TouchColor(255, 255, 255, 245) : TouchColor(205, 228, 255, 195);
	SDL_Color label_color = TouchColor(255, 255, 255, 240);
	float pixel = 3.0f * u;

	TouchDrawCircle(renderer, cx + 2.0f * u, cy + 3.0f * u, radius, TouchColor(0, 2, 12, 95));
	TouchDrawCircle(renderer, cx, cy, radius, disc);
	TouchDrawRing(renderer, cx, cy, radius, radius - 3.0f * u, ring);

	if (label != NULL)
	{
		float width_factor = (float)strlen(label) * 6.0f - 1.0f;
		if (width_factor > 0.0f)
		{
			float fit = radius * 1.45f / width_factor;
			if (fit < pixel)
				pixel = fit;
		}
		TouchDrawText(renderer, label, cx, cy - 3.5f * pixel, pixel, label_color, 1.0f * u);
	}

	if (caption != NULL)
	{
		float small_pixel = 1.55f * u;
		TouchDrawText(renderer, caption, cx, cy + radius + 5.0f * u, small_pixel, TouchColor(225, 240, 255, 225), 0.8f * u);
	}
}

static void TouchDrawStart(SDL_Renderer *renderer, const i_touch_layout_t *l, boolean pressed)
{
	float u = l->u;
	float cx = l->start_x;
	float cy = l->start_y;
	float radius = l->start_r;
	float bar_w = 6.0f * u;
	float bar_h = 19.0f * u;
	float gap = 5.0f * u;
	SDL_Color bar_color = TouchColor(255, 255, 255, 245);

	TouchDrawCircle(renderer, cx + 2.0f * u, cy + 3.0f * u, radius, TouchColor(0, 2, 12, 95));
	TouchDrawCircle(renderer, cx, cy, radius, pressed ? TouchColor(45, 132, 255, 230) : TouchColor(10, 22, 46, 145));
	TouchDrawRing(renderer, cx, cy, radius, radius - 3.0f * u, pressed ? TouchColor(255, 255, 255, 245) : TouchColor(205, 228, 255, 195));
	TouchDrawQuad(renderer, cx - gap * 0.5f - bar_w, cy - bar_h * 0.5f, cx - gap * 0.5f, cy + bar_h * 0.5f, bar_color);
	TouchDrawQuad(renderer, cx + gap * 0.5f, cy - bar_h * 0.5f, cx + gap * 0.5f + bar_w, cy + bar_h * 0.5f, bar_color);
}

void I_TouchRender(SDL_Renderer *renderer, int width, int height)
{
	i_touch_layout_t l;
	SDL_BlendMode old_blend = SDL_BLENDMODE_NONE;

	if (renderer == NULL || width <= 0 || height <= 0)
		return;

	TouchLayout(width, height, &l);

	SDL_GetRenderDrawBlendMode(renderer, &old_blend);
	SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

	// Left move stick and strafe buttons.
	TouchDrawStick(renderer, l.move_x, l.move_y, l.move_r, l.u, touch_move_x, touch_move_y, touch_move_mask);
	TouchDrawButton(renderer, l.strafe_l_x, l.strafe_l_y, l.strafe_r, l.u, TouchKindActive(TOUCH_KIND_STRAFE_LEFT), "L", "STRAFE");
	TouchDrawButton(renderer, l.strafe_r_x, l.strafe_r_y, l.strafe_r, l.u, TouchKindActive(TOUCH_KIND_STRAFE_RIGHT), "R", "STRAFE");

	// Small utility buttons: top-left two rows of three, top-right two.
	TouchDrawSmallButton(renderer, l.toss_x, l.toss_y, l.small_r, l.u, TouchKindActive(TOUCH_KIND_TOSS), "TOSS", "FLAG");
	TouchDrawSmallButton(renderer, l.normal_x, l.normal_y, l.small_r, l.u, TouchKindActive(TOUCH_KIND_RING), "RING", "NORMAL");
	TouchDrawSmallButton(renderer, l.custom2_x, l.custom2_y, l.small_r, l.u, TouchKindActive(TOUCH_KIND_CUSTOM2), "C2", "CUSTOM");
	TouchDrawSmallButton(renderer, l.wpn_prev_x, l.wpn_prev_y, l.small_r, l.u, TouchKindActive(TOUCH_KIND_WPN_PREV), "W<", "PREV");
	TouchDrawSmallButton(renderer, l.wpn_next_x, l.wpn_next_y, l.small_r, l.u, TouchKindActive(TOUCH_KIND_WPN_NEXT), "W>", "NEXT");
	TouchDrawSmallButton(renderer, l.custom3_x, l.custom3_y, l.small_r, l.u, TouchKindActive(TOUCH_KIND_CUSTOM3), "C3", "CUSTOM");
	TouchDrawSmallButton(renderer, l.view_x, l.view_y, l.small_r, l.u, TouchKindActive(TOUCH_KIND_VIEW), "VIEW", "CAMERA");
	TouchDrawSmallButton(renderer, l.cam_reset_x, l.cam_reset_y, l.small_r, l.u, TouchKindActive(TOUCH_KIND_CAM_RESET), "CAM", "RESET");

	// The camera stick is hidden on purpose. Its touch area still works: see
	// I_TouchHandleFingerDown() and I_TouchHandleFingerMotion().
	TouchDrawButton(renderer, l.ability_x, l.ability_y, l.ability_r, l.u, TouchKindActive(TOUCH_KIND_ABILITY), "D", "ABILITY");
	TouchDrawButton(renderer, l.spin_x, l.spin_y, l.spin_r, l.u, TouchKindActive(TOUCH_KIND_SPIN), "B", "SPIN");
	TouchDrawButton(renderer, l.fire_x, l.fire_y, l.fire_r, l.u, TouchKindActive(TOUCH_KIND_FIRE), "C", "FIRE");
	TouchDrawButton(renderer, l.jump_x, l.jump_y, l.jump_r, l.u, TouchKindActive(TOUCH_KIND_JUMP), "A", "JUMP");
	TouchDrawStart(renderer, &l, TouchKindActive(TOUCH_KIND_START));

	SDL_SetRenderDrawBlendMode(renderer, old_blend);
}
