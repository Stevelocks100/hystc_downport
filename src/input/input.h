#ifndef INPUT_H
#define INPUT_H

#include "../include/types.h"

/* IKBD make codes, not ASCII characters. */
#define MASK8 0x7E      /*Use with AND to clear 8th bit*/
#define RELEASE 0x80    /*Mask with AND to isolate 8th bit*/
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

/*----- Function: init_input -----
 PURPOSE: Take over IKBD receive polling using the tutorial's 0x16 setting.
 INPUT: None. Call from user mode before reading input.
 OUTPUT: Empty press queue and held-key state. TOS no longer handles key clicks.
*/
void init_input(void);

/*----- Function: shutdown_input -----
 PURPOSE: Finish a report in progress and return receive handling to TOS.
 INPUT: None. Call after the exit key has been released.
 OUTPUT: Restores the tutorial's normal TOS ACIA setting, 0x96.
*/
void shutdown_input(void);

/*----- Function: poll_input -----
 PURPOSE: Consume currently available IKBD bytes without waiting for input.
 INPUT: None. Call frequently from the main loop, in user mode.
 OUTPUT: Held states and new-press queue. non-keyboard reports are consumed.
         Assumes normal keyboard/mouse/joystick event reporting, from ikbd tutorial code.
*/
void poll_input(void);

/*----- Function: has_input -----
 PURPOSE: Poll the keyboard and report whether a new key press is queued.
 INPUT: None.
 OUTPUT: true if get_input can return a make code. Never waits for a key.
*/
bool has_input(void);

/*----- Function: get_input -----
 PURPOSE: Remove one new key press, suppressing repeated makes while held.
 INPUT: None.
 OUTPUT: Make scan code, or zero if none. Release codes only update held state.
         Queue capacity is 31 presses, and newest presses are dropped if full.
*/
UINT8 get_input(void);

/*----- Function: is_key_down -----
 PURPOSE: Query a held key for continuous actions such as walking or sprinting.
 INPUT: Make scan code. Call poll_input/has_input first to refresh the state.
 OUTPUT: true while held, and false for invalid codes or an inactive input driver.
*/
bool is_key_down(UINT8 key);

/*----- Function: set_keysound -----
 PURPOSE: Change the TOS keyboard click without changing other console flags.
 INPUT: true enables the click, false disables it. Called in user mode.
 OUTPUT: Previous click setting, for restoration when this test exits.
*/
bool set_keysound(bool enabled);

#endif
