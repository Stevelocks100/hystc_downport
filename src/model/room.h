#ifndef ROOM_H
#define ROOM_H

#include "tile.h"
#include "../include/globals.h"
#include "terminal.h"
#include "dispos.h"

/*Rooms are a 2D array of tiles*/
/* Each room has its own local tile grid. */
typedef struct {
    Tile room[ROOM_HEIGHT][ROOM_WIDTH];
    Terminal terminals[2];
    DisposalBin bin;
}Room;
#endif
