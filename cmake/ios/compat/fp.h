/*
 * Compatibility shim for the bundled libpng 1.6.37 on iOS.
 *
 * pngpriv.h includes the classic Mac OS header <fp.h> when TARGET_OS_MAC is
 * defined. The iOS SDK defines TARGET_OS_MAC (it is true for all Apple
 * platforms) but does not ship <fp.h>. Newer libpng versions use <math.h>
 * instead, so forward to it here.
 */
#ifndef SRB2_IOS_COMPAT_FP_H
#define SRB2_IOS_COMPAT_FP_H

#include <math.h>

#endif
