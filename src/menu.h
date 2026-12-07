#ifndef MENU_H
#define MENU_H

#include "include/types.h"

/*----- Function: run_menu -----
 PURPOSE: Run the title and instructions pages, with keyboard and mouse controls.
 INPUT: Screen/font, from user mode after init_input. Polling or IRQ input works.
 OUTPUT: true after Continue, false after Quit.
*/
bool run_menu(UINT8 *base, const UINT8 *font);

/*----- Function: render_loading -----
 PURPOSE: Replace the instructions panel with centred loading status.
 INPUT: Visible menu screen and font, after run_menu returns true.
 OUTPUT: LOADING retained until the first game buffer is displayed.
*/
void render_loading(UINT8 *base, const UINT8 *font);

#endif
