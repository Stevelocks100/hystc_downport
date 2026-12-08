#ifndef GAMEOVER_H
#define GAMEOVER_H

/* should just pretty much be a single variable plus a draw function */
/* actually ignore the variable part so that it doesn't get committed to memory hopefully. */

#include "../include/types.h"
#include "../render/raster.h"

#define WIN_PAUSE_TICKS 70
#define GAME_SCREEN_WIN 4

enum {WIN_NONE, WIN_WAIT, WIN_SCREEN};

typedef struct
{
    bool visible;
} GameOver;

/*----- Function: draw_gameover -----
 PURPOSE: Draw horizontal scan lines and a central NO SIGNAL panel when the
          game-over screen is visible.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
        font(UINT8*): Address of a readable 4096-byte font table containing 256
        characters of 8 by 16 pixels in TOS row layout.
        screen(GameOver): Game-over state. Drawing is skipped when visible is
        false.
 OUTPUT: Nothing.
 ASSUMPTIONS: This older module is not linked into the game and still contains
              unfinished font and text code.
*/
void draw_gameover(UINT8 *base, UINT8 *font, GameOver screen);

#endif
