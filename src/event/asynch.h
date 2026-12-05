#ifndef ASYNCH_H
#define ASYNCH_H

#include "../include/globals.h"
#include "../include/types.h"
#include "../model/model.h"

/*must be called after sprint_request*/
/*called every tick by game loop*/
/*player.moving must be set each tick depending on input*/
void movement_request(bool moving, Direction moveDir, Model *modelPtr);

/*check every tick for shift input in game loop*/
/*needs to be called before movement_request because it subtracts look penalty from player.speed*/
void sprint_request(Player *playerPtr, bool sprint);

void turn_request(Player *playerPtr, bool right);


/*called in game loop if q depressed*/
void flashlight_toggle_request(Player *playerPtr);

/*set catPtr = NULL in main game loop if no cat on tile*/

void interact_request(Player *playerPtr, Cat *catPtr, Room *roomPtr);

void look_dir_request(Player *playerPtr, bool right);


#endif
