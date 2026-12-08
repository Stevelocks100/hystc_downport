#include "stamina.h"

/* turns out the 8 char limit applies to file names. */
/*----- Function: stamina_width -----
 PURPOSE: Clamp the stamina fill width between zero and the bar's configured
          maximum width.
 INPUT: stamBar(StaminaBar): Stamina-bar state containing its current level,
        maximum level, screen position and timers.
 OUTPUT: int: Fill width from 0 through staminaTotal, or 0 when the maximum
         width is not positive.
*/
static int stamina_width(StaminaBar stamBar)
{
    if (stamBar.staminaTotal <= 0 || stamBar.stamina <= 0) return 0;
    if (stamBar.stamina > stamBar.staminaTotal) return stamBar.staminaTotal;
    return stamBar.stamina;
}

/*----- Function: draw_staminabar -----
 PURPOSE: Draw the stamina bar as a black border and empty portion with a white
          fill representing the remaining stamina.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        stamBar(StaminaBar): Stamina-bar state containing its current level,
        maximum level, screen position and timers.
 OUTPUT: Nothing.
*/
void draw_staminabar(UINT8 *base, StaminaBar stamBar)
{
    int filled = stamina_width(stamBar);
    if (stamBar.staminaTotal <= 0 || stamBar.height <= 0) return;
    plot_rectangle(base, stamBar.position.y, stamBar.position.x,
                   (UINT16)stamBar.height + 2, (UINT16)stamBar.staminaTotal + 2);

    if (filled > 0)
    {
        clear_region(base, stamBar.position.y + 1, stamBar.position.x + 1,
                     (UINT16)stamBar.height, (UINT16)filled);
    }
}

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
void redraw_staminabar(UINT8 *base, StaminaBar previous, StaminaBar current)
{
    int before = stamina_width(previous);
    int after = stamina_width(current);
    if (current.staminaTotal <= 0 || current.height <= 0 || before == after) return;
    if (after > before)
        clear_region(base, current.position.y + 1, current.position.x + 1 + before,
                     (UINT16)current.height, (UINT16)(after - before));
    else
        plot_rectangle(base, current.position.y + 1, current.position.x + 1 + after,
                       (UINT16)current.height, (UINT16)(before - after));
}

/*----- Function: init_staminabar -----
 PURPOSE: Initialize a full 200-point stamina bar at the top-left of the screen
          with a 16-pixel interior height and no recovery delay.
 INPUT: stamBar(StaminaBar*): Address of the stamina bar whose level, recovery
        delay and drain accumulator are updated.
 OUTPUT: Nothing.
*/
void init_staminabar(StaminaBar *stamBar)
{
    /* to fill the variables */
    stamBar->stamina = 200;
    stamBar->staminaTotal = 200;
    stamBar->position.x = 0;
    stamBar->position.y = 0;
    stamBar->height = 16;
    stamBar->cooldown = 0;
    stamBar->drainTicks = 0;
}



/*----- Function: can_run -----
 PURPOSE: Check whether the stamina bar contains at least one point of stamina.
 INPUT: stamBar(StaminaBar): Stamina-bar state containing its current level,
        maximum level, screen position and timers.
 OUTPUT: bool: true if stamina is greater than 0, otherwise false.
*/
bool can_run(StaminaBar stamBar) {
    return stamBar.stamina > 0;
}
