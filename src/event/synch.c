#include "synch.h"
#include "cond.h"

volatile UINT32 seconds = 0;

void second(void)
{
    seconds++; /* doesn't seem like this would necessarily be available outside of this file, so increase it via function */

    return;
}

/*----- Function: tick_cats -----
 PURPOSE: Keep wandering on the game clock even when the player is standing still.
 INPUT: Initialized cat array and map.
 OUTPUT: Every unfound cat's wait advances by one tick.
*/
void tick_cats(Cat cats[CATS], const Map *map)
{
    int index;
    for (index = 0; index < CATS; index++)
        wander(&cats[index], map);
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
/*----- Function: tick_copycat_path -----
 PURPOSE: Select a following cat once, detect its movement, and budget path work.
 INPUT: Initialized model after this tick's cat and door changes.
 OUTPUT: Stable target and incremental direction field.
         Removing the selected cat from playerCats allows a new target.
*/
void tick_copycat_path(Model *model)
{
    int i;
    Cat *catPtr, *first = 0;
    bool following = false;
    for (i = 0; i < CATS; i++)
    {
        catPtr = model->player.playerCats[i];
        if (catPtr == 0 || !catPtr->found)
            continue;
        if (first == 0)
            first = catPtr;
        if (catPtr == model->copycat.targetCat)
            following = true;
    }
    if (!following)
        setCopyCatTarget(&model->copycat, first, &model->map);
    copycat_target_changed(&model->copycat, &model->map);
    tick_path(&model->copycat.path, PATH_WORK_PER_TICK);
}
