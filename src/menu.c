/* Title menu, instructions and a small save-under software mouse pointer. */
#include "menu.h"
#include "input/input.h"
#include "render/raster.h"
#include "render/splash.h"
#include "render/sprites.h"
#include "sound/music.h"
#include "sound/effects.h"
#include <osbind.h>
#include <stdlib.h>

#define PANEL_ROW 48
#define PANEL_COL 64
#define PANEL_HEIGHT 304
#define PANEL_WIDTH 512
#define CONTINUE_ROW 280
#define CONTINUE_COL 244
#define CONTINUE_HEIGHT 26
#define CONTINUE_WIDTH 152
#define BACK_ROW 314

typedef enum
{
    MENU_NONE,
    MENU_PLAY,
    MENU_QUIT,
    MENU_BACK
} MenuAction;

typedef struct
{
    MenuAction selected;
    bool instructions;
} Menu;

typedef struct
{
    int x, y, width, height;
    bool visible;
    UINT8 saved[16][3];
} MenuCursor;

typedef void (*MenuVector)(void);
static volatile UINT32 menu_ticks;
static MenuVector original_menu_vbl;
static bool menu_clock_active;
void menu_vbl_isr(void);

/*----- Function: tick_menu -----
 PURPOSE: Advance the menu clock, music and sound effects by one VBL tick.
 INPUT: Nothing.
 OUTPUT: Nothing.
 ASSUMPTIONS: Called by the menu assembly wrapper in supervisor mode. Gameplay
              uses a separate VBL handler while the menu handler is suspended.
*/
void tick_menu(void)
{
    menu_ticks++;
    update_music(1);
    update_effects(1);
}

/*----- Function: start_menu_clock -----
 PURPOSE: Save the current VBL vector and install the menu clock and audio ISR.
 INPUT: Nothing.
 OUTPUT: Nothing.
 ASSUMPTIONS: Call from user mode before gameplay installs its VBL. Repeated
              calls while installed preserve the original saved vector.
*/
void start_menu_clock(void)
{
    MenuVector *slot = (MenuVector *)0x70;
    long previous;
    if (menu_clock_active) return;
    previous = Super(0);
    original_menu_vbl = *slot;
    menu_ticks = 0;
    *slot = menu_vbl_isr;
    menu_clock_active = true;
    Super(previous);
}

/*----- Function: stop_menu_clock -----
 PURPOSE: Restore the VBL vector saved before installing the menu clock.
 INPUT: Nothing.
 OUTPUT: Nothing.
 ASSUMPTIONS: Call from user mode after gameplay restores the menu VBL vector.
*/
void stop_menu_clock(void)
{
    MenuVector *slot = (MenuVector *)0x70;
    long previous;
    if (!menu_clock_active) return;
    previous = Super(0);
    *slot = original_menu_vbl;
    menu_clock_active = false;
    Super(previous);
}

/*----- Function: get_time -----
 PURPOSE: Read the menu's own VBL counter.
 INPUT: Nothing.
 OUTPUT: UINT32: Menu clock in 1/70-second ticks.
 ASSUMPTIONS: The menu clock ISR is installed or temporarily suspended by the
              gameplay VBL handler.
*/
static UINT32 get_time(void)
{
    return menu_ticks;
}

/*----- Function: update_menu_clock -----
 PURPOSE: Record the latest menu tick without advancing audio a second time.
 INPUT: previous(UINT32*): Address receiving the latest menu clock reading.
 OUTPUT: Nothing.
 ASSUMPTIONS: The menu ISR advances music and sound effects.
*/
static void update_menu_clock(UINT32 *previous)
{
    *previous = get_time();
}

