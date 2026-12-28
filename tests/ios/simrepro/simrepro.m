/*
 * Minimal iOS simulator test for the SRB2 video setup.
 *
 * Uses the same SDL2 version, patch, window flags, logic size, render path
 * and UIKit helper as the game, draws four colored quadrants plus a
 * diagonal, and writes UIKit, SDL and Metal view state to Documents/diag.txt
 * so CI can inspect it.
 */
#import <UIKit/UIKit.h>
#import <QuartzCore/QuartzCore.h>
#import <objc/runtime.h>
#include "SDL.h"
#include "SDL_syswm.h"
#include "i_ios_uikit.h"
#include <stdio.h>
#include <string.h>

#define LOGICAL_W 1040
#define LOGICAL_H 480
#define TEX_W 1040
#define TEX_H 480

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;
static SDL_Texture *texture = NULL;
static FILE *diagfile = NULL;
static unsigned long frame_count = 0;
static int last_out_w = 0;
static int last_out_h = 0;

static void check_renderer_output(void)
{
	int out_w = 0, out_h = 0;

	if (renderer == NULL) {
		return;
	}
	if (SDL_GetRendererOutputSize(renderer, &out_w, &out_h) != 0 || out_w <= 0 || out_h <= 0) {
		return;
	}
	if (out_w == last_out_w && out_h == last_out_h) {
		return;
	}
	last_out_w = out_w;
	last_out_h = out_h;
	if (diagfile) {
		fprintf(diagfile, "check_renderer_output: output changed to %dx%d, resetting logical size %dx%d\n",
			out_w, out_h, TEX_W, TEX_H);
		fflush(diagfile);
	}
	SDL_RenderSetLogicalSize(renderer, TEX_W, TEX_H);
}

