#include "copycat.h"
#include <stdlib.h>

void initCopyCat(CopyCat *copycatPtr, Map *mapPtr)
{
    int room;
    copycatPtr->targetCat = 0;
    copycatPtr->targetRoom.x = copycatPtr->targetRoom.y = 0;
    init_path(&copycatPtr->path);
    copycatPtr->state = 0;
    copycatPtr->moving = false;
    copycatPtr->roomCoords.x = rand() % 3;
    copycatPtr->roomCoords.y = 0;
    copycatPtr->caught = false;
    copycatPtr->render = false;
    copycatPtr->lookDir = SOUTH;

    switch (copycatPtr->roomCoords.x)
    {
    case 0:
        room = 0;
        break;
    case 1:
        room = 1;
        break;
    case 2:
        room = 2;
        break;
    }
    while (true)
    {
        Vec2 mapCoords;
        mapCoords.y = rand() % ROOM_HEIGHT;
        mapCoords.x = rand() % ROOM_WIDTH;
        if (mapPtr->rooms[room].room[mapCoords.y][mapCoords.x].type == NORMAL ||
            mapPtr->rooms[room].room[mapCoords.y][mapCoords.x].type == NOISETRAP)
        {
            copycatPtr->position = mapCoords;
            break;
        }
    }
}

/*----- Function: setCopyCatTarget -----
 PURPOSE: Retain one following cat as the copycat's target.
 INPUT: Initialized copycat, new cat or zero, and map.
 OUTPUT: Target flags updated and a new incremental field requested if needed.
*/
void setCopyCatTarget(CopyCat *copycatPtr, Cat *catPtr, const Map *mapPtr)
{
    if (copycatPtr->targetCat != catPtr)
    {
        if (copycatPtr->targetCat != 0)
            copycatPtr->targetCat->target = false;
        copycatPtr->targetCat = catPtr;
        init_path(&copycatPtr->path);
    }
    if (catPtr == 0)
        return;
    catPtr->target = true;
    copycatPtr->targetRoom = catPtr->roomCoords;
    request_path(&copycatPtr->path, map_room_at(mapPtr, catPtr->roomCoords),
                 catPtr->mapCoords);
}

/*----- Function: copycat_direction -----
 PURPOSE: Expose one field lookup without moving or rendering the copycat.
 INPUT: Initialized copycat and destination direction pointer.
 OUTPUT: Valid direction only when copycat and target occupy the same room.
*/
bool copycat_direction(const CopyCat *copycatPtr, Direction *direction)
{
    const Cat *catPtr = copycatPtr->targetCat;
    if (catPtr == 0 || copycatPtr->roomCoords.x != catPtr->roomCoords.x ||
        copycatPtr->roomCoords.y != catPtr->roomCoords.y ||
        copycatPtr->targetRoom.x != catPtr->roomCoords.x ||
        copycatPtr->targetRoom.y != catPtr->roomCoords.y ||
        copycatPtr->path.requested.x != catPtr->mapCoords.x ||
        copycatPtr->path.requested.y != catPtr->mapCoords.y)
        return false;
    return path_direction(&copycatPtr->path, copycatPtr->position, direction);
}
