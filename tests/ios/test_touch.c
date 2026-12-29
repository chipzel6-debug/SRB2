#include "SDL.h"
#include "d_event.h"
#include "keys.h"
#include "g_input.h"
#include "ios/i_ios.h"
#include "ios/i_touch.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static event_t g_events[512];
static int g_nevents = 0;
static int g_failures = 0;

void D_PostEvent(const event_t *ev)
{
	if (g_nevents < (int)(sizeof(g_events) / sizeof(g_events[0])))
		g_events[g_nevents++] = *ev;
}

static void ResetEvents(void)
{
	g_nevents = 0;
}

static void Check(int cond, const char *name)
{
	if (cond)
		printf("PASS: %s\n", name);
	else
	{
		printf("FAIL: %s\n", name);
		g_failures++;
	}
}

static int HasEvent(evtype_t type, int key)
{
	int i;
	for (i = 0; i < g_nevents; i++)
		if (g_events[i].type == type && g_events[i].key == key)
			return 1;
	return 0;
}

static int HasAnyKeyEnd(void)
{
	return HasEvent(ev_keydown, KEY_END) || HasEvent(ev_keyup, KEY_END);
}

static int AxisNear(int actual, int expect, int tolerance)
{
	int diff = actual - expect;
	if (diff < 0)
		diff = -diff;
	return diff <= tolerance;
}

static void MoveAxes(int *x, int *y)
{
	*x = -9999;
	*y = -9999;
	I_TouchGetMoveAxes(x, y);
}

static void CamAxes(int *x, int *y)
{
	*x = -9999;
	*y = -9999;
	I_TouchGetCamAxes(x, y);
}

static void Down(SDL_FingerID id, float px, float py, int w, int h)
{
	I_TouchHandleFingerDown(id, px / (float)w, py / (float)h, w, h);
}

static void Motion(SDL_FingerID id, float px, float py, int w, int h)
{
	I_TouchHandleFingerMotion(id, px / (float)w, py / (float)h, w, h);
}

static void Up(SDL_FingerID id, float px, float py, int w, int h)
{
	I_TouchHandleFingerUp(id, px / (float)w, py / (float)h, w, h);
}

/* Push or slide a stick at a fraction of its radius from the center. */
static void StickDown(SDL_FingerID id, float cx, float cy, float r, float fx, float fy, int w, int h)
{
	Down(id, cx + fx * r, cy + fy * r, w, h);
}

static void StickMotion(SDL_FingerID id, float cx, float cy, float r, float fx, float fy, int w, int h)
{
	Motion(id, cx + fx * r, cy + fy * r, w, h);
}

static void StickUp(SDL_FingerID id, float cx, float cy, float r, float fx, float fy, int w, int h)
{
	Up(id, cx + fx * r, cy + fy * r, w, h);
}

/* Check that the real iOS defaults (built with SRB2_IOS) wire the touch
 * events to the right game controls. */
static void TestDefaultBindings(void)
{
	G_DefineDefaultControls();

	Check(gamecontroldefault[gcs_fps][GC_FIRE][0] == KEY_RCTRL,
		"iOS default Fire uses Right Ctrl (touch C/FIRE)");
	Check(gamecontroldefault[gcs_fps][GC_STRAFELEFT][0] == 'q',
		"iOS default Strafe Left uses Q (touch L/STRAFE)");
	Check(gamecontroldefault[gcs_fps][GC_STRAFERIGHT][0] == 'e',
		"iOS default Strafe Right uses E (touch R/STRAFE)");
	Check(gamecontroldefault[gcs_fps][GC_JUMP][1] == KEY_JOY1 + 0,
		"iOS default Jump uses JOY1 button 0 (touch A/JUMP)");
	Check(gamecontroldefault[gcs_fps][GC_SPIN][1] == KEY_JOY1 + 2,
		"iOS default Spin uses JOY1 button 2 (touch B/SPIN)");
	Check(gamecontroldefault[gcs_fps][GC_FORWARD][0] == KEY_UPARROW
		&& gamecontroldefault[gcs_fps][GC_BACKWARD][0] == KEY_DOWNARROW,
		"iOS default move uses arrow up/down (menu left stick)");
	Check(gamecontroldefault[gcs_fps][GC_TURNLEFT][0] == KEY_LEFTARROW
		&& gamecontroldefault[gcs_fps][GC_TURNRIGHT][0] == KEY_RIGHTARROW,
		"iOS default turn uses arrow left/right (menu sticks)");
	Check(gamecontroldefault[gcs_fps][GC_LOOKUP][0] == KEY_PGUP
		&& gamecontroldefault[gcs_fps][GC_LOOKDOWN][0] == KEY_PGDN,
		"iOS default look uses Page Up/Page Down (physical keyboards)");
	Check(gamecontroldefault[gcs_fps][GC_CENTERVIEW][0] == KEY_END,
		"iOS default Center View uses End (camera stick release pulse)");

	Check(gamecontroldefault[gcs_fps][GC_CUSTOM1][0] == 'z',
		"default Custom Action 1 uses Z (touch D/ABILITY)");
	Check(gamecontroldefault[gcs_fps][GC_CUSTOM2][0] == 'x',
		"default Custom Action 2 uses X (touch C2)");
	Check(gamecontroldefault[gcs_fps][GC_CUSTOM3][0] == 'c',
		"default Custom Action 3 uses C (touch C3)");
	Check(gamecontroldefault[gcs_fps][GC_TOSSFLAG][0] == '\'',
		"default Toss Flag uses apostrophe (touch TOSS)");
	Check(gamecontroldefault[gcs_fps][GC_FIRENORMAL][0] == KEY_RALT,
		"default Fire Normal uses Right Alt (touch RING)");
	Check(gamecontroldefault[gcs_fps][GC_WEAPONNEXT][0] == KEY_MOUSEWHEELUP + 0,
		"default Next Weapon uses mouse wheel up (touch W>)");
	Check(gamecontroldefault[gcs_fps][GC_WEAPONPREV][0] == KEY_MOUSEWHEELDOWN + 0,
		"default Previous Weapon uses mouse wheel down (touch W<)");
	Check(gamecontroldefault[gcs_fps][GC_CAMTOGGLE][0] == 'v',
		"default camera toggle uses V (touch VIEW)");
	Check(gamecontroldefault[gcs_fps][GC_CAMRESET][0] == 'r',
		"default camera reset uses R (touch CAM)");
}

/* Check the logical size chosen for real displays. SRB2 draws its base
 * 320x200 UI at an integer scale, so the logical size must be an exact
 * multiple of 320x200. 960x600 is 3x the base screen; the iOS present path
 * keeps that 16:10 aspect and centers the frame on the display. */
static void TestScreenSizes(void)
{
	int w, h;

	/* iPhone 13: 844x390 points (1170x2532 pixels) in landscape. */
	I_IOSGetLogicalScreenSize(844, 390, &w, &h);
	Check(w == 960 && h == 600, "iPhone 13 (844x390 points) logical size is 960x600");
	Check(w == 320 * (h / 200), "logical size is an exact multiple of the 320x200 base screen");

	I_IOSGetLogicalScreenSize(1170, 2532, &w, &h);
	Check(w == 960 && h == 600, "iPhone 13 (1170x2532 pixels) logical size is 960x600");

	I_IOSGetLogicalScreenSize(1920, 1080, &w, &h);
	Check(w == 960 && h == 600, "16:9 display logical size is 960x600");

	I_IOSGetLogicalScreenSize(1024, 768, &w, &h);
	Check(w == 960 && h == 600, "4:3 display logical size is 960x600");

	I_IOSGetLogicalScreenSize(0, 0, &w, &h);
	Check(w == 960 && h == 600, "invalid display size falls back to 960x600");
}

