#ifndef COPYCAT_H
#define COPYCAT_H

#include "../include/types.h"
#include "../include/globals.h"
#include "vec2.h"


/* THIS NEEDS HUGE CHANGES */
typedef struct {
    int position[2]; /* Tile coordinates: [0]=column, [1]=row. */
    int state;
    bool moving;
    bool caught;
    bool render;
    Direction lookDir;
    Vec2 roomCoords; /* Room column/row; tile coordinates remain local. */
}CopyCat;

#endif
