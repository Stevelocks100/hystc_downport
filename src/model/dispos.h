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
 PURPOSE: Select the player's active disposal bin and mark its cat-selection
          display as visible.
 INPUT: playerPtr(struct Player*): Address of the player whose state is read or
        updated.
        disposPtr(DisposalBin*): Address of the disposal-bin state whose
        display-request flag is set.
 OUTPUT: Nothing.
 ASSUMPTIONS: Both pointers are valid. The cat-selection interface remains
              unfinished.
*/
void disposalInteract(struct Player *playerPtr, DisposalBin *disposPtr);

/*----- Function: dispose -----
 PURPOSE: Remove a found cat from the following list, preserve the order of the
          remaining cats and reinitialize the removed cat. Disposing of a fake
          grants four protected room entries.
 INPUT: catPtr(struct Cat*): Address of the cat whose state is read or updated.
        mapPtr(struct Map*): Address of the initialized map containing all ten
        rooms.
        playerPtr(struct Player*): Address of the player whose state is read or
        updated.
 OUTPUT: Nothing.
 ASSUMPTIONS: Pointers are valid and a found cat belongs to this player. The
              map contains a valid respawn tile.
*/
void dispose(struct Cat *catPtr, struct Map *mapPtr, struct Player *playerPtr);

#endif
