#ifndef TERMINAL_H
#define TERMINAL_H

#include "tile.h"
#include "../include/types.h"

/*Terminal is initialized by init_map*/
typedef struct {
    int progress;
    Tile *doors[2]; /*terminal's associated door tiles*/
    UINT16 *pathRevision; /* Owning room's door-change counter. */
}Terminal;

/*----- Function: terminalInteract -----
 PURPOSE: Increments terminal progress until complete. Calls toggleDoor() if complete. Resets on toggleDoor() or !holding
 INPUT: Pointer to terminal, bool holding flag for continued interaction
 OUTPUT: Call to toggleDoor()
*/
void terminalInteract(Terminal *termPtr, bool holding);

void toggleDoor(Terminal *terminalPtr);
#endif
