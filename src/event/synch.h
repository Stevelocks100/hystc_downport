#ifndef SYNCH_H
#define SYNCH_H

#include "../model/model.h"

extern volatile UINT32 seconds;

void second(void);

/*----- Function: tick_staminabar -----
 PURPOSE: Drain stamina while sprinting, or regenerate after the cooldown.
 INPUT: Actual player bar and whether moving at sprint speed for one VBL tick.
 OUTPUT: One point drained per two active ticks, but recovery is still 1 tick.
         Values stay between zero and staminaTotal.
*/
void tick_staminabar(StaminaBar *stamBar, bool active);

/*----- Function: tick_copycat_path -----
 PURPOSE: Select a following cat once, detect its movement, and budget path work.
 INPUT: Initialized model after this tick's cat and door changes.
 OUTPUT: Stable target and incremental direction field.
         Removing the selected cat from playerCats allows a new target.
*/
void tick_copycat_path(Model *model);

#endif
