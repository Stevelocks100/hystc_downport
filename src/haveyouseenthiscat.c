#include "include/globals.h"
#include "include/types.h"
#include "model/model.h"
#include "input/input.h"
#include "event/asynch.h"
#include "event/cond.h"
#include "event/events.h"
#include "event/synch.h"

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
    init_input();
    bool quit = false;
    while(!quit) {
        poll_input();
        while(has_input()) {
            UINT8 scancode = get_input();
            if(scancode == KEY_LEFT_SHIFT || scancode == KEY_RIGHT_SHIFT) {
                if(is_key_down(scancode)){
                    sprint_request(&model.player, true);
                }else{
                    sprint_request(&model.player, false);
                }
            }

            if(scancode == KEY_W || scancode == KEY_A || scancode == KEY_S || scancode == KEY_D) {
                if(is_key_down(scancode)){
                    Direction moveDir;
                    switch(scancode){
                        case KEY_W:
                            moveDir = NORTH;
                            break;
                        case KEY_A:
                            moveDir = WEST;
                            break;
                        case KEY_S:
                            moveDir = SOUTH;
                            break;
                        case KEY_D:
                            moveDir = EAST;
                            break;
                    }
                    movement_request(true, &model.player); /*TODO change this after updating movement_request*/
                }else{
                    movement_request(false, &model.player);
                }
                
            }
        }
    }
};