#ifndef SPLASH_H
#define SPLASH_H

#include "../include/types.h"

#define SPLASH_WIDTH 640
#define SPLASH_HEIGHT 400
#define SPLASH_BYTES 32000

/*----- Function: render_splash -----

 PURPOSE: Expand the PackBits splash directly into the supplied screen.
 INPUT: The screen base.
 OUTPUT: Complete 640x400 image.

*/
void render_splash(UINT8 *base);

#endif
