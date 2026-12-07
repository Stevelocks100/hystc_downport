#ifndef INPUT_H
#define INPUT_H

#include "../include/types.h"

/* Key identifiers are IKBD make codes */
#define MASK8 0x7F   /*Use with AND to clear 8th bit*/
#define RELEASE 0x80 /*Mask with AND to isolate 8th bit*/
#define KEY_ESCAPE 0x01
#define KEY_1 0x02
#define KEY_2 0x03
#define KEY_3 0x04
#define KEY_4 0x05
#define KEY_5 0x06
#define KEY_6 0x07
#define KEY_7 0x08
#define KEY_8 0x09
#define KEY_9 0x0A
#define KEY_0 0x0B
#define KEY_Q 0x10
#define KEY_W 0x11
#define KEY_E 0x12
#define KEY_RETURN 0x1C
#define KEY_A 0x1E
#define KEY_S 0x1F
#define KEY_D 0x20
#define KEY_LEFT_SHIFT 0x2A
#define KEY_C 0x2E
#define KEY_M 0x32
#define KEY_RIGHT_SHIFT 0x36
#define KEY_SPACE 0x39
#define KEY_UP 0x48
#define KEY_LEFT 0x4B
#define KEY_RIGHT 0x4D
#define KEY_DOWN 0x50

#define INPUT_QUEUE_SIZE 32
#define MOUSE_LEFT 0x02
#define MOUSE_RIGHT 0x01

typedef struct {
    int x, y;
    UINT8 buttons;
    bool left_pressed;
    int press_x, press_y;
} MouseState;

typedef void (*InputVector)(void);

/*----- Function: get_mouse_state -----
 PURPOSE: Snapshot the pointer while briefly masking only the shared ACIA source.
 INPUT: Output state. Polling mode refreshes first.
 OUTPUT: Consistent complete report and one consumed pending left press.
*/
void get_mouse_state(MouseState *state);

/*----- Function: set_mouse_position -----
 PURPOSE: Reposition the mouse without racing the receive ISR.
 INPUT: Pixel coordinates, after init_input.
 OUTPUT: Clipped position and no queued left press.
*/
void set_mouse_position(int x, int y);

/*----- Function: start_input_interrupts -----
 PURPOSE: Install the receive wrapper while masking just the shared ACIA source.
 INPUT: Assembly entry point, after init_input.
 OUTPUT: Saved vector/MFP bits and enabled byte interrupts.
*/
void start_input_interrupts(InputVector handler);
void ikbd_isr(void);

/*----- Function: do_ikbd_isr -----
 PURPOSE: Collect one byte per IRQ, preserving report state across interrupts.
 INPUT: None.
 OUTPUT: true when handled/acknowledged.
         Receive errors release held keys rather than leaving movement stuck.
*/
bool do_ikbd_isr(void);

/*----- Function: init_input -----
 PURPOSE: Take over IKBD receive polling using the tutorial's 0x16 setting.
 INPUT: None. Call from user mode before reading input.
 OUTPUT: Empty event queue, released controls and a centred software mouse.
*/
void init_input(void);

/*----- Function: shutdown_input -----
 PURPOSE: Give the keyboard back to TOS without leaving a partial report.
 INPUT: None. Caller has already waited for the exit key's release.
 OUTPUT: Normal 0x96 ACIA settings and the saved vector/MFP bits in IRQ mode.
         Waits only for remaining bytes of a report already in progress.
*/
void shutdown_input(void);

/*----- Function: poll_input -----
 PURPOSE: read available bytes, including releases and partial mouse reports.
 INPUT: None. Call frequently in polling mode.
 OUTPUT: Updated press/release queue and held states.
*/
void poll_input(void);

/*----- Function: has_input -----
 PURPOSE: Check queued key events, refreshing hardware only in polling mode.
 INPUT: None.
 OUTPUT: true if a press or release is waiting.
*/
bool has_input(void);

/*----- Function: get_input -----
 PURPOSE: Return the oldest queued key event, with no ASCII translation.
 INPUT: None.
 OUTPUT: Make code or release code (make | RELEASE), or zero when none is queued.
*/
UINT8 get_input(void);

/*----- Function: is_key_down -----
 PURPOSE: Expose held state separately from one-time press events.
 INPUT: Make code. Refresh first only when using polling mode.
 OUTPUT: true while the corresponding key is held.
*/
bool is_key_down(UINT8 key);

/*----- Function: set_keysound -----
 PURPOSE: Change the TOS keyboard click without changing other console flags.
 INPUT: true enables the click, false disables it. Called in user mode.
 OUTPUT: Previous click setting, for restoration when this test exits.
*/
bool set_keysound(bool enabled);

#endif
