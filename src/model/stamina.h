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

void draw_staminabar(UINT8 *base, StaminaBar stamBar);

/*----- Function: redraw_staminabar -----
 PURPOSE: Change only pixels between the previous and current stamina levels.
 INPUT: Framebuffer and two bars with the same position and dimensions.
 OUTPUT: Narrow strip updated. No drawing if clamped fill widths are unchanged.
*/
void redraw_staminabar(UINT8 *base, StaminaBar previous, StaminaBar current);

void init_staminabar(StaminaBar *stamBar);

/*----- Function: tick_staminabar -----
 PURPOSE: Drain stamina while sprinting, or regenerate after the cooldown.
 INPUT: Actual player bar and whether moving at sprint speed for one VBL tick.
 OUTPUT: One point drained per two active ticks, but recovery is still 1 tick.
         Values stay between zero and staminaTotal.
*/
void tick_staminabar(StaminaBar *stamBar, bool active);

bool can_run(StaminaBar stamBar);

#endif
