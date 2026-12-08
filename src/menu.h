#ifndef MENU_H
#define MENU_H

#include "include/types.h"

/*----- Function: start_menu_clock -----
 PURPOSE: Save the current VBL vector and install the menu clock and audio ISR.
 INPUT: Nothing.
 OUTPUT: Nothing.
 ASSUMPTIONS: Call from user mode before gameplay installs its VBL. Repeated
              calls while installed preserve the original saved vector.
*/
void start_menu_clock(void);

/*----- Function: stop_menu_clock -----
 PURPOSE: Restore the VBL vector saved before installing the menu clock.
 INPUT: Nothing.
 OUTPUT: Nothing.
 ASSUMPTIONS: Call from user mode after gameplay restores the menu VBL vector.
*/
void stop_menu_clock(void);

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
              font pointers are valid. The menu VBL handler remains installed
              after returning until stop_menu_clock restores the original vector.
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
