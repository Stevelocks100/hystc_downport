#include "cat.h"
#include "model.h"

/*----- Function: wander_delay -----
 PURPOSE: Choose a random wait of 5 to 20 seconds for a cat's next wandering
          attempt.
 INPUT: Nothing.
 OUTPUT: int: Wait from 350 through 1400 game ticks, including both endpoints.
*/
static int wander_delay(void)
{
    return CAT_WANDER_MIN_TICKS +
           rand() % (CAT_WANDER_MAX_TICKS - CAT_WANDER_MIN_TICKS + 1);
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

/*----- Function: move_wandering_cat -----
 PURPOSE: Attempt one step in the cat's facing direction, wrapping at room
          edges and rejecting solid tiles, missing rooms and the starting room.
 INPUT: catPtr(Cat*): Address of the cat whose state is read or updated.
        mapPtr(const Map*): Address of the initialized map containing all ten
        rooms.
 OUTPUT: bool: true if the cat moved to a traversable destination, otherwise
         false.
 ASSUMPTIONS: The cat and map are valid and the facing is NORTH, EAST, SOUTH or
              WEST.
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
    if (tile == NULL || isSolid(tile->type))
        return false;
    catPtr->mapCoords = position;
    catPtr->roomCoords = room;
    return true;
}

/*----- Function: wander -----
 PURPOSE: Advance an unfound cat's wandering timer by one tick. On expiry,
          attempt one random step and start a new wait even if the step is
          blocked. Stored cats remain stationary.
 INPUT: catPtr(Cat*): Address of the cat whose state is read or updated.
        mapPtr(const Map*): Address of the initialized map containing all ten
        rooms.
 OUTPUT: Nothing.
*/
void wander(Cat *catPtr, const Map *mapPtr)
{
    if (catPtr == NULL)
        return;
    catPtr->moving = false;
    if (catPtr->found || catPtr->stored || catPtr->missing || mapPtr == NULL)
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
 PURPOSE: Face a cat toward its next tile, including when that tile is across a
          room boundary. Preserve its facing if it stays in place.
 INPUT: catPtr(Cat*): Address of the cat whose state is read or updated.
        nextPos(Vec2): Room-local destination tile, with column in x and row in
        y.
        nextRoom(Vec2): Map-grid destination room, with column in x and row in
        y.
 OUTPUT: Nothing.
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
 PURPOSE: Move each found cat into the previous position of the player or
          preceding cat and update its facing. Preserve the order of the
          following list across room changes.
 INPUT: nextPos(Vec2): Player's previous room-local tile, passed down the
        following chain.
        nextRoom(Vec2): Player's previous map-grid room, passed down the
        following chain.
        catPtr(Cat*[CATS]): Array of CATS following-cat pointers in following
        order. NULL entries and cats that are not found are skipped.
 OUTPUT: Vec2: Previous tile position of the last moved cat, or nextPos if no
         cat moved.
*/
Vec2 follow(Vec2 nextPos, Vec2 nextRoom, Cat *catPtr[CATS])
{
    int i = 0;
    Vec2 lastPos, lastRoom;
    while (i < CATS)
    {
        if (catPtr[i] == NULL || !catPtr[i]->found || catPtr[i]->stored)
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
 PURPOSE: Place a cat on a random floor or noise-trap tile outside the starting
          room. Reset its storage, following, fake-cat, target, shaking and wandering
          state.
 INPUT: catPtr(Cat*): Address of the cat object to initialize or respawn.
        mapPtr(Map*): Address of the initialized map containing all ten rooms.
 OUTPUT: Nothing.
 ASSUMPTIONS: The map contains at least one floor or noise-trap tile in rooms 0
              through 8. Selection retries until it finds one.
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
            catPtr->stored = false;
            catPtr->fake = catPtr->missing = false;
            catPtr->patience = 120 * 70;
            catPtr->shakeTimer = catPtr->shakeTicks = 0;
            catPtr->shakeX = catPtr->shakeY = 0;
            catPtr->target = false;
            catPtr->moving = false;
            catPtr->moveTimer = wander_delay();
            catPtr->lookDir = SOUTH;
            break;
        }
    }
}

/*----- Function: elevator_tile_free -----
 PURPOSE: Check whether an elevator interior tile is unoccupied by a present cat.
 INPUT: model(const Model*): Address of the live game model.
        row(int): Starting-room tile row to inspect.
        column(int): Starting-room tile column to inspect.
 OUTPUT: bool: true for an empty elevator interior tile, otherwise false.
*/
static bool elevator_tile_free(const Model *model, int row, int column)
{
    int index;
    const Cat *cat;
    if (model->map.rooms[9].room[row][column].type != ELEVATOR)
        return false;
    for (index = 0; index < CATS; index++)
    {
        cat = &model->cats[index];
        if (!cat->missing && cat->roomCoords.x == 1 && cat->roomCoords.y == 3 &&
            cat->mapCoords.x == column && cat->mapCoords.y == row)
            return false;
    }
    return true;
}


/*----- Function: store_cat -----
 PURPOSE: Place one real follower in an empty elevator tile and stop its movement.
 INPUT: model(Model*): Address of the live game model.
        cat(Cat*): Address of the real following cat to store.
 OUTPUT: bool: true if the cat was stored, or false if no tile was available.
*/
bool store_cat(Model *model, Cat *cat)
{
    int row, column;
    for (row = 0; row < ROOM_HEIGHT; row++)
        for (column = 0; column < ROOM_WIDTH; column++)
            if (elevator_tile_free(model, row, column))
            {
                if (model->copycat.targetCat == cat)
                    setCopyCatTarget(&model->copycat, 0, &model->map);
                cat->mapCoords.x = column;
                cat->mapCoords.y = row;
                cat->roomCoords = model->player.roomCoords;
                cat->stored = true;
                cat->moving = cat->target = false;
                cat->moveTimer = 0;
                cat->lastNoiseCheckPosition = cat->mapCoords;
                cat->lastNoiseCheckRoom = cat->roomCoords;
                model->storedCats++;
                return true;
            }
    return false;
}
