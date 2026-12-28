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
/// \brief iOS UIKit window fitting helper.
///
/// UIKit owns the UIWindow frame and its orientation. This helper never asks
/// for orientation changes. It makes sure the SDL window and view fill the
/// display in the app's landscape orientation. A window that SDL created
/// before UIKit finished turning to landscape can stay portrait-sized on iOS
/// 26 otherwise, which leaves the game in only part of the screen.

#import <UIKit/UIKit.h>
#import <objc/runtime.h>

#include <math.h>
#include <stdio.h>

#include "SDL.h"
#include "SDL_syswm.h"
#include "i_ios.h"
#include "i_ios_uikit.h"

static void (*I_IOSOriginalSetFrame)(id, SEL, CGRect) = NULL;
static void (*I_IOSOriginalWindowLayoutSubviews)(id, SEL) = NULL;

static void I_IOSAddDisplaySize(CGSize size, CGFloat *longest, CGFloat *shortest)
{
	if (size.width <= 0.0 || size.height <= 0.0)
		return;

	*longest = MAX(*longest, MAX(size.width, size.height));
	*shortest = MIN(*shortest, MIN(size.width, size.height));
}

/* Full display size in the app's landscape orientation (long side x short
 * side). Reading the size from several UIKit sources avoids a stale portrait
 * value while the interface is still turning. */
static CGSize I_IOSDisplayLandscapeSize(UIWindow *window)
{
	CGFloat longest = 0.0;
	CGFloat shortest = CGFLOAT_MAX;

	if (window.screen != nil)
		I_IOSAddDisplaySize(window.screen.bounds.size, &longest, &shortest);
	if (window.windowScene != nil && window.windowScene.screen != nil)
		I_IOSAddDisplaySize(window.windowScene.screen.bounds.size, &longest, &shortest);
	I_IOSAddDisplaySize([UIScreen mainScreen].bounds.size, &longest, &shortest);

	if (longest <= 0.0 || shortest == CGFLOAT_MAX)
		return CGSizeZero;

	return CGSizeMake(longest, shortest);
}

/* On iPhone every app window fills the display. On iPad a window can be
 * smaller (Split View), so keep smaller windows as they are. */
static BOOL I_IOSWindowUsesFullDisplay(UIWindow *window)
{
	CGSize bounds, display;

	if (window == nil)
		return NO;

	if ([UIDevice currentDevice].userInterfaceIdiom == UIUserInterfaceIdiomPhone)
		return YES;

	bounds = window.bounds.size;
	display = I_IOSDisplayLandscapeSize(window);
	if (bounds.width <= 0.0 || bounds.height <= 0.0
		|| display.width <= 0.0 || display.height <= 0.0)
		return NO;

	return fabs(MIN(bounds.width, bounds.height) - display.height) < 1.0
		&& fabs(MAX(bounds.width, bounds.height) - display.width) < 1.0;
}

static CGSize I_IOSTargetViewSize(UIWindow *window)
{
	if (I_IOSWindowUsesFullDisplay(window))
	{
		CGSize display = I_IOSDisplayLandscapeSize(window);
		if (display.width > 0.0 && display.height > 0.0)
			return display;
	}

	return window.bounds.size;
}

/* Make a full-screen window cover the display in landscape, even if UIKit
 * still holds the portrait size from launch. Other windows are left alone. */
static void I_IOSApplyWindowFrame(UIWindow *window)
{
	CGSize target;
	CGRect frame;

	if (!I_IOSWindowUsesFullDisplay(window))
		return;

	target = I_IOSDisplayLandscapeSize(window);
	if (target.width <= 0.0 || target.height <= 0.0)
		return;

	if (window.bounds.size.width == target.width && window.bounds.size.height == target.height)
		return;

	frame = CGRectMake(0.0, 0.0, target.width, target.height);
	window.frame = frame;
}

/* SDL sets the view frame from its own idea of the window size. That idea can
 * be stale while UIKit rotates the window. Keep the size equal to the full
 * landscape display size for a full-screen window. Keep the origin so that
 * SDL's on-screen keyboard offset still works. */
