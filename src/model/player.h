#ifndef PLAYER_H
#define PLAYER_H

#include "../include/globals.h"
#include <stdio.h>
#include "stamina.h"
#include "room.h"
#include "vec2.h"
#include "cat.h"
#include "../include/types.h"


/* these also need big changes. */
typedef struct {
    Vec2 mapCoords;
    Vec2 roomCoords; /* The room the player is in with regard to the map. */
    Cat *playerCats[CATS];    /*this should point to the model's cat array*/
    StaminaBar staminaBar;
    bool flashlight;
    Direction lookDir;
    bool safe;
    int speed;
    int move_timer;
    Direction lastMoveDir;
}Player;

void movePlayer(Vec2 vec, Player* playerPtr, Room* roomPtr);

void turn(Player player, bool right);

void flashToggle(Player* player);

/*----- Function: initPlayer -----
 PURPOSE: Initializes players coordinates in bunker, clears playerCats of addresses, cals init_staminabar
 INPUT: Pointer to Player object stored in model
 OUTPUT: N/A
*/
void initPlayer(Player *playerPtr);
void initPlayer(Player *playerPtr) {
    playerPtr->mapCoords.x = 22;
    playerPtr->mapCoords.y = 12;
    playerPtr->roomCoords.x = 1;
    playerPtr->roomCoords.y = 3;
    int i = 0;
    while(i < CATS){
        playerPtr->playerCats[i] = NULL;
    };
    init_staminabar(playerPtr->staminaBar);
    playerPtr->lookDir = NORTH;
    playerPtr->safe = false;
    playerPtr->speed = WALK_SPEED;
    playerPtr->move_timer = playerPtr->speed;
    Direction lastMoveDir = NORTH;
}
#endif
