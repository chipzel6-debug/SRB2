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

#import <UIKit/UIKit.h>
#import <QuartzCore/QuartzCore.h>
#import <objc/runtime.h>

#include "SDL.h"
#include "SDL_syswm.h"
#include "i_ios_uikit.h"

static CGRect I_IOSLandscapeRect(CGRect rect)
{
	if (rect.size.width < rect.size.height)
	{
		CGFloat width = rect.size.width;
		rect.size.width = rect.size.height;
		rect.size.height = width;
	}
	return rect;
}

void I_IOSFitWindowToDisplay(SDL_Window *sdlwindow)
{
	@autoreleasepool
	{
		SDL_SysWMinfo info;
		UIWindow *uiwindow;
		UIWindowScene *scene = nil;
		UIView *root;
		CGRect windowBounds;
		CGRect target;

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

		if (@available(iOS 13.0, *))
			scene = uiwindow.windowScene;

		target = windowBounds;
		if (target.size.width < target.size.height)
		{
			/* SRB2 is landscape-only. If UIKit has left the window in a
			 * portrait shape, use the display's landscape size instead. */
			CGRect displayBounds = CGRectZero;

			if (@available(iOS 16.0, *))
			{
				if (scene != nil)
				{
					if (@available(iOS 26.0, *))
						displayBounds = scene.effectiveGeometry.coordinateSpace.bounds;
					else
						displayBounds = scene.coordinateSpace.bounds;
					if (!UIInterfaceOrientationIsLandscape(scene.effectiveGeometry.interfaceOrientation))
					{
						UIWindowSceneGeometryPreferencesIOS *preferences =
							[[UIWindowSceneGeometryPreferencesIOS alloc] initWithInterfaceOrientations:UIInterfaceOrientationMaskLandscape];
						[scene requestGeometryUpdateWithPreferences:preferences errorHandler:nil];
					}
				}
			}
			else if (scene != nil)
			{
				displayBounds = scene.coordinateSpace.bounds;
			}

			if (displayBounds.size.width <= 0.0 || displayBounds.size.height <= 0.0)
			{
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
				displayBounds = [UIScreen mainScreen].bounds;
#pragma clang diagnostic pop
			}

			target = I_IOSLandscapeRect(displayBounds);

			/* A full-screen window without a window scene can be resized
			 * directly. */
			if (scene == nil)
			{
				CGRect frame = uiwindow.frame;
				frame.origin = CGPointZero;
				frame.size = target.size;
				uiwindow.frame = frame;
				[uiwindow layoutIfNeeded];
			}
		}

		root = uiwindow.rootViewController.view;
		if (root != nil)
		{
			CGRect rootTarget = uiwindow.bounds;

			if (rootTarget.size.width < rootTarget.size.height &&
				target.size.width > target.size.height)
				rootTarget = target;

			if (!CGRectEqualToRect(root.frame, rootTarget))
			{
				root.frame = rootTarget;
				[root setNeedsLayout];
				[root layoutIfNeeded];
			}

			/* Make the SDL rendering view (Metal or OpenGL ES) fill the root
			 * view so its drawable is updated to the full screen size. */
			for (UIView *subview in root.subviews)
			{
				if (subview.tag == SDL_METALVIEW_TAG ||
					[[NSString stringWithUTF8String:object_getClassName(subview)] hasPrefix:@"SDL_uikit"])
				{
					if (!CGRectEqualToRect(subview.frame, root.bounds))
					{
						subview.frame = root.bounds;
						[subview setNeedsLayout];
						[subview layoutIfNeeded];
					}
				}
			}
		}

		[uiwindow setNeedsLayout];
		[uiwindow layoutIfNeeded];
	}
}
