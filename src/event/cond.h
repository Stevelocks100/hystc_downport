#ifndef COND_H
#define COND_H

#include "../model/tile.h"
#include "../model/terminal.h"
#include "../model/copycat.h"

void doorOpen(Terminal *terminalPtr);

void doorClose(Terminal *terminalPtr);

/*----- Function: cats_stepped_on_noise_trap -----
 PURPOSE: Detect cat trap entries within one cardinal room of the player.
 INPUT: Initialized cats, map and player room, after all movement has run.
 OUTPUT: true if an audible entry occurred. Distant entries are still recorded,
         so moving into hearing range later does not replay an old event.
*/
bool cats_stepped_on_noise_trap(Cat cats[CATS], const Map *map, Vec2 playerRoom);

/*----- Function: copycat_target_changed -----
 PURPOSE: Report the selected cat's location, including moves over several tiles.
 INPUT: Copycat and current map. Call after cats move and doors are updated.
 OUTPUT: Target change requested.
*/
void copycat_target_changed(CopyCat *copycatPtr, const Map *mapPtr);

#endif
