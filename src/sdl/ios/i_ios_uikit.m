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
///
/// UIKit owns the UIWindow frame and its orientation. This helper never
/// changes the UIWindow frame and never asks for orientation changes. It only
/// makes sure the SDL view uses the size of the UIWindow that holds it.

#import <UIKit/UIKit.h>
#import <objc/runtime.h>

#include "SDL.h"
#include "SDL_syswm.h"
#include "i_ios_uikit.h"

static void (*I_IOSOriginalSetFrame)(id, SEL, CGRect) = NULL;

/* SDL sets the view frame from its own idea of the window size. That idea can
 * be stale while UIKit rotates the window. Keep the size equal to the bounds
 * of the window that owns the view. Keep the origin so that SDL's on-screen
 * keyboard offset still works. */
static void I_IOSSetViewFrame(id self, SEL _cmd, CGRect frame)
{
	UIView *view = (UIView *)self;
	UIWindow *window = view.window;

	if (window != nil)
	{
		CGSize size = window.bounds.size;

		if (size.width > 0.0 && size.height > 0.0)
			frame.size = size;
	}

	I_IOSOriginalSetFrame(self, _cmd, frame);
}

static void I_IOSInstallViewFrameHook(void)
{
	static BOOL installed = NO;
	Class viewClass;
	Method method;

	if (installed)
		return;
	installed = YES;

	viewClass = objc_getClass("SDL_uikitview");
	if (viewClass == Nil)
		return;

	method = class_getInstanceMethod([UIView class], @selector(setFrame:));
	if (method == NULL)
		return;

	I_IOSOriginalSetFrame = (void (*)(id, SEL, CGRect))method_getImplementation(method);
	class_addMethod(viewClass, @selector(setFrame:), (IMP)I_IOSSetViewFrame, method_getTypeEncoding(method));
}

void I_IOSFitWindowToDisplay(SDL_Window *sdlwindow)
{
	@autoreleasepool
	{
		SDL_SysWMinfo info;
		UIWindow *uiwindow;
		UIView *root;
		CGRect windowBounds;

		I_IOSInstallViewFrameHook();

		if (sdlwindow == NULL)
			return;

		SDL_VERSION(&info.version);
		if (!SDL_GetWindowWMInfo(sdlwindow, &info) || info.subsystem != SDL_SYSWM_UIKIT)
			return;

		uiwindow = info.info.uikit.window;
		if (uiwindow == nil)
			return;

		windowBounds = uiwindow.bounds;
		if (windowBounds.size.width <= 0.0 || windowBounds.size.height <= 0.0)
			return;

		root = uiwindow.rootViewController.view;
		if (root != nil && !CGSizeEqualToSize(root.bounds.size, windowBounds.size))
		{
			CGRect frame = root.frame;
			frame.size = windowBounds.size;
			root.frame = frame;
			[root setNeedsLayout];
			[root layoutIfNeeded];
		}

		[uiwindow setNeedsLayout];
		[uiwindow layoutIfNeeded];
	}
}
