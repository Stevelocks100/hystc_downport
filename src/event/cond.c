#include "cond.h"


void doorOpen(Terminal *terminalPtr)
{
    terminalPtr->doors[0]->type = OPENDOOR;
    terminalPtr->doors[1]->type = OPENDOOR;
    /*TODO implement copycat behaviour*/
    /* this will include interrupting the pathfind if the copycat happens to want to path past the door. */
}


void doorClose(Terminal *terminalPtr)
{
    terminalPtr->doors[0]->type = CLOSEDDOOR;
    terminalPtr->doors[0]->type = CLOSEDDOOR;
    /*TODO implement copycat behaviour*/
    /* this will include interrupting the pathfind if the copycat happens to want to path past the door. */
}