#ifndef STAMINABAR_H
#define STAMINABAR_H

#include "../include/types.h"
#include "../render/raster.h"
#include "./vec2.h"

#define STAMINA_DRAIN_TICKS 2

/* for simplicity, position is the top left: x is column, y is row. */
/* should be drawn as a regular rectangle, with black surrounding it (using clear region as interior) */

/* size is now height, and width is determined from stamina total. */
/* this means that less calculations are required to render the stamina bar.*/
/* cooldown now exists, as a slight delay before actually regenerating. */

typedef struct
{
    int stamina;
    int staminaTotal;
    Vec2 position;
    int height;
    int cooldown;
    int drainTicks; /* Accumulates active ticks, including across brief pauses. */
} StaminaBar;

/* hypothetically, function overrides exist. */

/*----- Function: draw_staminabar -----
 PURPOSE: Draw the stamina bar as a black border and empty portion with a white
          fill representing the remaining stamina.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        stamBar(StaminaBar): Stamina-bar state containing its current level,
        maximum level, screen position and timers.
 OUTPUT: Nothing.
*/
void draw_staminabar(UINT8 *base, StaminaBar stamBar);

/*----- Function: redraw_staminabar -----
 PURPOSE: Change only the interior strip between the previous and current
          stamina fill widths.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        previous(StaminaBar): Previous stamina-bar value drawn in this buffer.
        current(StaminaBar): Current stamina-bar value with the same position
        and dimensions as previous.
 OUTPUT: Nothing.
 ASSUMPTIONS: Both values have the same position, height and maximum width, and
              the previous bar is already drawn in this buffer.
*/
void redraw_staminabar(UINT8 *base, StaminaBar previous, StaminaBar current);

/*----- Function: init_staminabar -----
 PURPOSE: Initialize a full 200-point stamina bar at the top-left of the screen
          with a 16-pixel interior height and no recovery delay.
 INPUT: stamBar(StaminaBar*): Address of the stamina bar whose level, recovery
        delay and drain accumulator are updated.
 OUTPUT: Nothing.
*/
void init_staminabar(StaminaBar *stamBar);


/*----- Function: can_run -----
 PURPOSE: Check whether the stamina bar contains at least one point of stamina.
 INPUT: stamBar(StaminaBar): Stamina-bar state containing its current level,
        maximum level, screen position and timers.
 OUTPUT: bool: true if stamina is greater than 0, otherwise false.
*/
bool can_run(StaminaBar stamBar);

#endif
