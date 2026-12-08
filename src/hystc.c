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
#include "model/message.h"
#include "sound/music.h"
#include "sound/effects.h"
#include "sound/psg.h"
#include <linea.h>
#include <osbind.h>

/*----- Function: display_screen -----
 PURPOSE: Schedule the supplied screen for display and wait for a vertical
          blank before allowing the old front buffer to be reused.
 INPUT: screen(UINT8*): Address of a complete 32000-byte screen buffer aligned
        to a 256-byte boundary.
 OUTPUT: Nothing.
 ASSUMPTIONS: The game VBL handler is running and the caller is outside an
              interrupt.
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
 PURPOSE: Stop music, effects and input collection, restore the previous
          keyboard click setting, clear the original screen and show the
          console cursor.
 INPUT: base(UINT8*): Address of the original screen buffer to clear before
        returning to the console.
        keysound(bool): Keyboard click setting saved before the program
        disabled it.
 OUTPUT: Nothing.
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
 PURPOSE: Copy the model's visible properties into a rendering snapshot and
          retry if a VBL update occurred during the copy.
 INPUT: model(const Model*): Address of the initialized game model containing
        the player, map, cats and encounter state.
        frame(RenderState*): Address of the rendering snapshot to fill with a
        consistent set of drawing properties.
 OUTPUT: Nothing.
 ASSUMPTIONS: The game VBL owns model updates. The copy is retried rather than
              masking interrupts.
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
 PURPOSE: Run the title menu, initialize a game and render changes using two
          screen buffers. Restore the original hardware state when the player
          quits.
 INPUT: Nothing.
 OUTPUT: int: 0 when the program exits normally.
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
    set_render_font(font);
    base = (UINT8 *)Physbase();
    Cconws("\033f");
    keysound = set_keysound(false);
    init_input();
    start_input_interrupts(ikbd_isr);
    stop_music();
    stop_effects();
    stop_sound();
    start_ambient_music();

menu_again:
    clear_system_message();
    stop_effects();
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

    model.messagesShown = 0;
    model.storedCats = 0;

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
    model.endScr.visible = false;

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
            /* Encounter path work is owned by VBL, so requests cannot race BFS. */
            capture_frame(&model, &current);
            if (!quit_request && render_frame_changed(&current, &drawn[front]))
            {
                /* Each buffer may contain an older room/stamina image. */
                render_frame_if_changed(&current, screens[back], &drawn[back]);
                if (current.presentation == CC_SCREEN_OVER)
                {
                    plot_string(screens[back], font, 168, 284, "NO SIGNAL");
                    plot_string(screens[back], font, 208, 208, "ENTER / ESC: RETURN TO MENU");
                }
                display_screen(screens[back]);
                if (model.copycat.screen == current.presentation)
                    model.copycat.screenShown = true;
                front ^= 1;
                back ^= 1;
            }
        }
    }
    while (is_key_down(KEY_ESCAPE))
        poll_input(); /* wait until esc released. */

    display_screen(base);
    stop_vbl();
    if (model.endScr.visible)
    {
        while (is_key_down(KEY_RETURN) || is_key_down(KEY_ESCAPE)) poll_input();
        while (has_input()) get_input();
        goto menu_again;
    }
    shutdown_program(base, keysound);
    return 0;
}
