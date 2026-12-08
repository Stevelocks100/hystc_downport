#include "common.h"
#include "../menu.h"
#include "../input/input.h"
#include "../render/raster.h"
#include "../sound/music.h"
#include "../sound/effects.h"
#include "../sound/psg.h"
#include <stdio.h>
#include <linea.h>
#include <osbind.h>

/* Both assembly wrappers share a file; this driver installs only IKBD. */
void do_vbl_isr(void)
{
}

static void show_loading(UINT8 *base, const UINT8 *font)
{
    UINT32 started;
    UINT32 previous;
    UINT32 current;
    UINT32 elapsed;

    render_loading(base, font);
    started = get_test_ticks();
    previous = started;
    current = started;
    while (current - started < 140)
    {
        current = get_test_ticks();
        elapsed = current - previous;
        update_music(elapsed);
        update_effects(elapsed);
        previous = current;
    }
}

/* Data: Play -> Continue, Play -> Back, Quit, Escape; test clicks and keys on separate runs. */
int main(void)
{
    UINT8 *base;
    const UINT8 *font;
    bool previous_click;
    bool start_game;

    linea0();
    base = (UINT8 *)Physbase();
    font = (const UINT8 *)V_FNT_AD;
    previous_click = set_keysound(false);
    init_input();
    start_input_interrupts(ikbd_isr);
    stop_sound();
    start_ambient_music();
    Cconws("\033f");
    start_game = run_menu(base, font); /* Data: Menu on physical screen; IRQ input, centred cursor and ambient music. */
    if (start_game)
    {
        show_loading(base, font); /* Data: Continue confirmed; display loading for 140 ticks. */
    }
    stop_music();
    stop_effects();
    stop_sound();
    shutdown_input();
    stop_menu_clock();
    set_keysound(previous_click);
    clear_screen(base);
    Cconws("\033e");
    printf("Expected: 1 after Play then Continue; 0 after Quit.\n");
    printf("Actual menu return: %d\n", start_game);
    printf("Play shows instructions; only Continue shows LOADING.\n");
    printf("Check mouse/keyboard selection and one click per highlight change.\n");
    printf("Check clipping at screen edges, no cursor trails, and Escape back.\n");
    printf("Instructions have Continue above Back; both accept clicks or keys.\n");
    printf("The confirming key/button must not activate the next screen.\n");
    printf("Press any key.\n");
    pause_tests();
    return 0;
}
