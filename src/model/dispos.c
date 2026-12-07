#include "dispos.h"
#include "player.h"
#include "map.h"
#include "cat.h"

/*----- Function: disposalInteract -----
 PURPOSE: Request the disposal selection display. Selection UI is unfinished.
 INPUT: Player and the room's disposal-bin state.
 OUTPUT: Sets the bin's rendered flag.
*/
void disposalInteract(Player *playerPtr, DisposalBin *disposPtr)
{
    playerPtr->activeDispos = disposPtr;
    int catCount = 0;
    int i = 0;
    while(i < CATS){
        if(playerPtr->playerCats[i] != NULL)
            catCount++;
        i++;
    }
    playerPtr->activeDispos->visible = 1;
}

/*----- Function: dispose -----
 PURPOSE: Remove a found cat from the following chain and reinitialize it.
 INPUT: Cat, map and player owning the following list.
 OUTPUT: Remaining pointers keep their order; the last slot is cleared.
*/
void dispose(Cat *catPtr, Map *mapPtr, Player *playerPtr)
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
        initCat(catPtr, mapPtr);
    }
}
