/* Title menu, instructions and a small save-under software mouse pointer. */
#include "menu.h"
#include "input/input.h"
#include "render/raster.h"
#include "render/splash.h"
#include "render/sprites.h"
#include "sound/music.h"
#include "sound/effects.h"
#include <osbind.h>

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
    if (elapsed != 0)
    {
        update_music(elapsed);
        update_effects(elapsed);
    }
}

/*----- Function: hide_cursor -----
 PURPOSE: Restore only the bytes covered by the previous cursor.
 INPUT: Screen and cursor holding its small saved background.
 OUTPUT: Cursor removed. Call before redrawing anything beneath it.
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
 PURPOSE: Save at most 48 bytes and stamp the masked atlas cursor over the art.
 INPUT: Screen, hidden cursor and an in-bounds mouse position.
 OUTPUT: The mouse.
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
 PURPOSE: Draw vertically aligned Continue and Back buttons with shared selection.
 INPUT: Current instructions selection, framebuffer and font.
 OUTPUT: Both buttons, with the selected action marked by >.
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
 PURPOSE: Draw the current page's buttons using the shared keyboard/mouse selection.
 INPUT: Current selection, screen base and font address.
 OUTPUT: Rectangular buttons and a ">" showing which action is selected.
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
 PURPOSE: Reset the menu before showing it.
 INPUT: Pointer to the menu state.
 OUTPUT: Title page with Play selected.
*/
static void init_menu(Menu *menu)
{
    menu->selected = MENU_PLAY;
    menu->instructions = false;
}

/*----- Function: render_menu -----
 PURPOSE: Draw the linked splash and initial menu text.
 INPUT: Menu state, screen base and font address.
 OUTPUT: Full menu. Changing selection only redraws buttons.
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
 PURPOSE: Place the controls and confirmation button in the centre of the splash.
 INPUT: Instructions page state, screen and font.
 OUTPUT: White panel over the art. The splash is redrawn only on page changes.
*/
static void render_instructions(const Menu *menu, UINT8 *base, const UINT8 *font)
{
    render_splash(base);
    /* Cover the splash's old button area before drawing the instructions over it. */
    plot_rectangle(base, 267, 0, 133, 212);
    clear_region(base, PANEL_ROW, PANEL_COL, PANEL_HEIGHT, PANEL_WIDTH);
    plot_string(base, font, 66, 272, "INSTRUCTIONS");
    plot_string(base, font, 96, 104, "Find cats and lead them back to the elevator.");
    plot_string(base, font, 126, 104, "Do not return defects. They shake.");
    plot_string(base, font, 152, 104, "W / S     Move forwards / backwards");
    plot_string(base, font, 176, 104, "A / D     Turn left / right");
    plot_string(base, font, 200, 104, "SHIFT     Sprint");
    plot_string(base, font, 224, 104, "Q         Toggle flashlight");
    plot_string(base, font, 248, 104, "E         Collect a cat / interact");
    render_buttons(menu, base, font);
}

/*----- Function: render_loading -----
 PURPOSE: Replace the instructions panel with centred loading status.
 INPUT: Visible menu screen and font, after run_menu returns true.
 OUTPUT: LOADING retained until the first game buffer is displayed.
*/
void render_loading(UINT8 *base, const UINT8 *font)
{
    plot_rectangle(base, 267, 0, 133, 212);
    clear_region(base, PANEL_ROW, PANEL_COL, PANEL_HEIGHT, PANEL_WIDTH);
    plot_string(base, font, (SCREEN_HEIGHT - 16) / 2, (SCREEN_WIDTH - 7 * 8) / 2,
                "LOADING...");
}

/*----- Function: button_at -----
 PURPOSE: Find the button under the top-left mouse hotspot.
 INPUT: Current page and pixel position.
 OUTPUT: Button action, or MENU_NONE for the space around buttons.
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
 PURPOSE: Move the shared selection or confirm from a fresh keyboard press.
 INPUT: Menu and make/break event.
 OUTPUT: Confirmed action, or MENU_NONE.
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
 PURPOSE: Select on real movement and confirm the button at a latched left press.
 INPUT: Menu, new snapshot and whether the pointer moved since the previous frame.
 OUTPUT: Confirmed action, or MENU_NONE. An idle pointer leaves keyboard selection alone.
*/
static MenuAction update_mouse(Menu *menu, const MouseState *mouse, bool moved)
{
    MenuAction button;
    if (mouse->left_pressed)
        button = button_at(menu, mouse->press_x, mouse->press_y);
    else if (moved)
        button = button_at(menu, mouse->x, mouse->y);
    else
        return MENU_NONE;
    if (button != MENU_NONE)
        menu->selected = button;
    return mouse->left_pressed ? button : MENU_NONE;
}

/*----- Function: release_controls -----
 PURPOSE: Prevent confirmation presses from carrying into the next page or game.
 INPUT: Previous audio clock.
 OUTPUT: Return, Escape and left mouse released.
*/
static void release_controls(UINT32 *previous)
{
    MouseState mouse;
    do
    {
        get_mouse_state(&mouse);
        update_sound(previous);
    } while (is_key_down(KEY_RETURN) || is_key_down(KEY_ESCAPE) ||
             (mouse.buttons & MOUSE_LEFT));
    while (has_input())
        get_input();
}

/*----- Function: show_page -----
 PURPOSE: Change pages without saving a screen or leaving old cursor pixels behind.
 INPUT: Menu, framebuffer/font, cursor and previous audio reading.
 OUTPUT: New page with a fresh confirmation required and its cursor background saved.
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
 PURPOSE: Run the title and instructions pages, with keyboard and mouse controls.
 INPUT: Screen/font, from user mode after init_input. Polling or IRQ input works.
 OUTPUT: true after Continue, false after Quit.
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
    init_menu(&menu);
    cursor.visible = false;
    set_mouse_position(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
    previous = get_time();
    show_page(&menu, base, font, &cursor, &previous);
    frame = previous;
    for (;;)
    {
        poll_input();
        update_sound(&previous);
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
            update_sound(&previous);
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
