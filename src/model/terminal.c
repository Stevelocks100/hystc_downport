#include "terminal.h"
#include "../event/cond.h"
#include "../include/globals.h"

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
void terminalInteract(Terminal *termPtr, bool holding) {
    if (termPtr == 0)
        return;
    if (!holding || termPtr->doors[0] == 0 || termPtr->doors[1] == 0)
    {
        termPtr->progress = 0;
        return;
    }
    if (termPtr->progress >= TERM_INTERACT)
        return;
    termPtr->progress += TERM_SPEED;
    if (termPtr->progress >= TERM_INTERACT)
    {
        termPtr->progress = TERM_INTERACT;
        toggleDoor(termPtr);
    }
}
    
/*----- Function: toggleDoor -----
 PURPOSE: Toggle both halves of the terminal's linked door between open and
          closed.
 INPUT: terminalPtr(Terminal*): Address of the terminal containing pointers to
        both door halves and its room path revision.
 OUTPUT: Nothing.
*/
void toggleDoor(Terminal *terminalPtr) {
    if (terminalPtr == 0 || terminalPtr->doors[0] == 0 || terminalPtr->doors[1] == 0)
        return;
    if(terminalPtr->doors[0]->type == OPENDOOR)
        doorClose(terminalPtr);
    else
        doorOpen(terminalPtr);
}
