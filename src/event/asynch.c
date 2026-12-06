
#include "asynch.h"

/*----- Function: movement_request -----
 PURPOSE: Publish held movement and direction together for the next VBL.
 INPUT: Whether movement is held, its direction and the game model.
 OUTPUT: One request byte. Does not move the player or restart its timer.
*/
void movement_request(bool moving, Direction moveDir, Model *modelPtr)
{
    modelPtr->player.move_request = moving ? (UINT8)(MOVE_REQUEST_ACTIVE | (UINT8)moveDir) : 0;
}

/*----- Function: sprint_request -----
 PURPOSE: Select the divisor used by the continuously cycling movement timer.
 INPUT: Player and whether either Shift key is held.
 OUTPUT: Speed 2 while held, otherwise 1.
*/
void sprint_request(Player *playerPtr, bool sprint)
{
    playerPtr->speed = sprint ? SPRINT_SPEED : WALK_SPEED;
}

void turn_request(Player *playerPtr, bool right)
{
    switch (playerPtr->lookDir)
    {
    case NORTH:
        if (right)
            playerPtr->lookDir = EAST;
        else
            playerPtr->lookDir = WEST;
        break;

    case WEST:
        if (right)
            playerPtr->lookDir = NORTH;
        else
            playerPtr->lookDir = SOUTH;
        break;

    case SOUTH:
        if (right)
            playerPtr->lookDir = WEST;
        else
            playerPtr->lookDir = EAST;
        break;
        
    case EAST:
        if (right)
            playerPtr->lookDir = SOUTH;
        else
            playerPtr->lookDir = NORTH;
        break;
    }
}

/*called in game loop if q depressed*/
void flashlight_toggle_request(Player *playerPtr)
{
    playerPtr->flashlight = !playerPtr->flashlight;
}

/* IMPLEMENT INTERACT REQUEST SOON PLZ*/

/*set catPtr = NULL in main game loop if no cat on tile*/
void interact_request(Player *playerPtr, Cat *catPtr, Room *roomPtr)
{
    if (catPtr != NULL)
    {
        catPtr->found = true;
        catPtr->moving = false;
    };
    return;

    switch (roomPtr->room[playerPtr->mapCoords.y][playerPtr->mapCoords.x].type)
    {
    case DISPOSALBIN:
        /*TODO implement disposal bin*/
        break;
    case TERMINAL:
        updateTermProgress(&roomPtr->terminals[0]);
        break;
    };
}

void look_dir_request(Player *playerPtr, bool right)
{
    switch (playerPtr->lookDir)
    {
    case NORTH:
        if (right)
        {
            playerPtr->lookDir = EAST;
        }
        else
        {
            playerPtr->lookDir = WEST;
        }
        break;
    case EAST:
        if (right)
        {
            playerPtr->lookDir = SOUTH;
        }
        else
        {
            playerPtr->lookDir = NORTH;
        }
        break;
    case SOUTH:
        if (right)
        {
            playerPtr->lookDir = WEST;
        }
        else
        {
            playerPtr->lookDir = EAST;
        }
        break;
    case WEST:
        if (right)
        {
            playerPtr->lookDir = NORTH;
        }
        else
        {
            playerPtr->lookDir = SOUTH;
        }
        break;
    };
}
