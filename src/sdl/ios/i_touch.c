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
/// input queue through D_PostEvent(). It does not rely on a physical joystick,
/// so the default keyboard/gamepad bindings work out of the box:
///   Left stick  -> arrow up/down, Q/E strafe in game (camera-relative move)
///                  arrow keys in menus
///   Right stick -> arrow left/right turn and PgUp/PgDn look in game
///                  arrow keys in menus
///   A           -> JOY1 button 0 (jump in game, confirm in menus)
///   B           -> JOY1 button 2 (spin in game)
///   C           -> Right Ctrl (fire/toss rings in game)
///   L / R       -> Q / E (strafe left/right in game)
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
	TOUCH_KIND_START
} touch_kind_t;

typedef enum
{
	TOUCH_KEY_UP = 0,
	TOUCH_KEY_DOWN,
	TOUCH_KEY_LEFT,
	TOUCH_KEY_RIGHT,
	TOUCH_KEY_LOOKUP,
	TOUCH_KEY_LOOKDOWN,
	TOUCH_KEY_JUMP,
	TOUCH_KEY_SPIN,
	TOUCH_KEY_FIRE,
	TOUCH_KEY_STRAFE_LEFT,
	TOUCH_KEY_STRAFE_RIGHT,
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
	KEY_PGUP,
	KEY_PGDN,
	KEY_JOY1 + 0,
	KEY_JOY1 + 2,
	KEY_RCTRL,
	'q',
	'e',
	KEY_ESCAPE
};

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
 * send only the changes. Several sources can hold the same key (for example
 * the left stick and the L button both strafe left); the key is released only
 * when all of them let go. */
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
				want[TOUCH_KEY_SPIN] = true;
				break;
			case TOUCH_KIND_FIRE:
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
			case TOUCH_KIND_START:
				want[TOUCH_KEY_START] = true;
				break;
			default:
				break;
		}
	}

	if (touch_move_mask & TOUCH_DIR_UP)
		want[TOUCH_KEY_UP] = true;
	if (touch_move_mask & TOUCH_DIR_DOWN)
		want[TOUCH_KEY_DOWN] = true;
	if (touch_move_mask & TOUCH_DIR_LEFT)
		want[(touch_gameplay && touch_analog) ? TOUCH_KEY_STRAFE_LEFT : TOUCH_KEY_LEFT] = true;
	if (touch_move_mask & TOUCH_DIR_RIGHT)
		want[(touch_gameplay && touch_analog) ? TOUCH_KEY_STRAFE_RIGHT : TOUCH_KEY_RIGHT] = true;

	if (touch_cam_mask & TOUCH_DIR_LEFT)
		want[TOUCH_KEY_LEFT] = true;
	if (touch_cam_mask & TOUCH_DIR_RIGHT)
		want[TOUCH_KEY_RIGHT] = true;
	if (touch_cam_mask & TOUCH_DIR_UP)
		want[touch_gameplay ? TOUCH_KEY_LOOKUP : TOUCH_KEY_UP] = true;
	if (touch_cam_mask & TOUCH_DIR_DOWN)
		want[touch_gameplay ? TOUCH_KEY_LOOKDOWN : TOUCH_KEY_DOWN] = true;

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

	// Strafe buttons sit above the left stick, like shoulder buttons.
	l->strafe_r = 30.0f * u;
	l->strafe_l_x = l->move_x - 50.0f * u;
	l->strafe_r_x = l->move_x + 50.0f * u;
	l->strafe_l_y = l->strafe_r_y = l->move_y - 146.0f * u;

	l->start_r = 23.0f * u;
	l->start_x = w - margin_x - 26.0f * u;
	l->start_y = margin_top + 26.0f * u;

	// Camera stick: right side of the screen, close to and below the pause
	// button. The hit areas keep a small gap.
	l->cam_r = 54.0f * u;
	l->cam_x = l->start_x;
	l->start_hit_r = l->start_r * 1.45f;
	l->cam_hit_r = l->cam_r * 1.3f;
	l->cam_y = l->start_y + l->start_hit_r + 10.0f * u + l->cam_hit_r;

	// Generous touch targets, kept apart so no two controls overlap.
	l->move_hit_r = l->move_r * 1.35f;
	l->jump_hit_r = l->jump_r * 1.22f;
	l->spin_hit_r = l->spin_r * 1.3f;
	l->fire_hit_r = l->fire_r * 1.25f;
	l->strafe_hit_r = l->strafe_r * 1.25f;
}

void I_TouchGetLayout(int width, int height, i_touch_layout_t *layout)
{
	if (layout != NULL)
		TouchLayout(width, height, layout);
}