/* Check that the 960x600 frame is fitted inside the display without
 * stretching. A wide iPhone gets black bars on the sides, so the picture is
 * less wide than the display instead of looking stretched. */
static void TestPresentRect(void)
{
	int x = -1, y = -1, w = -1, h = -1;

	/* iPhone 13 landscape: 2532x1170 pixels, wider than 16:10. */
	I_IOSGetPresentRect(960, 600, 2532, 1170, &x, &y, &w, &h);
	Check(w == 1872 && h == 1170 && x == 330 && y == 0,
		"iPhone 13 2532x1170: 960x600 frame is 1872x1170 at (330,0)");
	Check(w < 2532 && x > 0 && x + w < 2532,
		"iPhone 13: frame is less wide than the display and has side bars");
	Check(w * 600 == h * 960, "iPhone 13: presented frame keeps the 16:10 aspect");
	Check(x + w / 2 == 2532 / 2 && y + h / 2 == 1170 / 2,
		"iPhone 13: presented frame is centered");

	/* 16:10 display: the frame fills the display. */
	I_IOSGetPresentRect(960, 600, 1280, 800, &x, &y, &w, &h);
	Check(x == 0 && y == 0 && w == 1280 && h == 800,
		"16:10 display: 960x600 frame fills 1280x800");

	/* 16:9 display: only small side bars. */
	I_IOSGetPresentRect(960, 600, 1920, 1080, &x, &y, &w, &h);
	Check(w == 1728 && h == 1080 && x == 96 && y == 0 && w * 600 == h * 960,
		"16:9 display: frame is 1728x1080 at (96,0) centered");

	/* 4:3 iPad display: bars on the top and bottom. */
	I_IOSGetPresentRect(960, 600, 2048, 1536, &x, &y, &w, &h);
	Check(w == 2048 && h == 1280 && x == 0 && y == 128 && w * 600 == h * 960,
		"4:3 display: frame is 2048x1280 at (0,128) centered");

	/* Invalid sizes give an empty rectangle and do not crash. */
	I_IOSGetPresentRect(0, 0, 1920, 1080, &x, &y, &w, &h);
	Check(x == 0 && y == 0 && w == 0 && h == 0,
		"invalid frame size gives an empty rectangle");
	I_IOSGetPresentRect(960, 600, 0, 0, &x, &y, &w, &h);
	Check(x == 0 && y == 0 && w == 0 && h == 0,
		"invalid display size gives an empty rectangle");
	I_IOSGetPresentRect(960, 600, 1920, 1080, NULL, NULL, NULL, NULL);
	Check(1, "NULL output pointers are accepted");
}

/* Fixed-point scale used by the Twin Stick camera turn speed. */
static void TestAxisFraction(void)
{
	Check(I_TouchAxisFraction(0) == 0, "axis fraction: zero is 0");
	Check(I_TouchAxisFraction(-1023) == 0, "axis fraction: negative is clamped to 0");
	Check(I_TouchAxisFraction(1023) == FRACUNIT, "axis fraction: full push is FRACUNIT");
	Check(I_TouchAxisFraction(4096) == FRACUNIT, "axis fraction: over-range is clamped to FRACUNIT");
	Check(I_TouchAxisFraction(1) == 64, "axis fraction: 1/1023 rounds to 64");
	Check(I_TouchAxisFraction(512) == 32800, "axis fraction: half push is 32800");
	Check(I_TouchAxisFraction(658) > 42000 && I_TouchAxisFraction(658) < 42300,
		"axis fraction: 0.64 push gives about 0.643 in fixed point");
}

typedef struct
{
	const char *name;
	float x, y, r, hit_r;
} ControlCircle;

#define NUM_CONTROLS 17

/* Check the layout returned by I_TouchGetLayout(): every control must fit on
 * screen and no two touch targets may overlap. Also check that the camera
 * touch area sits on the right side, directly below the pause button. */
static void CheckLayout(int w, int h)
{
	i_touch_layout_t l;
	ControlCircle c[NUM_CONTROLS];
	char label[160];
	int i, j;
	float gap, u;

	I_TouchGetLayout(w, h, &l);
	u = l.u;
	c[0] = (ControlCircle){ "move stick", l.move_x, l.move_y, l.move_r, l.move_hit_r };
	c[1] = (ControlCircle){ "camera area", l.cam_x, l.cam_y, l.cam_r, l.cam_hit_r };
	c[2] = (ControlCircle){ "jump", l.jump_x, l.jump_y, l.jump_r, l.jump_hit_r };
	c[3] = (ControlCircle){ "spin", l.spin_x, l.spin_y, l.spin_r, l.spin_hit_r };
	c[4] = (ControlCircle){ "fire", l.fire_x, l.fire_y, l.fire_r, l.fire_hit_r };
	c[5] = (ControlCircle){ "strafe left", l.strafe_l_x, l.strafe_l_y, l.strafe_r, l.strafe_hit_r };
	c[6] = (ControlCircle){ "strafe right", l.strafe_r_x, l.strafe_r_y, l.strafe_r, l.strafe_hit_r };
	c[7] = (ControlCircle){ "start", l.start_x, l.start_y, l.start_r, l.start_hit_r };
	c[8] = (ControlCircle){ "ability", l.ability_x, l.ability_y, l.ability_r, l.ability_hit_r };
	c[9] = (ControlCircle){ "toss", l.toss_x, l.toss_y, l.small_r, l.small_hit_r };
	c[10] = (ControlCircle){ "ring", l.normal_x, l.normal_y, l.small_r, l.small_hit_r };
	c[11] = (ControlCircle){ "custom 2", l.custom2_x, l.custom2_y, l.small_r, l.small_hit_r };
	c[12] = (ControlCircle){ "custom 3", l.custom3_x, l.custom3_y, l.small_r, l.small_hit_r };
	c[13] = (ControlCircle){ "weapon prev", l.wpn_prev_x, l.wpn_prev_y, l.small_r, l.small_hit_r };
	c[14] = (ControlCircle){ "weapon next", l.wpn_next_x, l.wpn_next_y, l.small_r, l.small_hit_r };
	c[15] = (ControlCircle){ "view", l.view_x, l.view_y, l.small_r, l.small_hit_r };
	c[16] = (ControlCircle){ "camera reset", l.cam_reset_x, l.cam_reset_y, l.small_r, l.small_hit_r };

	for (i = 0; i < NUM_CONTROLS; i++)
	{
		int inside = c[i].x - c[i].r >= 0.0f && c[i].x + c[i].r <= (float)w
			&& c[i].y - c[i].r >= 0.0f && c[i].y + c[i].r <= (float)h
			&& c[i].x - c[i].hit_r >= 0.0f && c[i].x + c[i].hit_r <= (float)w
			&& c[i].y - c[i].hit_r >= 0.0f && c[i].y + c[i].hit_r <= (float)h;

		snprintf(label, sizeof(label), "%dx%d %s and hit area inside screen", w, h, c[i].name);
		Check(inside, label);
	}

	for (i = 0; i < NUM_CONTROLS; i++)
	{
		for (j = i + 1; j < NUM_CONTROLS; j++)
		{
			float dx = c[i].x - c[j].x;
			float dy = c[i].y - c[j].y;
			float sum = c[i].hit_r + c[j].hit_r;

			snprintf(label, sizeof(label), "%dx%d %s and %s hit areas do not overlap", w, h, c[i].name, c[j].name);
			Check(dx * dx + dy * dy >= sum * sum, label);
		}
	}

	snprintf(label, sizeof(label), "%dx%d camera touch area is on the right side", w, h);
	Check(l.cam_x > (float)w * 0.5f, label);

	snprintf(label, sizeof(label), "%dx%d camera touch area is below the pause button", w, h);
	Check(l.cam_x == l.start_x && l.cam_y > l.start_y, label);

	gap = l.cam_y - l.cam_hit_r - (l.start_y + l.start_hit_r);
	snprintf(label, sizeof(label), "%dx%d camera touch area is close to the pause button, with a small gap between hit areas", w, h);
	Check(gap > 0.0f && gap <= 15.0f * u, label);

	snprintf(label, sizeof(label), "%dx%d ability button is on the right half", w, h);
	Check(l.ability_x > (float)w * 0.5f, label);

	snprintf(label, sizeof(label), "%dx%d utility buttons are at the top and sides of the screen", w, h);
	Check(l.toss_y < (float)h * 0.25f && l.toss_x < (float)w * 0.5f
		&& l.view_y < (float)h * 0.25f && l.view_x > (float)w * 0.5f
		&& l.cam_reset_x > (float)w * 0.5f, label);
}

