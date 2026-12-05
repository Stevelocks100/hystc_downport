#ifndef COPYCAT_H
#define COPYCAT_H

#include "../include/types.h"
#include "../include/globals.h"
#include "vec2.h"
#include "map.h"
#include "cat.h"
#include "path.h"


/* THIS NEEDS HUGE CHANGES */
typedef struct {
    Vec2 position; /* Tile coordinates. */
    int state;
    bool moving;
    bool caught;
    bool render;
    Direction lookDir;
    Vec2 roomCoords; /* Room column/row; tile coordinates remain local. */
    Cat *targetCat; /* Kept until this cat is no longer following the player. */
    Vec2 targetRoom; /* Room used by the last target-location event. */
    Path path; /* Directions for the target's room, built across game ticks. */
}CopyCat;

/*----- Function: initCopyCat -----
 PURPOSE: Initializes copycat location in upper row of map, places location randomly in room
 INPUT: Pointer to copycat object in model, Pointer to map object in model
 OUTPUT: N/A
*/
void initCopyCat(CopyCat *copycatPtr, Map *mapPtr);

/*----- Function: setCopyCatTarget -----
 PURPOSE: Retain one following cat as the copycat's target.
 INPUT: Initialized copycat, new cat or zero, and map.
 OUTPUT: Target flags updated and a new incremental field requested if needed.
*/
void setCopyCatTarget(CopyCat *copycatPtr, Cat *catPtr, const Map *mapPtr);

/*----- Function: copycat_direction -----
 PURPOSE: Expose one field lookup without moving or rendering the copycat.
 INPUT: Initialized copycat and destination direction pointer.
 OUTPUT: Valid direction only when copycat and target occupy the same room.
*/
bool copycat_direction(const CopyCat *copycatPtr, Direction *direction);


#endif
