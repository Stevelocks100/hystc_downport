/* IKBD byte collection, with polling fallback for standalone menu/sound tests. */
#include "input.h"
#include "../include/globals.h"
#include <osbind.h>

#define IKBD_CONTROL (*(volatile UINT8 *)0xFFFC00)
#define IKBD_STATUS (*(volatile const UINT8 *)0xFFFC00)
#define IKBD_DATA (*(volatile const UINT8 *)0xFFFC02)

#define MIDI_STATUS (*(volatile const UINT8 *)0xFFFC04)

#define MFP_IERB (*(volatile UINT8 *)0xFFFA09)
#define MFP_ISRB (*(volatile UINT8 *)0xFFFA11)
#define MFP_IMRB (*(volatile UINT8 *)0xFFFA15)
#define MFP_VR (*(volatile const UINT8 *)0xFFFA17)

#define RECEIVE_READY 0x01
#define ACIA_IRQ 0x80
#define RECEIVE_ERROR 0x70
#define IKBD_MFP_BIT 0x40
#define NO_INTERRUPT 0x16
#define DEFAULT_SETTINGS 0x96
#define MOUSE_HEADER 0xF8

static volatile bool active, interrupt_input;
static volatile bool held[128];
static volatile UINT8 events[INPUT_QUEUE_SIZE];
static volatile UINT8 head, tail;
static volatile UINT8 packet_remaining;
static volatile UINT16 receive_errors;
static UINT8 packet_header;
static int mouse_dx;
static volatile MouseState mouse;
static UINT8 saved_enable, saved_mask;
static InputVector volatile *vector_slot;
/* Read by the assembly wrapper when MIDI or an incorrect IRQ needs the old ISR. */
InputVector volatile previous_input_vector;

/*----- Function: clear_held_keys -----
 PURPOSE: Release all software-held keys and mouse buttons and reset partial
          input-report state.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
static void clear_held_keys(void)
{
    int i;
    for (i = 0; i < 128; i++)
        held[i] = false;
    packet_remaining = 0;
    packet_header = 0;
    mouse.buttons = 0;
    mouse.left_pressed = false;
}

/*----- Function: receive_mouse -----
 PURPOSE: Complete a relative mouse report by applying its signed vertical
          movement and stored horizontal movement. Clamp the pointer to the
          screen and record a new left-button press.
 INPUT: byte(UINT8): One raw byte received from the IKBD.
 OUTPUT: Nothing.
*/
static void receive_mouse(UINT8 byte)
{
    int dy;
    UINT8 buttons;
    /* Code referenced from my IKBD tutorial code. */
    dy = (signed char)byte;
    mouse.x += mouse_dx;
    mouse.y += dy;
    if (mouse.x < 0)
        mouse.x = 0;
    else if (mouse.x >= SCREEN_WIDTH)
        mouse.x = SCREEN_WIDTH - 1;
    if (mouse.y < 0)
        mouse.y = 0;
    else if (mouse.y >= SCREEN_HEIGHT)
        mouse.y = SCREEN_HEIGHT - 1;
    buttons = packet_header & (MOUSE_LEFT | MOUSE_RIGHT);
    if ((buttons & MOUSE_LEFT) && !(mouse.buttons & MOUSE_LEFT) &&
        !mouse.left_pressed)
    {
        mouse.left_pressed = true;
        mouse.press_x = mouse.x;
        mouse.press_y = mouse.y;
    }
    mouse.buttons = buttons;
}

/*----- Function: report_length -----
 PURPOSE: Identify an IKBD report header and determine how many payload bytes
          follow it.
 INPUT: byte(UINT8): One raw byte received from the IKBD.
 OUTPUT: UINT8: Number of payload bytes following a recognized report header,
         or 0 for an ordinary keyboard byte.
*/
static UINT8 report_length(UINT8 byte)
{
    if ((byte & 0xFC) == MOUSE_HEADER)
        return 2;
    switch (byte)
    {
    case 0xF6:
        return 7; /* Status report. */
    case 0xF7:
        return 5; /* Absolute mouse. */
    case 0xFC:
        return 6; /* Clock. */
    case 0xFD:
        return 2; /* Both joysticks. */
    case 0xFE:
    case 0xFF:
        return 1; /* One joystick. */
    }
    return 0;
}

