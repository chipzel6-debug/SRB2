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
/// \brief iOS platform helpers (filesystem paths and logical screen size).

#ifndef I_IOS_H
#define I_IOS_H

#ifdef __cplusplus
extern "C" {
#endif

/** Returns the writable base directory for SRB2 user data on iOS.
  * The path has no trailing slash. Returns NULL on failure.
  * Do not free the returned string.
  */
const char *I_IOSGetHomeDir(void);

/** Returns the read-only directory that holds the files inside the .app bundle.
  * The path has no trailing slash. Returns NULL on failure.
  * Do not free the returned string.
  */
const char *I_IOSGetResourcesDir(void);

/** Computes the game's logical screen size for a display.
  * iOS always uses 960x600, which is exactly 3x the 320x200 base screen, so
  * the base UI and intro art fill the whole frame. The present path keeps the
  * 16:10 frame aspect and centers the frame on the display. Either output
  * pointer may be NULL.
  */
void I_IOSGetLogicalScreenSize(int display_width, int display_height, int *width, int *height);

/** Fits a frame inside an output rectangle without stretching it.
  * The result keeps the frame's aspect ratio and is centered. The output area
  * that the frame does not cover stays black. Invalid sizes give a zero
  * rectangle. Any output pointer may be NULL.
  */
void I_IOSGetPresentRect(int frame_width, int frame_height, int out_width, int out_height,
	int *x, int *y, int *width, int *height);

/** Returns the app's Documents directory (no trailing slash).
  * The Files app and Finder show this folder, so users can copy add-ons into
  * it. Returns NULL on failure. Do not free the returned string.
  */
const char *I_IOSGetDocumentsDir(void);

/** Returns the shared add-ons folder, Documents/addons (no trailing slash).
  * Returns NULL on failure. Do not free the returned string.
  */
const char *I_IOSGetAddonsDir(void);

#ifdef __cplusplus
}
#endif

#endif // I_IOS_H
