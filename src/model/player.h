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
    bool moving;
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
#endif
