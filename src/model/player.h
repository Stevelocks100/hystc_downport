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
    int graceRooms; /* Protected non-starting room entries: 3 initially, 4 for fake disposal. */
    bool flashlight;
    Direction lookDir;
    bool safe;
    bool inElevatorSideArea; /* Standing on any tile of the dotted 3x3 area of starting room. */
    volatile int speed; /* Divides PLAYER_MOVE_TICKS. */
    int move_timer; /* Remaining walking-rate ticks. zero means ready to move. */
    Direction lastMoveDir;
    bool moving;
    bool interactHeld; /* Tracks pickup presses, disposal releases and held terminal use. */
    bool interactBlocked; /* Ignore interaction until E is released after closing disposal. */
    Terminal *activeTerminal; /* Movement is locked until use ends; NULL otherwise. */
    DisposalBin *activeDispos;
    volatile UINT8 move_request; /* Active bit plus Direction, published together. */
}Player;

/*----- Function: movePlayer -----
 PURPOSE: Attempt one cardinal tile step, checking the destination room and
          tile for collisions. On success, update player position, safe-area
          flags and the following cats.
 INPUT: vec(Vec2): Cardinal unit step. Use (0,-1) north, (1,0) east, (0,1)
        south or (-1,0) west.
        playerPtr(Player*): Address of the player whose state is read or
        updated.
        mapPtr(const Map*): Address of the initialized map containing all ten
        rooms.
 OUTPUT: bool: true if the player moved, or false if terminal use, disposal
         selection, invalid movement or a blocked destination prevented it.
 ASSUMPTIONS: Player and map pointers are valid. This operation attempts a step
              immediately and does not enforce the movement interval.
*/
bool movePlayer(Vec2 vec, Player* playerPtr, const Map* mapPtr);

/*----- Function: catInteract -----
 PURPOSE: Add an available cat to the first free slot in the player's following
          list, mark it found, start its patience timer and request a meow.
 INPUT: playerPtr(Player*): Address of the player whose state is read or
        updated.
        catPtr(Cat*): Address of the cat whose state is read or updated.
 OUTPUT: bool: true if the cat was added to the following list, or false if it
         is already found, stored, missing or the list is full.
 ASSUMPTIONS: Both pointers are valid. The caller checks that the player is
              close enough to collect the cat.
*/
bool catInteract(Player *playerPtr, Cat *catPtr);

/*----- Function: flashToggle -----
 PURPOSE: Reserve the interface for toggling a player's flashlight. This
          declaration has no implementation in the current module.
 INPUT: player(Player*): Address of the player whose state is read or updated.
 OUTPUT: Nothing.
 ASSUMPTIONS: The declaration is currently unused. Calling it requires an
              implementation to be supplied.
*/
void flashToggle(Player* player);

/*----- Function: initPlayer -----
 PURPOSE: Place the player in the starting room, clear the following list, fill
          stamina and reset controls, facing and flashlight state. Grant three
          protected non-starting room entries.
 INPUT: playerPtr(Player*): Address of the player object to initialize.
 OUTPUT: Nothing.
*/
void initPlayer(Player *playerPtr);
#endif
