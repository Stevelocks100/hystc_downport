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
 PURPOSE: Receive a cat-location event without restarting a running search.
 INPUT: Path, current target room, and current target tile.
 OUTPUT: Rebuild on room/door changes. otherwise update or remember the target.
*/
void request_path(Path *path, const Room *room, Vec2 target);

/*----- Function: tick_path -----
 PURPOSE: Share clearing, searching and long target updates across game ticks.
 INPUT: Initialized workspace and positive tile-work budget.
 OUTPUT: At most budget tile operations. Door changes invalidate any phase.
*/
void tick_path(Path *path, int budget);

/*----- Function: path_ready -----
 PURPOSE: Prevent movement using partial or stale direction fields.
 INPUT: Initialized path.
 OUTPUT: true only for the requested target and unchanged room layout.
*/
bool path_ready(const Path *path);

/*----- Function: path_direction -----
 PURPOSE: Supply a safe next step without running a search.
 INPUT: Path, copycat tile, and output direction pointer.
 OUTPUT: false for unavailable fields, blocked/unreachable tiles or the target.
*/
bool path_direction(const Path *path, Vec2 position, Direction *direction);

#endif
