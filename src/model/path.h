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
 PURPOSE: Reset path metadata to an idle state without clearing the large
          direction and queue arrays immediately.
 INPUT: path(Path*): Address of the persistent path workspace to initialize.
 OUTPUT: Nothing.
 ASSUMPTIONS: The workspace has persistent storage. Its direction bytes are not
              usable until a complete requested field is ready.
*/
void init_path(Path *path);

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
void request_path(Path *path, const Room *room, Vec2 target);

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
void tick_path(Path *path, int budget);

/*----- Function: path_ready -----
 PURPOSE: Check whether the direction field is complete for the latest
          requested target and unchanged room layout.
 INPUT: path(const Path*): Address of the initialized direction-field workspace
        for one active room.
 OUTPUT: bool: true only if the field is complete, matches the requested target
         and has the current room revision.
*/
bool path_ready(const Path *path);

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
bool path_direction(const Path *path, Vec2 position, Direction *direction);

#endif
