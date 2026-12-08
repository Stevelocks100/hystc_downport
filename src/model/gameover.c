#include "gameover.h"
#include "include/globals.h"

/*----- Function: draw_gameover -----
 PURPOSE: Draw horizontal scan lines and a central NO SIGNAL panel when the
          game-over screen is visible.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        font(UINT8*): Address of a readable 4096-byte font table containing 256
        characters of 8 by 16 pixels in TOS row layout.
        screen(GameOver): Game-over state. Drawing is skipped when visible is
        false.
 OUTPUT: Nothing.
 ASSUMPTIONS: This older module is not linked into the game and still contains
              unfinished font and text code.
*/
void draw_gameover(UINT8 *base, UINT8 *font, GameOver screen) {
    /* on second thought, it should be procedurally generated.*/
    /* first, just do horizontal lines across the screen. */
    int i;


    if (!screen.visible) {
        return;
    }

    for (i = 0; i < SCREEN_HEIGHT; i += 2) {
        plot_horizontal_line(base, i, 0, SCREEN_WIDTH);
    }

    /* afterwards, clear the approximate center. 177 x 155. region is 286 x 90 */

    clear_region(base, 155, 177, 286, 90);
    plot_string(base, font, 155+20,177+20, 'NO SIGNAL');
    /* determine the string pos later. */
}

