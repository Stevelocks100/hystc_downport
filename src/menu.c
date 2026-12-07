/* Keyboard title menu. Resource startup remains with the calling program. */
#include "menu.h"
#include "input/input.h"
#include "render/raster.h"
#include "render/splash.h"
#include "sound/music.h"
#include "sound/effects.h"
#include <osbind.h>

typedef enum {
    MENU_NONE,
    MENU_PLAY,
    MENU_QUIT
} MenuAction;

typedef struct {
    MenuAction selected;
} Menu;

/*----- Function: get_time -----
 PURPOSE: Read the TOS 70 Hz counter for menu audio timing.
 INPUT: None.
 OUTPUT: Current tick count.
*/
static UINT32 get_time(void)
{
    long previous;
    UINT32 ticks;
    previous = Super(0);
    ticks = *(volatile UINT32 *)0x462;
    Super(previous);
    return ticks;
}

/*----- Function: update_sound -----
 PURPOSE: Advance current audio while the menu waits for input.
 INPUT: Previous clock value prior to entering the menu.
 OUTPUT: Music and effects advance by elapsed ticks; clock reading is updated.
*/
static void update_sound(UINT32 *previous)
{
    UINT32 now, elapsed;
    now = get_time();
    elapsed = now - *previous;
    *previous = now;
    if (elapsed != 0) {
        update_music(elapsed);
        update_effects(elapsed);
    }
}

/*----- Function: render_buttons -----
 PURPOSE: Draw the two rectangular buttons in the splash's lower left panel.
 INPUT: Current selection, screen base and font address.
 OUTPUT: The buttons and a ">" acting to show the user what they have selected.
*/
static void render_buttons(const Menu *menu, UINT8 *base, const UINT8 *font)
{
    plot_rectangle(base,307,30,26,150);
    clear_region(base,308,31,24,148);
    plot_rectangle(base,340,30,26,150);
    clear_region(base,341,31,24,148);
    plot_string(base,font,312,80,"PLAY");
    plot_string(base,font,345,80,"QUIT");
    if (menu->selected == MENU_PLAY)
        plot_character(base,font,312,48,'>');
    else
        plot_character(base,font,345,48,'>');
}

/*----- Function: init_menu -----
 PURPOSE: Reset the menu before showing it.
 INPUT: Pointer to the menu state.
 OUTPUT: None. However it sets the current selected button to "play"
*/
static void init_menu(Menu *menu)
{
    menu->selected = MENU_PLAY;
}

/*----- Function: render_menu -----
 PURPOSE: Draw the linked splash and initial menu text.
 INPUT: Menu state, screen base and font address.
 OUTPUT: Full menu. Changing selected only changes buttons.
*/
static void render_menu(const Menu *menu, UINT8 *base, const UINT8 *font)
{
    render_splash(base);
    clear_region(base,282,20,106,168);
    plot_string(base,font,286,24,"W/S ENTER");
    render_buttons(menu,base,font);
    plot_string(base,font,370,36,"ESC: QUIT");
}

/*----- Function: render_loading -----
 PURPOSE: Show loading status in a cleared space at the centre of the splash art.
 INPUT: Visible menu screen and font address, after Play has been selected.
 OUTPUT: Centred LOADING text, retained until the first game buffer is displayed.
*/
void render_loading(UINT8 *base, const UINT8 *font)
{
    /* cuz it looks like your input on the menu screen does nothing. */
    clear_region(base,(SCREEN_HEIGHT - 32) / 2,(SCREEN_WIDTH - 96) / 2,32,96);
    plot_string(base,font,(SCREEN_HEIGHT - 16) / 2,(SCREEN_WIDTH - 7 * 8) / 2,
                "LOADING");
}

/*----- Function: update_menu -----
 PURPOSE: Move the selection or confirm a menu action from a new press.
 INPUT: Menu state, press/release event, screen/font and previous audio time.
 OUTPUT: Confirmed action, or MENU_NONE.
*/
static MenuAction update_menu(Menu *menu, UINT8 key, UINT8 *base, const UINT8 *font,
                               UINT32 *previous_time)
{
    MenuAction previous;
    if (key & RELEASE) return MENU_NONE;
    previous = menu->selected;
    switch (key) {
        case KEY_W:
        case KEY_S:
            menu->selected = menu->selected == MENU_PLAY ? MENU_QUIT : MENU_PLAY;
            break;
        case KEY_RETURN: return menu->selected;
        case KEY_ESCAPE: return MENU_QUIT;
    }
    if (previous != menu->selected)
    {
        render_buttons(menu,base,font);
        /* Advance old audio before starting the click after the redraw. */
        update_sound(previous_time);
        play_click();
    }
    return MENU_NONE;
}

/*----- Function: release_key -----
 PURPOSE: Prevent the confirming press from carrying into other parts of the system.
         Aka fix the extremely annoying bug.
 INPUT: Confirmation make code and the menu's previous audio clock reading.
 OUTPUT: Key is released and queued events discarded.
*/
static void release_key(UINT8 key, UINT32 *previous)
{
    do {
        poll_input();
        update_sound(previous);
    } while (is_key_down(key));
    while (has_input())
        get_input();
}

/*----- Function: run_menu -----
 PURPOSE: Show the menu and wait for a Play or Quit choice. May be called again.
 INPUT: The screen base, and address to the font. Call from user mode after init_input.
 OUTPUT: true = play, false = quit. The confirming key is released
         before returning to prevent that one annoying bug.
         Current music/effects advance while the menu runs.
*/
bool run_menu(UINT8 *base, const UINT8 *font)
{
    Menu menu;
    MenuAction action;
    UINT32 previous;
    UINT8 key;
    while (has_input())
        get_input();
    previous = get_time();
    init_menu(&menu);
    render_menu(&menu,base,font);
    action = MENU_NONE;
    while (action == MENU_NONE) {
        update_sound(&previous);
        key = get_input();
        action = update_menu(&menu,key,base,font,&previous);
    }
    release_key(key,&previous);
    return action == MENU_PLAY;
}
