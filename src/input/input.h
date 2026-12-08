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
 PURPOSE: Copy a consistent mouse position, button state and pending left press
          into the supplied storage. Consume the pending press after copying
          it.
 INPUT: state(MouseState*): Address of the mouse snapshot to fill. A NULL
        pointer is ignored. Any pending left press is consumed after a
        successful copy.
 OUTPUT: Nothing.
 ASSUMPTIONS: Call from user mode. Reading the snapshot consumes one pending
              left press without releasing a held button.
*/
void get_mouse_state(MouseState *state);

/*----- Function: set_mouse_position -----
 PURPOSE: Set the software mouse position, clamp it to the screen and discard
          any pending left-button press.
 INPUT: x(int): Screen column in pixels, measured rightward from the left edge.
        y(int): Screen row in pixels, measured downward from the top edge.
 OUTPUT: Nothing.
 ASSUMPTIONS: Input is initialized and the caller is in user mode.
*/
void set_mouse_position(int x, int y);

/*----- Function: start_input_interrupts -----
 PURPOSE: Install the supplied IKBD interrupt entry point, save the previous
          vector and MFP settings, and enable receive interrupts.
 INPUT: handler(InputVector): Assembly IKBD interrupt entry point to install.
        NULL is ignored.
 OUTPUT: Nothing.
 ASSUMPTIONS: Input is initialized and the caller is in user mode. The handler
              preserves registers and returns as an interrupt entry point.
*/
void start_input_interrupts(InputVector handler);
/*----- Function: ikbd_isr -----
 PURPOSE: Preserve CPU registers around IKBD interrupt processing and return
          from the interrupt. Forward unhandled shared interrupts to the
          previous handler.
 INPUT: Nothing.
 OUTPUT: Nothing.
 ASSUMPTIONS: Installed as the shared ACIA interrupt vector. This assembly
              entry point must not be called as an ordinary C function.
*/
void ikbd_isr(void);

/*----- Function: do_ikbd_isr -----
 PURPOSE: Read one available IKBD byte during a receive interrupt and
          acknowledge the MFP source when no MIDI interrupt still needs
          handling. Count receive errors and clear held controls on a fault.
 INPUT: Nothing.
 OUTPUT: bool: true if the interrupt was fully handled and acknowledged,
         otherwise false so the previous handler can run.
 ASSUMPTIONS: Called through the assembly interrupt wrapper in supervisor mode.
              The previous handler receives unhandled shared interrupts.
*/
bool do_ikbd_isr(void);

/*----- Function: init_input -----
 PURPOSE: Initialize direct IKBD polling, clear keyboard events, held state and
          the receive-error count, and place the mouse at the centre of the
          screen. Disable receive interrupts until interrupt input is enabled.
 INPUT: Nothing.
 OUTPUT: Nothing.
 ASSUMPTIONS: Call from user mode. Input is initialized only once until
              shutdown.
*/
void init_input(void);

/*----- Function: shutdown_input -----
 PURPOSE: Finish any partial input report, restore normal keyboard reception
          and stop software input collection.
 INPUT: Nothing.
 OUTPUT: Nothing.
 ASSUMPTIONS: Call from user mode after waiting for exit keys to be released.
              The routine can wait for the remaining bytes of a partial report.
*/
void shutdown_input(void);

/*----- Function: poll_input -----
 PURPOSE: Read all currently available IKBD bytes in polling mode and update
          keyboard and mouse state. Count receive errors and clear held controls
          on a fault. Do nothing while interrupt collection is active.
 INPUT: Nothing.
 OUTPUT: Nothing.
 ASSUMPTIONS: Call from user mode when using polling input. Partial reports
              remain buffered across calls.
*/
void poll_input(void);

/*----- Function: has_input -----
 PURPOSE: Check whether a keyboard press or release is queued. Refresh hardware
          input first when operating in polling mode.
 INPUT: Nothing.
 OUTPUT: bool: true if a keyboard press or release is queued, otherwise false.
*/
bool has_input(void);

/*----- Function: get_input -----
 PURPOSE: Remove and return the oldest queued keyboard press or release code
          without translating it to ASCII.
 INPUT: Nothing.
 OUTPUT: UINT8: Oldest queued make or break scan code, or 0 if no event is
         queued. A break code has the RELEASE bit set.
*/
UINT8 get_input(void);

/*----- Function: is_key_down -----
 PURPOSE: Check the stored held state of one keyboard key without consuming a
          queued event or reading new hardware input.
 INPUT: key(UINT8): Key make scan code from 1 through 127. Do not pass the
        release-bit form.
 OUTPUT: bool: true if input is active and the supplied make code identifies a
         held key, otherwise false.
 ASSUMPTIONS: In polling mode, refresh input before relying on the stored
              state. Interrupt mode updates it as bytes arrive.
*/
bool is_key_down(UINT8 key);

/*----- Function: get_input_errors -----
 PURPOSE: Read the number of ACIA receive errors observed since input was
          initialized. Keep the count available after shutdown for reporting.
 INPUT: Nothing.
 OUTPUT: UINT16: Receive-error count, initially zero and reset on fresh input
         initialization. The count wraps after 65535 errors.
*/
UINT16 get_input_errors(void);

/*----- Function: set_keysound -----
 PURPOSE: Enable or disable the TOS keyboard click while preserving the other
          console settings.
 INPUT: enabled(bool): true to enable the keyboard click, or false to disable
        it.
 OUTPUT: bool: The previous keyboard click setting, with true meaning enabled.
 ASSUMPTIONS: Call from user mode so supervisor access can be entered and
              restored safely.
*/
bool set_keysound(bool enabled);

#endif
