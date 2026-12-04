#include "player.h"

/*----- Function: initPlayer -----
 PURPOSE: Initializes players coordinates in bunker, clears playerCats of addresses, cals init_staminabar
 INPUT: Pointer to Player object stored in model
 OUTPUT: N/A
*/
void initPlayer(Player *playerPtr) {
    int i;
    playerPtr->mapCoords.x = 22;
    playerPtr->mapCoords.y = 12;
    playerPtr->roomCoords.x = 1;
    playerPtr->roomCoords.y = 3;
    i = 0;
    while(i < CATS){
        playerPtr->playerCats[i] = NULL;
        i++;
    };
    init_staminabar(&playerPtr->staminaBar);
    playerPtr->lookDir = NORTH;
    playerPtr->safe = false;
    playerPtr->flashlight = false;
    playerPtr->moving = false;
    playerPtr->speed = WALK_SPEED;
    playerPtr->move_timer = playerPtr->speed;
    playerPtr->lastMoveDir = NORTH;
}

/*receives moveVector, playerPtr, and roomPtr from asynch.movement_request()*/
void movePlayer(Vec2 moveVec, Player* playerPtr, Room* roomPtr){
    Vec2 destCoords = playerPtr->mapCoords;
    Vec2 prevPosition;
    destCoords.x += moveVec.x;
    destCoords.y += moveVec.y;

    if( destCoords.x < 0 ||                                     /*out of bounds error handling*/
        destCoords.x >=(SCREEN_WIDTH/TILE_SIZE) || 
        destCoords.y < 0 || 
        destCoords.y >= (SCREEN_HEIGHT/TILE_SIZE))
        return;

    switch(roomPtr->room[destCoords.y][destCoords.x].type) {    /*checks for destination tile type*/
        case WALL:                                              /*no movement for wall*/
        case CLOSEDDOOR:
            break;                                              /*funny idea, what if running into a wall
                                                                  stunned you*/
        case NOISETRAP:
            /*TODO implement noisetrap call*/
        case SAFE:
            playerPtr->safe = true;
        case NORMAL:
        case OPENDOOR:
        case DISPOSALBIN:
        case TERMINAL:
        case ELEVATOR:
            prevPosition.x = playerPtr->mapCoords.x;
            prevPosition.y = playerPtr->mapCoords.y;
            playerPtr->mapCoords.x = destCoords.x;
            playerPtr->mapCoords.y = destCoords.y;
            playerPtr->move_timer = playerPtr->speed;
            follow(prevPosition, playerPtr->playerCats);
            break;
    };

    
}

