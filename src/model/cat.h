#ifndef CAT_H
#define CAT_H

#include "../include/globals.h"
#include "vec2.h"
#include "../include/types.h"
#include <stdlib.h>
#include "map.h"

typedef struct
{
    Vec2 mapCoords;
    Vec2 roomCoords; /* Room column/row; tile coordinates remain local. */
    bool found;
    bool target; /* true while this cat is the copycat's selected target. */
    bool moving;
    int moveTimer;
    Direction lookDir; /* Facing, independent of the movement timer. */
} Cat;

void wander(Cat *catPtr);

Vec2 follow(Vec2 nextPos, Cat *catPtr[CATS]);

void initCat(Cat *catPtr, Map *mapPtr);
#endif
