/*
 * Minimal iOS simulator test for the SRB2 video setup.
 *
 * Uses the same SDL2 version, window flags, logic size and render path as the
 * game, draws four colored quadrants plus a diagonal, and writes UIKit, SDL
 * and Metal view state to Documents/diag.txt so CI can inspect it.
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

static void write_diag(const char *when)
{
	if (!diagfile) {
		return;
	}

	int ww = 0, wh = 0, pw = 0, ph = 0, ow = 0, oh = 0;
	SDL_GetWindowSize(window, &ww, &wh);
	SDL_GetWindowSizeInPixels(window, &pw, &ph);
	SDL_GetRendererOutputSize(renderer, &ow, &oh);

	SDL_DisplayMode dm;
	SDL_zero(dm);
	SDL_GetCurrentDisplayMode(0, &dm);

	SDL_RendererInfo ri;
	SDL_zero(ri);
	SDL_GetRendererInfo(renderer, &ri);

	fprintf(diagfile, "=== %s (frame %lu) ===\n", when, frame_count);
	fprintf(diagfile, "SDL: window %dx%d pixels %dx%d renderer %dx%d display %dx%d flags 0x%x renderer_name %s\n",
		ww, wh, pw, ph, ow, oh, dm.w, dm.h,
		(unsigned)SDL_GetWindowFlags(window), ri.name ? ri.name : "?");

	SDL_SysWMinfo info;
	SDL_VERSION(&info.version);
	if (SDL_GetWindowWMInfo(window, &info) && info.subsystem == SDL_SYSWM_UIKIT) {
		UIWindow *uiwin = info.info.uikit.window;
		UIScreen *screen = [UIScreen mainScreen];
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
		UIInterfaceOrientation sbo = [UIApplication sharedApplication].statusBarOrientation;
#pragma clang diagnostic pop
		fprintf(diagfile, "UIKit: screen bounds %.0fx%.0f scale %.2f nativeScale %.2f statusBarOrientation %ld\n",
			screen.bounds.size.width, screen.bounds.size.height,
			screen.scale, screen.nativeScale, (long)sbo);
		if (uiwin) {
			fprintf(diagfile, "UIKit: uiwindow frame %.0f,%.0f %.0fx%.0f bounds %.0f,%.0f %.0fx%.0f windowScene %s\n",
				uiwin.frame.origin.x, uiwin.frame.origin.y, uiwin.frame.size.width, uiwin.frame.size.height,
				uiwin.bounds.origin.x, uiwin.bounds.origin.y, uiwin.bounds.size.width, uiwin.bounds.size.height,
				uiwin.windowScene ? "yes" : "no");
			if (uiwin.windowScene) {
				if (@available(iOS 16.0, *)) {
					UIWindowSceneGeometry *g = uiwin.windowScene.effectiveGeometry;
					fprintf(diagfile, "UIKit: scene interfaceOrientation %ld coordinateSpace %.0fx%.0f\n",
						(long)g.interfaceOrientation,
						uiwin.windowScene.coordinateSpace.bounds.size.width,
						uiwin.windowScene.coordinateSpace.bounds.size.height);
				} else {
					fprintf(diagfile, "UIKit: scene coordinateSpace %.0fx%.0f\n",
						uiwin.windowScene.coordinateSpace.bounds.size.width,
						uiwin.windowScene.coordinateSpace.bounds.size.height);
				}
			}
			UIView *root = uiwin.rootViewController.view;
			fprintf(diagfile, "UIKit: rootVC %s rootView frame %.0f,%.0f %.0fx%.0f bounds %.0fx%.0f autoresize 0x%x\n",
				uiwin.rootViewController ? object_getClassName(uiwin.rootViewController) : "nil",
				root ? root.frame.origin.x : 0.0, root ? root.frame.origin.y : 0.0,
				root ? root.frame.size.width : 0.0, root ? root.frame.size.height : 0.0,
				root ? root.bounds.size.width : 0.0, root ? root.bounds.size.height : 0.0,
				root ? (unsigned)root.autoresizingMask : 0);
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
	int x, y;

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
}

static void draw_frame(void)
{
	SDL_Rect src = { 0, 0, TEX_W, TEX_H };

	fill_texture();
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
	write_diag("after CreateWindow");

	renderer = SDL_CreateRenderer(window, -1, 0);
	if (!renderer) {
		fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
		return 1;
	}
	SDL_RenderSetLogicalSize(renderer, LOGICAL_W, LOGICAL_H);
	write_diag("after CreateRenderer");

	texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, TEX_W, TEX_H);
	if (!texture) {
		fprintf(stderr, "SDL_CreateTexture failed: %s\n", SDL_GetError());
		return 1;
	}
	write_diag("after CreateTexture");
	I_IOSFitWindowToDisplay(window);
	write_diag("after FitWindow");

	start = SDL_GetTicks();
	for (;;) {
		while (SDL_PollEvent(&event)) {
			if (event.type == SDL_QUIT) {
				write_diag("quit");
				return 0;
			}
			if (event.type == SDL_WINDOWEVENT) {
				if (event.window.event == SDL_WINDOWEVENT_SHOWN ||
				    event.window.event == SDL_WINDOWEVENT_RESIZED ||
				    event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
					I_IOSFitWindowToDisplay(window);
				}
				if (diagfile) {
					fprintf(diagfile, "event: window %u data %d,%d\n", (unsigned)event.window.event, event.window.data1, event.window.data2);
					fflush(diagfile);
				}
			}
		}
		draw_frame();
		if (frame_count == 2 || frame_count == 30 || frame_count == 120 || frame_count == 300 || frame_count % 300 == 0) {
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