static void write_diag(const char *when)
{
	if (!diagfile) {
		return;
	}

	int ww = 0, wh = 0, pw = 0, ph = 0, ow = 0, oh = 0;
	int lw = 0, lh = 0;
	SDL_Rect vp = {0, 0, 0, 0};
	float sx = 0.0f, sy = 0.0f;
	SDL_GetWindowSize(window, &ww, &wh);
	SDL_GetWindowSizeInPixels(window, &pw, &ph);
	SDL_GetRendererOutputSize(renderer, &ow, &oh);
	SDL_RenderGetLogicalSize(renderer, &lw, &lh);
	SDL_RenderGetViewport(renderer, &vp);
	SDL_RenderGetScale(renderer, &sx, &sy);

	SDL_DisplayMode dm;
	SDL_zero(dm);
	SDL_GetCurrentDisplayMode(0, &dm);
	SDL_DisplayMode ddm;
	SDL_zero(ddm);
	SDL_GetDesktopDisplayMode(0, &ddm);
	SDL_Rect db = {0, 0, 0, 0};
	SDL_GetDisplayBounds(0, &db);

	SDL_RendererInfo ri;
	SDL_zero(ri);
	SDL_GetRendererInfo(renderer, &ri);

	fprintf(diagfile, "=== %s (frame %lu) ===\n", when, frame_count);
	fprintf(diagfile, "SDL: window %dx%d pixels %dx%d renderer %dx%d display %dx%d desktop %dx%d bounds %dx%d flags 0x%x renderer_name %s\n",
		ww, wh, pw, ph, ow, oh, dm.w, dm.h, ddm.w, ddm.h, db.w, db.h,
		(unsigned)SDL_GetWindowFlags(window), ri.name ? ri.name : "?");
	fprintf(diagfile, "SDL: logical %dx%d viewport %d,%d %dx%d scale %.5f,%.5f\n",
		lw, lh, vp.x, vp.y, vp.w, vp.h, sx, sy);

	SDL_SysWMinfo info;
	SDL_VERSION(&info.version);
	if (SDL_GetWindowWMInfo(window, &info) && info.subsystem == SDL_SYSWM_UIKIT) {
		UIWindow *uiwin = info.info.uikit.window;
		UIScreen *screen = [UIScreen mainScreen];
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
		UIInterfaceOrientation sbo = [UIApplication sharedApplication].statusBarOrientation;
#pragma clang diagnostic pop
		fprintf(diagfile, "UIKit: screen bounds %.0fx%.0f nativeBounds %.0fx%.0f scale %.2f nativeScale %.2f statusBarOrientation %ld\n",
			screen.bounds.size.width, screen.bounds.size.height,
			screen.nativeBounds.size.width, screen.nativeBounds.size.height,
			screen.scale, screen.nativeScale, (long)sbo);
		fprintf(diagfile, "UIKit: connectedScenes %lu\n",
			(unsigned long)[[UIApplication sharedApplication].connectedScenes count]);
		fprintf(diagfile, "UIKit: app delegate %s\n",
			[UIApplication sharedApplication].delegate ? object_getClassName([UIApplication sharedApplication].delegate) : "nil");
		if (uiwin) {
			fprintf(diagfile, "UIKit: uiwindow class %s frame %.0f,%.0f %.0fx%.0f bounds %.0f,%.0f %.0fx%.0f center %.0f,%.0f windowScene %s windowLevel %.0f hidden %d key %d\n",
				object_getClassName(uiwin),
				uiwin.frame.origin.x, uiwin.frame.origin.y, uiwin.frame.size.width, uiwin.frame.size.height,
				uiwin.bounds.origin.x, uiwin.bounds.origin.y, uiwin.bounds.size.width, uiwin.bounds.size.height,
				uiwin.center.x, uiwin.center.y,
				uiwin.windowScene ? "yes" : "no", (double)uiwin.windowLevel,
				(int)uiwin.hidden, (int)uiwin.isKeyWindow);
			if (uiwin.windowScene) {
				if (@available(iOS 16.0, *)) {
					UIWindowSceneGeometry *g = uiwin.windowScene.effectiveGeometry;
					fprintf(diagfile, "UIKit: scene interfaceOrientation %ld coordinateSpace %.0fx%.0f effectiveBounds %.0fx%.0f\n",
						(long)g.interfaceOrientation,
						uiwin.windowScene.coordinateSpace.bounds.size.width,
						uiwin.windowScene.coordinateSpace.bounds.size.height,
						g.coordinateSpace.bounds.size.width,
						g.coordinateSpace.bounds.size.height);
				} else {
					fprintf(diagfile, "UIKit: scene coordinateSpace %.0fx%.0f\n",
						uiwin.windowScene.coordinateSpace.bounds.size.width,
						uiwin.windowScene.coordinateSpace.bounds.size.height);
				}
			}
			UIView *root = uiwin.rootViewController.view;
			fprintf(diagfile, "UIKit: rootVC %s rootView %s frame %.0f,%.0f %.0fx%.0f bounds %.0f,%.0f %.0fx%.0f center %.0f,%.0f autoresize 0x%x\n",
				uiwin.rootViewController ? object_getClassName(uiwin.rootViewController) : "nil",
				root ? object_getClassName(root) : "nil",
				root ? root.frame.origin.x : 0.0, root ? root.frame.origin.y : 0.0,
				root ? root.frame.size.width : 0.0, root ? root.frame.size.height : 0.0,
				root ? root.bounds.origin.x : 0.0, root ? root.bounds.origin.y : 0.0,
				root ? root.bounds.size.width : 0.0, root ? root.bounds.size.height : 0.0,
				root ? root.center.x : 0.0, root ? root.center.y : 0.0,
				root ? (unsigned)root.autoresizingMask : 0);
			if (root != nil) {
				CALayer *rlayer = root.layer;
				fprintf(diagfile, "UIKit: root layer %s bounds %.0fx%.0f position %.0f,%.0f anchor %.2f,%.2f contentsScale %.2f\n",
					object_getClassName(rlayer),
					rlayer.bounds.size.width, rlayer.bounds.size.height,
					rlayer.position.x, rlayer.position.y,
					rlayer.anchorPoint.x, rlayer.anchorPoint.y, rlayer.contentsScale);
				if ([rlayer isKindOfClass:[CAMetalLayer class]]) {
					CAMetalLayer *layer = (CAMetalLayer *)rlayer;
					fprintf(diagfile, "UIKit: root metal layer drawableSize %.0fx%.0f contentsScale %.2f bounds %.0fx%.0f\n",
						layer.drawableSize.width, layer.drawableSize.height,
						layer.contentsScale, layer.bounds.size.width, layer.bounds.size.height);
				}
			}
			for (UIView *sub in root.subviews) {
				fprintf(diagfile, "UIKit: subview %s tag %ld frame %.0f,%.0f %.0fx%.0f bounds %.0fx%.0f autoresize 0x%x\n",
					object_getClassName(sub), (long)sub.tag,
					sub.frame.origin.x, sub.frame.origin.y, sub.frame.size.width, sub.frame.size.height,
					sub.bounds.size.width, sub.bounds.size.height, (unsigned)sub.autoresizingMask);
				if ([sub.layer isKindOfClass:[CAMetalLayer class]]) {
					CAMetalLayer *layer = (CAMetalLayer *)sub.layer;
					fprintf(diagfile, "UIKit: metal layer drawableSize %.0fx%.0f contentsScale %.2f bounds %.0fx%.0f\n",
						layer.drawableSize.width, layer.drawableSize.height,
						layer.contentsScale, layer.bounds.size.width, layer.bounds.size.height);
				}
			}
		}
	} else {
		fprintf(diagfile, "UIKit: WMInfo unavailable\n");
	}
	fflush(diagfile);
}

