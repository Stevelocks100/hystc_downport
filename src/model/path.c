#include "path.h"

/* Reverse Breadth First Search implementation for the copycat. */

/*----- Function: same_tile -----
 PURPOSE: Compare two room-local tile positions for equal column and row
          coordinates.
 INPUT: a(Vec2): First position, with column in x and row in y.
        b(Vec2): Second position, with column in x and row in y.
 OUTPUT: bool: true if both x and y coordinates match, otherwise false.
*/
static bool same_tile(Vec2 a, Vec2 b)
{
    return a.x == b.x && a.y == b.y;
}

/*----- Function: in_room -----
 PURPOSE: Check whether a tile position is inside the room's 40 by 25 tile
          grid.
 INPUT: tile(Vec2): Room-local tile position, with column in x and row in y.
 OUTPUT: bool: true for columns 0 through 39 and rows 0 through 24, otherwise
         false.
*/
static bool in_room(Vec2 tile)
{
    return tile.x >= 0 && tile.x < ROOM_WIDTH &&
           tile.y >= 0 && tile.y < ROOM_HEIGHT;
}

/*----- Function: walkable -----
 PURPOSE: Check whether a room tile is traversable by the copycat's single-tile
          footprint, including safe tiles and open doors.
 INPUT: room(const Room*): Address of the room containing the tiles to inspect.
        tile(Vec2): Room-local tile position, with column in x and row in y.
 OUTPUT: bool: true if the tile exists and the copycat can enter it, otherwise
         false.
*/
static bool walkable(const Room *room, Vec2 tile)
{
    TileType type;
    if (room == 0 || !in_room(tile))
        return false;
    type = room->room[tile.y][tile.x].type;
    return type == NORMAL || type == SAFE || type == OPENDOOR ||
           type == NOISETRAP || type == EXIT ||
           (type >= ELEVATOR_SIDE_TOP_LEFT && type <= ELEVATOR_SIDE_BOTTOM_RIGHT);
}

/*----- Function: next_tile -----
 PURPOSE: Calculate the adjacent tile in a cardinal direction without checking
          bounds or wrapping between rooms.
 INPUT: tile(Vec2): Room-local tile position, with column in x and row in y.
        direction(UINT8): Cardinal direction selected from NORTH, EAST, SOUTH
        or WEST.
 OUTPUT: Vec2: Adjacent tile coordinates, without bounds checking. An invalid
         direction leaves the position unchanged.
*/
static Vec2 next_tile(Vec2 tile, UINT8 direction)
{
    switch (direction)
    {
    case NORTH:
        tile.y--;
        break;
    case EAST:
        tile.x++;
        break;
    case SOUTH:
        tile.y++;
        break;
    case WEST:
        tile.x--;
        break;
    }
    return tile;
}

/*----- Function: init_path -----
 PURPOSE: Reset path metadata to an idle state without clearing the large
          direction and queue arrays immediately.
 INPUT: path(Path*): Address of the persistent path workspace to initialize.
 OUTPUT: Nothing.
 ASSUMPTIONS: The workspace has persistent storage. Its direction bytes are not
              usable until a complete requested field is ready.
*/
void init_path(Path *path)
{
    path->room = 0;
    path->state = PATH_IDLE;
    path->head = path->tail = path->cleared = path->steps = 0;
    path->revision = 0;
    path->target.x = path->target.y = 0;
    path->requested = path->cursor = path->destination = path->target;
    path->reverse = PATH_TARGET;
}

/*----- Function: rebuild_path -----
 PURPOSE: Invalidate the old direction field, record the current room revision
          and schedule a full clear and reverse breadth-first search.
 INPUT: path(Path*): Address of the initialized direction-field workspace for
        one active room.
 OUTPUT: Nothing.
 ASSUMPTIONS: The workspace has a valid room and traversable requested target.
*/
static void rebuild_path(Path *path)
{
    path->target = path->requested;
    path->revision = path->room->pathRevision;
    path->head = path->tail = path->cleared = path->steps = 0;
    path->cursor.x = path->cursor.y = 0;
    path->state = PATH_CLEAR;
}

