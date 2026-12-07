#include "cat.h"

/*----- Function: wander_delay -----
 PURPOSE: Choose a fresh wait without running a random calculation every tick.
 INPUT: None.
 OUTPUT: 350-1400 ticks, including both the 5 second and 20 second limits.
*/
static int wander_delay(void)
{
    return CAT_WANDER_MIN_TICKS +
           rand() % (CAT_WANDER_MAX_TICKS - CAT_WANDER_MIN_TICKS + 1);
}

/*----- Function: move_wandering_cat -----
 PURPOSE: Attempt one tile step using room-edge wrapping and map collisions.
 INPUT: Cat with a cardinal lookDir, and initialized map.
 OUTPUT: true after moving. Walls, closed doors, solid objects and missing rooms
         Open exits can lead to neighbouring rooms.
*/
static bool move_wandering_cat(Cat *catPtr, const Map *mapPtr)
{
    static const Vec2 steps[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    Vec2 position = catPtr->mapCoords;
    Vec2 room = catPtr->roomCoords;
    const Tile *tile;
    position.x += steps[catPtr->lookDir].x;
    position.y += steps[catPtr->lookDir].y;
    if (position.x < 0)
    {
        position.x = ROOM_WIDTH - 1;
        room.x--;
    }
    else if (position.x >= ROOM_WIDTH)
    {
        position.x = 0;
        room.x++;
    }
    if (position.y < 0)
    {
        position.y = ROOM_HEIGHT - 1;
        room.y--;
    }
    else if (position.y >= ROOM_HEIGHT)
    {
        position.y = 0;
        room.y++;
    }
    if (room.x == 1 && room.y == 3)
        return false;
        /* no pathing into starting room >:3 */
    tile = tileAt(mapPtr, room, position);
    if (tile == NULL || !(tile->type == NORMAL || tile->type == SAFE ||
                          tile->type == OPENDOOR || tile->type == NOISETRAP || tile->type == EXIT ||
                          (tile->type >= ELEVATOR_SIDE_TOP_LEFT && tile->type <= ELEVATOR_SIDE_BOTTOM_RIGHT)))
        return false;
    catPtr->mapCoords = position;
    catPtr->roomCoords = room;
    return true;
}

/*----- Function: wander -----
 PURPOSE: Advance an unfound cat's independent wandering timer by one VBL tick.
 INPUT: Cat in the hat and map.
 OUTPUT: One random step at expiry, then a new 5-20 second wait even if blocked.
*/
void wander(Cat *catPtr, const Map *mapPtr)
{
    if (catPtr == NULL)
        return;
    catPtr->moving = false;
    if (catPtr->found || mapPtr == NULL)
        return;
    if (catPtr->moveTimer > 0)
        catPtr->moveTimer--;
    if (catPtr->moveTimer > 0)
        return;
    catPtr->lookDir = (Direction)(rand() % 4);
    catPtr->moveTimer = wander_delay();
    catPtr->moving = move_wandering_cat(catPtr, mapPtr);
}

/*----- Function: face_cat_destination -----
 PURPOSE: Face a following cat towards its next tile, including room crossings.
 INPUT: Cat's old position and destination tile/room.
 OUTPUT: Movement flag and facing. A stationary cat keeps its previous facing.
*/
static void face_cat_destination(Cat *catPtr, Vec2 nextPos, Vec2 nextRoom)
{
    int dx, dy;
    dx = (nextRoom.x - catPtr->roomCoords.x) * ROOM_WIDTH +
         nextPos.x - catPtr->mapCoords.x;
    dy = (nextRoom.y - catPtr->roomCoords.y) * ROOM_HEIGHT +
         nextPos.y - catPtr->mapCoords.y;
    catPtr->moving = dx != 0 || dy != 0;
    if (dx > 0)
        catPtr->lookDir = EAST;
    else if (dx < 0)
        catPtr->lookDir = WEST;
    else if (dy > 0)
        catPtr->lookDir = SOUTH;
    else if (dy < 0)
        catPtr->lookDir = NORTH;
}

/*----- Function: follow -----
 PURPOSE: Advance found cats along the player's previous tiles, across rooms.
 INPUT: Previous player tile/room and the following cat pointers.
 OUTPUT: Cats move and face along the chain. Returns the final previous tile.
*/
Vec2 follow(Vec2 nextPos, Vec2 nextRoom, Cat *catPtr[CATS])
{
    int i = 0;
    Vec2 lastPos, lastRoom;
    while (i < CATS)
    {
        if (catPtr[i] == NULL || !catPtr[i]->found)
        {
            i++;
            continue;
        }
        lastPos = catPtr[i]->mapCoords;
        lastRoom = catPtr[i]->roomCoords;

        face_cat_destination(catPtr[i], nextPos, nextRoom);
        catPtr[i]->mapCoords = nextPos;
        catPtr[i]->roomCoords = nextRoom;

        nextPos = lastPos;
        nextRoom = lastRoom;
        i++;
    };
    return nextPos;
}
/*----- Function: initCat -----
 PURPOSE: Initializes cat coordinates outside the starting room, rerolling until a valid tile is found
 INPUT: Pointer to cat stored in model, Pointer to map stored in model
 OUTPUT: N/A
*/
void initCat(Cat *catPtr, Map *mapPtr)
{
    while (1)
    {                                         /*loops random rooms and coordinates until a valid tile is found*/
        int room = rand() % (ROOM_COUNT - 1); /* Rooms 0..8 and NOT IN THE STARTING ROOM lol */
        Vec2 mapCoords;
        mapCoords.y = rand() % ROOM_HEIGHT;
        mapCoords.x = rand() % ROOM_WIDTH;
        if (mapPtr->rooms[room].room[mapCoords.y][mapCoords.x].type == NORMAL ||
            mapPtr->rooms[room].room[mapCoords.y][mapCoords.x].type == NOISETRAP)
        {
            catPtr->mapCoords = mapCoords;
            catPtr->roomCoords = getRoomCoords(room);
            catPtr->lastNoiseCheckPosition = catPtr->mapCoords;
            catPtr->lastNoiseCheckRoom = catPtr->roomCoords;
            catPtr->found = false;
            catPtr->target = false;
            catPtr->moving = false;
            catPtr->moveTimer = wander_delay();
            catPtr->lookDir = SOUTH;
            break;
        }
    }
}