/*----- Function: receive_byte -----
 PURPOSE: Parse one IKBD byte into a keyboard event or report payload. Update
          held keys, ignore repeated presses of held keys and publish completed
          relative mouse reports.
 INPUT: byte(UINT8): One raw byte received from the IKBD.
 OUTPUT: Nothing.
*/
static void receive_byte(UINT8 byte)
{
    UINT8 key, next;
    if (packet_remaining != 0)
    {
        if ((packet_header & 0xFC) == MOUSE_HEADER)
        {
            if (packet_remaining == 2)
                mouse_dx = (signed char)byte;
            else
                receive_mouse(byte);
        }
        packet_remaining--;
        return;
    }
    packet_remaining = report_length(byte);
    if (packet_remaining != 0)
    {
        packet_header = byte;
        return;
    }
    key = byte & MASK8;
    if (key == 0)
        return;
    if (byte & RELEASE)
    {
        held[key] = false;
    }
    else
    {
        if (held[key])
            return;
        held[key] = true;
    }
    next = (UINT8)((head + 1) & (INPUT_QUEUE_SIZE - 1));
    if (next != tail)
    {
        events[head] = byte;
        head = next;
    }
}

/*----- Function: init_input -----
 PURPOSE: Initialize direct IKBD polling, clear keyboard events, held state and
          the receive-error count, and place the mouse at the centre of the
          screen. Disable receive interrupts until interrupt input is enabled.
 INPUT: Nothing.
 OUTPUT: Nothing.
 ASSUMPTIONS: Call from user mode. Input is initialized only once until
              shutdown.
*/
void init_input(void)
{
    long previous;
    if (active)
        return;
    previous = Super(0);
    IKBD_CONTROL = NO_INTERRUPT;
    clear_held_keys();
    mouse.x = mouse.press_x = SCREEN_WIDTH / 2;
    mouse.y = mouse.press_y = SCREEN_HEIGHT / 2;
    head = tail = 0;
    receive_errors = 0;
    interrupt_input = false;
    active = true;
    Super(previous);
}

/*----- Function: start_input_interrupts -----
 PURPOSE: Install the supplied IKBD interrupt entry point, save the previous
          vector and MFP settings, and enable receive interrupts.
 INPUT: handler(InputVector): Assembly IKBD interrupt entry point to install.
        NULL is ignored.
 OUTPUT: Nothing.
 ASSUMPTIONS: Input is initialized and the caller is in user mode. The handler
              preserves registers and returns as an interrupt entry point.
*/
void start_input_interrupts(InputVector handler)
{
    long previous;
    if (!active || interrupt_input || handler == 0)
        return;
    previous = Super(0);
    saved_mask = MFP_IMRB & IKBD_MFP_BIT;
    MFP_IMRB &= (UINT8)~IKBD_MFP_BIT;
    IKBD_CONTROL = NO_INTERRUPT;
    saved_enable = MFP_IERB & IKBD_MFP_BIT;
    vector_slot = (InputVector volatile *)((long)((MFP_VR & 0xF0) + 6) << 2);
    previous_input_vector = *vector_slot;
    *vector_slot = handler;
    interrupt_input = true;
    MFP_IERB |= IKBD_MFP_BIT;
    MFP_ISRB = (UINT8)~IKBD_MFP_BIT;
    IKBD_CONTROL = DEFAULT_SETTINGS;
    MFP_IMRB |= IKBD_MFP_BIT;
    Super(previous);
}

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
bool do_ikbd_isr(void)
{
    UINT8 status, byte;
    if (!active || !interrupt_input)
        return false;
    status = IKBD_STATUS;
    if ((status & (ACIA_IRQ | RECEIVE_READY)) != (ACIA_IRQ | RECEIVE_READY))
        return false;
    byte = IKBD_DATA;
    if (status & RECEIVE_ERROR)
    {
        receive_errors++;
        clear_held_keys();
    }
    else
        receive_byte(byte);
    if (MIDI_STATUS & ACIA_IRQ)
        return false;
    /* Writing ones preserves the other MFP in-service bits. */
    MFP_ISRB = (UINT8)~IKBD_MFP_BIT;
    return true;
}

