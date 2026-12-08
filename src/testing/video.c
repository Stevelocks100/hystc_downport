/* Startup diagnostics for the direct video/font and menu VBL replacements.
 * Team/author: fill in the submitting team member names before submission.
 */
#include "common.h"
#include "../render/raster.h"
#include "../render/font.h"
#include "../input/input.h"
#include "../menu.h"
#include "../sound/music.h"
#include "../sound/effects.h"
#include "../sound/psg.h"
#include <osbind.h>
#include <stdio.h>

/* Unused game entry referenced by the shared IKBD assembly file. */
void do_vbl_isr(void)
{
}

/*----- Function: main -----
 PURPOSE: Print each startup stage before executing it to locate a bus error.
 INPUT: Escape exits after the menu interrupt has been installed.
 OUTPUT: int: 0 after successful startup and cleanup, or 1 for a screen-address
         mismatch. The final printed stage identifies an interrupted operation.
*/
int main(void)
{
    const UINT8 *text_font;
    UINT8 *expected, *actual;
    Cconws("\033EVIDEO STARTUP CHECK\r\n");
    Cconws("V01: preparing embedded font\r\n");
    text_font = get_game_font();
    show_number("Font letter A has data", 1, text_font['A' + 4 * 256] != 0);
    expected = (UINT8 *)Physbase();
    Cconws("V02: reading hardware video base\r\n");
    actual = get_video_base();
    printf("TOS base: %lx    Hardware base: %lx\n",
           (unsigned long)expected, (unsigned long)actual);
    if (actual != expected)
    {
        Cconws("Address mismatch. Game drawing would use the wrong address.\r\n");
        pause_tests();
        return 1;
    }
    Cconws("V02b: writing the same video base with MOVEP\r\n");
    set_video_base(actual);
    show_number("Video base preserved after write", 1, get_video_base() == expected);
    Cconws("V03: installing input interrupt\r\n");
    init_input();
    start_input_interrupts(ikbd_isr);
    Cconws("V04: initializing ambient sound\r\n");
    stop_music();
    stop_effects();
    stop_sound();
    start_ambient_music();
    Cconws("V05: installing menu VBL\r\n");
    start_menu_clock();
    Cconws("V06: menu VBL active. Press Escape to finish.\r\n");
    while (!is_key_down(KEY_ESCAPE))
        poll_input();
    while (is_key_down(KEY_ESCAPE))
        poll_input();
    stop_music();
    stop_effects();
    stop_sound();
    shutdown_input();
    stop_menu_clock();
    Cconws("V07: startup and cleanup finished\r\n");
    return 0;
}
