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
static UINT8 packet_header;
static int mouse_dx;
static volatile MouseState mouse;
static UINT8 saved_enable, saved_mask;
static InputVector volatile *vector_slot;
/* Read by the assembly wrapper when MIDI or an incorrect IRQ needs the old ISR. */
InputVector volatile previous_input_vector;

/*----- Function: clear_held_keys -----
 PURPOSE: Reset software key state initially or after random issues.
 INPUT: None.
 OUTPUT: Keys/buttons released and packet parser reset, preventing stuck controls.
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
 PURPOSE: Finish a relative packet before publishing its signed movement/buttons.
 INPUT: Any part of the mouse packet, in the order of header, X, Y.
 OUTPUT: Mouse pos updated, and a latched left press setup.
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
 PURPOSE: Identify non-keyboard reports sharing the IKBD byte stream.
 INPUT: First byte, when not already inside another report.
 OUTPUT: Number of following payload bytes, or zero for a keyboard byte.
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
 PURPOSE: Separate keyboard codes from reports and track press/release edges.
 INPUT: One received byte. Partial report state survives between polls or IRQs.
 OUTPUT: Keyboard events/held state or a completed relative mouse report.
         Repeated makes while held are ignored; payload bytes never become keys.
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
 PURPOSE: Start direct receive polling, following my ikbd tutorial ACIA setup.
 INPUT: None.
 OUTPUT: Receive IRQ disabled, with fresh software input state.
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
    interrupt_input = false;
    active = true;
    Super(previous);
}

/*----- Function: start_input_interrupts -----
 PURPOSE: Install the receive wrapper while masking just the shared ACIA source.
 INPUT: Assembly entry point, after init_input.
 OUTPUT: Saved vector/MFP bits and enabled byte interrupts.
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
 PURPOSE: Collect one byte per IRQ, preserving report state across interrupts.
 INPUT: None.
 OUTPUT: true when handled/acknowledged.
         Receive errors release held keys rather than leaving movement stuck.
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
        clear_held_keys();
    else
        receive_byte(byte);
    if (MIDI_STATUS & ACIA_IRQ)
        return false;
    /* Writing ones preserves the other MFP in-service bits. */
    MFP_ISRB = (UINT8)~IKBD_MFP_BIT;
    return true;
}

/*----- Function: poll_input -----
 PURPOSE: read available bytes, including releases and partial mouse reports.
 INPUT: None. Call frequently in polling mode.
 OUTPUT: Updated press/release queue and held states.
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
            clear_held_keys();
        else
            receive_byte(byte);
    }
    Super(previous);
}

/*----- Function: has_input -----
 PURPOSE: Check queued key events, refreshing hardware only in polling mode.
 INPUT: None.
 OUTPUT: true if a press or release is waiting.
*/
bool has_input(void)
{
    poll_input();
    return active && head != tail;
}

/*----- Function: get_input -----
 PURPOSE: Return the oldest queued key event, with no ASCII translation.
 INPUT: None.
 OUTPUT: Make code or release code (make | RELEASE), or zero when none is queued.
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
 PURPOSE: Expose held state separately from one-time press events.
 INPUT: Make code. Refresh first only when using polling mode.
 OUTPUT: true while the corresponding key is held.
*/
bool is_key_down(UINT8 key)
{
    return active && key != 0 && key < 128 && held[key];
}

/*----- Function: get_mouse_state -----
 PURPOSE: Snapshot the pointer while briefly masking only the shared ACIA source.
 INPUT: Output state. Polling mode refreshes first.
 OUTPUT: Consistent complete report and one consumed pending left press.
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
 PURPOSE: Reposition the mouse without racing the receive ISR.
 INPUT: Pixel coordinates, after init_input.
 OUTPUT: Clipped position and no queued left press.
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
 PURPOSE: Restore the old receiver only between complete IKBD reports.
 INPUT: None. interrupts can complete a partial report on retry.
 OUTPUT: true when restored, false if the current report still needs bytes.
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
 PURPOSE: Give the keyboard back to TOS without leaving a partial report.
 INPUT: None. Caller has already waited for the exit key's release.
 OUTPUT: Normal 0x96 ACIA settings and the saved vector/MFP bits in IRQ mode.
         Waits only for remaining bytes of a report already in progress.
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
 PURPOSE: Change the TOS keyboard click without changing other console flags.
 INPUT: true enables the click, false disables it. Called in user mode.
 OUTPUT: Previous click setting, for restoration when this test exits.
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