static void TestInput(int w, int h, int full)
{
	i_touch_layout_t l;
	int i, mx, my, cx, cy;
	char label[160];

	I_TouchGetLayout(w, h, &l);
	CheckLayout(w, h);

	I_TouchInit();
	I_TouchSetGameplay(1, 1);
	I_TouchReset();
	ResetEvents();
	Check(I_TouchGameplayIsAnalog() == 1, "twin-stick gameplay reports analog mode");

	/* ---- Gameplay: left stick reports analog movement, sends no keys. ---- */
	MoveAxes(&mx, &my);
	Check(mx == 0 && my == 0, "move axes start at zero");
	CamAxes(&cx, &cy);
	Check(cx == 0 && cy == 0, "camera axes start at zero");

	StickDown(1, l.move_x, l.move_y, l.move_r, 0.0f, -0.7f, w, h);
	MoveAxes(&mx, &my);
	Check(mx == 0 && my < -550 && my > -750, "move stick up gives a forward analog axis");
	Check(AxisNear(my, -649, 3), "move stick up at 0.7 radius gives -649");
	Check(g_nevents == 0, "move stick up sends no key events in gameplay");
	ResetEvents();
	StickMotion(1, l.move_x, l.move_y, l.move_r, 1.0f, 0.0f, w, h);
	MoveAxes(&mx, &my);
	Check(mx == 1023 && my == 0, "move stick full right gives full strafe axis (+1023)");
	Check(g_nevents == 0, "move stick right sends no arrow keys in gameplay");
	ResetEvents();
	StickMotion(1, l.move_x, l.move_y, l.move_r, 2.0f, 0.0f, w, h);
	MoveAxes(&mx, &my);
	Check(mx == 1023 && my == 0, "move stick beyond the rim stays clamped at +1023");
	StickMotion(1, l.move_x, l.move_y, l.move_r, 0.25f, 0.0f, w, h);
	MoveAxes(&mx, &my);
	Check(AxisNear(mx, 87, 3), "move stick just past the dead zone gives a small analog value");
	StickMotion(1, l.move_x, l.move_y, l.move_r, 0.5f, 0.5f, w, h);
	MoveAxes(&mx, &my);
	Check(mx > 0 && my > 0 && AxisNear(mx, 465, 3) && AxisNear(my, 465, 3),
		"move stick diagonal gives equal strafe and backward axes");
	StickUp(1, l.move_x, l.move_y, l.move_r, 0.5f, 0.5f, w, h);
	MoveAxes(&mx, &my);
	Check(mx == 0 && my == 0, "move stick release centers the axes");
	Check(g_nevents == 0, "move stick release sends no key events");
	Check(!HasAnyKeyEnd(), "move stick release emits no center view");
	ResetEvents();

	/* Move stick dead zone */
	StickDown(1, l.move_x, l.move_y, l.move_r, 0.1f, -0.1f, w, h);
	MoveAxes(&mx, &my);
	Check(mx == 0 && my == 0 && g_nevents == 0, "move stick dead zone reports zero and emits nothing");
	StickUp(1, l.move_x, l.move_y, l.move_r, 0.1f, -0.1f, w, h);
	Check(g_nevents == 0, "move stick dead zone release emits nothing");

	/* ---- Gameplay: camera stick reports analog turn and tilt. ---- */
	StickDown(2, l.cam_x, l.cam_y, l.cam_r, 0.7f, 0.0f, w, h);
	CamAxes(&cx, &cy);
	Check(AxisNear(cx, 658, 3) && cy == 0, "camera stick right gives analog turn (+658)");
	Check(g_nevents == 0, "camera stick right sends no key events in gameplay");
	ResetEvents();
	StickMotion(2, l.cam_x, l.cam_y, l.cam_r, 1.0f, 0.0f, w, h);
	CamAxes(&cx, &cy);
	Check(cx == 1023 && cy == 0, "camera stick full right gives full turn (+1023)");
	StickUp(2, l.cam_x, l.cam_y, l.cam_r, 1.0f, 0.0f, w, h);
	CamAxes(&cx, &cy);
	Check(cx == 0 && cy == 0, "camera stick horizontal release centers the axes");
	Check(g_nevents == 0 && !HasAnyKeyEnd(), "camera stick horizontal release emits nothing");
	ResetEvents();

	StickDown(2, l.cam_x, l.cam_y, l.cam_r, -0.7f, 0.0f, w, h);
	CamAxes(&cx, &cy);
	Check(AxisNear(cx, -658, 3) && cy == 0, "camera stick left gives analog turn (-658)");
	Check(g_nevents == 0, "camera stick left sends no key events in gameplay");
	StickUp(2, l.cam_x, l.cam_y, l.cam_r, -0.7f, 0.0f, w, h);
	Check(g_nevents == 0 && !HasAnyKeyEnd(), "camera stick left release emits nothing");
	ResetEvents();

	/* Vertical tilt is analog while held; releasing it levels the camera with
	 * a short End pulse. Sliding to horizontal starts the pulse too. */
	StickDown(2, l.cam_x, l.cam_y, l.cam_r, 0.0f, -0.7f, w, h);
	CamAxes(&cx, &cy);
	Check(cx == 0 && AxisNear(cy, -658, 3), "camera stick up gives analog tilt up (-658)");
	Check(g_nevents == 0, "camera stick up sends no key events in gameplay");
	ResetEvents();
	StickMotion(2, l.cam_x, l.cam_y, l.cam_r, 0.7f, 0.0f, w, h);
	CamAxes(&cx, &cy);
	Check(AxisNear(cx, 658, 3) && cy == 0, "camera stick slide up->right turns right with no tilt");
	Check(g_nevents == 1 && HasEvent(ev_keydown, KEY_END),
		"camera stick slide up->right starts the center view pulse");
	ResetEvents();
	I_TouchUpdate();
	I_TouchUpdate();
	Check(g_nevents == 0, "center view pulse stays held for the first frames");
	I_TouchUpdate();
	Check(g_nevents == 1 && HasEvent(ev_keyup, KEY_END), "center view pulse ends after three frames");
	ResetEvents();
	I_TouchUpdate();
	Check(g_nevents == 0, "ended center view pulse emits nothing more");
	ResetEvents();
	StickUp(2, l.cam_x, l.cam_y, l.cam_r, 0.7f, 0.0f, w, h);
	Check(g_nevents == 0, "camera stick release after slide emits nothing");
	ResetEvents();

	StickDown(2, l.cam_x, l.cam_y, l.cam_r, 0.0f, 0.7f, w, h);
	CamAxes(&cx, &cy);
	Check(cx == 0 && AxisNear(cy, 658, 3), "camera stick down gives analog tilt down (+658)");
	Check(g_nevents == 0, "camera stick down sends no key events in gameplay");
	ResetEvents();
	StickUp(2, l.cam_x, l.cam_y, l.cam_r, 0.0f, 0.7f, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keydown, KEY_END),
		"camera stick down release starts the center view pulse");
	ResetEvents();
	I_TouchUpdate();
	I_TouchUpdate();
	Check(g_nevents == 0, "center view pulse after tilt release is still held after two frames");
	I_TouchUpdate();
	Check(g_nevents == 1 && HasEvent(ev_keyup, KEY_END), "center view pulse after tilt release ends on the third frame");
	ResetEvents();

	/* Pushing the stick up again during a center pulse cancels the pulse. */
	StickDown(2, l.cam_x, l.cam_y, l.cam_r, 0.0f, -0.7f, w, h);
	ResetEvents();
	StickUp(2, l.cam_x, l.cam_y, l.cam_r, 0.0f, -0.7f, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keydown, KEY_END), "camera stick up release starts center view pulse");
	ResetEvents();
	StickDown(2, l.cam_x, l.cam_y, l.cam_r, 0.0f, -0.7f, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keyup, KEY_END),
		"camera stick up again cancels the pulse");
	ResetEvents();
	StickUp(2, l.cam_x, l.cam_y, l.cam_r, 0.0f, -0.7f, w, h);
	Check(HasEvent(ev_keydown, KEY_END), "camera stick release starts a new pulse after the canceled press");
	ResetEvents();
	I_TouchUpdate();
	I_TouchUpdate();
	I_TouchUpdate();
	Check(g_nevents == 1 && HasEvent(ev_keyup, KEY_END), "pulse cleans up after the canceled press");
	ResetEvents();

	/* Sliding up to down keeps the tilt held (no center pulse). */
	StickDown(2, l.cam_x, l.cam_y, l.cam_r, 0.0f, -0.7f, w, h);
	ResetEvents();
	StickMotion(2, l.cam_x, l.cam_y, l.cam_r, 0.0f, 0.7f, w, h);
	CamAxes(&cx, &cy);
	Check(cy > 0 && AxisNear(cy, 658, 3), "camera stick slide up->down flips the analog tilt");
	Check(g_nevents == 0 && !HasAnyKeyEnd(), "camera stick slide between up and down emits no center view");
	StickUp(2, l.cam_x, l.cam_y, l.cam_r, 0.0f, 0.7f, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keydown, KEY_END),
		"camera stick release after slide starts center view pulse");
	ResetEvents();
	I_TouchUpdate();
	I_TouchUpdate();
	I_TouchUpdate();
	Check(g_nevents == 1 && HasEvent(ev_keyup, KEY_END), "center pulse after slide ends cleanly");
	ResetEvents();

	/* Camera stick dead zone */
	StickDown(2, l.cam_x, l.cam_y, l.cam_r, 0.0f, 0.0f, w, h);
	CamAxes(&cx, &cy);
	Check(cx == 0 && cy == 0 && g_nevents == 0, "camera stick center dead zone reports zero and emits nothing");
	StickUp(2, l.cam_x, l.cam_y, l.cam_r, 0.0f, 0.0f, w, h);
	Check(g_nevents == 0, "camera stick dead zone release emits nothing");

	/* ---- Action buttons in gameplay ---- */
	{
		static const struct
		{
			const char *name;
			int key;
		} buttons[] = {
			{ "jump", KEY_JOY1 + 0 },
			{ "spin", KEY_JOY1 + 2 },
			{ "fire", KEY_RCTRL },
			{ "ability", 'z' },
			{ "toss", '\'' },
			{ "ring (fire normal)", KEY_RALT },
			{ "custom 2", 'x' },
			{ "custom 3", 'c' },
			{ "weapon prev", KEY_MOUSEWHEELDOWN },
			{ "weapon next", KEY_MOUSEWHEELUP },
			{ "view", 'v' },
			{ "camera reset", 'r' },
			{ "strafe left", 'q' },
			{ "strafe right", 'e' },
			{ "start", KEY_ESCAPE }
		};
		float bx[15], by[15];
		SDL_FingerID fid = 100;

		bx[0] = l.jump_x; by[0] = l.jump_y;
		bx[1] = l.spin_x; by[1] = l.spin_y;
		bx[2] = l.fire_x; by[2] = l.fire_y;
		bx[3] = l.ability_x; by[3] = l.ability_y;
		bx[4] = l.toss_x; by[4] = l.toss_y;
		bx[5] = l.normal_x; by[5] = l.normal_y;
		bx[6] = l.custom2_x; by[6] = l.custom2_y;
		bx[7] = l.custom3_x; by[7] = l.custom3_y;
		bx[8] = l.wpn_prev_x; by[8] = l.wpn_prev_y;
		bx[9] = l.wpn_next_x; by[9] = l.wpn_next_y;
		bx[10] = l.view_x; by[10] = l.view_y;
		bx[11] = l.cam_reset_x; by[11] = l.cam_reset_y;
		bx[12] = l.strafe_l_x; by[12] = l.strafe_l_y;
		bx[13] = l.strafe_r_x; by[13] = l.strafe_r_y;
		bx[14] = l.start_x; by[14] = l.start_y;

		for (i = 0; i < 15; i++)
		{
			ResetEvents();
			Down(fid++, bx[i], by[i], w, h);
			snprintf(label, sizeof(label), "%s button -> keydown %d", buttons[i].name, buttons[i].key);
			Check(g_nevents == 1 && HasEvent(ev_keydown, buttons[i].key), label);
			if (i == 0)
				Check(g_events[0].repeated == false, "jump keydown is not repeated");
			ResetEvents();
			Up(fid - 1, bx[i], by[i], w, h);
			snprintf(label, sizeof(label), "%s button release -> keyup %d", buttons[i].name, buttons[i].key);
			Check(g_nevents == 1 && HasEvent(ev_keyup, buttons[i].key), label);
		}
		ResetEvents();
	}

	/* Outside any control */
	Down(5, (float)w * 0.45f, (float)h * 0.35f, w, h);
	Up(5, (float)w * 0.45f, (float)h * 0.35f, w, h);
	Check(g_nevents == 0, "touch outside controls emits nothing");
	ResetEvents();

	/* ---- Left stick and strafe button can work at the same time. ---- */
	StickDown(21, l.move_x, l.move_y, l.move_r, 0.7f, 0.0f, w, h);
	Down(20, l.strafe_l_x, l.strafe_l_y, w, h);
	MoveAxes(&mx, &my);
	Check(mx > 600 && my == 0, "left stick keeps its analog strafe while L is held");
	Check(g_nevents == 1 && HasEvent(ev_keydown, 'q'), "strafe left button holds Q while the stick is held");
	ResetEvents();
	Up(20, l.strafe_l_x, l.strafe_l_y, w, h);
	MoveAxes(&mx, &my);
	Check(g_nevents == 1 && HasEvent(ev_keyup, 'q'), "releasing strafe button releases Q");
	Check(mx > 600, "releasing strafe button keeps the stick axis");
	ResetEvents();
	StickUp(21, l.move_x, l.move_y, l.move_r, 0.7f, 0.0f, w, h);
	MoveAxes(&mx, &my);
	Check(mx == 0 && g_nevents == 0, "releasing the stick centers the axis and emits nothing");
	ResetEvents();

	/* ---- Digital gameplay (2D levels or a play style without analog): the
	 * left stick still reports analog axes; G_BuildTiccmd() maps its x axis
	 * to turning and the strafe buttons still send Q/E. ---- */
	I_TouchSetGameplay(1, 0);
	Check(I_TouchGameplayIsAnalog() == 0, "digital gameplay reports non-analog mode");
	Check(g_nevents == 0, "twin-stick->digital gameplay switch with no sticks held emits nothing");
	StickDown(24, l.move_x, l.move_y, l.move_r, -0.7f, 0.0f, w, h);
	MoveAxes(&mx, &my);
	Check(AxisNear(mx, -649, 3) && my == 0, "digital gameplay move stick left reports analog x (-649)");
	Check(g_nevents == 0, "digital gameplay move stick sends no turn keys");
	ResetEvents();
	StickMotion(24, l.move_x, l.move_y, l.move_r, 0.7f, -0.7f, w, h);
	MoveAxes(&mx, &my);
	Check(mx > 0 && my < 0, "digital gameplay move stick diagonal reports analog x and forward");
	Down(25, l.strafe_l_x, l.strafe_l_y, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keydown, 'q'), "digital gameplay strafe left button still sends Q");
	ResetEvents();
	Up(25, l.strafe_l_x, l.strafe_l_y, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keyup, 'q'), "digital gameplay strafe left release -> keyup Q");
	ResetEvents();
	StickDown(26, l.cam_x, l.cam_y, l.cam_r, 0.7f, 0.0f, w, h);
	CamAxes(&cx, &cy);
	Check(cx > 600 && cy == 0 && g_nevents == 0, "digital gameplay camera stick still reports analog turn");
	StickUp(26, l.cam_x, l.cam_y, l.cam_r, 0.7f, 0.0f, w, h);
	StickUp(24, l.move_x, l.move_y, l.move_r, 0.7f, -0.7f, w, h);
	MoveAxes(&mx, &my);
	Check(mx == 0 && my == 0, "digital gameplay sticks recenter on release");
	ResetEvents();

	/* Switching between digital and twin-stick gameplay drops held sticks. */
	StickDown(27, l.move_x, l.move_y, l.move_r, -0.7f, 0.0f, w, h);
	MoveAxes(&mx, &my);
	Check(mx < -500, "digital gameplay move stick holds an analog x axis");
	ResetEvents();
	I_TouchSetGameplay(1, 1);
	MoveAxes(&mx, &my);
	Check(mx == 0 && my == 0, "digital->twin-stick switch drops the held move stick");
	Check(g_nevents == 0, "digital->twin-stick switch with only a stick held emits no keys");
	ResetEvents();
	StickMotion(27, l.move_x, l.move_y, l.move_r, 0.7f, 0.0f, w, h);
	MoveAxes(&mx, &my);
	Check(mx == 0 && g_nevents == 0, "dropped move stick ignores motion after mode switch");
	StickUp(27, l.move_x, l.move_y, l.move_r, 0.7f, 0.0f, w, h);
	Check(g_nevents == 0, "dropped move stick release emits nothing");
	ResetEvents();

	/* ---- Menus: both sticks send arrow keys and report zero analog axes. ---- */
	I_TouchSetGameplay(0, 0);
	Check(g_nevents == 0, "switching to menu mode with no sticks held emits nothing");
	Check(I_TouchGameplayIsAnalog() == 0, "menu mode reports non-analog");

	StickDown(30, l.move_x, l.move_y, l.move_r, 0.0f, -0.7f, w, h);
	MoveAxes(&mx, &my);
	Check(mx == 0 && my == 0, "menu move stick reports zero analog axes");
	Check(g_nevents == 1 && HasEvent(ev_keydown, KEY_UPARROW), "menu move stick up -> keydown UP");
	ResetEvents();
	StickMotion(30, l.move_x, l.move_y, l.move_r, 0.7f, 0.0f, w, h);
	Check(g_nevents == 2 && HasEvent(ev_keyup, KEY_UPARROW) && HasEvent(ev_keydown, KEY_RIGHTARROW),
		"menu move stick slide up->right -> keyup UP + keydown RIGHT");
	ResetEvents();
	StickMotion(30, l.move_x, l.move_y, l.move_r, 0.5f, 0.5f, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keydown, KEY_DOWNARROW), "menu move stick slide right->down-right -> keydown DOWN");
	ResetEvents();
	StickUp(30, l.move_x, l.move_y, l.move_r, 0.5f, 0.5f, w, h);
	Check(g_nevents == 2 && HasEvent(ev_keyup, KEY_RIGHTARROW) && HasEvent(ev_keyup, KEY_DOWNARROW),
		"menu move stick release -> keyup RIGHT + DOWN");
	Check(!HasAnyKeyEnd(), "menu move stick emits no center view");
	ResetEvents();

	{
		static const struct { float fx, fy; int key; const char *dir; } cam_dirs[4] = {
			{ 0.0f, -0.7f, KEY_UPARROW, "up" },
			{ 0.0f, 0.7f, KEY_DOWNARROW, "down" },
			{ -0.7f, 0.0f, KEY_LEFTARROW, "left" },
			{ 0.7f, 0.0f, KEY_RIGHTARROW, "right" }
		};

		for (i = 0; i < 4; i++)
		{
			ResetEvents();
			StickDown(31, l.cam_x, l.cam_y, l.cam_r, cam_dirs[i].fx, cam_dirs[i].fy, w, h);
			CamAxes(&cx, &cy);
			Check(cx == 0 && cy == 0, "menu camera stick reports zero analog axes");
			snprintf(label, sizeof(label), "menu camera stick %s -> keydown arrow", cam_dirs[i].dir);
			Check(g_nevents == 1 && HasEvent(ev_keydown, cam_dirs[i].key), label);
			ResetEvents();
			StickUp(31, l.cam_x, l.cam_y, l.cam_r, cam_dirs[i].fx, cam_dirs[i].fy, w, h);
			snprintf(label, sizeof(label), "menu camera stick %s release -> keyup arrow, no center view", cam_dirs[i].dir);
			Check(g_nevents == 1 && HasEvent(ev_keyup, cam_dirs[i].key) && !HasAnyKeyEnd(), label);
		}
		ResetEvents();
	}

	/* Gameplay-only buttons do nothing in menus; jump and start still work. */
	{
		struct { const char *name; float x, y, r; } menu_buttons[] = {
			{ "spin", l.spin_x, l.spin_y, l.spin_hit_r },
			{ "fire", l.fire_x, l.fire_y, l.fire_hit_r },
			{ "ability", l.ability_x, l.ability_y, l.ability_hit_r },
			{ "toss", l.toss_x, l.toss_y, l.small_hit_r },
			{ "ring", l.normal_x, l.normal_y, l.small_hit_r },
			{ "custom 2", l.custom2_x, l.custom2_y, l.small_hit_r },
			{ "custom 3", l.custom3_x, l.custom3_y, l.small_hit_r },
			{ "weapon prev", l.wpn_prev_x, l.wpn_prev_y, l.small_hit_r },
			{ "weapon next", l.wpn_next_x, l.wpn_next_y, l.small_hit_r },
			{ "view", l.view_x, l.view_y, l.small_hit_r },
			{ "camera reset", l.cam_reset_x, l.cam_reset_y, l.small_hit_r },
			{ "strafe left", l.strafe_l_x, l.strafe_l_y, l.strafe_hit_r },
			{ "strafe right", l.strafe_r_x, l.strafe_r_y, l.strafe_hit_r }
		};

		for (i = 0; i < (int)(sizeof(menu_buttons) / sizeof(menu_buttons[0])); i++)
		{
			ResetEvents();
			Down(80 + i, menu_buttons[i].x, menu_buttons[i].y, w, h);
			Up(80 + i, menu_buttons[i].x, menu_buttons[i].y, w, h);
			snprintf(label, sizeof(label), "menu %s button emits nothing", menu_buttons[i].name);
			Check(g_nevents == 0, label);
		}
		ResetEvents();
	}
	Down(34, l.jump_x, l.jump_y, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keydown, KEY_JOY1 + 0), "menu jump button confirms (JOY1+0)");
	ResetEvents();
	Up(34, l.jump_x, l.jump_y, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keyup, KEY_JOY1 + 0), "menu jump button release");
	ResetEvents();

	/* ---- Mode changes drop held sticks so they cannot carry over. ---- */
	StickDown(40, l.move_x, l.move_y, l.move_r, -0.7f, 0.0f, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keydown, KEY_LEFTARROW), "menu move stick left -> keydown LEFT");
	ResetEvents();
	I_TouchSetGameplay(1, 1);
	MoveAxes(&mx, &my);
	Check(g_nevents == 1 && HasEvent(ev_keyup, KEY_LEFTARROW) && mx == 0 && my == 0,
		"menu->gameplay switch drops held move stick (keyup LEFT, no analog axis)");
	ResetEvents();
	StickMotion(40, l.move_x, l.move_y, l.move_r, 0.0f, -0.7f, w, h);
	MoveAxes(&mx, &my);
	Check(g_nevents == 0 && mx == 0 && my == 0, "dropped move stick ignores motion after mode switch");
	StickUp(40, l.move_x, l.move_y, l.move_r, 0.0f, -0.7f, w, h);
	Check(g_nevents == 0, "dropped move stick release emits nothing");
	ResetEvents();

	StickDown(41, l.cam_x, l.cam_y, l.cam_r, 0.0f, -0.7f, w, h);
	CamAxes(&cx, &cy);
	Check(cy < -500 && g_nevents == 0, "gameplay camera stick up holds an analog tilt axis");
	ResetEvents();
	I_TouchSetGameplay(0, 0);
	CamAxes(&cx, &cy);
	Check(cx == 0 && cy == 0, "gameplay->menu switch drops the held camera stick axis");
	Check(g_nevents == 0 && !HasAnyKeyEnd(), "gameplay->menu switch emits no keys or center pulse");
	ResetEvents();
	StickUp(41, l.cam_x, l.cam_y, l.cam_r, 0.0f, -0.7f, w, h);
	Check(g_nevents == 0, "dropped camera stick release emits nothing");
	ResetEvents();

	/* A center pulse that is active when the menu opens ends cleanly. */
	I_TouchSetGameplay(1, 1);
	StickDown(42, l.cam_x, l.cam_y, l.cam_r, 0.0f, 0.7f, w, h);
	ResetEvents();
	StickUp(42, l.cam_x, l.cam_y, l.cam_r, 0.0f, 0.7f, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keydown, KEY_END), "camera stick down release starts center pulse");
	ResetEvents();
	I_TouchSetGameplay(0, 0);
	Check(g_nevents == 1 && HasEvent(ev_keyup, KEY_END), "mode switch ends active center pulse");
	ResetEvents();
	I_TouchUpdate();
	Check(g_nevents == 0, "ended pulse after mode switch emits nothing");
	ResetEvents();

	/* Back to gameplay for multi-touch checks. */
	I_TouchSetGameplay(1, 1);
	Check(g_nevents == 0, "menu->gameplay switch with nothing held emits nothing");

	/* Multi-touch only when full suite is requested */
	if (full)
	{
		/* Two fingers on the same button: only the first owns it. */
		Down(50, l.jump_x, l.jump_y, w, h);
		ResetEvents();
		Down(51, l.jump_x + 4.0f, l.jump_y, w, h);
		Check(g_nevents == 0, "second finger on held jump button is ignored");
		Up(50, l.jump_x, l.jump_y, w, h);
		Check(g_nevents == 1 && HasEvent(ev_keyup, KEY_JOY1 + 0), "release owner finger releases jump");
		ResetEvents();
		Up(51, l.jump_x + 4.0f, l.jump_y, w, h);
		Check(g_nevents == 0, "release ignored finger emits nothing");
		ResetEvents();

		/* Move, look, jump and fire at the same time. */
		StickDown(52, l.move_x, l.move_y, l.move_r, 0.0f, -0.7f, w, h);
		StickDown(53, l.cam_x, l.cam_y, l.cam_r, 0.7f, 0.0f, w, h);
		Down(54, l.jump_x, l.jump_y, w, h);
		Down(55, l.fire_x, l.fire_y, w, h);
		MoveAxes(&mx, &my);
		CamAxes(&cx, &cy);
		Check(my < -550 && mx == 0 && cx > 550 && cy == 0,
			"move + camera sticks report their analog axes at the same time");
		Check(g_nevents == 2 && HasEvent(ev_keydown, KEY_JOY1 + 0) && HasEvent(ev_keydown, KEY_RCTRL),
			"move + camera + jump + fire multi-touch buttons");
		ResetEvents();
		Up(55, l.fire_x, l.fire_y, w, h);
		Check(g_nevents == 1 && HasEvent(ev_keyup, KEY_RCTRL), "releasing fire keeps move, camera and jump held");
		ResetEvents();
		StickUp(53, l.cam_x, l.cam_y, l.cam_r, 0.7f, 0.0f, w, h);
		CamAxes(&cx, &cy);
		Check(g_nevents == 0 && cx == 0 && cy == 0, "releasing camera stick keeps move and jump held");
		ResetEvents();
		StickUp(52, l.move_x, l.move_y, l.move_r, 0.0f, -0.7f, w, h);
		Up(54, l.jump_x, l.jump_y, w, h);
		MoveAxes(&mx, &my);
		Check(g_nevents == 1 && HasEvent(ev_keyup, KEY_JOY1 + 0) && mx == 0 && my == 0,
			"releasing move and jump after camera and fire");
		ResetEvents();

		/* Move forward, strafe left, and fire at the same time. */
		StickDown(56, l.move_x, l.move_y, l.move_r, 0.0f, -0.7f, w, h);
		Down(57, l.strafe_l_x, l.strafe_l_y, w, h);
		Down(58, l.fire_x, l.fire_y, w, h);
		MoveAxes(&mx, &my);
		Check(my < -550 && g_nevents == 2 && HasEvent(ev_keydown, 'q') && HasEvent(ev_keydown, KEY_RCTRL),
			"move + strafe left + fire multi-touch");
		ResetEvents();
		Up(58, l.fire_x, l.fire_y, w, h);
		Check(g_nevents == 1 && HasEvent(ev_keyup, KEY_RCTRL), "releasing fire keeps move and strafe held");
		ResetEvents();
		Up(57, l.strafe_l_x, l.strafe_l_y, w, h);
		StickUp(56, l.move_x, l.move_y, l.move_r, 0.0f, -0.7f, w, h);
		MoveAxes(&mx, &my);
		Check(g_nevents == 1 && HasEvent(ev_keyup, 'q') && my == 0,
			"releasing strafe left and move stick");
		ResetEvents();

		/* Focus loss reset releases every held key exactly once. */
		StickDown(60, l.move_x, l.move_y, l.move_r, -0.7f, 0.0f, w, h);
		StickDown(61, l.cam_x, l.cam_y, l.cam_r, 0.0f, -0.7f, w, h);
		Down(62, l.spin_x, l.spin_y, w, h);
		Down(63, l.start_x, l.start_y, w, h);
		Down(64, l.fire_x, l.fire_y, w, h);
		Down(65, l.strafe_r_x, l.strafe_r_y, w, h);
		MoveAxes(&mx, &my);
		CamAxes(&cx, &cy);
		Check(g_nevents == 4 && HasEvent(ev_keydown, KEY_JOY1 + 2) && HasEvent(ev_keydown, KEY_ESCAPE)
			&& HasEvent(ev_keydown, KEY_RCTRL) && HasEvent(ev_keydown, 'e'),
			"six simultaneous touches (both sticks and four buttons)");
		Check(mx < -550 && cy < -550, "both sticks report axes during six simultaneous touches");
		ResetEvents();
		I_TouchReset();
		MoveAxes(&mx, &my);
		CamAxes(&cx, &cy);
		Check(g_nevents == 4 && HasEvent(ev_keyup, 'e') && HasEvent(ev_keyup, KEY_JOY1 + 2)
			&& HasEvent(ev_keyup, KEY_ESCAPE) && HasEvent(ev_keyup, KEY_RCTRL)
			&& !HasAnyKeyEnd(),
			"I_TouchReset releases all keys held by touch, with no center pulse");
		Check(mx == 0 && my == 0 && cx == 0 && cy == 0, "I_TouchReset centers both sticks");
		ResetEvents();
		I_TouchReset();
		Check(g_nevents == 0, "second I_TouchReset emits nothing");
		ResetEvents();
		StickUp(60, l.move_x, l.move_y, l.move_r, -0.7f, 0.0f, w, h);
		StickUp(61, l.cam_x, l.cam_y, l.cam_r, 0.0f, -0.7f, w, h);
		Up(62, l.spin_x, l.spin_y, w, h);
		Up(63, l.start_x, l.start_y, w, h);
		Up(64, l.fire_x, l.fire_y, w, h);
		Up(65, l.strafe_r_x, l.strafe_r_y, w, h);
		Check(g_nevents == 0, "finger-up after reset emits nothing");
		ResetEvents();

		/* Reset during an active center pulse. */
		StickDown(66, l.cam_x, l.cam_y, l.cam_r, 0.0f, 0.7f, w, h);
		ResetEvents();
		StickUp(66, l.cam_x, l.cam_y, l.cam_r, 0.0f, 0.7f, w, h);
		Check(g_nevents == 1 && HasEvent(ev_keydown, KEY_END),
			"camera tilt release starts pulse before reset");
		ResetEvents();
		I_TouchReset();
		Check(g_nevents == 1 && HasEvent(ev_keyup, KEY_END), "I_TouchReset ends an active center pulse");
		ResetEvents();
		I_TouchUpdate();
		Check(g_nevents == 0, "reset center pulse does not emit later");
		ResetEvents();
	}
}

