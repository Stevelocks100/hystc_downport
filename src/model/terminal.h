#ifndef TERMINAL_H
#define TERMINAL_H

#include "tile.h"
#include "../include/types.h"

typedef struct {
    int progress;
    Tile *doors[2]; /*terminal's associated door tiles*/
    UINT16 *pathRevision; /* Owning room's door-change counter. */
}Terminal;

void updateTermProgress(Terminal *terminalPtr);

void toggleDoor(Terminal *terminalPtr);
#endif
