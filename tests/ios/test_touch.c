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
}

/* Check the logical size chosen for real displays. This must match the
 * display aspect ratio and use a 480-pixel height so the game fills the
 * screen and the touch overlay uses the same coordinates as the frame. */
static void TestScreenSizes(void)
{
	int w, h;

	/* iPhone 13: 844x390 points (1170x2532 pixels) in landscape. */
	I_IOSGetLogicalScreenSize(844, 390, &w, &h);
	Check(w == 1040 && h == 480, "iPhone 13 (844x390 points) logical size is 1040x480");
	Check(w / 320 >= 2 && h / 200 >= 2, "iPhone 13 logical size gives at least 2x UI scale");

	I_IOSGetLogicalScreenSize(1170, 2532, &w, &h);
	Check(w == 1040 && h == 480, "iPhone 13 (1170x2532 pixels) logical size is 1040x480");

	I_IOSGetLogicalScreenSize(1920, 1080, &w, &h);
	Check(w == 852 && h == 480, "16:9 display logical size is 852x480");

	I_IOSGetLogicalScreenSize(1024, 768, &w, &h);
	Check(w == 640 && h == 480, "4:3 display logical size is 640x480");

	I_IOSGetLogicalScreenSize(0, 0, &w, &h);
	Check(w == 852 && h == 480, "invalid display size falls back to 852x480");
}

typedef struct
{
	const char *name;
	float x, y, r, hit_r;
} ControlCircle;

/* Check the layout returned by I_TouchGetLayout(): every control must fit on
 * screen and no two touch targets may overlap. */
static void CheckLayout(int w, int h)
{
	i_touch_layout_t l;
	ControlCircle c[7];
	char label[160];
	int i, j;

	I_TouchGetLayout(w, h, &l);
	c[0] = (ControlCircle){ "dpad", l.dpad_x, l.dpad_y, l.dpad_r, l.dpad_hit_r };
	c[1] = (ControlCircle){ "jump", l.jump_x, l.jump_y, l.jump_r, l.jump_hit_r };
	c[2] = (ControlCircle){ "spin", l.spin_x, l.spin_y, l.spin_r, l.spin_hit_r };
	c[3] = (ControlCircle){ "fire", l.fire_x, l.fire_y, l.fire_r, l.fire_hit_r };
	c[4] = (ControlCircle){ "strafe left", l.strafe_l_x, l.strafe_l_y, l.strafe_r, l.strafe_hit_r };
	c[5] = (ControlCircle){ "strafe right", l.strafe_r_x, l.strafe_r_y, l.strafe_r, l.strafe_hit_r };
	c[6] = (ControlCircle){ "start", l.start_x, l.start_y, l.start_r, l.start_hit_r };

	for (i = 0; i < 7; i++)
	{
		int inside = c[i].x - c[i].r >= 0.0f && c[i].x + c[i].r <= (float)w
			&& c[i].y - c[i].r >= 0.0f && c[i].y + c[i].r <= (float)h
			&& c[i].x - c[i].hit_r >= 0.0f && c[i].x + c[i].hit_r <= (float)w
			&& c[i].y - c[i].hit_r >= 0.0f && c[i].y + c[i].hit_r <= (float)h;

		snprintf(label, sizeof(label), "%dx%d %s drawn and hit area inside screen", w, h, c[i].name);
		Check(inside, label);
	}

	for (i = 0; i < 7; i++)
	{
		for (j = i + 1; j < 7; j++)
		{
			float dx = c[i].x - c[j].x;
			float dy = c[i].y - c[j].y;
			float sum = c[i].hit_r + c[j].hit_r;

			snprintf(label, sizeof(label), "%dx%d %s and %s hit areas do not overlap", w, h, c[i].name, c[j].name);
			Check(dx * dx + dy * dy >= sum * sum, label);
		}
	}
}