static void fill_texture(void)
{
	static Uint16 pixels[TEX_W * TEX_H];
	const Uint16 red = 0xF800;
	const Uint16 green = 0x07E0;
	const Uint16 blue = 0x001F;
	const Uint16 yellow = 0xFFE0;
	const Uint16 white = 0xFFFF;
	static int filled = 0;
	int x, y;

	if (filled) {
		return;
	}
	for (y = 0; y < TEX_H; y++) {
		for (x = 0; x < TEX_W; x++) {
			Uint16 color;
			if (x < TEX_W / 2 && y < TEX_H / 2) color = red;
			else if (x >= TEX_W / 2 && y < TEX_H / 2) color = green;
			else if (x < TEX_W / 2) color = blue;
			else color = yellow;
			/* white border and diagonals */
			if (x < 6 || y < 6 || x >= TEX_W - 6 || y >= TEX_H - 6)
				color = white;
			if (abs(x - (y * TEX_W) / TEX_H) < 5 || abs((TEX_W - 1 - x) - (y * TEX_W) / TEX_H) < 5)
				color = white;
			pixels[y * TEX_W + x] = color;
		}
	}
	SDL_UpdateTexture(texture, NULL, pixels, TEX_W * sizeof(Uint16));
	filled = 1;
}

static void draw_frame(void)
{
	SDL_Rect src = { 0, 0, TEX_W, TEX_H };

	fill_texture();
	check_renderer_output();
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
	SDL_RenderClear(renderer);
	SDL_RenderCopy(renderer, texture, &src, NULL);
	SDL_RenderPresent(renderer);
	frame_count++;
}

int main(int argc, char *argv[])
{
	SDL_Event event;
	Uint32 start;
	char diagpath[1024];
	const char *home;
	NSString *docs;
	(void)argc;
	(void)argv;

	@autoreleasepool {
		docs = [NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES) firstObject];
		if (docs != nil) {
			snprintf(diagpath, sizeof(diagpath), "%s/diag.txt", docs.UTF8String);
			diagfile = fopen(diagpath, "w");
		}
	}
	if (!diagfile) {
		home = getenv("HOME");
		if (home) {
			snprintf(diagpath, sizeof(diagpath), "%s/Documents/diag.txt", home);
			diagfile = fopen(diagpath, "w");
		}
	}
	fprintf(stderr, "simrepro starting\n");

	SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
	SDL_SetHint(SDL_HINT_IOS_HIDE_HOME_INDICATOR, "1");
	SDL_SetHint(SDL_HINT_VIDEO_HIGHDPI_DISABLED, "0");

	if (SDL_Init(SDL_INIT_VIDEO) < 0) {
		fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
		return 1;
	}
	write_diag("after SDL_Init");

	window = SDL_CreateWindow("SimRepro", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		LOGICAL_W, LOGICAL_H, SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_ALLOW_HIGHDPI);
	if (!window) {
		fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
		return 1;
	}
	I_IOSFitWindowToDisplay(window);
	write_diag("after CreateWindow");

	renderer = SDL_CreateRenderer(window, -1, 0);
	if (!renderer) {
		fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
		return 1;
	}
	SDL_RenderSetLogicalSize(renderer, LOGICAL_W, LOGICAL_H);
	I_IOSFitWindowToDisplay(window);
	write_diag("after CreateRenderer");

	texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, TEX_W, TEX_H);
	if (!texture) {
		fprintf(stderr, "SDL_CreateTexture failed: %s\n", SDL_GetError());
		return 1;
	}
	I_IOSFitWindowToDisplay(window);
	write_diag("after CreateTexture");

	start = SDL_GetTicks();
	for (;;) {
		while (SDL_PollEvent(&event)) {
			if (event.type == SDL_QUIT) {
				write_diag("quit");
				return 0;
			}
			if (event.type == SDL_WINDOWEVENT) {
				if (diagfile) {
					fprintf(diagfile, "event: window %u data %d,%d\n", (unsigned)event.window.event, event.window.data1, event.window.data2);
					fflush(diagfile);
				}
				if (event.window.event == SDL_WINDOWEVENT_SHOWN ||
					event.window.event == SDL_WINDOWEVENT_RESIZED ||
					event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
					I_IOSFitWindowToDisplay(window);
				}
			}
			if (event.type == SDL_APP_WILLENTERFOREGROUND || event.type == SDL_APP_DIDENTERFOREGROUND) {
				I_IOSFitWindowToDisplay(window);
			}
		}
		draw_frame();
		if (frame_count == 2 || frame_count == 10 || frame_count == 30 || frame_count == 120 || frame_count == 300 || frame_count % 300 == 0) {
			write_diag("frame");
		}
		if (SDL_GetTicks() - start > 90000) {
			write_diag("timeout");
			break;
		}
		SDL_Delay(16);
	}
	return 0;
}
