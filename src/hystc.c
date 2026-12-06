#include "include/globals.h"
#include "include/types.h"
#include "model/model.h"
#include "input/input.h"
#include "vbl.h"
#include "event/asynch.h"
#include "event/cond.h"
#include "event/events.h"
#include "event/synch.h"
#include "menu.h"
#include "render/raster.h"
#include "render/render.h"
#include "sound/music.h"
#include "sound/effects.h"
#include "sound/psg.h"
#include <linea.h>
#include <osbind.h>

/*----- Function: get_time -----
 PURPOSE: Read the 70 Hz clock for synchronous game events.
 INPUT: None.
 OUTPUT: Current tick count, using the checkpoint 3 system-clock method.
*/
static UINT32 get_time(void)
{
    long previous;
    UINT32 ticks;
    previous = Super(0L);
    ticks = *(volatile UINT32 *)0x462L;
    Super(previous);
    return ticks;
}

/*----- Function: shutdown_program -----
 PURPOSE: Restore the console when quitting from the menu or game.
 INPUT: actual screen base and previous keyboard click setting.
 OUTPUT: Audio stopped, keyboard returned to TOS, and screen cleared.
*/
static void shutdown_program(UINT8 *base, bool keysound)
{
    stop_music();
    stop_effects();
    stop_sound();
    shutdown_input();
    set_keysound(keysound);
    clear_screen(base);
    Cconws("\033e");
}

/* mild issue where pressing enter to start the program doesn't get released. fix later. */

/*----- Function: main -----
 PURPOSE: Show the starting menu, then enter the game setup and loop.
 INPUT: None.
 OUTPUT: Play continues to the rest of the game (UNFINISHED), and Quit restores the console.
*/
int main(void)
{
    static Model model;
    static RenderState drawn;
    UINT8 *base;
    const UINT8 *font;
    bool keysound, quit;
    int i;
    UINT32 timeThen, timeNow, timeElapsed;

    linea0();
    font = (const UINT8 *)V_FNT_AD;
    base = (UINT8 *)Physbase();
    Cconws("\033f");
    keysound = set_keysound(false);
    init_input();
    stop_music();
    stop_effects();
    stop_sound();
    start_ambient_music();

    if (!run_menu(base, font))
    {
        shutdown_program(base, keysound);
        return 0;
        /* returning false means quit. */
    }
    stop_music(); /*TODO advance gameplay audio from the timed game loop*/
    clear_screen(base);

    /*Initialize map*/
    init_map(&model.map);

    /*Initialize player*/
    initPlayer(&model.player);
    model.stamBar = model.player.staminaBar;

    /*Initalize cats, disperses across map*/
    i = 0;
    while (i < CATS)
    {
        initCat(&(model.cats[i]), &(model.map));
        i++;
    }

    /*Init Copycat*/
    initCopyCat(&model.copycat, &model.map);

    /*TODO implement disposal bins*/
    /*TODO implement GameOver screen initialization*/

    /* Draw initialized models before starting the gameplay clock. */
    drawn.valid = false;
    render_if_changed(&model, base, &drawn);

    /*player input*/
    quit = false;
    timeThen = get_time();
    while (!quit)
    {
        poll_input();

        while (!quit && has_input()) {
            UINT8 scancode = get_input();
            UINT8 releaseMasked = scancode & RELEASE;
            switch(scancode & MASK8){
                case KEY_ESCAPE:
                    if(releaseMasked != RELEASE)
                        quit = true;
                    break;
                case KEY_LEFT_SHIFT:
                case KEY_RIGHT_SHIFT:
                    /* Releasing one Shift must not cancel the other held Shift. */
                    /*TODO ignore sprint while a disposal bin/menu is rendered*/
                    sprint_request(&model.player, is_key_down(KEY_LEFT_SHIFT) ||
                                                  is_key_down(KEY_RIGHT_SHIFT));
                        
                    break;
                case KEY_W:
                    if(releaseMasked != RELEASE)
                        movement_request(true, model.player.lookDir, &model);
                    else
                        movement_request(false, model.player.lookDir, &model);
                    break;
                case KEY_S:
                    switch(model.player.lookDir) {
                        case NORTH:
                            if(releaseMasked != RELEASE)
                                movement_request(true, SOUTH, &model);
                            else
                                movement_request(false, SOUTH, &model);
                            break;
                        case WEST:
                            if(releaseMasked != RELEASE)
                                movement_request(true, EAST, &model);
                            else
                                movement_request(false, EAST, &model);
                            break;
                        case SOUTH:
                            if(releaseMasked != RELEASE)
                                movement_request(true, NORTH, &model);
                            else
                                movement_request(false, NORTH, &model);
                            break;
                        case EAST:
                            if(releaseMasked != RELEASE)
                                movement_request(true, WEST, &model);
                            else
                                movement_request(false, WEST, &model);
                            break;
                    }
                    break;
                case KEY_A:
                    if(releaseMasked != RELEASE)
                        turn_request(&model.player, false);
                    break;
                case KEY_D:
                    if(releaseMasked != RELEASE)
                        turn_request(&model.player, true);
                    break;
            }
        }
        timeNow = get_time();
        timeElapsed = timeNow - timeThen;
        if (!quit && timeElapsed != 0) {    /*Synchronous event trigger*/
            timeThen = timeNow;
            /*TODO timed movement and door events belong before path updates. */
            /* After cat movement/door events. */
            tick_copycat_path(&model);
            render_if_changed(&model, base, &drawn);
        }
    }
    while (is_key_down(KEY_ESCAPE))
        poll_input(); /* wait until esc released. */

    shutdown_program(base, keysound);
    return 0;
}
