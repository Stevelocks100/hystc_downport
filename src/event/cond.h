#ifndef COND_H
#define COND_H

#include "../model/tile.h"
#include "../model/terminal.h"
#include "../model/copycat.h"

void doorOpen(Terminal *terminalPtr);

void doorClose(Terminal *terminalPtr);

/*----- Function: cats_stepped_on_noise_trap -----
 PURPOSE: Detect trap entry by any cat, including following cats.
 INPUT: Initialized cat array and map, after movement has run.
 OUTPUT: true if at least one cat changed tile/room onto a trap. Updates all
         cats' last-checked positions so standing still does not retrigger.
*/
bool cats_stepped_on_noise_trap(Cat cats[CATS], const Map *map);

/*----- Function: copycat_target_changed -----
 PURPOSE: Report the selected cat's location, including moves over several tiles.
 INPUT: Copycat and current map. Call after cats move and doors are updated.
 OUTPUT: Target change requested.
*/
void copycat_target_changed(CopyCat *copycatPtr, const Map *mapPtr);

#endif
