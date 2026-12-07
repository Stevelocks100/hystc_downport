#ifndef CAT_H
#define CAT_H

#include "../include/globals.h"
#include "vec2.h"
#include "../include/types.h"
#include <stdlib.h>
#include "map.h"

/* Keep the tag: dispos.h forward-declares struct Cat to avoid circular includes. */
typedef struct Cat
{
    Vec2 mapCoords;
    Vec2 roomCoords; /* Room column/row */
    bool found;
    bool target; /* true while this cat is the copycat's selected target. */
    bool moving;
    int moveTimer;
    Direction lookDir; /* Facing, independent of the movement timer. */
    Vec2 lastNoiseCheckPosition; /* Last tile checked for trap-entry events. */
    Vec2 lastNoiseCheckRoom;
} Cat;

void wander(Cat *catPtr);

/*----- Function: follow -----
 PURPOSE: Advance found cats along the player's previous tiles, across rooms.
 INPUT: Previous player tile/room and the following cat pointers.
 OUTPUT: Cats move along the chain. returns the final previous tile.
*/
Vec2 follow(Vec2 nextPos, Vec2 nextRoom, Cat *catPtr[CATS]);

void initCat(Cat *catPtr, Map *mapPtr);
#endif
