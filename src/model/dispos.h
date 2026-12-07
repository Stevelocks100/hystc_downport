#ifndef DISPOSALBIN_H
#define DISPOSALBIN_H

#include "../include/types.h"

/* Pointer declarations avoid the room/map/player header cycle.
 * The definitions in player.h, cat.h and map.h must keep these matching tags.
 */
struct Player;
struct Cat;
struct Map;

typedef struct {
    int index;
    bool rendered;
}DisposalBin;

void disposalInteract(struct Player *playerPtr, DisposalBin *disposPtr);

void dispose(struct Cat *catPtr, struct Map *mapPtr, struct Player *playerPtr);

#endif
