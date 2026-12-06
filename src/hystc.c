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

/*----- Function: display_screen -----
 PURPOSE: Schedule a complete back buffer, then wait until it can be displayed.
 INPUT: 256-byte-aligned screen. Custom VBL must already be running.
 OUTPUT: Screen is visible, and the previous front buffer can now be drawn into.
*/
static void display_screen(UINT8 *screen)
{
    UINT32 frame;
    set_video_base(screen);
    frame = vbl_ticks;
    while (vbl_ticks == frame)
        ; /* Wait for a refresh after programming the video base. */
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

/*----- Function: capture_frame -----
 PURPOSE: Capture a consistent image while VBL may move the player and cats.
 INPUT: Live model and a small rendering snapshot.
 OUTPUT: Snapshot from between two VBLs.
*/
static void capture_frame(const Model *model, RenderState *frame)
{
    UINT32 before;
    do
    {
        before = vbl_ticks;
        capture_render_state(model, frame);
    } while (before != vbl_ticks);
}

/*----- Function: main -----
 PURPOSE: Show the starting menu, then enter the game setup and loop.
 INPUT: None.
 OUTPUT: Play continues to the rest of the game (UNFINISHED), and Quit restores the console.
*/
int main(void)
{
    static Model model;
    static RenderState drawn[2], current;
    /* One extra screen, plus up to 255 bytes to align its usable 32000 bytes. */
    static UINT8 back_memory[BYTES_PER_SCREEN + 255];
    UINT8 *screens[2];
    UINT8 *base;
    const UINT8 *font;
    bool keysound;
    int i, front, back;

    linea0();
    font = (const UINT8 *)V_FNT_AD;
    base = (UINT8 *)Physbase();
    Cconws("\033f");
    keysound = set_keysound(false);
    init_input();
    start_input_interrupts(ikbd_isr);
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

    render_loading(base, font);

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

    /* Keep LOADING visible until the first back-buffer frame is complete. */
    screens[0] = base;
    screens[1] = (UINT8 *)(((unsigned long)back_memory + 255) & ~255);
    drawn[0].valid = drawn[1].valid = false;
    front = 0;
    back = 1;
    start_ambient_music();
    vbl_set_model(&model);
    start_vbl();
    capture_frame(&model, &current);
    render_frame_if_changed(&current, screens[back], &drawn[back]);
    display_screen(screens[back]);
    front = 1;
    back = 0;
    render_request = false;

    /* VBL consumes gameplay input. */
    while (!quit_request)
    {
        if (!quit_request && render_request)
        { /*Synchronous event trigger*/
            render_request = false;
            /* Movement runs in VBL, but pathing stuff stays here. */
            tick_copycat_path(&model);
            capture_frame(&model, &current);
            if (!quit_request && render_frame_changed(&current, &drawn[front]))
            {
                /* Each buffer may contain an older room/stamina image. */
                render_frame_if_changed(&current, screens[back], &drawn[back]);
                display_screen(screens[back]);
                front ^= 1;
                back ^= 1;
            }
        }
    }
    while (is_key_down(KEY_ESCAPE))
        poll_input(); /* wait until esc released. */

    display_screen(base);
    stop_vbl();
    shutdown_program(base, keysound);
    return 0;
}
