
#include "asynch.h"

/*must be called after sprint_request*/
/*called every tick by game loop*/
/*player.moving must be set each tick depending on input*/
/*TODO update to include */
void movement_request(bool moving, Direction moveDir, Model *modelPtr) {
    

}
/*check every tick for shift input in game loop*/
/*needs to be called before movement_request because it subtracts look penalty from player.speed*/
void sprint_request(Player *playerPtr, bool sprint)
{
    if (can_run(playerPtr->staminaBar) && sprint)
        playerPtr->speed = SPRINT_SPEED;
    else
        playerPtr->speed = WALK_SPEED;
}

void turn_request(Player *playerPtr, bool right){
    switch(playerPtr->lookDir){
        case NORTH:
            if(right)
                playerPtr->lookDir = EAST;
            else
                playerPtr->lookDir = WEST;
            break;
        case WEST:
            if(right)
                playerPtr->lookDir = NORTH;
            else
                playerPtr->lookDir = SOUTH;
            break;
        case SOUTH:
            if(right)
                playerPtr->lookDir = WEST;
            else
                playerPtr->lookDir = EAST;
            break;
        case EAST:
            if(right)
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

/*set catPtr = NULL in main game loop if no cat on tile*/
void interact_request(Player *playerPtr, Cat *catPtr, Room *roomPtr)
{
    if (catPtr != NULL)
    {
        catPtr->found = true;
        catPtr->moving = false;
    };
    return;

    switch (roomPtr->room[playerPtr->mapCoords.y][playerPtr->mapCoords.x].type) {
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
