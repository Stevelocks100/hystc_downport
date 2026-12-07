#include "terminal.h"
#include "../event/cond.h"
#include "../include/globals.h"

/*----- Function: terminalInteract -----
 PURPOSE: Increments terminal progress until complete. Calls toggleDoor() if complete. Resets on toggleDoor() or !holding
 INPUT: Pointer to terminal, bool holding flag for continued interaction
 OUTPUT: Call to toggleDoor()
*/
void terminalInteract(Terminal *termPtr, bool holding) {
    if(holding){
        termPtr->progress += TERM_SPEED;
        if(termPtr->progress >= TERM_INTERACT){
            toggleDoor(termPtr);
            termPtr->progress = 0;
        }
    }else
        termPtr->progress = 0;
}
    
void toggleDoor(Terminal *terminalPtr) {
    if(terminalPtr->doors[0]->type == OPENDOOR)
        doorClose(terminalPtr);
    else
        doorOpen(terminalPtr);
}
