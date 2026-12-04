#ifndef COPYCAT_H
#define COPYCAT_H

#include "../include/types.h"
#include "../include/globals.h"
#include "vec2.h"
#include "map.h"


/* THIS NEEDS HUGE CHANGES */
typedef struct {
    Vec2 position; /* Tile coordinates. */
    int state;
    bool moving;
    bool caught;
    bool render;
    Direction lookDir;
    Vec2 roomCoords; /* Room column/row; tile coordinates remain local. */
}CopyCat;

/*----- Function: initCopyCat -----
 PURPOSE: Initializes copycat location in upper row of map, places location randomly in room
 INPUT: Pointer to copycat object in model, Pointer to map object in model
 OUTPUT: N/A
*/
void initCopyCat(CopyCat *copycatPtr, Map *mapPtr);


#endif
