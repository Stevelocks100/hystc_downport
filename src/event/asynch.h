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

/*----- Function: interact_request -----
 PURPOSE: Determines the object being interacted with, then calls appropriate interaction handler function.
 INPUT: Pointer to game moddel, bool hold for held interactions(Terminal)
 OUTPUT: Call to specific object interaction object
 Object Interaction Priority: Cat > Disposal Bin | Terminal
*/
void interact_request(Model *modelPtr, bool interacting);

void look_dir_request(Player *playerPtr, bool right);


#endif
