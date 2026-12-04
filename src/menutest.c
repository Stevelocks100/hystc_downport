/* Standalone menu driver: initialize resources, show the menu, dispatch actions.
 * Gameplay is deliberately a placeholder so this builds independently of models.
 */
#include "menu.h"
#include "input/input.h"
#include "render/raster.h"
#include "sound/psg.h"
#include "sound/music.h"
#include "sound/effects.h"
#include <linea.h>
#include <osbind.h>

typedef struct {
    UINT8 *base;
    const UINT8 *font;
    UINT32 previous;
    bool keysound;
} MenuTest;

/*----- Function: get_time -----
 PURPOSE: Read the TOS 70 Hz counter for music and effect timing.
 INPUT: None. Called in user mode, in monochrome resolution.
 OUTPUT: Current tick count.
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

/*----- Function: preload_test -----
 PURPOSE: Prepare screen, font, sound and input before entering the menu loop.
 INPUT: Test context. Assumes monochrome resolution.
 OUTPUT: Saved click setting and initialized resources.
         TODO: Preload game assets and models here later.
*/
static void preload_test(MenuTest *test)
{
    linea0();
    test->font = (const UINT8 *)V_FNT_AD;
    test->base = (UINT8 *)Physbase();
    Cconws("\033f");
    test->keysound = set_keysound(false);
    init_input();
    stop_music();
    stop_effects();
    stop_sound();
    start_ambient_music();
    test->previous = get_time();
}

/*----- Function: update_sound -----
 PURPOSE: Keep the music and effects advancing while waiting for input.
 INPUT: Test context containing the previous clock reading.
 OUTPUT: Audio advances by elapsed ticks, without blocking for the next tick.
*/
static void update_sound(MenuTest *test)
{
    UINT32 now, elapsed;
    now = get_time();
    elapsed = now - test->previous;
    test->previous = now;
    if (elapsed != 0) {
        update_music(elapsed);
        update_effects(elapsed);
    }
}

/*----- Function: release_key -----
 PURPOSE: Keep a confirmation press from carrying into the following screen.
 INPUT: Test context and the make code that confirmed an action.
 OUTPUT: Key is released and queued presses are discarded; audio keeps running.
*/
static void release_key(MenuTest *test, UINT8 key)
{
    do {
        poll_input();
        update_sound(test);
    } while (is_key_down(key));
    while (has_input())
        get_input();
}

/*----- Function: on_play -----
 PURPOSE: Provide a place to connect the game after Play is selected.
 INPUT: Initialized test context.
 OUTPUT: Placeholder screen until Escape returns to the menu.
         TODO: Replace this placeholder with game initialization and its loop.
*/
static void on_play(MenuTest *test)
{
    UINT8 key;
    test->previous = get_time();
    clear_screen(test->base);
    plot_string(test->base,test->font,160,224,"PLAY SELECTED");
    plot_string(test->base,test->font,192,168,"Game loop goes here later.");
    plot_string(test->base,test->font,224,144,"Escape returns to the menu.");
    do {
        update_sound(test);
        key = get_input();
    } while (key != KEY_ESCAPE);
    release_key(test,key);
}

/*----- Function: on_quit -----
 PURPOSE: Provide a place for work specific to choosing Quit.
 INPUT: None.
 OUTPUT: Audio stops. TODO: Save settings or other game state here if needed.
         Shared input and screen cleanup remains in shutdown_test.
*/
static void on_quit(void)
{
    stop_music();
    stop_effects();
    stop_sound();
}

/*----- Function: shutdown_test -----
 PURPOSE: Restore the console after the menu has finished.
 INPUT: Test context with screen base and saved keyboard click setting.
 OUTPUT: Keyboard returned to TOS, click setting restored and screen cleared.
*/
static void shutdown_test(const MenuTest *test)
{
    shutdown_input();
    set_keysound(test->keysound);
    clear_screen(test->base);
    Cconws("\033e");
}

/*----- Function: main -----
 PURPOSE: Initialize everything used by this menu test and dispatch actions.
 INPUT: Up/Down select, Enter confirms, Escape quits.
 OUTPUT: Standalone menu demonstration, followed by input/cursor restoration.
*/
int main(void)
{
    MenuTest test;
    if (Getrez() != 2) {
        Cconws("Menu test requires 640x400 monochrome mode.\r\n");
        return 1;
    }
    preload_test(&test);
    while (run_menu(test.base,test.font))
        on_play(&test);
    on_quit();
    shutdown_test(&test);
    return 0;
}