/*----- Function: poll_input -----
 PURPOSE: Read all currently available IKBD bytes in polling mode and update
          keyboard and mouse state. Count receive errors and clear held controls
          on a fault. Do nothing while interrupt collection is active.
 INPUT: Nothing.
 OUTPUT: Nothing.
 ASSUMPTIONS: Call from user mode when using polling input. Partial reports
              remain buffered across calls.
*/
void poll_input(void)
{
    long previous;
    UINT8 status, byte;
    if (!active || interrupt_input)
        return;
    previous = Super(0);
    while ((status = IKBD_STATUS) & RECEIVE_READY)
    {
        byte = IKBD_DATA;
        if (status & RECEIVE_ERROR)
        {
            receive_errors++;
            clear_held_keys();
        }
        else
            receive_byte(byte);
    }
    Super(previous);
}

/*----- Function: has_input -----
 PURPOSE: Check whether a keyboard press or release is queued. Refresh hardware
          input first when operating in polling mode.
 INPUT: Nothing.
 OUTPUT: bool: true if a keyboard press or release is queued, otherwise false.
*/
bool has_input(void)
{
    poll_input();
    return active && head != tail;
}

/*----- Function: get_input -----
 PURPOSE: Remove and return the oldest queued keyboard press or release code
          without translating it to ASCII.
 INPUT: Nothing.
 OUTPUT: UINT8: Oldest queued make or break scan code, or 0 if no event is
         queued. A break code has the RELEASE bit set.
*/
UINT8 get_input(void)
{
    UINT8 key;
    if (!has_input())
        return 0;
    key = events[tail];
    tail = (UINT8)((tail + 1) & (INPUT_QUEUE_SIZE - 1));
    return key;
}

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
bool is_key_down(UINT8 key)
{
    return active && key != 0 && key < 128 && held[key];
}

/*----- Function: get_input_errors -----
 PURPOSE: Read the number of ACIA receive errors observed since input was
          initialized. Keep the count available after shutdown for reporting.
 INPUT: Nothing.
 OUTPUT: UINT16: Receive-error count, initially zero and reset on fresh input
         initialization. The count wraps after 65535 errors.
*/
UINT16 get_input_errors(void)
{
    return receive_errors;
}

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
void get_mouse_state(MouseState *state)
{
    long previous;
    UINT8 mask;
    if (state == 0)
        return;
    poll_input();
    previous = Super(0);
    mask = MFP_IMRB & IKBD_MFP_BIT;
    MFP_IMRB &= (UINT8)~IKBD_MFP_BIT;
    state->x = mouse.x;
    state->y = mouse.y;
    state->buttons = active ? mouse.buttons : 0;
    state->left_pressed = active && mouse.left_pressed;
    state->press_x = mouse.press_x;
    state->press_y = mouse.press_y;
    mouse.left_pressed = false;
    MFP_IMRB = (UINT8)((MFP_IMRB & ~IKBD_MFP_BIT) | mask);
    Super(previous);
}