static Uint32 PixelAt(const SDL_Surface *surf, int x, int y)
{
	const Uint32 *row = (const Uint32 *)((const Uint8 *)surf->pixels + y * surf->pitch);
	return row[x];
}

/* The camera touch area must be invisible but still work. Render the overlay
 * over a solid color and check that no pixel of the camera stick or its label
 * is drawn, while the move stick and the new utility buttons are drawn. Then
 * hold the camera area and check that it stays invisible. */
static void TestCameraAreaHidden(int w, int h)
{
	i_touch_layout_t l;
	SDL_Window *win = NULL;
	SDL_Renderer *ren = NULL;
	SDL_Texture *tex = NULL;
	SDL_Surface *surf = NULL;
	struct { const char *name; int x, y; } points[5];
	Uint32 bg;
	char label[160];
	int i;

	I_TouchGetLayout(w, h, &l);

	win = SDL_CreateWindow("touch-test", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, w, h, SDL_WINDOW_HIDDEN);
	if (win != NULL)
		ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
	if (ren != NULL)
		tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, w, h);
	if (tex != NULL)
		surf = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);

	if (surf == NULL)
	{
		Check(0, "camera hidden test can create a render target");
		if (tex != NULL)
			SDL_DestroyTexture(tex);
		if (ren != NULL)
			SDL_DestroyRenderer(ren);
		if (win != NULL)
			SDL_DestroyWindow(win);
		return;
	}

	bg = SDL_MapRGB(surf->format, 12, 34, 56);
	points[0].name = "camera center";
	points[0].x = (int)l.cam_x;
	points[0].y = (int)l.cam_y;
	points[1].name = "camera base plate";
	points[1].x = (int)(l.cam_x - l.cam_r * 0.7f);
	points[1].y = (int)l.cam_y;
	points[2].name = "camera arrow";
	points[2].x = (int)(l.cam_x + l.cam_r * 0.7f);
	points[2].y = (int)l.cam_y;
	points[3].name = "camera label";
	points[3].x = (int)l.cam_x;
	points[3].y = (int)(l.cam_y + l.cam_r + 11.0f * l.u);
	points[4].name = "camera knob";
	points[4].x = (int)(l.cam_x + l.cam_r * 0.5f);
	points[4].y = (int)(l.cam_y - l.cam_r * 0.5f);

	I_TouchInit();
	I_TouchSetGameplay(1, 1);
	I_TouchReset();
	ResetEvents();

	/* Idle overlay: no camera pixels, move stick and new buttons still drawn. */
	SDL_SetRenderTarget(ren, tex);
	SDL_SetRenderDrawColor(ren, 12, 34, 56, 255);
	SDL_RenderClear(ren);
	I_TouchRender(ren, w, h);
	SDL_RenderReadPixels(ren, NULL, SDL_PIXELFORMAT_ARGB8888, surf->pixels, surf->pitch);

	for (i = 0; i < 5; i++)
	{
		snprintf(label, sizeof(label), "%dx%d %s is not drawn", w, h, points[i].name);
		Check(PixelAt(surf, points[i].x, points[i].y) == bg, label);
	}
	snprintf(label, sizeof(label), "%dx%d move stick is still drawn", w, h);
	Check(PixelAt(surf, (int)(l.move_x + 0.5f), (int)(l.move_y + 0.5f)) != bg, label);
	snprintf(label, sizeof(label), "%dx%d ability button is drawn", w, h);
	Check(PixelAt(surf, (int)(l.ability_x + l.ability_r * 0.6f), (int)(l.ability_y + l.ability_r * 0.6f)) != bg, label);
	snprintf(label, sizeof(label), "%dx%d toss button is drawn", w, h);
	Check(PixelAt(surf, (int)(l.toss_x + l.small_r * 0.6f), (int)(l.toss_y + l.small_r * 0.6f)) != bg, label);
	snprintf(label, sizeof(label), "%dx%d view button is drawn", w, h);
	Check(PixelAt(surf, (int)(l.view_x + l.small_r * 0.6f), (int)(l.view_y + l.small_r * 0.6f)) != bg, label);

	/* Hold the camera area to the right. It must still stay invisible. */
	StickDown(201, l.cam_x, l.cam_y, l.cam_r, 0.8f, 0.0f, w, h);
	ResetEvents();
	SDL_SetRenderDrawColor(ren, 12, 34, 56, 255);
	SDL_RenderClear(ren);
	I_TouchRender(ren, w, h);
	SDL_RenderReadPixels(ren, NULL, SDL_PIXELFORMAT_ARGB8888, surf->pixels, surf->pitch);

	for (i = 0; i < 5; i++)
	{
		snprintf(label, sizeof(label), "%dx%d held %s is not drawn", w, h, points[i].name);
		Check(PixelAt(surf, points[i].x, points[i].y) == bg, label);
	}

	StickUp(201, l.cam_x, l.cam_y, l.cam_r, 0.8f, 0.0f, w, h);
	ResetEvents();
	I_TouchReset();
	SDL_SetRenderTarget(ren, NULL);

	SDL_FreeSurface(surf);
	SDL_DestroyTexture(tex);
	SDL_DestroyRenderer(ren);
	SDL_DestroyWindow(win);
}