static void I_IOSSetViewFrame(id self, SEL _cmd, CGRect frame)
{
	UIView *view = (UIView *)self;
	UIWindow *window = view.window;

	if (window != nil)
	{
		CGSize size = I_IOSTargetViewSize(window);

		if (size.width > 0.0 && size.height > 0.0)
			frame.size = size;
	}

	I_IOSOriginalSetFrame(self, _cmd, frame);
}

/* UIKit calls layoutSubviews when the window joins a scene, when the scene
 * turns, and when the app returns to the foreground. Re-assert the landscape
 * frame before SDL lays out the view. */
static void I_IOSWindowLayoutSubviews(id self, SEL _cmd)
{
	I_IOSApplyWindowFrame((UIWindow *)self);
	I_IOSOriginalWindowLayoutSubviews(self, _cmd);
}

static void I_IOSInstallHooks(void)
{
	static BOOL installed = NO;
	Class viewClass, windowClass;
	Method method;

	if (installed)
		return;
	installed = YES;

	viewClass = objc_getClass("SDL_uikitview");
	if (viewClass != Nil)
	{
		method = class_getInstanceMethod([UIView class], @selector(setFrame:));
		if (method != NULL)
		{
			I_IOSOriginalSetFrame = (void (*)(id, SEL, CGRect))method_getImplementation(method);
			class_addMethod(viewClass, @selector(setFrame:), (IMP)I_IOSSetViewFrame, method_getTypeEncoding(method));
		}
	}

	windowClass = objc_getClass("SDL_uikitwindow");
	if (windowClass != Nil)
	{
		method = class_getInstanceMethod(windowClass, @selector(layoutSubviews));
		if (method != NULL)
		{
			I_IOSOriginalWindowLayoutSubviews = (void (*)(id, SEL))method_getImplementation(method);
			class_replaceMethod(windowClass, @selector(layoutSubviews), (IMP)I_IOSWindowLayoutSubviews, method_getTypeEncoding(method));
		}
	}
}

/* Documents is the app folder that the Files app and Finder show. */
const char *I_IOSGetDocumentsDir(void)
{
	static char documentsdir[1024];
	static BOOL ready = NO;

	if (!ready)
	{
		@autoreleasepool
		{
			NSArray<NSString *> *paths = NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES);
			NSString *documents = (paths.count > 0) ? paths[0] : nil;

			documentsdir[0] = '\0';
			if (documents != nil
				&& ![documents getFileSystemRepresentation:documentsdir maxLength:sizeof(documentsdir)])
				documentsdir[0] = '\0';
		}
		ready = YES;
	}

	return (documentsdir[0] != '\0') ? documentsdir : NULL;
}

const char *I_IOSGetAddonsDir(void)
{
	static char addonsdir[1024];
	static BOOL ready = NO;

	if (!ready)
	{
		const char *documents = I_IOSGetDocumentsDir();

		addonsdir[0] = '\0';
		if (documents != NULL)
			snprintf(addonsdir, sizeof(addonsdir), "%s/addons", documents);
		ready = YES;
	}

	return (addonsdir[0] != '\0') ? addonsdir : NULL;
}

void I_IOSFitWindowToDisplay(SDL_Window *sdlwindow)
{
	@autoreleasepool
	{
		SDL_SysWMinfo info;
		UIWindow *uiwindow;
		UIView *root;
		CGSize target;

		I_IOSInstallHooks();

		if (sdlwindow == NULL)
			return;

		SDL_VERSION(&info.version);
		if (!SDL_GetWindowWMInfo(sdlwindow, &info) || info.subsystem != SDL_SYSWM_UIKIT)
			return;

		uiwindow = info.info.uikit.window;
		if (uiwindow == nil)
			return;

		I_IOSApplyWindowFrame(uiwindow);

		target = I_IOSTargetViewSize(uiwindow);
		if (target.width <= 0.0 || target.height <= 0.0)
			return;

		root = uiwindow.rootViewController.view;
		if (root != nil
			&& (root.bounds.size.width != target.width || root.bounds.size.height != target.height))
		{
			CGRect frame = root.frame;
			frame.size = target;
			root.frame = frame;
		}

		[uiwindow setNeedsLayout];
		[uiwindow layoutIfNeeded];
	}
}
