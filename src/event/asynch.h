#ifndef ASYNCH_H
#define ASYNCH_H

#include "../include/globals.h"
#include "../include/types.h"
#include "../model/model.h"

/*----- Function: movement_request -----
 PURPOSE: Store whether movement is requested and the requested direction in
          the player's movement request byte.
 INPUT: moving(bool): true while movement is requested, or false to clear the
        active movement request.
        moveDir(Direction): Requested movement direction selected from NORTH,
        EAST, SOUTH or WEST.
        modelPtr(Model*): Address of the initialized game model containing the
        player, map, cats and encounter state.
 OUTPUT: Nothing.
*/
void movement_request(bool moving, Direction moveDir, Model *modelPtr);

/*----- Function: sprint_request -----
 PURPOSE: Set the player's speed divisor for walking or sprinting and adjust
          the remaining movement interval to preserve time already elapsed.
 INPUT: playerPtr(Player*): Address of the player whose state is read or
        updated.
        sprint(bool): true to select sprint speed, or false to select walking
        speed.
 OUTPUT: Nothing.
*/
void sprint_request(Player *playerPtr, bool sprint);

/*----- Function: turn_request -----
 PURPOSE: Rotate the player's facing direction by 90 degrees to the left or
          right.
 INPUT: playerPtr(Player*): Address of the player whose state is read or
        updated.
        right(bool): true to turn clockwise by 90 degrees, or false to turn
        counterclockwise.
 OUTPUT: Nothing.
*/
void turn_request(Player *playerPtr, bool right);


/*----- Function: flashlight_toggle_request -----
 PURPOSE: Toggle the player's flashlight between on and off and request a
          switch click sound.
 INPUT: playerPtr(Player*): Address of the player whose state is read or
        updated.
 OUTPUT: Nothing.
*/
void flashlight_toggle_request(Player *playerPtr);

/*----- Function: interact_request -----
 PURPOSE: Collect cats on a new interaction press or advance an adjacent
          terminal while interaction is held. Terminal use locks movement and
          ends on release or when facing away. Releasing interaction while
          facing a disposal bin opens its display and stops player movement.
          Ignore interaction after disposal closes until E is released.
 INPUT: modelPtr(Model*): Address of the initialized game model containing the
        player, map, cats and encounter state.
        interacting(bool): true while interaction is held, or false to release
        the current interaction.
 OUTPUT: Nothing.
*/
void interact_request(Model *modelPtr, bool interacting);

/*----- Function: look_dir_request -----
 PURPOSE: Rotate the player's facing direction by 90 degrees to the left or
          right.
 INPUT: playerPtr(Player*): Address of the player whose state is read or
        updated.
        right(bool): true to turn clockwise by 90 degrees, or false to turn
        counterclockwise.
 OUTPUT: Nothing.
*/
void look_dir_request(Player *playerPtr, bool right);


#endif
