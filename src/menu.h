#ifndef MENU_H
#define MENU_H

#include "include/types.h"

/*----- Function: run_menu -----
 PURPOSE: Display and run the title and instructions pages with keyboard and
          mouse selection until the player confirms starting or quitting. Play
          a click when the selection changes.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        font(const UINT8*): Address of a readable 4096-byte font table
        containing 256 characters of 8 by 16 pixels in TOS row layout.
 OUTPUT: bool: true after Continue confirms starting the game, or false after
         Quit is selected.
 ASSUMPTIONS: Input is initialized and the caller is in user mode. Screen and
              font pointers are valid. Menu audio timing runs while the game
              VBL handler is stopped.
*/
bool run_menu(UINT8 *base, const UINT8 *font);

/*----- Function: render_loading -----
 PURPOSE: Cover the central splash area with a white panel and draw the loading
          message in its centre.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        font(const UINT8*): Address of a readable 4096-byte font table
        containing 256 characters of 8 by 16 pixels in TOS row layout.
 OUTPUT: Nothing.
 ASSUMPTIONS: The visible splash screen and font are valid. The message remains
              until the first game frame replaces it.
*/
void render_loading(UINT8 *base, const UINT8 *font);

#endif
