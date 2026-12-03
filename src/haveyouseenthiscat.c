#include "include/globals.h"
#include "include/types.h"
#include "model/model.h"

int main() {
    /*TODO function to populate map*/

    /* TODO initialize models*/
    Model model = {
        /*player initialize*/
        { 0 },
        { 0 },
        { 0 },
        { 0 },
        { 0 },
        { 0 },
        { 0 },
        { 0 },
    };

    /*Initialize map*/
    init_map(&model.map);

    /*Initialize player*/
    initPlayer(&model.player);
    int i = 0;                                      /*Disperses Cats*/
    while(i < CATS){
        initCat(&(model.cats[i]), &(model.map));
        i++;
    }
    

    /*TODO Draw main menu/splash screen*/

    /*player input*/
};