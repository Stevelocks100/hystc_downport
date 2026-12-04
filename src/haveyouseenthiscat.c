#include "include/globals.h"
#include "include/types.h"
#include "model/model.h"

int main() {
    Model model = {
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
    model.stamBar = model.player.staminaBar;

    /*Initalize cats, disperses across map*/
    int i = 0;
    while(i < CATS){
        initCat(&(model.cats[i]), &(model.map));
        i++;
    }

    /*Init Copycat*/
    initCopyCat(&model.copycat, &model.map);

    /*TODO implement disposal bins*/
    /*TODO implement GameOver screen initialization*/

    

    /*TODO Draw main menu/splash screen*/

    /*player input*/
};