/*----- Function: hide_cursor -----
 PURPOSE: Restore the screen bytes saved beneath the visible menu cursor and
          mark the cursor as hidden.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
        cursor(MenuCursor*): Address of the menu cursor state, including its
        position, visibility and saved screen bytes.
 OUTPUT: Nothing.
 ASSUMPTIONS: Restore the saved bytes before changing the drawing beneath the
              cursor.
*/
static void hide_cursor(UINT8 *base, MenuCursor *cursor)
{
    UINT8 *destination;
    int row, column;
    if (!cursor->visible)
        return;
    destination = base + cursor->y * SCREEN_WIDTH_BYTES + (cursor->x >> 3);
    for (row = 0; row < cursor->height; row++)
    {
        for (column = 0; column < cursor->width; column++)
            destination[column] = cursor->saved[row][column];
        destination += SCREEN_WIDTH_BYTES;
    }
    cursor->visible = false;
}

/*----- Function: show_cursor -----
 PURPOSE: Save the screen bytes beneath the mouse position and draw the masked
          16 by 16 cursor with its top-left corner at that position.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
        cursor(MenuCursor*): Address of a hidden cursor state that receives its
        position and saved screen bytes.
        mouse(const MouseState*): Address of the mouse snapshot with x from 0
        through 639 and y from 0 through 399.
 OUTPUT: Nothing.
 ASSUMPTIONS: The cursor is hidden before drawing and the mouse position lies
              inside the screen.
*/
static void show_cursor(UINT8 *base, MenuCursor *cursor, const MouseState *mouse)
{
    UINT8 *destination;
    UINT32 bits, mask;
    int row, column, shift, byte_shift;
    cursor->x = mouse->x;
    cursor->y = mouse->y;
    cursor->height = SCREEN_HEIGHT - cursor->y;
    if (cursor->height > 16)
        cursor->height = 16;
    shift = cursor->x & 7;
    cursor->width = (16 + shift + 7) >> 3;
    if ((cursor->x >> 3) + cursor->width > SCREEN_WIDTH_BYTES)
        cursor->width = SCREEN_WIDTH_BYTES - (cursor->x >> 3);
    destination = base + cursor->y * SCREEN_WIDTH_BYTES + (cursor->x >> 3);
    for (row = 0; row < cursor->height; row++)
    {
        bits = ((UINT32)cursor_bits[row] << 8) >> shift;
        mask = ((UINT32)cursor_mask[row] << 8) >> shift;
        for (column = 0; column < cursor->width; column++)
        {
            byte_shift = 16 - column * 8;
            cursor->saved[row][column] = destination[column];
            destination[column] = (UINT8)((destination[column] &
                                           (UINT8) ~(mask >> byte_shift)) |
                                          ((bits & mask) >> byte_shift));
        }
        destination += SCREEN_WIDTH_BYTES;
    }
    cursor->visible = true;
}

/*----- Function: render_instruction_buttons -----
 PURPOSE: Draw the vertically arranged Continue and Back buttons and the marker
          for the current selection.
 INPUT: menu(const Menu*): Address of the menu state containing the current
        page and selected button.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
        font(const UINT8*): Address of a readable 4096-byte font table
        containing 256 characters of 8 by 16 pixels in TOS row layout.
 OUTPUT: Nothing.
*/
static void render_instruction_buttons(const Menu *menu, UINT8 *base, const UINT8 *font)
{
    plot_rectangle(base, CONTINUE_ROW, CONTINUE_COL, CONTINUE_HEIGHT, CONTINUE_WIDTH);
    clear_region(base, CONTINUE_ROW + 1, CONTINUE_COL + 1,
                 CONTINUE_HEIGHT - 2, CONTINUE_WIDTH - 2);
    plot_rectangle(base, BACK_ROW, CONTINUE_COL, CONTINUE_HEIGHT, CONTINUE_WIDTH);
    clear_region(base, BACK_ROW + 1, CONTINUE_COL + 1,
                 CONTINUE_HEIGHT - 2, CONTINUE_WIDTH - 2);
    plot_string(base, font, CONTINUE_ROW + 5, CONTINUE_COL + 44, "CONTINUE");
    plot_string(base, font, BACK_ROW + 5, CONTINUE_COL + 60, "BACK");
    if (menu->selected == MENU_PLAY)
        plot_character(base, font, CONTINUE_ROW + 5, CONTINUE_COL + 16, '>');
    else
        plot_character(base, font, BACK_ROW + 5, CONTINUE_COL + 16, '>');
}

