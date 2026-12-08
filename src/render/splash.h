#ifndef SPLASH_H
#define SPLASH_H

#include "../include/types.h"

#define SPLASH_WIDTH 640
#define SPLASH_HEIGHT 400
#define SPLASH_BYTES 32000

/*----- Function: render_splash -----
 PURPOSE: Decompress the PackBits splash image directly into the supplied
          monochrome screen buffer.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
 OUTPUT: Nothing.
*/
void render_splash(UINT8 *base);

#endif
