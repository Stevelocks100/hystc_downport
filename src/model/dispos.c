#include "dispos.h"
#include "player.h"
#include "map.h"
#include "cat.h"

/*----- Function: disposalInteract -----
 PURPOSE: Select the player's active disposal bin and mark its cat-selection
          display as visible.
 INPUT: playerPtr(Player*): Address of the player whose state is read or
        updated.
        disposPtr(DisposalBin*): Address of the disposal-bin state whose
        display-request flag is set.
 OUTPUT: Nothing.
 ASSUMPTIONS: Both pointers are valid. The cat-selection interface remains
              unfinished.
*/
void disposalInteract(Player *playerPtr, DisposalBin *disposPtr)
{
    int catCount = 0;
    int i = 0;
    playerPtr->activeDispos = disposPtr;
    while(i < CATS){
        if(playerPtr->playerCats[i] != NULL)
            catCount++;
        i++;
    }
    (void)catCount; /* TODO: Use this count when implementing the selection UI. */
    playerPtr->activeDispos->visible = 1;
}

/*----- Function: dispose -----
 PURPOSE: Remove a found cat from the following list, preserve the order of the
          remaining cats and reinitialize the removed cat. Disposing of a fake
          grants four protected room entries.
 INPUT: catPtr(Cat*): Address of the cat whose state is read or updated.
        mapPtr(Map*): Address of the initialized map containing all ten rooms.
        playerPtr(Player*): Address of the player whose state is read or
        updated.
 OUTPUT: Nothing.
 ASSUMPTIONS: Pointers are valid and a found cat belongs to this player. The
              map contains a valid respawn tile.
*/
void dispose(Cat *catPtr, Map *mapPtr, Player *playerPtr, DisposalBin *disposPtr)
{
    int i = 0;
    if (catPtr->found)
    {
        while (i < CATS)
        { /*loop to find which playerCat the cat is*/
            if (playerPtr->playerCats[i] == catPtr)
            {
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
                break;
            }
            i++;
        }
        if (catPtr->fake)
            playerPtr->graceRooms = 4;
        initCat(catPtr, mapPtr);
        if(disposPtr->index != 0)
            disposPtr->index--;
    }
}