/*----- Function: render_buttons -----
 PURPOSE: Draw the buttons for the current menu page and its selection marker.
 INPUT: menu(const Menu*): Address of the menu state containing the current
        page and selected button.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
        font(const UINT8*): Address of a readable 4096-byte font table
        containing 256 characters of 8 by 16 pixels in TOS row layout.
 OUTPUT: Nothing.
*/
static void render_buttons(const Menu *menu, UINT8 *base, const UINT8 *font)
{
    if (menu->instructions)
    {
        render_instruction_buttons(menu, base, font);
        return;
    }
    plot_rectangle(base, 307, 30, 26, 150);
    clear_region(base, 308, 31, 24, 148);
    plot_rectangle(base, 340, 30, 26, 150);
    clear_region(base, 341, 31, 24, 148);
    plot_string(base, font, 312, 80, "PLAY");
    plot_string(base, font, 345, 80, "QUIT");
    if (menu->selected == MENU_PLAY)
        plot_character(base, font, 312, 48, '>');
    else
        plot_character(base, font, 345, 48, '>');
}

/*----- Function: init_menu -----
 PURPOSE: Reset the menu to the title page with its initial button selected.
 INPUT: menu(Menu*): Address of the menu state to initialize.
 OUTPUT: Nothing.
*/
static void init_menu(Menu *menu)
{
    menu->selected = MENU_PLAY;
    menu->instructions = false;
}

/*----- Function: render_menu -----
 PURPOSE: Draw the splash image, title-page buttons and selection marker.
 INPUT: menu(const Menu*): Address of the menu state containing the current
        page and selected button.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
        font(const UINT8*): Address of a readable 4096-byte font table
        containing 256 characters of 8 by 16 pixels in TOS row layout.
 OUTPUT: Nothing.
*/
static void render_menu(const Menu *menu, UINT8 *base, const UINT8 *font)
{
    render_splash(base);
    clear_region(base, 282, 20, 106, 168);
    plot_string(base, font, 286, 24, "UP/DOWN, ENTER");
    render_buttons(menu, base, font);
    plot_string(base, font, 370, 36, "ESC: QUIT");
}

/*----- Function: render_instructions -----
 PURPOSE: Draw the splash image, cover the original button area in black and
          place the white instructions panel and its buttons above it.
 INPUT: menu(const Menu*): Address of the menu state containing the current
        page and selected button.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
        font(const UINT8*): Address of a readable 4096-byte font table
        containing 256 characters of 8 by 16 pixels in TOS row layout.
 OUTPUT: Nothing.
*/
static void render_instructions(const Menu *menu, UINT8 *base, const UINT8 *font)
{
    render_splash(base);
    /* Cover the splash's old button area before drawing the instructions over it. */
    plot_rectangle(base, 267, 0, 133, 212);
    clear_region(base, PANEL_ROW, PANEL_COL, PANEL_HEIGHT, PANEL_WIDTH);
    plot_string(base, font, 66, 272, "INSTRUCTIONS");
    plot_string(base, font, 96, 104, "Find cats and lead them back to the elevator.");
    plot_string(base, font, 126, 104, "Look out for the Copycat hiding within...");
    plot_string(base, font, 152, 104, "W / S          Move forwards / backwards");
    plot_string(base, font, 176, 104, "A / D          Turn left / right");
    plot_string(base, font, 200, 104, "SHIFT / SPACE  Sprint");
    plot_string(base, font, 224, 104, "Q              Toggle flashlight");
    plot_string(base, font, 248, 104, "E              Collect a cat / interact");
    render_buttons(menu, base, font);
}

/*----- Function: render_loading -----
 PURPOSE: Cover the central splash area with a white panel and draw the loading
          message in its centre.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
        font(const UINT8*): Address of a readable 4096-byte font table
        containing 256 characters of 8 by 16 pixels in TOS row layout.
 OUTPUT: Nothing.
 ASSUMPTIONS: The visible splash screen and font are valid. The message remains
              until the first game frame replaces it.
*/
void render_loading(UINT8 *base, const UINT8 *font)
{
    plot_rectangle(base, 267, 0, 133, 212);
    clear_region(base, PANEL_ROW, PANEL_COL, PANEL_HEIGHT, PANEL_WIDTH);
    plot_string(base, font, (SCREEN_HEIGHT - 16) / 2, (SCREEN_WIDTH - 7 * 8) / 2,
                "LOADING...");
}

