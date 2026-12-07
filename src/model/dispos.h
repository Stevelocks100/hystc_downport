#ifndef DISPOSALBIN_H
#define DISPOSALBIN_H

#include  "player.h"
#include "map.h"
#include 

typedef struct {
    int index;
    bool rendered;
}DisposalBin;

void disposalInteract(Player *playerPtr, DisposalBin *disposPtr);

#endif
