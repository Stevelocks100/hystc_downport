#include "synch.h"
#include "cond.h"

volatile UINT32 seconds = 0;

/*----- Function: second -----
 PURPOSE: Increase the shared elapsed-seconds counter by one.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void second(void)
{
    seconds++; /* doesn't seem like this would necessarily be available outside of this file, so increase it via function */

    return;
}

/*----- Function: tick_cats -----
 PURPOSE: Advance each cat's wandering timer by one game tick and attempt any
          wandering steps that become due.
 INPUT: cats(Cat[CATS]): Array of CATS initialized cats whose positions and
        movement state are read or updated.
        map(const Map*): Address of the initialized map containing all ten
        rooms.
 OUTPUT: Nothing.
*/
void tick_cats(Cat cats[CATS], const Map *map)
{
    int index;
    for (index = 0; index < CATS; index++)
        wander(&cats[index], map);
}

/*----- Function: tick_staminabar -----
 PURPOSE: Drain one stamina point every two active sprint ticks. After
          sprinting stops, count down the recovery delay and restore one point
          per tick until full.
 INPUT: stamBar(StaminaBar*): Address of the stamina bar whose level, recovery
        delay and drain accumulator are updated.
        active(bool): true for one active sprinting tick, or false for an idle
        or walking recovery tick.
 OUTPUT: Nothing.
 ASSUMPTIONS: The bar is initialized and this function is called once per game
              tick. Sprinting ticks may accumulate across short pauses.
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
 PURPOSE: Retain a following cat as the path target, update its destination and
          process a limited amount of direction-field work.
 INPUT: model(Model*): Address of the initialized live game model. Its
        encounter and cat state are updated for one game tick.
 OUTPUT: Nothing.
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

/*----- Function: tick_win -----
 PURPOSE: Count down the frozen victory delay and request the win screen when
          exactly 70 ticks have elapsed.
 INPUT: model(Model*): Address of the live game model and victory timer.
 OUTPUT: Nothing.
*/
void tick_win(Model *model)
{
    if (model->winState != WIN_WAIT) return;
    if (model->winTimer > 0) model->winTimer--;
    if (model->winTimer == 0)
    {
        model->winState = WIN_SCREEN;
        model->winScreenShown = false;
        model->endScr.visible = true;
    }
}
