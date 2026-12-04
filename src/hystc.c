#include "include/globals.h"
#include "include/types.h"
#include "model/model.h"
#include "input/input.h"
#include "event/asynch.h"
#include "event/cond.h"
#include "event/events.h"
#include "event/synch.h"
#include "menu.h"
#include "render/raster.h"
#include "sound/music.h"
#include "sound/effects.h"
#include "sound/psg.h"
#include <linea.h>
#include <osbind.h>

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
    UINT8 *base;
    const UINT8 *font;
    Room *roomPtr;
    bool keysound, quit;
    int i;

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

    /*player input*/
    quit = false;
    while (!quit)
    {
        poll_input();
        if (model.player.roomCoords.x == 1 && model.player.roomCoords.y == 3)
            roomPtr = &model.map.rooms[9];
        else
            roomPtr = &model.map.rooms[model.player.roomCoords.y * 3 +
                                       model.player.roomCoords.x];
        while (has_input())
        {
            UINT8 scancode = get_input();
            if (scancode == KEY_ESCAPE)
            {
                quit = true;
                break;
            }
            if (scancode == KEY_LEFT_SHIFT || scancode == KEY_RIGHT_SHIFT)
            {
                if (is_key_down(scancode))
                {
                    sprint_request(&model.player, true);
                }
                else
                {
                    sprint_request(&model.player, false);
                }
            }

            if (scancode == KEY_W || scancode == KEY_A || scancode == KEY_S || scancode == KEY_D)
            {
                if (is_key_down(scancode))
                {
                    Direction moveDir = model.player.lastMoveDir;
                    switch (scancode)
                    {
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
                    movement_request(true, moveDir, &model.player, roomPtr);
                }
                else
                {
                    movement_request(false, model.player.lastMoveDir, &model.player, roomPtr);
                }
            }
        }
    }
    while (is_key_down(KEY_ESCAPE))
        poll_input(); /* wait until esc released. */

    shutdown_program(base, keysound);
    return 0;
}
