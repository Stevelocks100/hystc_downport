#include "player.h"
#include "../sound/sounds.h"

/*----- Function: initPlayer -----
 PURPOSE: Place the player in the starting room, clear the following list, fill
          stamina and reset controls, facing and flashlight state. Grant three
          protected non-starting room entries.
 INPUT: playerPtr(Player*): Address of the player object to initialize.
 OUTPUT: Nothing.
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
    playerPtr->graceRooms = 3;
    playerPtr->moving = false;
    playerPtr->interactHeld = false;
    playerPtr->interactBlocked = false;
    playerPtr->activeTerminal = NULL;
    playerPtr->activeDispos = NULL;
    playerPtr->speed = WALK_SPEED;
    playerPtr->move_timer = 0;
    playerPtr->lastMoveDir = NORTH;
    playerPtr->move_request = 0;
}

/*----- Function: movement_destination -----
 PURPOSE: Wrap a proposed tile position across a room boundary and adjust the
          destination room coordinates to match.
 INPUT: tile(Vec2*): Address of the proposed destination tile. Receives wrapped
        local coordinates if an edge is crossed.
        room(Vec2*): Address of the proposed map-grid room. Receives the
        neighboring room coordinates after wrapping.
 OUTPUT: Nothing.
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
 PURPOSE: Check whether a tile type blocks player movement.
 INPUT: type(TileType): Tile type to check or assign.
 OUTPUT: bool: true for walls, closed doors, elevator interiors or walls,
         disposal bins and terminals, otherwise false.
*/
static bool isSolid(TileType type)
{
    return (type == WALL || type == CLOSEDDOOR || type == ELEVATOR || type == ELEVATOR_WALL || type == DISPOSALBIN || type == TERMINAL);
}

/*----- Function: movePlayer -----
 PURPOSE: Attempt one cardinal tile step, checking the destination room and
          tile for collisions. On success, update player position, safe-area
          flags and the following cats.
 INPUT: moveVec(Vec2): Cardinal unit step. Use (0,-1) north, (1,0) east, (0,1)
        south or (-1,0) west.
        playerPtr(Player*): Address of the player whose state is read or
        updated.
        mapPtr(const Map*): Address of the initialized map containing all ten
        rooms.
 OUTPUT: bool: true if the player moved, or false if terminal use, disposal
         selection, invalid movement or a blocked destination prevented it.
 ASSUMPTIONS: Player and map pointers are valid. This operation attempts a step
              immediately and does not enforce the movement interval.
*/
bool movePlayer(Vec2 moveVec, Player *playerPtr, const Map *mapPtr)
{
    Vec2 destCoords = playerPtr->mapCoords;
    Vec2 destRoom = playerPtr->roomCoords;
    Vec2 prevPosition, prevRoom;
    const Tile *tilePtr;
    TileType type;

    if (playerPtr->activeTerminal != NULL ||
        (playerPtr->activeDispos != NULL && playerPtr->activeDispos->visible))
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

/*----- Function: catInteract -----
 PURPOSE: Add an available cat to the first free slot in the player's following
          list, mark it found, start its patience timer and request a meow.
 INPUT: playerPtr(Player*): Address of the player whose state is read or
        updated.
        catPtr(Cat*): Address of the cat whose state is read or updated.
 OUTPUT: bool: true if the cat was added to the following list, or false if it
         is already found, stored, missing or the list is full.
 ASSUMPTIONS: Both pointers are valid. The caller checks that the player is
              close enough to collect the cat.
*/
bool catInteract(Player *playerPtr, Cat *catPtr)
{

    int i = 0;
    if (catPtr->found || catPtr->stored || catPtr->missing)
        return false;

    while (i < CATS)
    {
        if (playerPtr->playerCats[i] == NULL)
        {
            playerPtr->playerCats[i] = catPtr;
            catPtr->found = true;
            catPtr->patience = 120 * 70;
            play_cat_meow();
            return true;
        }
        i++;
    }
    return false;
}
