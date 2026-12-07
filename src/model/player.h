#ifndef PLAYER_H
#define PLAYER_H

#include "../include/globals.h"
#include <stdio.h>
#include "stamina.h"
#include "room.h"
#include "vec2.h"
#include "cat.h"
#include "../include/types.h"

#define MOVE_REQUEST_ACTIVE 0x80

/* these also need big changes. */
typedef struct Player {
    Vec2 mapCoords;
    Vec2 roomCoords; /* The room the player is in with regard to the map. */
    Cat *playerCats[CATS];    /*this should point to the model's cat array*/
    StaminaBar staminaBar;
    bool flashlight;
    Direction lookDir;
    bool safe;
    bool inElevatorSideArea; /* Standing on any tile of the dotted 3x3 area of starting room. */
    volatile int speed; /* Divides PLAYER_MOVE_TICKS. */
    int move_timer; /* Remaining walking-rate ticks. zero means ready to move. */
    Direction lastMoveDir;
    bool moving;
    bool interactHeld; /* Separates one-time pickup/bin presses from held terminal use. */
    Terminal *activeTerminal; /* Movement is locked until use ends; NULL otherwise. */
    DisposalBin *activeDispos;
    volatile UINT8 move_request; /* Active bit plus Direction, published together. */
}Player;

/*----- Function: movePlayer -----
 PURPOSE: Move one tile, checking walls and the entry tile of adjacent rooms.
 INPUT: Cardinal unit vector, player and initialized map.
 OUTPUT: true on movement. Updates following cats, safe and inElevatorSideArea.
*/
bool movePlayer(Vec2 vec, Player* playerPtr, const Map* mapPtr);

bool catInteract(Player *playerPtr, Cat *catPtr);

void flashToggle(Player* player);

/*----- Function: initPlayer -----
 PURPOSE: Initializes players coordinates in bunker, clears playerCats of addresses, calls init_staminabar
 INPUT: Pointer to Player object stored in model
 OUTPUT: N/A
*/
void initPlayer(Player *playerPtr);
#endif
