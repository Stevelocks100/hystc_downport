#ifndef SYNCH_H
#define SYNCH_H

#include "../model/model.h"

extern volatile UINT32 seconds;

void second(void);

/*----- Function: tick_cats -----
 PURPOSE: Keep wandering on the game clock even when the player is standing still.
 INPUT: Initialized cat array and map.
 OUTPUT: Every unfound cat's wait advances by one tick.
*/
void tick_cats(Cat cats[CATS], const Map *map);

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