/*----- Function: button_at -----
 PURPOSE: Determine which button on the current menu page contains a mouse
          position.
 INPUT: menu(const Menu*): Address of the menu state containing the current
        page and selected button.
        x(int): Screen column in pixels, measured rightward from the left edge.
        y(int): Screen row in pixels, measured downward from the top edge.
 OUTPUT: MenuAction: Button containing the point, or MENU_NONE if the point is
         outside all buttons.
*/
static MenuAction button_at(const Menu *menu, int x, int y)
{
    if (menu->instructions)
    {
        if (x >= CONTINUE_COL && x < CONTINUE_COL + CONTINUE_WIDTH &&
            y >= CONTINUE_ROW && y < CONTINUE_ROW + CONTINUE_HEIGHT)
            return MENU_PLAY;
        if (x >= CONTINUE_COL && x < CONTINUE_COL + CONTINUE_WIDTH &&
            y >= BACK_ROW && y < BACK_ROW + CONTINUE_HEIGHT)
            return MENU_BACK;
    }
    else if (x >= 30 && x < 180)
    {
        if (y >= 307 && y < 333)
            return MENU_PLAY;
        if (y >= 340 && y < 366)
            return MENU_QUIT;
    }
    return MENU_NONE;
}

/*----- Function: update_menu -----
 PURPOSE: Change the menu selection or request the selected action from a fresh
          keyboard press.
 INPUT: menu(Menu*): Address of the menu state containing the current page and
        selected button.
        key(UINT8): Fresh keyboard make scan code, or 0 when there is no
        keyboard event to process.
 OUTPUT: MenuAction: Requested menu action, or MENU_NONE when the key only
         changes selection or has no action.
*/
static MenuAction update_menu(Menu *menu, UINT8 key)
{
    if (key & RELEASE)
        return MENU_NONE;
    switch (key)
    {
    case KEY_W:
    case KEY_S:
    case KEY_UP:
    case KEY_DOWN:
        if (menu->selected == MENU_PLAY)
            menu->selected = menu->instructions ? MENU_BACK : MENU_QUIT;
        else
            menu->selected = MENU_PLAY;
        break;
    case KEY_RETURN:
        return menu->selected;
    case KEY_ESCAPE:
        return menu->instructions ? MENU_BACK : MENU_QUIT;
    }
    return MENU_NONE;
}

/*----- Function: update_mouse -----
 PURPOSE: Change the menu selection when the mouse moves over a button and
          request an action on a recorded left press.
 INPUT: menu(Menu*): Address of the menu state containing the current page and
        selected button.
        mouse(const MouseState*): Address of the captured mouse position,
        button state and pending left-press position.
        moved(bool): true if the pointer moved since the previous menu update,
        allowing hover selection to change.
 OUTPUT: MenuAction: Button action requested by a recorded left press, or
         MENU_NONE when no button was clicked.
*/
static MenuAction update_mouse(Menu *menu, const MouseState *mouse, bool moved)
{
    MenuAction button;
    int random;
    if (mouse->left_pressed)
    {
        if (mouse->press_x % 2 == 1)
        {
            random = rand();
        }
        if (mouse->press_y % 2 == 1)
        {
            random = rand();
        }
        button = button_at(menu, mouse->press_x, mouse->press_y);
    }
    else if (moved)
    {
        if (mouse->press_x % 3 == 1)
        {
            random = rand();
        }
        button = button_at(menu, mouse->x, mouse->y);
    }
    else
    {
        return MENU_NONE;
    }
    if (button != MENU_NONE)
        menu->selected = button;
    return mouse->left_pressed ? button : MENU_NONE;
}