static void SaveShot(const char *name, int w, int h, int active)
{
	i_touch_layout_t l;
	SDL_Surface *surf = NULL;
	SDL_Window *win = NULL;
	SDL_Renderer *ren = NULL;
	SDL_Texture *tex = NULL;
	SDL_Rect ground;
	int i;

	I_TouchGetLayout(w, h, &l);

	win = SDL_CreateWindow("touch-test", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, w, h, SDL_WINDOW_HIDDEN);
	if (!win)
		return;
	ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
	if (!ren)
		return;
	tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, w, h);
	if (!tex)
		return;
	surf = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
	if (!surf)
		return;

	I_TouchInit();
	I_TouchSetGameplay(1, 1);
	I_TouchReset();
	if (active)
	{
		/* Move up-right, camera right, jump, spin, fire, ability, toss
		 * and strafe left pressed; the other buttons stay idle. */
		StickDown(100, l.move_x, l.move_y, l.move_r, 0.55f, -0.55f, w, h);
		StickDown(101, l.cam_x, l.cam_y, l.cam_r, 0.7f, 0.0f, w, h);
		Down(102, l.jump_x, l.jump_y, w, h);
		Down(103, l.spin_x, l.spin_y, w, h);
		Down(104, l.fire_x, l.fire_y, w, h);
		Down(105, l.strafe_l_x, l.strafe_l_y, w, h);
		Down(106, l.ability_x, l.ability_y, w, h);
		Down(107, l.toss_x, l.toss_y, w, h);
	}

	SDL_SetRenderTarget(ren, tex);
	/* Fake game frame: sky, sun, hills, checkered ground. */
	SDL_SetRenderDrawColor(ren, 40, 110, 200, 255);
	SDL_RenderClear(ren);
	SDL_SetRenderDrawColor(ren, 250, 220, 90, 255);
	SDL_Rect sun = { (int)(w * 0.48f), 40, 70, 70 };
	SDL_RenderFillRect(ren, &sun);
	SDL_SetRenderDrawColor(ren, 45, 140, 70, 255);
	SDL_Rect hill = { 0, (int)(h * 0.62f), w, (int)(h * 0.2f) };
	SDL_RenderFillRect(ren, &hill);
	ground.x = 0;
	ground.y = (int)(h * 0.75f);
	ground.w = w;
	ground.h = h - ground.y;
	SDL_SetRenderDrawColor(ren, 130, 85, 40, 255);
	SDL_RenderFillRect(ren, &ground);
	for (i = 0; i < 2; i++)
	{
		SDL_SetRenderDrawColor(ren, 180, 120, 60, 255);
		SDL_Rect tile = { (i * 60) % w, ground.y, 30, 30 };
		SDL_RenderFillRect(ren, &tile);
	}

	I_TouchRender(ren, w, h);

	if (SDL_RenderReadPixels(ren, NULL, SDL_PIXELFORMAT_ARGB8888, surf->pixels, surf->pitch) == 0)
		SDL_SaveBMP(surf, name);

	SDL_FreeSurface(surf);
	SDL_DestroyTexture(tex);
	SDL_DestroyRenderer(ren);
	SDL_DestroyWindow(win);
}

