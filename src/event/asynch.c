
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
/*interact priority:unfound cat > tiletype*/
void interact_request(Model *modelPtr)
{
    Vec2 playerCoords = modelPtr->player.roomCoords;
    Vec2 catCoords;

    /*First checks if any cats are on the same tile as player*/
    int i = 0;
    while(i < CATS){
        catCoords = modelPtr->cats[i].roomCoords;
        if(playerCoords.x == catCoords.x && playerCoords.y == catCoords.y){
            playerCoords = modelPtr->player.mapCoords;
            catCoords = modelPtr->cats[i].mapCoords;
            if((playerCoords.x == catCoords.x && playerCoords.y == catCoords.y) && 
            catInteract(&modelPtr->player, &modelPtr->cats[i]))
                return;
        }
        i++;
    }

    /*Next checks for a disposal bin or terminal*/
    playerCoords = modelPtr->player.roomCoords;
    Room *roomPtr = map_room_at(&modelPtr->map, playerCoords);
    if(roomPtr->room[playerCoords.y][playerCoords.x].type == DISPOSALBIN){  /*not done, need to finalize Disposal model and functions*/
        disposalInteract(&modelPtr->player, &modelPtr->disposal);
    }else if(roomPtr->room[playerCoords.y][playerCoords.x].type == TERMINAL){/*terminalInteract not done, need to finalize terminal model first*/
        terminalInteract(&modelPtr->player, &modelPtr->terminals[0]);   
    }
    return;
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
