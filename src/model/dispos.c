#include "dispos.h"
#include "player.h"
#include "map.h"
#include "cat.h"

/*----- Function: disposalInteract -----
 PURPOSE: Open the bin's cat-selection display at the first entry and stop
          the player's movement and sprinting.
 INPUT: playerPtr(Player*): Address of the player whose state is read or
        updated.
        disposPtr(DisposalBin*): Address of the disposal-bin state whose
        display-request flag is set.
 OUTPUT: Nothing.
 ASSUMPTIONS: Both pointers are valid.
*/
void disposalInteract(Player *playerPtr, DisposalBin *disposPtr)
{
    playerPtr->activeDispos = disposPtr;
    disposPtr->index = 0;
    disposPtr->visible = true;
    playerPtr->interactBlocked = false;
    playerPtr->move_request = 0;
    playerPtr->moving = false;
    playerPtr->speed = WALK_SPEED;
}

/*----- Function: disposalSelect -----
 PURPOSE: Move the selection through the following cats and the final Done
          entry without passing either end of the list.
 INPUT: playerPtr(Player*): Address of the player with an open disposal bin.
        direction(int): Negative to select upwards or positive downwards.
 OUTPUT: Nothing.
*/
void disposalSelect(Player *playerPtr, int direction)
{
    int count = 0;
    DisposalBin *disposPtr = playerPtr->activeDispos;
    if (disposPtr == NULL || !disposPtr->visible) return;
    while (count < CATS && playerPtr->playerCats[count] != NULL)
        count++;
    if (disposPtr->index > count)
        disposPtr->index = count;
    if (direction < 0 && disposPtr->index > 0)
        disposPtr->index--;
    else if (direction > 0 && disposPtr->index < count)
        disposPtr->index++;
}

/*----- Function: disposalClose -----
 PURPOSE: Close the disposal display, clear movement and block interaction
          until E has been released.
 INPUT: playerPtr(Player*): Address of the player leaving the display.
 OUTPUT: Nothing.
*/
void disposalClose(Player *playerPtr)
{
    if (playerPtr->activeDispos != NULL)
        playerPtr->activeDispos->visible = false;
    playerPtr->activeDispos = NULL;
    playerPtr->interactBlocked = playerPtr->interactHeld;
    playerPtr->moving = false;
    playerPtr->move_request = 0;
}

/*----- Function: disposalConfirm -----
 PURPOSE: Discard the selected following cat or close the display when Done
          is selected.
 INPUT: playerPtr(Player*): Address of the player with an open disposal bin.
        mapPtr(Map*): Address of the map used to respawn discarded cats.
 OUTPUT: Nothing.
*/
void disposalConfirm(Player *playerPtr, Map *mapPtr)
{
    DisposalBin *disposPtr = playerPtr->activeDispos;
    if (disposPtr == NULL || !disposPtr->visible) return;
    if (disposPtr->index >= 0 && disposPtr->index < CATS &&
        playerPtr->playerCats[disposPtr->index] != NULL)
        dispose(playerPtr->playerCats[disposPtr->index], mapPtr, playerPtr, disposPtr);
    else
        disposalClose(playerPtr);
}

/*----- Function: dispose -----
 PURPOSE: Remove a found cat from the following list, preserve the order of the
          remaining cats and reinitialize the removed cat. Disposing of a fake
          grants four protected room entries.
 INPUT: catPtr(Cat*): Address of the cat whose state is read or updated.
        mapPtr(Map*): Address of the initialized map containing all ten rooms.
        playerPtr(Player*): Address of the player whose state is read or
        updated.
        disposPtr(DisposalBin*): Address of the bin whose selection moves up
        after removal, or NULL when no selection needs updating.
 OUTPUT: Nothing.
 ASSUMPTIONS: Pointers are valid and a found cat belongs to this player. The
              map contains a valid respawn tile.
*/
void dispose(Cat *catPtr, Map *mapPtr, Player *playerPtr, DisposalBin *disposPtr)
{
    int i = 0;
    if (catPtr != NULL && catPtr->found)
    {
        while (i < CATS && playerPtr->playerCats[i] != catPtr)
            i++;
        if (i == CATS) return;
        while (i < CATS)
        { /*loop to preserve the order of playerCats*/
            if ((i + 1) < CATS)
            {
                playerPtr->playerCats[i] = playerPtr->playerCats[i + 1];
            }
            else
            {
                playerPtr->playerCats[i] = NULL;
            }
            i++;
        }
        if (catPtr->fake)
            playerPtr->graceRooms = 4;
        initCat(catPtr, mapPtr);
        if (disposPtr != NULL && disposPtr->index > 0)
            disposPtr->index--;
    }
}
