#ifndef COND_H
#define COND_H

#include "../model/tile.h"
#include "../model/terminal.h"
#include "../model/copycat.h"

void doorOpen(Terminal *terminalPtr);

void doorClose(Terminal *terminalPtr);

/*----- Function: copycat_target_changed -----
 PURPOSE: Report the selected cat's location, including moves over several tiles.
 INPUT: Copycat and current map. Call after cats move and doors are updated.
 OUTPUT: Target change requested.
*/
void copycat_target_changed(CopyCat *copycatPtr, const Map *mapPtr);

#endif