static void TestInput(int w, int h, int full)
{
	i_touch_layout_t l;

	I_TouchGetLayout(w, h, &l);
	CheckLayout(w, h);

	I_TouchInit();
	I_TouchReset();
	ResetEvents();

	/* D-pad: up, then slide to right, then to down-right, then release. */
	Down(1, l.dpad_x, l.dpad_y - 50.0f, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keydown, KEY_UPARROW), "dpad up -> keydown UP");
	ResetEvents();
	Motion(1, l.dpad_x + 50.0f, l.dpad_y, w, h);
	Check(g_nevents == 2 && HasEvent(ev_keyup, KEY_UPARROW) && HasEvent(ev_keydown, KEY_RIGHTARROW),
		"dpad slide up->right -> keyup UP + keydown RIGHT");
	ResetEvents();
	Motion(1, l.dpad_x + 40.0f, l.dpad_y + 40.0f, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keydown, KEY_DOWNARROW),
		"dpad slide right->down-right -> keydown DOWN only (RIGHT stays held)");
	Check(!HasEvent(ev_keyup, KEY_RIGHTARROW), "dpad diagonal keeps RIGHT held");
	ResetEvents();
	Up(1, l.dpad_x + 40.0f, l.dpad_y + 40.0f, w, h);
	Check(g_nevents == 2 && HasEvent(ev_keyup, KEY_RIGHTARROW) && HasEvent(ev_keyup, KEY_DOWNARROW),
		"dpad release -> keyup RIGHT + DOWN");
	Check(!HasEvent(ev_keyup, KEY_UPARROW), "dpad release does not re-release UP");

	/* D-pad dead zone */
	ResetEvents();
	Down(1, l.dpad_x + 2.0f, l.dpad_y + 2.0f, w, h);
	Check(g_nevents == 0, "dpad center dead zone emits nothing");
	Up(1, l.dpad_x, l.dpad_y, w, h);
	Check(g_nevents == 0, "dpad dead zone release emits nothing");

	/* Jump */
	ResetEvents();
	Down(2, l.jump_x, l.jump_y, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keydown, KEY_JOY1 + 0), "jump button -> keydown JOY1+0");
	Check(g_events[0].repeated == false, "jump keydown is not repeated");
	ResetEvents();
	Up(2, l.jump_x, l.jump_y, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keyup, KEY_JOY1 + 0), "jump release -> keyup JOY1+0");

	/* Spin */
	ResetEvents();
	Down(3, l.spin_x, l.spin_y, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keydown, KEY_JOY1 + 2), "spin button -> keydown JOY1+2");
	ResetEvents();
	Up(3, l.spin_x, l.spin_y, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keyup, KEY_JOY1 + 2), "spin release -> keyup JOY1+2");

	/* Fire */
	ResetEvents();
	Down(9, l.fire_x, l.fire_y, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keydown, KEY_RCTRL), "fire button -> keydown RCTRL");
	ResetEvents();
	Up(9, l.fire_x, l.fire_y, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keyup, KEY_RCTRL), "fire release -> keyup RCTRL");

	/* Strafe left */
	ResetEvents();
	Down(10, l.strafe_l_x, l.strafe_l_y, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keydown, 'q'), "strafe left button -> keydown Q");
	ResetEvents();
	Up(10, l.strafe_l_x, l.strafe_l_y, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keyup, 'q'), "strafe left release -> keyup Q");

	/* Strafe right */
	ResetEvents();
	Down(11, l.strafe_r_x, l.strafe_r_y, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keydown, 'e'), "strafe right button -> keydown E");
	ResetEvents();
	Up(11, l.strafe_r_x, l.strafe_r_y, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keyup, 'e'), "strafe right release -> keyup E");

	/* Start */
	ResetEvents();
	Down(4, l.start_x, l.start_y, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keydown, KEY_ESCAPE), "start button -> keydown ESCAPE");
	ResetEvents();
	Up(4, l.start_x, l.start_y, w, h);
	Check(g_nevents == 1 && HasEvent(ev_keyup, KEY_ESCAPE), "start release -> keyup ESCAPE");

	/* Outside any control */
	ResetEvents();
	Down(5, (float)w * 0.45f, (float)h * 0.4f, w, h);
	Up(5, (float)w * 0.45f, (float)h * 0.4f, w, h);
	Check(g_nevents == 0, "touch outside controls emits nothing");

	/* Multi-touch only when full suite is requested */
	if (full)
	{
		/* Two fingers on the same button: only the first owns it. */
		ResetEvents();
		Down(2, l.jump_x, l.jump_y, w, h);
		ResetEvents();
		Down(3, l.jump_x + 4.0f, l.jump_y, w, h);
		Check(g_nevents == 0, "second finger on held jump button is ignored");
		Up(2, l.jump_x, l.jump_y, w, h);
		Check(g_nevents == 1 && HasEvent(ev_keyup, KEY_JOY1 + 0), "release owner finger releases jump");
		ResetEvents();
		Up(3, l.jump_x + 4.0f, l.jump_y, w, h);
		Check(g_nevents == 0, "release ignored finger emits nothing");

		/* D-pad + jump held at the same time. */
		ResetEvents();
		Down(4, l.dpad_x, l.dpad_y - 50.0f, w, h);
		Down(5, l.jump_x, l.jump_y, w, h);
		Check(HasEvent(ev_keydown, KEY_UPARROW) && HasEvent(ev_keydown, KEY_JOY1 + 0), "dpad + jump multi-touch");
		ResetEvents();
		Motion(4, l.dpad_x + 50.0f, l.dpad_y, w, h);
		Check(HasEvent(ev_keyup, KEY_UPARROW) && HasEvent(ev_keydown, KEY_RIGHTARROW), "dpad slides while jump held");
		Check(!HasEvent(ev_keyup, KEY_JOY1 + 0), "dpad slide does not release jump");
		ResetEvents();
		Up(5, l.jump_x, l.jump_y, w, h);
		Check(g_nevents == 1 && HasEvent(ev_keyup, KEY_JOY1 + 0), "releasing jump keeps dpad held");
		ResetEvents();
		Up(4, l.dpad_x + 50.0f, l.dpad_y, w, h);
		Check(g_nevents == 1 && HasEvent(ev_keyup, KEY_RIGHTARROW), "releasing dpad after jump");

		/* Move forward, strafe left, and fire at the same time. */
		ResetEvents();
		Down(12, l.dpad_x, l.dpad_y - 50.0f, w, h);
		Down(13, l.strafe_l_x, l.strafe_l_y, w, h);
		Down(14, l.fire_x, l.fire_y, w, h);
		Check(g_nevents == 3 && HasEvent(ev_keydown, KEY_UPARROW) && HasEvent(ev_keydown, 'q') && HasEvent(ev_keydown, KEY_RCTRL),
			"dpad + strafe left + fire multi-touch");
		ResetEvents();
		Up(14, l.fire_x, l.fire_y, w, h);
		Check(g_nevents == 1 && HasEvent(ev_keyup, KEY_RCTRL), "releasing fire keeps move and strafe held");
		ResetEvents();
		Up(13, l.strafe_l_x, l.strafe_l_y, w, h);
		Up(12, l.dpad_x, l.dpad_y - 50.0f, w, h);
		Check(g_nevents == 2 && HasEvent(ev_keyup, 'q') && HasEvent(ev_keyup, KEY_UPARROW),
			"releasing strafe left and dpad");

		/* Focus loss reset releases every held key exactly once. */
		ResetEvents();
		Down(6, l.dpad_x - 50.0f, l.dpad_y, w, h);
		Down(7, l.spin_x, l.spin_y, w, h);
		Down(8, l.start_x, l.start_y, w, h);
		Down(15, l.fire_x, l.fire_y, w, h);
		Down(16, l.strafe_r_x, l.strafe_r_y, w, h);
		Check(HasEvent(ev_keydown, KEY_LEFTARROW) && HasEvent(ev_keydown, KEY_JOY1 + 2) && HasEvent(ev_keydown, KEY_RCTRL)
			&& HasEvent(ev_keydown, 'e') && HasEvent(ev_keydown, KEY_ESCAPE),
			"five simultaneous touches");
		ResetEvents();
		I_TouchReset();
		Check(g_nevents == 5 && HasEvent(ev_keyup, KEY_LEFTARROW) && HasEvent(ev_keyup, KEY_JOY1 + 2) && HasEvent(ev_keyup, KEY_RCTRL)
			&& HasEvent(ev_keyup, 'e') && HasEvent(ev_keyup, KEY_ESCAPE),
			"I_TouchReset releases all held keys");
		ResetEvents();
		I_TouchReset();
		Check(g_nevents == 0, "second I_TouchReset emits nothing");
		ResetEvents();
		Up(6, l.dpad_x - 50.0f, l.dpad_y, w, h);
		Up(7, l.spin_x, l.spin_y, w, h);
		Up(8, l.start_x, l.start_y, w, h);
		Up(15, l.fire_x, l.fire_y, w, h);
		Up(16, l.strafe_r_x, l.strafe_r_y, w, h);
		Check(g_nevents == 0, "finger-up after reset emits nothing");
	}
}

