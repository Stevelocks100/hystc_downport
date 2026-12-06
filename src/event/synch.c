#include "synch.h"
#include "cond.h"

volatile UINT32 seconds = 0;

void second(void)
{
    seconds++; /* doesn't seem like this would necessarily be available outside of this file, so increase it via function */

    return;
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
