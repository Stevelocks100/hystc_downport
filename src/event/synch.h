#ifndef SYNCH_H
#define SYNCH_H

#include "../model/model.h"

extern volatile UINT32 seconds;

void second(void);

/*----- Function: tick_copycat_path -----
 PURPOSE: Select a following cat once, detect its movement, and budget path work.
 INPUT: Initialized model after this tick's cat and door changes.
 OUTPUT: Stable target and incremental direction field.
         Removing the selected cat from playerCats allows a new target.
*/
void tick_copycat_path(Model *model);

#endif
