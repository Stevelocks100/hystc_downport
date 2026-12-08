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
 PURPOSE: Advance held terminal use by one tick and toggle the linked door once
          when progress reaches completion. Keep completed progress full until
          release and clear progress when use ends.
 INPUT: termPtr(Terminal*): Address of the terminal whose interaction progress
        and linked doors are updated.
        holding(bool): true while terminal interaction is held, or false to
        reset its progress.
 OUTPUT: Nothing.
 ASSUMPTIONS: Call once per game tick while interaction is held. NULL terminals
              and terminals without both door links cannot advance.
*/
void terminalInteract(Terminal *termPtr, bool holding);

/*----- Function: toggleDoor -----
 PURPOSE: Toggle both halves of the terminal's linked door between open and
          closed.
 INPUT: terminalPtr(Terminal*): Address of the terminal containing pointers to
        both door halves and its room path revision.
 OUTPUT: Nothing.
*/
void toggleDoor(Terminal *terminalPtr);
#endif