static void PrintLayout(const char *tag, int w, int h)
{
	i_touch_layout_t l;

	I_TouchGetLayout(w, h, &l);
	printf("Layout %s: move=(%.1f,%.1f r=%.1f) cam=(%.1f,%.1f r=%.1f) jump=(%.1f,%.1f) spin=(%.1f,%.1f) fire=(%.1f,%.1f) ability=(%.1f,%.1f) strafe=(%.1f,%.1f)/(%.1f,%.1f) start=(%.1f,%.1f) small=(%.1f,%.1f r=%.1f)\n",
		tag, l.move_x, l.move_y, l.move_r, l.cam_x, l.cam_y, l.cam_r, l.jump_x, l.jump_y,
		l.spin_x, l.spin_y, l.fire_x, l.fire_y, l.ability_x, l.ability_y,
		l.strafe_l_x, l.strafe_l_y, l.strafe_r_x, l.strafe_r_y, l.start_x, l.start_y,
		l.toss_x, l.toss_y, l.small_r);
}

int main(int argc, char **argv)
{
	static const struct { int w, h; const char *tag; } sizes[] = {
		{ 960, 600, "960x600 (480x300 scaled 2x, 16:10)" },
		{ 1298, 600, "1298x600 (iPhone 13 aspect)" },
		{ 800, 600, "800x600 (4:3 limit)" },
		{ 1440, 600, "1440x600 (2.4:1 limit)" }
	};
	size_t i;

	(void)argc;
	(void)argv;

	if (SDL_Init(SDL_INIT_VIDEO) != 0)
	{
		fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
		return 2;
	}

	TestScreenSizes();
	TestPresentRect();
	TestAxisFraction();
	TestDefaultBindings();

	for (i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++)
	{
		printf("Logical size %dx%d\n", sizes[i].w, sizes[i].h);
		CheckLayout(sizes[i].w, sizes[i].h);
		PrintLayout(sizes[i].tag, sizes[i].w, sizes[i].h);
	}

	TestInput(960, 600, 1);
	PrintLayout("960x600 input suite", 960, 600);

	/* Offscreen renders */
	SaveShot("build/touch-test/touch_960_idle.bmp", 960, 600, 0);
	SaveShot("build/touch-test/touch_960_active.bmp", 960, 600, 1);
	SaveShot("build/touch-test/touch_1298_active.bmp", 1298, 600, 1);
	TestCameraAreaHidden(960, 600);
	TestCameraAreaHidden(1298, 600);

	SDL_Quit();
	if (g_failures)
	{
		printf("FAILURES: %d\n", g_failures);
		return 1;
	}
	printf("ALL TESTS PASSED\n");
	return 0;
}