static Uint8 TouchStickMask(float px, float py, float cx, float cy, float deadzone)
{
	float dx = px - cx;
	float dy = py - cy;
	float ax = fabsf(dx);
	float ay = fabsf(dy);
	Uint8 mask = 0;

	if (ax < deadzone && ay < deadzone)
		return 0;

	// 8-way direction with 22.5 degree sectors.
	if (ay > ax * 2.41421356f)
		mask = (dy < 0.0f) ? TOUCH_DIR_UP : TOUCH_DIR_DOWN;
	else if (ax > ay * 2.41421356f)
		mask = (dx < 0.0f) ? TOUCH_DIR_LEFT : TOUCH_DIR_RIGHT;
	else
	{
		mask = (dx < 0.0f) ? TOUCH_DIR_LEFT : TOUCH_DIR_RIGHT;
		mask |= (dy < 0.0f) ? TOUCH_DIR_UP : TOUCH_DIR_DOWN;
	}

	return mask;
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
	else if (touch_gameplay && TouchHit(px, py, l.strafe_l_x, l.strafe_l_y, l.strafe_hit_r))
		TouchPressButton(finger, TOUCH_KIND_STRAFE_LEFT);
	else if (touch_gameplay && TouchHit(px, py, l.strafe_r_x, l.strafe_r_y, l.strafe_hit_r))
		TouchPressButton(finger, TOUCH_KIND_STRAFE_RIGHT);
	else if (TouchHit(px, py, l.cam_x, l.cam_y, l.cam_hit_r))
	{
		if (TouchKindActive(TOUCH_KIND_CAM))
			finger->kind = TOUCH_KIND_NONE;
		else
		{
			Uint8 old_mask = touch_cam_mask;
			finger->kind = TOUCH_KIND_CAM;
			touch_cam_mask = TouchStickMask(px, py, l.cam_x, l.cam_y, 9.0f * l.u);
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
			touch_move_mask = TouchStickMask(px, py, l.move_x, l.move_y, 12.0f * l.u);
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
		touch_move_mask = TouchStickMask(px, py, l.move_x, l.move_y, 12.0f * l.u);
	else
	{
		Uint8 old_mask = touch_cam_mask;
		touch_cam_mask = TouchStickMask(px, py, l.cam_x, l.cam_y, 9.0f * l.u);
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
		touch_move_mask = 0;
	else if (finger->kind == TOUCH_KIND_CAM)
	{
		Uint8 old_mask = touch_cam_mask;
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
	{ 'E', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F } },
	{ 'F', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10 } },
	{ 'I', { 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x1F } },
	{ 'J', { 0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C } },
	{ 'L', { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F } },
	{ 'M', { 0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11 } },
	{ 'N', { 0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11 } },
	{ 'P', { 0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10 } },
	{ 'R', { 0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11 } },
	{ 'S', { 0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E } },
	{ 'T', { 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 } },
	{ 'U', { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } }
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

/* One joystick: base plate, direction arrows and a thumb knob. The geometry
 * scales with the stick radius so the camera stick matches the larger move
 * stick. */
static void TouchDrawStick(SDL_Renderer *renderer, float cx, float cy, float r, float u, Uint8 mask)
{
	float dx = (mask & TOUCH_DIR_RIGHT ? 1.0f : 0.0f) - (mask & TOUCH_DIR_LEFT ? 1.0f : 0.0f);
	float dy = (mask & TOUCH_DIR_DOWN ? 1.0f : 0.0f) - (mask & TOUCH_DIR_UP ? 1.0f : 0.0f);
	float knob_r = r * 0.282f;
	float ring_w = r * 0.045f;
	float knob_ring_w = r * 0.038f;
	float arrow_offset = r * 0.641f;
	float arrow_len = r * 0.154f;
	float arrow_half = r * 0.167f;
	float knob_x, knob_y;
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
	if (dx != 0.0f && dy != 0.0f)
	{
		dx *= 0.70710678f;
		dy *= 0.70710678f;
	}
	knob_x = cx + dx * r * 0.487f;
	knob_y = cy + dy * r * 0.487f;
	if (mask != 0)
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
	int i;
	boolean jump_pressed = false;
	boolean spin_pressed = false;
	boolean fire_pressed = false;
	boolean strafe_l_pressed = false;
	boolean strafe_r_pressed = false;
	boolean start_pressed = false;
	SDL_BlendMode old_blend = SDL_BLENDMODE_NONE;

	if (renderer == NULL || width <= 0 || height <= 0)
		return;

	TouchLayout(width, height, &l);

	for (i = 0; i < TOUCH_MAX_FINGERS; i++)
	{
		if (!touch_fingers[i].active)
			continue;
		if (touch_fingers[i].kind == TOUCH_KIND_JUMP)
			jump_pressed = true;
		else if (touch_fingers[i].kind == TOUCH_KIND_SPIN)
			spin_pressed = true;
		else if (touch_fingers[i].kind == TOUCH_KIND_FIRE)
			fire_pressed = true;
		else if (touch_fingers[i].kind == TOUCH_KIND_STRAFE_LEFT)
			strafe_l_pressed = true;
		else if (touch_fingers[i].kind == TOUCH_KIND_STRAFE_RIGHT)
			strafe_r_pressed = true;
		else if (touch_fingers[i].kind == TOUCH_KIND_START)
			start_pressed = true;
	}

	SDL_GetRenderDrawBlendMode(renderer, &old_blend);
	SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

	TouchDrawStick(renderer, l.move_x, l.move_y, l.move_r, l.u, touch_move_mask);
	TouchDrawButton(renderer, l.strafe_l_x, l.strafe_l_y, l.strafe_r, l.u, strafe_l_pressed, "L", "STRAFE");
	TouchDrawButton(renderer, l.strafe_r_x, l.strafe_r_y, l.strafe_r, l.u, strafe_r_pressed, "R", "STRAFE");
	TouchDrawStick(renderer, l.cam_x, l.cam_y, l.cam_r, l.u, touch_cam_mask);
	TouchDrawText(renderer, "CAM", l.cam_x, l.cam_y + l.cam_r + 7.0f * l.u, 1.75f * l.u, TouchColor(225, 240, 255, 225), 1.0f * l.u);
	TouchDrawButton(renderer, l.spin_x, l.spin_y, l.spin_r, l.u, spin_pressed, "B", "SPIN");
	TouchDrawButton(renderer, l.fire_x, l.fire_y, l.fire_r, l.u, fire_pressed, "C", "FIRE");
	TouchDrawButton(renderer, l.jump_x, l.jump_y, l.jump_r, l.u, jump_pressed, "A", "JUMP");
	TouchDrawStart(renderer, &l, start_pressed);

	SDL_SetRenderDrawBlendMode(renderer, old_blend);
}
