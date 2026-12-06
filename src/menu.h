#ifndef MENU_H
#define MENU_H

#include "include/types.h"

/*----- Function: run_menu -----
 PURPOSE: Show the menu and wait for a Play or Quit choice. May be called again.
 INPUT: The screen base, and address to the font. Call from user mode after init_input.
 OUTPUT: true = play, false = quit. The confirming key is released
         before returning to prevent that one annoying bug. 
         Current music/effects advance while the menu runs.
*/
bool run_menu(UINT8 *base, const UINT8 *font);

/*----- Function: render_loading -----
 PURPOSE: Show loading status in a cleared space at the centre of the splash art.
 INPUT: Visible menu screen and font address, after Play has been selected.
 OUTPUT: Centred LOADING text, retained until the first game buffer is displayed.
*/
void render_loading(UINT8 *base, const UINT8 *font);

#endif
