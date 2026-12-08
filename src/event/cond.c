#include "../sound/sounds.h"
#include "cond.h"

/*----- Function: change_door -----
 PURPOSE: Set both linked door halves to the requested tile type and increase
          the room's path revision when their state changes.
 INPUT: terminalPtr(Terminal*): Address of the terminal containing pointers to
        both door halves and its room path revision.
        type(TileType): Tile type to check or assign.
 OUTPUT: Nothing.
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
 PURPOSE: Open both halves of the terminal's linked door and invalidate paths
          if the door changes.
 INPUT: terminalPtr(Terminal*): Address of the terminal containing pointers to
        both door halves and its room path revision.
 OUTPUT: Nothing.
*/
void doorOpen(Terminal *terminalPtr)
{
    change_door(terminalPtr, OPENDOOR);
}

/*----- Function: doorClose -----
 PURPOSE: Close both halves of the terminal's linked door and invalidate paths
          if the door changes.
 INPUT: terminalPtr(Terminal*): Address of the terminal containing pointers to
        both door halves and its room path revision.
 OUTPUT: Nothing.
*/
void doorClose(Terminal *terminalPtr)
{
    change_door(terminalPtr, CLOSEDDOOR);
}

/*----- Function: cats_stepped_on_noise_trap -----
 PURPOSE: Record cats entering new tiles and detect noise-trap entries in the
          player's room or a cardinally adjacent room. Distant entries are
          recorded without being replayed later.
 INPUT: cats(Cat[CATS]): Array of CATS initialized cats whose positions and
        movement state are read or updated.
        map(const Map*): Address of the initialized map containing all ten
        rooms.
        playerRoom(Vec2): Player's map-grid room coordinates used to determine
        hearing range.
 OUTPUT: bool: true if at least one cat entered an audible noise-trap tile,
         otherwise false.
*/
bool cats_stepped_on_noise_trap(Cat cats[CATS], const Map *map, Vec2 playerRoom)
{
    int index, roomX, roomY;
    bool triggered = false;
    Cat *catPtr;
    const Tile *tile;
    for (index = 0; index < CATS; index++)
    {
        catPtr = &cats[index];
        if (catPtr->mapCoords.x == catPtr->lastNoiseCheckPosition.x &&
            catPtr->mapCoords.y == catPtr->lastNoiseCheckPosition.y &&
            catPtr->roomCoords.x == catPtr->lastNoiseCheckRoom.x &&
            catPtr->roomCoords.y == catPtr->lastNoiseCheckRoom.y)
            continue;
        catPtr->lastNoiseCheckPosition = catPtr->mapCoords;
        catPtr->lastNoiseCheckRoom = catPtr->roomCoords;
        roomX = catPtr->roomCoords.x - playerRoom.x;
        roomY = catPtr->roomCoords.y - playerRoom.y;
        if (roomX < 0) roomX = -roomX;
        if (roomY < 0) roomY = -roomY;
        if (roomX + roomY > 1)
            continue;
        tile = tileAt(map, catPtr->roomCoords, catPtr->mapCoords);
        if (!catPtr->missing && tile != 0 && tile->type == NOISETRAP)
            triggered = true;
    }
    return triggered;
}

/*----- Function: copycat_target_changed -----
 PURPOSE: Update the copycat's requested path target when its selected cat
          moves or the target room changes.
 INPUT: copycatPtr(CopyCat*): Address of the initialized copycat and its
        encounter and path state.
        mapPtr(const Map*): Address of the initialized map containing all ten
        rooms.
 OUTPUT: Nothing.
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
