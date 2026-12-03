#ifndef SPLASH_H
#define SPLASH_H

#include "../include/types.h"

#define SPLASH_WIDTH 640
#define SPLASH_HEIGHT 400
#define SPLASH_BYTES 32000

/*----- Function: render_splash -----

 PURPOSE: Copy the prepared splash image directly into a monochrome screen.
 INPUT: Base of an even-aligned buffer holding at least SPLASH_BYTES bytes.
 OUTPUT: Entire 640x400 image, replacing all previous pixels. Uses the normal
         TOS monochrome polarity: one bits are black, zero bits are white.
         No clearing, clipping, decompression or OS calls are performed.

*/
void render_splash(UINT8 *base);

#endif