/*----- Function: retarget_path -----
 PURPOSE: Redirect a completed direction field to the latest requested target.
          Update an adjacent target immediately or schedule reversal of a
          longer route. Rebuild if the new target was unreachable.
 INPUT: path(Path*): Address of the initialized direction-field workspace for
        one active room.
 OUTPUT: Nothing.
 ASSUMPTIONS: The field is complete and the requested target is a traversable
              room tile.
*/
static void retarget_path(Path *path)
{
    UINT8 direction;
    Vec2 tile;
    if (same_tile(path->target, path->requested))
        return;
    if (path->direction[path->requested.y][path->requested.x] == PATH_UNVISITED)
    {
        rebuild_path(path);
        return;
    }
    for (direction = NORTH; direction <= WEST; direction++)
    {
        tile = next_tile(path->target, direction);
        if (same_tile(tile, path->requested))
        {
            path->direction[path->target.y][path->target.x] = direction;
            path->direction[tile.y][tile.x] = PATH_TARGET;
            path->target = tile;
            return;
        }
    }
    path->cursor = path->destination = path->requested;
    path->reverse = PATH_TARGET;
    path->steps = 0;
    path->state = PATH_RETARGET;
}

/*----- Function: request_path -----
 PURPOSE: Store the requested target room and tile. Schedule a full rebuild
          after room or door changes, update a ready field or remember the
          destination while work is in progress.
 INPUT: path(Path*): Address of the initialized direction-field workspace for
        one active room.
        room(const Room*): Address of the room containing the tiles to inspect.
        target(Vec2): Room-local destination tile, with column in x and row in
        y.
 OUTPUT: Nothing.
*/
void request_path(Path *path, const Room *room, Vec2 target)
{
    const Room *previous = path->room;
    path->room = room;
    path->requested = target;
    if (!walkable(room, target))
    {
        path->state = PATH_IDLE;
        return;
    }
    if (previous != room || path->state == PATH_IDLE ||
        path->revision != room->pathRevision)
    {
        rebuild_path(path);
        return;
    }
    if (path->state == PATH_READY)
        retarget_path(path);
}

/*----- Function: clear_path_tile -----
 PURPOSE: Mark one direction-field tile as unvisited and seed the reverse
          breadth-first search when all tiles have been cleared.
 INPUT: path(Path*): Address of the initialized direction-field workspace for
        one active room.
 OUTPUT: Nothing.
 ASSUMPTIONS: The workspace is in its clearing phase with a valid cursor.
*/
static void clear_path_tile(Path *path)
{
    path->direction[path->cursor.y][path->cursor.x] = PATH_UNVISITED;
    path->cleared++;
    path->cursor.x++;
    if (path->cursor.x == ROOM_WIDTH)
    {
        path->cursor.x = 0;
        path->cursor.y++;
    }
    if (path->cleared == PATH_TILES)
    {
        path->direction[path->target.y][path->target.x] = PATH_TARGET;
        path->queue[path->tail++] = (UINT16)((path->target.y << 6) | path->target.x);
        path->state = PATH_SEARCH;
    }
}

/*----- Function: search_path_tile -----
 PURPOSE: Expand one queued tile in the reverse breadth-first search and point
          each newly reached neighbor toward it.
 INPUT: path(Path*): Address of the initialized direction-field workspace for
        one active room.
 OUTPUT: Nothing.
 ASSUMPTIONS: The search queue is nonempty. Room width is at most 64 tiles for
              packed queue coordinates.
*/
static void search_path_tile(Path *path)
{
    UINT16 packed = path->queue[path->head++];
    UINT8 direction;
    Vec2 tile, neighbour;
    tile.x = packed & 63;
    tile.y = packed >> 6;
    for (direction = NORTH; direction <= WEST; direction++)
    {
        neighbour = next_tile(tile, direction);
        if (!walkable(path->room, neighbour))
            continue;
        if (path->direction[neighbour.y][neighbour.x] != PATH_UNVISITED)
            continue;
        path->direction[neighbour.y][neighbour.x] = (UINT8)((direction + 2) & 3);
        path->queue[path->tail++] = (UINT16)((neighbour.y << 6) | neighbour.x);
    }
    if (path->head == path->tail)
        path->state = PATH_READY;
}

