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
/// \brief iOS filesystem helpers (home directory and read-only app resources).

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

#ifdef __cplusplus
}
#endif

#endif // I_IOS_H
