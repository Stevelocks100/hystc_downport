#ifndef CAT_H
#define CAT_H

#include "../include/globals.h"
#include "vec2.h"
#include "../include/types.h"
#include <stdlib.h>
#include "map.h"

#define CAT_WANDER_MIN_TICKS (5 * 70)
#define CAT_WANDER_MAX_TICKS (20 * 70)
/* 5 to 20 seconds. */

/* Keep the tag: dispos.h forward-declares struct Cat to avoid circular includes. */
typedef struct Cat
{
    Vec2 mapCoords;
    Vec2 roomCoords; /* Room column/row */
    bool found;
    bool target; /* true while this cat is the copycat's selected target. */
    bool moving;
    int moveTimer; /* VBL ticks until the next unfound-cat wandering attempt. */
    Direction lookDir; /* Facing, independent of the movement timer. */
    Vec2 lastNoiseCheckPosition; /* Last tile checked for trap-entry events. */
    Vec2 lastNoiseCheckRoom;
} Cat;

/*----- Function: wander -----
 PURPOSE: Advance an unfound cat's independent wandering timer by one VBL tick.
 INPUT: Cat in the hat and map.
 OUTPUT: One random step at expiry, then a new 5-20 second wait even if blocked.
*/
void wander(Cat *catPtr, const Map *mapPtr);

/*----- Function: follow -----
 PURPOSE: Advance found cats along the player's previous tiles, across rooms.
 INPUT: Previous player tile/room and the following cat pointers.
 OUTPUT: Cats move and face along the chain, including room crossings.
         Stationary cats keep their facing. Returns the final previous tile.
*/
Vec2 follow(Vec2 nextPos, Vec2 nextRoom, Cat *catPtr[CATS]);

void initCat(Cat *catPtr, Map *mapPtr);
#endif