/*----- Function: set_mouse_position -----
 PURPOSE: Set the software mouse position, clamp it to the screen and discard
          any pending left-button press.
 INPUT: x(int): Screen column in pixels, measured rightward from the left edge.
        y(int): Screen row in pixels, measured downward from the top edge.
 OUTPUT: Nothing.
 ASSUMPTIONS: Input is initialized and the caller is in user mode.
*/
void set_mouse_position(int x, int y)
{
    long previous;
    UINT8 mask;
    if (!active)
        return;
    if (x < 0) x = 0;
    if (x >= SCREEN_WIDTH) x = SCREEN_WIDTH - 1;
    if (y < 0) y = 0;
    if (y >= SCREEN_HEIGHT) y = SCREEN_HEIGHT - 1;
    previous = Super(0);
    mask = MFP_IMRB & IKBD_MFP_BIT;
    MFP_IMRB &= (UINT8)~IKBD_MFP_BIT;
    mouse.x = mouse.press_x = x;
    mouse.y = mouse.press_y = y;
    mouse.left_pressed = false;
    MFP_IMRB = (UINT8)((MFP_IMRB & ~IKBD_MFP_BIT) | mask);
    Super(previous);
}

/*----- Function: stop_input_interrupts -----
 PURPOSE: Restore the saved IKBD vector and MFP settings once the current input
          report has finished.
 INPUT: Nothing.
 OUTPUT: bool: true after restoring the saved receiver, or false if a partial
         report still needs bytes.
 ASSUMPTIONS: Input interrupts are active and the saved vector and MFP state
              are valid. Call from user mode.
*/
static bool stop_input_interrupts(void)
{
    long previous = Super(0);
    MFP_IMRB &= (UINT8)~IKBD_MFP_BIT;
    if (packet_remaining != 0)
    {
        MFP_IMRB |= IKBD_MFP_BIT;
        Super(previous);
        return false;
    }
    IKBD_CONTROL = NO_INTERRUPT;
    *vector_slot = previous_input_vector;
    interrupt_input = active = false;
    head = tail = 0;
    MFP_IERB = (UINT8)((MFP_IERB & ~IKBD_MFP_BIT) | saved_enable);
    MFP_ISRB = (UINT8)~IKBD_MFP_BIT;
    IKBD_CONTROL = DEFAULT_SETTINGS;
    MFP_IMRB = (UINT8)((MFP_IMRB & ~IKBD_MFP_BIT) | saved_mask);
    Super(previous);
    return true;
}

/*----- Function: shutdown_input -----
 PURPOSE: Finish any partial input report, restore normal keyboard reception
          and stop software input collection.
 INPUT: Nothing.
 OUTPUT: Nothing.
 ASSUMPTIONS: Call from user mode after waiting for exit keys to be released.
              The routine can wait for the remaining bytes of a partial report.
*/
void shutdown_input(void)
{
    long previous;
    if (!active)
        return;
    if (interrupt_input)
    {
        while (!stop_input_interrupts())
            ; /* Let the receive ISR finish the current mouse/report packet. */
        return;
    }
    while (packet_remaining != 0)
        poll_input();
    previous = Super(0);
    IKBD_CONTROL = DEFAULT_SETTINGS;
    active = false;
    head = tail = 0;
    Super(previous);
}

/*----- Function: set_keysound -----
 PURPOSE: Enable or disable the TOS keyboard click while preserving the other
          console settings.
 INPUT: enabled(bool): true to enable the keyboard click, or false to disable
        it.
 OUTPUT: bool: The previous keyboard click setting, with true meaning enabled.
 ASSUMPTIONS: Call from user mode so supervisor access can be entered and
              restored safely.
*/
bool set_keysound(bool enabled)
{
    volatile UINT8 *conterm;
    long previous;
    bool was_enabled;
    conterm = (volatile UINT8 *)0x484;
    previous = Super(0);
    was_enabled = (*conterm & 1) != 0;
    if (enabled)
        *conterm |= 1;
    else
        *conterm &= 0xFE;
    Super(previous);
    return was_enabled;
}
