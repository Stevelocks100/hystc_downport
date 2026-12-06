#ifndef ASYNCH_H
#define ASYNCH_H

#include "../include/globals.h"
#include "../include/types.h"
#include "../model/model.h"

/*----- Function: movement_request -----
 PURPOSE: Publish held movement and direction together for the next VBL.
 INPUT: Whether movement is held, its direction and the game model.
 OUTPUT: One request byte. Does not move the player or restart its timer.
*/
void movement_request(bool moving, Direction moveDir, Model *modelPtr);

/*----- Function: sprint_request -----
 PURPOSE: Select the divisor used by the continuously cycling movement timer.
 INPUT: Player and whether either Shift key is held.
 OUTPUT: Speed 2 while held, otherwise 1.
*/
void sprint_request(Player *playerPtr, bool sprint);

void turn_request(Player *playerPtr, bool right);


/*called in game loop if q depressed*/
void flashlight_toggle_request(Player *playerPtr);

/*set catPtr = NULL in main game loop if no cat on tile*/

void interact_request(Player *playerPtr, Cat *catPtr, Room *roomPtr);

void look_dir_request(Player *playerPtr, bool right);


#endif
