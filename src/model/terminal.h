#ifndef TERMINAL_H
#define TERMINAL_H

#include "tile.h"
#include "../include/types.h"
#include "vec2.h"

/*Terminal is initialized by init_map*/
typedef struct {
    int progress;
    Vec2 position; /* Room-local terminal tile, used by its progress overlay. */
    Tile *doors[2]; /*terminal's associated door tiles*/
    UINT16 *pathRevision; /* Owning room's door-change counter. */
}Terminal;

/*----- Function: terminalInteract -----
 PURPOSE: Advance one interaction tick, toggling once until the key is released.
 INPUT: Terminal and whether interaction is held. Call once per VBL.
 OUTPUT: Progress stays full after completion. releasing resets it to zero.
*/
void terminalInteract(Terminal *termPtr, bool holding);

void toggleDoor(Terminal *terminalPtr);
#endif
