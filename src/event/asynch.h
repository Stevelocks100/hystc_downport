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
 PURPOSE: Change speed while preserving elapsed time in the current step interval.
 INPUT: Player and whether either Shift key is held.
 OUTPUT: New speed and rescaled remaining timer. An idle timer stays zero.
*/
void sprint_request(Player *playerPtr, bool sprint);

void turn_request(Player *playerPtr, bool right);


/*called in game loop if q depressed*/
void flashlight_toggle_request(Player *playerPtr);

/*----- Function: interact_request -----
 PURPOSE: Pick up cats once per press, or hold E facing an adjacent terminal.
 INPUT: Model and current held interaction state. Call once per VBL.
 OUTPUT: Timed terminal progress and movement lock. release/turning away cancels.
         Disposal interaction remains a placeholder.
*/
void interact_request(Model *modelPtr, bool interacting);

void look_dir_request(Player *playerPtr, bool right);


#endif
