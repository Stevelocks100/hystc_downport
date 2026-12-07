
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
/*----- Function: interact_request -----
 PURPOSE: Try a cat on the player's tile before checking the room's bin or terminal.
 INPUT: Game model with room-local player/cat coordinates.
 OUTPUT: Calls the matching interaction handler. Invalid room/tile does nothing.
*/
void interact_request(Model *modelPtr)
{
    Vec2 roomCoords = modelPtr->player.roomCoords;
    Vec2 playerCoords = modelPtr->player.mapCoords;
    Vec2 catCoords;
    Room *roomPtr;
    int i = 0;

    /* Lookup is read-only, but this room belongs to the mutable model supplied here. */
    roomPtr = (Room *)map_room_at(&modelPtr->map, roomCoords);
    if (roomPtr == NULL || playerCoords.x < 0 || playerCoords.x >= ROOM_WIDTH ||
        playerCoords.y < 0 || playerCoords.y >= ROOM_HEIGHT)
    {
        return;
    }

    /*First checks if any cats are on the same tile as player*/
    while(i < CATS){
        catCoords = modelPtr->cats[i].roomCoords;
        if(roomCoords.x == catCoords.x && roomCoords.y == catCoords.y){
            catCoords = modelPtr->cats[i].mapCoords;
            if((playerCoords.x == catCoords.x && playerCoords.y == catCoords.y) && 
            catInteract(&modelPtr->player, &modelPtr->cats[i]))
                return;
        }
        i++;
    }

    /*Next checks for a disposal bin or terminal*/
    if(roomPtr->room[playerCoords.y][playerCoords.x].type == DISPOSALBIN){  /*not done, need to finalize Disposal model and functions*/
        disposalInteract(&modelPtr->player, &roomPtr->bin);
    }else if(roomPtr->room[playerCoords.y][playerCoords.x].type == TERMINAL){/*terminalInteract not done, need to finalize terminal model first*/
        terminalInteract(&modelPtr->player, &roomPtr->terminal);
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