/*----- Function: reverse_path_tile -----
 PURPOSE: Reverse one link along an existing route to make the moved target its
          new root. Keep the field unavailable until the reversal finishes.
 INPUT: path(Path*): Address of the initialized direction-field workspace for
        one active room.
 OUTPUT: Nothing.
 ASSUMPTIONS: The workspace is in its route-reversal phase.
*/
static void reverse_path_tile(Path *path)
{
    UINT8 direction = path->direction[path->cursor.y][path->cursor.x];
    Vec2 next;
    if (direction == PATH_TARGET)
    {
        path->direction[path->cursor.y][path->cursor.x] = path->reverse;
        path->target = path->destination;
        path->state = PATH_READY;
        return;
    }
    next = next_tile(path->cursor, direction);
    if (direction > WEST || !walkable(path->room, next) ||
        ++path->steps >= PATH_TILES)
    {
        rebuild_path(path);
        return;
    }
    path->direction[path->cursor.y][path->cursor.x] = path->reverse;
    path->reverse = (UINT8)((direction + 2) & 3);
    path->cursor = next;
}

/*----- Function: tick_path -----
 PURPOSE: Perform at most the requested number of clearing, searching or
          route-reversal operations. Restart the field when the room's door
          revision changes.
 INPUT: path(Path*): Address of the initialized direction-field workspace for
        one active room.
        budget(int): Maximum number of tile operations allowed in this call.
        Zero or a negative value performs no work.
 OUTPUT: Nothing.
*/
void tick_path(Path *path, int budget)
{
    if (path->state == PATH_IDLE || budget <= 0)
        return;
    if (path->revision != path->room->pathRevision)
        rebuild_path(path);
    while (budget-- > 0)
    {
        if (path->state == PATH_READY)
        {
            retarget_path(path);
            if (path->state == PATH_READY)
                return;
        }
        switch (path->state)
        {
        case PATH_CLEAR:
            clear_path_tile(path);
            break;
        case PATH_SEARCH:
            search_path_tile(path);
            break;
        case PATH_RETARGET:
            reverse_path_tile(path);
            break;
        default:
            return;
        }
    }
}

/*----- Function: path_ready -----
 PURPOSE: Check whether the direction field is complete for the latest
          requested target and unchanged room layout.
 INPUT: path(const Path*): Address of the initialized direction-field workspace
        for one active room.
 OUTPUT: bool: true only if the field is complete, matches the requested target
         and has the current room revision.
*/
bool path_ready(const Path *path)
{
    return path->state == PATH_READY && path->room != 0 &&
           path->revision == path->room->pathRevision &&
           same_tile(path->target, path->requested);
}

/*----- Function: path_direction -----
 PURPOSE: Store the direction of the next traversable step from a tile toward
          the current target when the direction field is ready.
 INPUT: path(const Path*): Address of the initialized direction-field workspace
        for one active room.
        position(Vec2): Room-local tile position, with column in x and row in
        y.
        direction(Direction*): Address receiving the next cardinal movement
        direction on success. The value is unchanged on failure.
 OUTPUT: bool: true if a valid next step was stored, or false for an
         unavailable field, target tile, blocked tile or unreachable position.
 ASSUMPTIONS: The workspace is valid. A NULL destination pointer is rejected.
*/
bool path_direction(const Path *path, Vec2 position, Direction *direction)
{
    UINT8 step;
    if (direction == 0 || !path_ready(path) || !walkable(path->room, position))
        return false;
    step = path->direction[position.y][position.x];
    if (step > WEST || !walkable(path->room, next_tile(position, step)))
        return false;
    *direction = (Direction)step;
    return true;
}
