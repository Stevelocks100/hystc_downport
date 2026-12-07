#include "terminal.h"
#include "../event/cond.h"
#include "../include/globals.h"

/*----- Function: terminalInteract -----
 PURPOSE: Advance one interaction tick, toggling once until the key is released.
 INPUT: Terminal and whether interaction is held. Call once per VBL.
 OUTPUT: Progress stays full after completion. releasing resets it to zero.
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
    
void toggleDoor(Terminal *terminalPtr) {
    if (terminalPtr == 0 || terminalPtr->doors[0] == 0 || terminalPtr->doors[1] == 0)
        return;
    if(terminalPtr->doors[0]->type == OPENDOOR)
        doorClose(terminalPtr);
    else
        doorOpen(terminalPtr);
}
