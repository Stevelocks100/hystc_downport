#ifndef DISPOSALBIN_H
#define DISPOSALBIN_H

#include "../include/types.h"

/* Pointer declarations avoid the room/map/player header cycle.
 * The definitions in player.h, cat.h and map.h must keep these matching tags.
 */
struct Player;
struct Cat;
struct Map;

typedef struct {
    int index;
    bool visible;
}DisposalBin;

/*----- Function: disposalInteract -----
 PURPOSE: Open the bin's cat-selection display at the first entry and stop
          the player's movement and sprinting.
 INPUT: playerPtr(struct Player*): Address of the player whose state is read or
        updated.
        disposPtr(DisposalBin*): Address of the disposal-bin state whose
        display-request flag is set.
 OUTPUT: Nothing.
 ASSUMPTIONS: Both pointers are valid.
*/
void disposalInteract(struct Player *playerPtr, DisposalBin *disposPtr);

/*----- Function: disposalSelect -----
 PURPOSE: Move the selection through following cats and Done, stopping at the
          first or last entry.
 INPUT: playerPtr(struct Player*): Address of the player with an open bin.
        direction(int): Negative for upwards or positive for downwards.
 OUTPUT: Nothing.
*/
void disposalSelect(struct Player *playerPtr, int direction);

/*----- Function: disposalClose -----
 PURPOSE: Close the disposal display, clear movement and block interaction
          until E has been released.
 INPUT: playerPtr(struct Player*): Address of the player leaving the display.
 OUTPUT: Nothing.
*/
void disposalClose(struct Player *playerPtr);

/*----- Function: disposalConfirm -----
 PURPOSE: Discard the selected following cat or close the display on Done.
 INPUT: playerPtr(struct Player*): Address of the player with an open bin.
        mapPtr(struct Map*): Address of the map used to respawn discarded cats.
 OUTPUT: Nothing.
*/
void disposalConfirm(struct Player *playerPtr, struct Map *mapPtr);

/*----- Function: dispose -----
 PURPOSE: Remove a found cat from the following list, preserve the order of the
          remaining cats and reinitialize the removed cat. Disposing of a fake
          grants four protected room entries.
 INPUT: catPtr(struct Cat*): Address of the cat whose state is read or updated.
        mapPtr(struct Map*): Address of the initialized map containing all ten
        rooms.
        playerPtr(struct Player*): Address of the player whose state is read or
        updated.
        disposPtr(DisposalBin*): Address of the bin whose selection moves up
        after removal, or NULL when no selection needs updating.
 OUTPUT: Nothing.
 ASSUMPTIONS: Pointers are valid and a found cat belongs to this player. The
              map contains a valid respawn tile.
*/
void dispose(struct Cat *catPtr, struct Map *mapPtr, struct Player *playerPtr,
             DisposalBin *disposPtr);

#endif
