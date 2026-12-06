#include "stamina.h"

/* turns out the 8 char limit applies to file names. */
/*----- Function: stamina_width -----
 PURPOSE: Clamp the displayed fill to the bar's configured width.
 INPUT: Stamina bar.
 OUTPUT: Fill width between zero and staminaTotal.
*/
static int stamina_width(StaminaBar stamBar)
{
    if (stamBar.staminaTotal <= 0 || stamBar.stamina <= 0) return 0;
    if (stamBar.stamina > stamBar.staminaTotal) return stamBar.staminaTotal;
    return stamBar.stamina;
}

/*----- Function: draw_staminabar -----
 PURPOSE: Draw the horizontal stamina bar above the room and darkness.
 INPUT: Framebuffer and stamina bar using pixel coordinates.
 OUTPUT: Black border/empty portion with a white stamina fill.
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
 PURPOSE: Change only pixels between the previous and current stamina levels.
 INPUT: Framebuffer and two bars with the same position and dimensions.
 OUTPUT: Narrow strip updated. No drawing if clamped fill widths are unchanged.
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

/*----- Function: tick_staminabar -----
 PURPOSE: Drain stamina while sprinting, or regenerate after the cooldown.
 INPUT: Actual player bar and whether moving at sprint speed for one VBL tick.
 OUTPUT: One point drained per two active ticks, but recovery is still 1 tick.
         Values stay between zero and staminaTotal.
*/
void tick_staminabar(StaminaBar *stamBar, bool active)
{
    if (active)
    {
        stamBar->cooldown = 70;
        /* assuming it's 70 ticks per second (TPS) */
        if (stamBar->stamina > 0)
        {
            stamBar->drainTicks++;
            if (stamBar->drainTicks >= STAMINA_DRAIN_TICKS)
            {
                stamBar->stamina--;
                stamBar->drainTicks = 0;
            }
        }
    }
    else
    {
        if (stamBar->cooldown > 1)
        {
            stamBar->cooldown--;
            /* don't do anything with stamina. */
        }
        else
        {
            /* regen stamina. */
            if (stamBar->stamina < stamBar->staminaTotal)
                stamBar->stamina++;
        }
    }
}

bool can_run(StaminaBar stamBar) {
    return stamBar.stamina > 0;
}
