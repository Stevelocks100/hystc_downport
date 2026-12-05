#include "../sound/sounds.h"
#include "cond.h"

/*----- Function: change_door -----
 PURPOSE: Change both halves of a terminal's door and invalidate room paths.
 INPUT: Initialized terminal and open/closed tile type.
 OUTPUT: Room revision increments once per actual change, including opening.
*/
static void change_door(Terminal *terminalPtr, TileType type)
{
    int i;
    bool changed = false;
    for (i = 0; i < 2; i++)
    {
        if (terminalPtr->doors[i] == 0 || terminalPtr->doors[i]->type == type)
            continue;
        terminalPtr->doors[i]->type = type;
        changed = true;
    }
    if (changed)
        play_door_open();
    if (changed && terminalPtr->pathRevision != 0)
        (*terminalPtr->pathRevision)++;
}

/*----- Function: doorOpen -----
 PURPOSE: Open a terminal's associated door and schedule a path rebuild.
 INPUT: Initialized terminal.
 OUTPUT: Both door halves open.
*/
void doorOpen(Terminal *terminalPtr)
{
    change_door(terminalPtr, OPENDOOR);
}

/*----- Function: doorClose -----
 PURPOSE: Close a terminal's associated door and schedule a path rebuild.
 INPUT: Initialized terminal.
 OUTPUT: Both door halves closed.
*/
void doorClose(Terminal *terminalPtr)
{
    change_door(terminalPtr, CLOSEDDOOR);
}

/*----- Function: copycat_target_changed -----
 PURPOSE: Report the selected cat's location, including moves over several tiles.
 INPUT: Copycat and current map. Call after cats move and doors are updated.
 OUTPUT: Target change requested.
*/
void copycat_target_changed(CopyCat *copycatPtr, const Map *mapPtr)
{
    Cat *catPtr = copycatPtr->targetCat;
    if (catPtr == 0)
        return;
    copycatPtr->targetRoom = catPtr->roomCoords;
    request_path(&copycatPtr->path, map_room_at(mapPtr, catPtr->roomCoords),
                 catPtr->mapCoords);
}