/*----- Function: release_controls -----
 PURPOSE: Drain queued key events and wait for Enter, Escape and the left mouse
          button to be released while advancing menu audio.
 INPUT: previous(UINT32*): Address of the previous menu clock reading in
        1/70-second ticks. Receives the latest reading after audio is advanced.
 OUTPUT: Nothing.
*/
static void release_controls(UINT32 *previous)
{
    MouseState mouse;
    do
    {
        get_mouse_state(&mouse);
        update_menu_clock(previous);
    } while (is_key_down(KEY_RETURN) || is_key_down(KEY_ESCAPE) ||
             (mouse.buttons & MOUSE_LEFT));
    while (has_input())
        get_input();
}

/*----- Function: show_page -----
 PURPOSE: Remove the old cursor, draw the selected menu page, wait for
          confirmation controls to be released and draw the cursor again.
 INPUT: menu(const Menu*): Address of the menu state containing the current
        page and selected button.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
        font(const UINT8*): Address of a readable 4096-byte font table
        containing 256 characters of 8 by 16 pixels in TOS row layout.
        cursor(MenuCursor*): Address of the menu cursor state, including its
        position, visibility and saved screen bytes.
        previous(UINT32*): Address of the previous menu clock reading in
        1/70-second ticks. Receives the latest reading after audio is advanced.
 OUTPUT: Nothing.
*/
static void show_page(const Menu *menu, UINT8 *base, const UINT8 *font,
                      MenuCursor *cursor, UINT32 *previous)
{
    MouseState mouse;
    hide_cursor(base, cursor);
    if (menu->instructions)
        render_instructions(menu, base, font);
    else
        render_menu(menu, base, font);
    release_controls(previous);
    get_mouse_state(&mouse);
    show_cursor(base, cursor, &mouse);
}

/*----- Function: run_menu -----
 PURPOSE: Display and run the title and instructions pages with keyboard and
          mouse selection until the player confirms starting or quitting. Play
          a click when the selection changes.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
        font(const UINT8*): Address of a readable 4096-byte font table
        containing 256 characters of 8 by 16 pixels in TOS row layout.
 OUTPUT: bool: true after Continue confirms starting the game, or false after
         Quit is selected.
 ASSUMPTIONS: Input is initialized and the caller is in user mode. Screen and
              font pointers are valid. The menu VBL handler remains installed
              after returning until stop_menu_clock restores the original vector.
*/
bool run_menu(UINT8 *base, const UINT8 *font)
{
    Menu menu;
    MenuCursor cursor;
    MouseState mouse;
    MenuAction action, selected;
    UINT32 previous, frame;
    bool moved;
    UINT8 key;
    start_menu_clock();
    init_menu(&menu);
    cursor.visible = false;
    set_mouse_position(0, 0); /* mouse starting pos */
    /* it was at center of the screen but it was kinda acting weird. */
    previous = get_time();
    show_page(&menu, base, font, &cursor, &previous);
    frame = previous;
    for (;;)
    {
        poll_input();
        update_menu_clock(&previous);
        if (previous == frame)
            continue;
        frame = previous;
        get_mouse_state(&mouse);
        moved = mouse.x != cursor.x || mouse.y != cursor.y;
        selected = menu.selected;
        key = get_input();
        action = update_menu(&menu, key);
        if (action == MENU_NONE)
            action = update_mouse(&menu, &mouse, moved);
        if (selected != menu.selected)
        {
            hide_cursor(base, &cursor);
            render_buttons(&menu, base, font);
            update_menu_clock(&previous);
            play_click();
        }
        if (action != MENU_NONE)
        {
            hide_cursor(base, &cursor);
            if (action == MENU_QUIT || (action == MENU_PLAY && menu.instructions))
            {
                release_controls(&previous);
                return action == MENU_PLAY;
            }
            menu.instructions = action == MENU_PLAY;
            menu.selected = MENU_PLAY;
            show_page(&menu, base, font, &cursor, &previous);
        }
        else if (moved || !cursor.visible)
        {
            hide_cursor(base, &cursor);
            show_cursor(base, &cursor, &mouse);
        }
    }
}
