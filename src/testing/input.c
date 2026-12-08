#include "common.h"
#include "../input/input.h"
#include <stdio.h>

void do_vbl_isr(void)
{
}

/*----- Function: print_key_event -----
 PURPOSE: Display one queued key transition and the held-key state sampled
          before printing the line.
 INPUT: event(UINT8): Keyboard make or break scan code removed from the queue.
 OUTPUT: Nothing.
*/
static void print_key_event(UINT8 event)
{
    bool w_down = is_key_down(KEY_W);
    bool left_shift_down = is_key_down(KEY_LEFT_SHIFT);
    bool right_shift_down = is_key_down(KEY_RIGHT_SHIFT);
    UINT16 errors = get_input_errors();
    const char *action;

    if (event & RELEASE)
    {
        action = "released";
    }
    else
    {
        action = "pressed";
    }
    printf("Code %u %s  NOW W=%d  Left Shift=%d  Right Shift=%d  RX errors=%u\n",
           (unsigned int)(event & MASK8), action, w_down, left_shift_down,
           right_shift_down, (unsigned int)errors);
}

/*----- Function: test_busy_collection -----
 PURPOSE: Leave keyboard events unconsumed for four seconds, then report how
          many were queued and whether W is currently held.
 INPUT: Nothing.
 OUTPUT: Nothing.
 ASSUMPTIONS: Interrupt input is active. Finish tapping W before the wait ends
              so newly arriving events do not extend the drain loop.
*/
static void test_busy_collection(void)
{
    int event_count;

    printf("For four seconds, tap W repeatedly, then leave it released.\n");
    wait_test_ticks(280); /* Data: IRQ mode; tap W for 280 ticks, ending with W released. */
    event_count = 0;
    while (has_input())
    {
        get_input();
        event_count++;
    }
    printf("Expected up to 31 queued events, not necessarily exactly 31.\n");
    printf("Actual queued events: %d\n", event_count);
    printf("If W is released, expected W=0; actual %d\n", is_key_down(KEY_W));
}

/*----- Function: run_input_mode -----
 PURPOSE: Exercise keyboard and mouse collection in the selected input mode,
          display current held states and receive errors, and restore input on
          Escape release. Repeat initialization and shutdown to check safe reuse.
 INPUT: use_interrupts(bool): true for interrupt collection or false for polling.
 OUTPUT: Nothing.
*/
static void run_input_mode(bool use_interrupts)
{
    UINT8 event;
    MouseState mouse;
    bool finished;
    UINT16 previous_errors = 0;
    UINT16 errors;

    init_input();
    init_input(); /* Data: Repeat initialization while the driver is already active. */
    if (use_interrupts)
    {
        start_input_interrupts(0); /* Data: NULL interrupt-handler pointer. */
        start_input_interrupts(ikbd_isr);
    }
    set_mouse_position(-10, 500);
    get_mouse_state(&mouse);
    show_number("Mouse x clips to the left edge", 0, mouse.x); /* Data: set_mouse_position(-10,500). */
    show_number("Mouse y clips to the bottom edge", 399, mouse.y); /* Data: set_mouse_position(-10,500). */
    set_mouse_position(700, -10);
    get_mouse_state(&mouse);
    show_number("Mouse x clips to the right edge", 639, mouse.x); /* Data: set_mouse_position(700,-10). */
    show_number("Mouse y clips to the top edge", 0, mouse.y); /* Data: set_mouse_position(700,-10). */
    set_mouse_position(320, 200);
    printf("First press each Shift alone without W.\n");
    printf("Expect code 42 for Left Shift and code 54 for Right Shift.\n");
    printf("Each pressed line should appear before you release that Shift.\n");
    printf("Then overlap both Shifts, test with W, and move the mouse.\n");
    printf("Expect one make per press, a break on release, no mouse key events.\n");
    printf("Escape ends this phase. Space in IRQ mode tests a busy consumer.\n");
    printf("Move to each edge and left-click: positions stay inside 640x400.\n");
    printf("Holding left prints once; a fresh click prints again.\n");
    printf("NOW fields show current held state, not state at the queued event.\n");
    printf("RX errors should remain zero. An error clears stored held keys.\n");
    finished = false;
    while (!finished)
    {
        poll_input();
        get_mouse_state(&mouse);
        errors = get_input_errors();
        if (errors != previous_errors)
        {
            printf("Receive error: held keys reset. RX errors=%u\n", (unsigned int)errors);
            previous_errors = errors;
        }
        if (mouse.left_pressed)
        {
            printf("Left press at x=%d y=%d; current buttons=%u\n",
                   mouse.press_x, mouse.press_y, (unsigned int)mouse.buttons);
        }
        while (has_input() && !finished)
        {
            event = get_input();
            print_key_event(event);
            if (event == KEY_ESCAPE)
            {
                finished = true;
            }
            if (use_interrupts && event == KEY_SPACE)
            {
                test_busy_collection(); /* Data: Space press during the IRQ phase. */
            }
        }
    }
    while (is_key_down(KEY_ESCAPE))
    {
        poll_input();
    }
    shutdown_input();
    shutdown_input(); /* Data: Repeat shutdown after the driver is inactive. */
    show_number("Receive errors during this phase", 0, get_input_errors());
}

int main(void)
{
    bool previous_click;

    /* Show single modifier events immediately instead of buffering several lines. */
    setbuf(stdout, NULL);
    begin_test_section("Inactive inputs tests (I01)"); /* Data: No init_input() call; empty driver state. */
    show_number("No pending event before initialization", 0, has_input()); /* Data: Input driver not initialized. */
    show_number("Empty get_input result", 0, get_input()); /* Data: Input driver not initialized; no queued events. */
    show_number("Invalid key zero is not held", 0, is_key_down(0)); /* Data: Key code=0, before initialization. */
    show_number("Invalid key 128 is not held", 0, is_key_down(128)); /* Data: Key code=128, before initialization. */
    pause_tests();
    previous_click = set_keysound(false);
    /* Data: use_interrupts=false; tap/hold W, overlap Shifts, move/click mouse. */
    begin_test_section("Polling mode tests (I02)");
    run_input_mode(false); /* Data: use_interrupts=false; W, both Shifts, Escape and mouse buttons/movement. */
    /* Data: use_interrupts=true; same keys/mouse plus Space busy-queue test. */
    begin_test_section("Interrupt mode tests (I03)");
    run_input_mode(true); /* Data: use_interrupts=true; W, both Shifts, Escape and mouse buttons/movement. */
    set_keysound(previous_click);
    /* Data: Both phases shut down; verify empty queue and released held states. */
    begin_test_section("Restored input tests (I04)");
    /* Data: Both input phases finished; shutdown_input() called twice. */
    show_number("No queued events after shutdown", 0, has_input());
    show_number("No held W after shutdown", 0, is_key_down(KEY_W)); /* Data: Input driver shut down; query KEY_W. */
    printf("Press a key through normal TOS input to finish.\n");
    pause_tests();
    return 0;
}
