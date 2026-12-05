#ifndef PATH_H
#define PATH_H

#include "map.h"
#include "../include/types.h"
#include "../include/globals.h"

#define PATH_TILES (ROOM_WIDTH * ROOM_HEIGHT)

#define PATH_UNVISITED 4
#define PATH_TARGET 5

typedef enum {PATH_IDLE, PATH_CLEAR, PATH_SEARCH, PATH_RETARGET, PATH_READY} PathState;

/* One workspace for the copycat's active room, rather than one per map room.
 * Direction bytes use NORTH/EAST/SOUTH/WEST, or the two status values above.
 * Keep this in the model, not as a local variable on the Atari stack.
 */
typedef struct {
    UINT8 direction[ROOM_HEIGHT][ROOM_WIDTH];
    UINT16 queue[PATH_TILES]; /* Packed x/y coordinates; each tile queued once. */
    UINT16 head, tail, cleared, revision, steps;
    const Room *room;
    Vec2 target, requested, cursor, destination;
    UINT8 reverse;
    PathState state;
} Path;

/*----- Function: init_path -----
 PURPOSE: Reset the workspace without clearing all its tiles in one call.
 INPUT: Pointer to a path stored in the model.
 OUTPUT: Idle path; its direction bytes must not be read until ready.
*/
void init_path(Path *path);

/*----- Function: request_path -----
 PURPOSE: Report the target cat's current room/tile and detect door changes.
 INPUT: Initialized path, room pointer, and target tile coordinates.
 OUTPUT: Starts a rebuild or changes the target. No full-room loop here.
         Repeated requests while building do not restart an unchanged room.
*/
void request_path(Path *path, const Room *room, Vec2 target);

/*----- Function: tick_path -----
 PURPOSE: Advance clearing, BFS or a multi-tile target update by bounded work.
 INPUT: Initialized path and maximum tile operations for this game tick.
 OUTPUT: Partially built or ready field. No movement or rendering occurs here.
*/
void tick_path(Path *path, int budget);

/*----- Function: path_ready -----
 PURPOSE: Check that the whole field matches the current room and target.
 INPUT: Initialized path.
 OUTPUT: false while building, retargeting, or invalidated by a door change.
*/
bool path_ready(const Path *path);

/*----- Function: path_direction -----
 PURPOSE: Read one safe copycat step from a completed direction field.
 INPUT: Path, current tile, and destination for the movement direction.
 OUTPUT: true with a direction, or false at the target/unreachable/unfinished.
*/
bool path_direction(const Path *path, Vec2 position, Direction *direction);

#endif
