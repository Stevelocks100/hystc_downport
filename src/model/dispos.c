#include "dispos.h"

void disposalInteract(Player *playerPtr, DisposalBin *disposPtr) {
    disposPtr->rendered = 1;

}

void dispose(Cat *catPtr, Map *mapPtr, Player *playerPtr) {
    int i = 0;
    if(catPtr->found) {
        while(i < CATS){    /*loop to find which playerCat the cat is*/
            if(playerPtr->playerCats[i] == catPtr){
                while(i < CATS){    /*loop to preserve the order of playerCats*/
                    if((i + 1) < CATS){
                        playerPtr->playerCats[i] = playerPtr->playerCats[i + 1];

                    }else{
                        playerPtr->playerCats[i] = NULL;
                    }
                    i++;
                }
                break;
            }
        }
        initCat(catPtr, mapPtr);
    }
}