static void SaveShot(const char *name, int w, int h, int w_pressed, int h_pressed)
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
	I_TouchReset();
	if (w_pressed)
	{
		/* D-pad up-right, jump, fire, strafe left, start pressed; spin idle. */
		Down(100, l.dpad_x + 36.0f, l.dpad_y - 36.0f, w, h);
		Down(101, l.jump_x, l.jump_y, w, h);
		Down(102, l.start_x, l.start_y, w, h);
		Down(103, l.fire_x, l.fire_y, w, h);
		Down(104, l.strafe_l_x, l.strafe_l_y, w, h);
	}
	else if (h_pressed)
	{
		/* D-pad left, spin, fire, strafe right pressed. */
		Down(110, l.dpad_x - 46.0f, l.dpad_y, w, h);
		Down(111, l.spin_x, l.spin_y, w, h);
		Down(112, l.fire_x, l.fire_y, w, h);
		Down(113, l.strafe_r_x, l.strafe_r_y, w, h);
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
	printf("Layout %s: dpad=(%.1f,%.1f) jump=(%.1f,%.1f) spin=(%.1f,%.1f) fire=(%.1f,%.1f) strafe=(%.1f,%.1f)/(%.1f,%.1f) start=(%.1f,%.1f)\n",
		tag, l.dpad_x, l.dpad_y, l.jump_x, l.jump_y, l.spin_x, l.spin_y, l.fire_x, l.fire_y,
		l.strafe_l_x, l.strafe_l_y, l.strafe_r_x, l.strafe_r_y, l.start_x, l.start_y);
}

int main(int argc, char **argv)
{
	int w = 1040, h = 480;

	(void)argc;
	(void)argv;

	if (SDL_Init(SDL_INIT_VIDEO) != 0)
	{
		fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
		return 2;
	}

	printf("Logical size %dx%d\n", w, h);
	TestScreenSizes();
	TestDefaultBindings();

	TestInput(w, h, 1);
	PrintLayout("1040x480", w, h);

	/* 640x480 (4:3 iPad) */
	TestInput(640, 480, 1);
	PrintLayout("640x480", 640, 480);

	/* 852x480 (16:9 iPhone) */
	TestInput(852, 480, 1);

	/* Offscreen renders */
	SaveShot("build/touch-test/touch_1040_idle.bmp", 1040, 480, 0, 0);
	SaveShot("build/touch-test/touch_1040_active.bmp", 1040, 480, 1, 0);
	SaveShot("build/touch-test/touch_640_active.bmp", 640, 480, 1, 0);
	SaveShot("build/touch-test/touch_640_bactive.bmp", 640, 480, 0, 1);

	SDL_Quit();
	if (g_failures)
	{
		printf("FAILURES: %d\n", g_failures);
		return 1;
	}
	printf("ALL TESTS PASSED\n");
	return 0;
}
