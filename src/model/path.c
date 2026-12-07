#include "path.h"

/* Reverse Breadth First Search implementation for the copycat. */

/*----- Function: same_tile -----
 PURPOSE: Compare two room-local tile coordinates.
 INPUT: Two coordinates.
 OUTPUT: true when both coordinates match.
*/
static bool same_tile(Vec2 a, Vec2 b)
{
    return a.x == b.x && a.y == b.y;
}

/*----- Function: in_room -----
 PURPOSE: Check coordinates before indexing the room or direction field.
 INPUT: Room-local coordinates.
 OUTPUT: true for an existing tile.
*/
static bool in_room(Vec2 tile)
{
    return tile.x >= 0 && tile.x < ROOM_WIDTH &&
           tile.y >= 0 && tile.y < ROOM_HEIGHT;
}

/*----- Function: walkable -----
 PURPOSE: Identify tiles the copycat can enter using its single-tile footprint.
 INPUT: Room and coordinates.
 OUTPUT: false for solid objects, safe spots, closed doors or invalid tiles.
*/
static bool walkable(const Room *room, Vec2 tile)
{
    TileType type;
    if (room == 0 || !in_room(tile))
        return false;
    type = room->room[tile.y][tile.x].type;
    return type == NORMAL || type == OPENDOOR ||
           type == NOISETRAP || type == EXIT ||
           (type >= ELEVATOR_SIDE_TOP_LEFT && type <= ELEVATOR_SIDE_BOTTOM_RIGHT);
}

/*----- Function: next_tile -----
 PURPOSE: Find the neighbour in one of the four movement directions.
 INPUT: Starting coordinates and direction.
 OUTPUT: Neighbour coordinates.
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
 PURPOSE: Reset path metadata. the large arrays are cleared over future ticks.
 INPUT: Path workspace.
 OUTPUT: Idle field with no room or usable directions.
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
 PURPOSE: Schedule a full BFS after initialization or a room change (eg door closing).
 INPUT: Path whose room and requested target have been assigned.
 OUTPUT: Clearing scheduled.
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
 PURPOSE: Follow an adjacent cat cheaply, or schedule reversal of a longer route.
 INPUT: Completed field and latest requested target.
 OUTPUT: New target is cleared to PATH_TARGET to prevent direction loops.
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
 PURPOSE: Receive a cat-location event without restarting a running search.
 INPUT: Path, current target room, and current target tile.
 OUTPUT: Rebuild on room/door changes. otherwise update or remember the target.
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
 PURPOSE: Clear one direction byte, using coordinates rather than division.
 INPUT: Path in its clearing phase.
 OUTPUT: Next tile cleared, or BFS seeded when clearing finishes.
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
 PURPOSE: Expand one reverse-BFS tile and point new neighbours back toward it.
 INPUT: Path with a non-empty search queue.
 OUTPUT: At most four neighbours queued (each tile can only be queued once).
         Six bits encode x (room width must be at most 64).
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
 PURPOSE: Re-root one link of an existing route after a multi-tile cat move.
 INPUT: Path in retargeting phase.
 OUTPUT: One arrow reversed. The field stays unavailable until reversal ends.
         Target movement during reversal is handled after this route finishes.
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
 PURPOSE: Share clearing, searching and long target updates across game ticks.
 INPUT: Initialized workspace and positive tile-work budget.
 OUTPUT: At most budget tile operations. Door changes invalidate any phase.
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
 PURPOSE: Prevent movement using partial or stale direction fields.
 INPUT: Initialized path.
 OUTPUT: true only for the requested target and unchanged room layout.
*/
bool path_ready(const Path *path)
{
    return path->state == PATH_READY && path->room != 0 &&
           path->revision == path->room->pathRevision &&
           same_tile(path->target, path->requested);
}

/*----- Function: path_direction -----
 PURPOSE: Supply a safe next step without running a search.
 INPUT: Path, copycat tile, and output direction pointer.
 OUTPUT: false for unavailable fields, blocked/unreachable tiles or the target.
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
