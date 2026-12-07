#include "player.h"
#include "../sound/sounds.h"

/*----- Function: initPlayer -----
 PURPOSE: Initializes players coordinates in bunker, clears playerCats of addresses, cals init_staminabar
 INPUT: Pointer to Player object stored in model
 OUTPUT: N/A
*/
void initPlayer(Player *playerPtr)
{
    int i;
    playerPtr->mapCoords.x = 22;
    playerPtr->mapCoords.y = 12;
    playerPtr->roomCoords.x = 1;
    playerPtr->roomCoords.y = 3;
    i = 0;
    while (i < CATS)
    {
        playerPtr->playerCats[i] = NULL;
        i++;
    };
    init_staminabar(&playerPtr->staminaBar);
    playerPtr->lookDir = NORTH;
    playerPtr->safe = false;
    playerPtr->inElevatorSideArea = false;
    playerPtr->flashlight = false;
    playerPtr->moving = false;
    playerPtr->interactHeld = false;
    playerPtr->activeTerminal = NULL;
    playerPtr->activeDispos = NULL;
    playerPtr->speed = WALK_SPEED;
    playerPtr->move_timer = 0;
    playerPtr->lastMoveDir = NORTH;
    playerPtr->move_request = 0;
}

/*----- Function: movement_destination -----
 PURPOSE: Wrap a tile crossing to the neighboring room's corresponding edge.
 INPUT: Destination tile and room coordinates, modified in place.
 OUTPUT: Local tile coordinates and the proposed room.
*/
static void movement_destination(Vec2 *tile, Vec2 *room)
{
    if (tile->x < 0)
    {
        tile->x = ROOM_WIDTH - 1;
        room->x--;
    }
    else if (tile->x >= ROOM_WIDTH)
    {
        tile->x = 0;
        room->x++;
    }
    if (tile->y < 0)
    {
        tile->y = ROOM_HEIGHT - 1;
        room->y--;
    }
    else if (tile->y >= ROOM_HEIGHT)
    {
        tile->y = 0;
        room->y++;
    }
}

/*----- Function: isSolid -----
 PURPOSE: Determine whether a specific tile type is solid.
 INPUT: The desired TileType.
 OUTPUT: true if the tile is something that shouldn't be passed through.
*/
static bool isSolid(TileType type)
{
    return (type == WALL || type == CLOSEDDOOR || type == ELEVATOR || type == ELEVATOR_WALL || type == DISPOSALBIN || type == TERMINAL);
}

/*----- Function: movePlayer -----
 PURPOSE: Move one tile, checking walls and the entry tile of adjacent rooms.
 INPUT: Cardinal unit vector, player and initialized map.
 OUTPUT: true on movement. updates following cat's previous tiles and rooms.
*/
bool movePlayer(Vec2 moveVec, Player *playerPtr, const Map *mapPtr)
{
    Vec2 destCoords = playerPtr->mapCoords;
    Vec2 destRoom = playerPtr->roomCoords;
    Vec2 prevPosition, prevRoom;
    const Tile *tilePtr;
    TileType type;

    if (playerPtr->activeTerminal != NULL)
        return false;
    if (!((moveVec.x == 0 && (moveVec.y == -1 || moveVec.y == 1)) ||
          (moveVec.y == 0 && (moveVec.x == -1 || moveVec.x == 1))))
        return false;

    destCoords.x += moveVec.x;
    destCoords.y += moveVec.y;
    movement_destination(&destCoords, &destRoom);

    tilePtr = tileAt(mapPtr, destRoom, destCoords);
    if (tilePtr == NULL)
        return false;
    type = tilePtr->type;

    if (isSolid(type))
        return false;

    prevPosition = playerPtr->mapCoords;
    prevRoom = playerPtr->roomCoords;

    playerPtr->mapCoords = destCoords;
    playerPtr->roomCoords = destRoom;
    playerPtr->safe = type == SAFE && !playerPtr->flashlight;
    playerPtr->inElevatorSideArea = type >= ELEVATOR_SIDE_TOP_LEFT &&
                                    type <= ELEVATOR_SIDE_BOTTOM_RIGHT;

    follow(prevPosition, prevRoom, playerPtr->playerCats);
    return true;
}

bool catInteract(Player *playerPtr, Cat *catPtr)
{

    int i = 0;
    if (catPtr->found)
        return false;

    while (i < CATS)
    {
        if (playerPtr->playerCats[i] == NULL)
        {
            playerPtr->playerCats[i] = catPtr;
            catPtr->found = true;
            play_cat_meow();
            return true;
        }
        i++;
    }
    return false;
}
