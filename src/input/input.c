#include "input.h"
#include <osbind.h>

#define IKBD_CONTROL (*(volatile UINT8 *)0xFFFC00L)
#define IKBD_STATUS (*(volatile const UINT8 *)0xFFFC00L)
#define IKBD_DATA (*(volatile const UINT8 *)0xFFFC02L)
#define RECEIVE_READY 0x01
#define NO_INTERRUPT 0x16
#define DEFAULT_SETTINGS 0x96
#define QUEUE_SIZE 32

static bool active;
static bool held[128];
static UINT8 presses[QUEUE_SIZE];
static UINT8 head, tail;
static UINT8 packet_remaining;

/*----- Function: report_length -----
 PURPOSE: Identify non-keyboard reports sharing the IKBD byte stream.
 INPUT: First byte, when not already inside another report.
 OUTPUT: Number of following payload bytes, or zero for a keyboard byte.
*/
static UINT8 report_length(UINT8 byte)
{
    if ((byte & 0xFC) == 0xF8)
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
 INPUT: One received byte. Partial report state survives between polls.
 OUTPUT: One queued event for an up-to-down transition; releases rearm the key.
*/
static void receive_byte(UINT8 byte)
{
    UINT8 key, next;
    if (packet_remaining != 0)
    {
        packet_remaining--;
        return;
    }
    packet_remaining = report_length(byte);
    if (packet_remaining != 0)
        return;
    key = byte & 0x7F;
    if (key == 0)
        return;
    if (byte & 0x80)
    {
        held[key] = false;
        return;
    }
    if (held[key])
        return;
    held[key] = true;
    next = (UINT8)((head + 1) & (QUEUE_SIZE - 1));
    if (next != tail)
    {
        presses[head] = key;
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
    int i;
    if (active)
        return;
    previous = Super(0L);
    IKBD_CONTROL = NO_INTERRUPT;
    for (i = 0; i < 128; i++)
        held[i] = false;
    head = tail = 0;
    packet_remaining = 0;
    active = true;
    Super(previous);
}

/*----- Function: poll_input -----
 PURPOSE: Drain available bytes, including releases and partial mouse reports.
 INPUT: None. Must be called frequently since this is not an interrupt handler.
 OUTPUT: Updated press queue and held states. Returns when no byte is ready.
*/
void poll_input(void)
{
    long previous;
    if (!active)
        return;
    previous = Super(0L);
    while (IKBD_STATUS & RECEIVE_READY)
        receive_byte(IKBD_DATA);
    Super(previous);
}

/*----- Function: has_input -----
 PURPOSE: Refresh input and check for a queued press without consuming it.
 INPUT: None.
 OUTPUT: true if a new press is waiting.
*/
bool has_input(void)
{
    poll_input();
    return active && head != tail;
}

/*----- Function: get_input -----
 PURPOSE: Return the oldest queued press, with no ASCII translation.
 INPUT: None.
 OUTPUT: Make code, or zero when nothing is queued.
*/
UINT8 get_input(void)
{
    UINT8 key;
    if (!has_input())
        return 0;
    key = presses[tail];
    tail = (UINT8)((tail + 1) & (QUEUE_SIZE - 1));
    return key;
}

/*----- Function: is_key_down -----
 PURPOSE: Expose held state separately from one-time press events.
 INPUT: Make code. the caller must refresh input before querying.
 OUTPUT: true while the corresponding key is held.
*/
bool is_key_down(UINT8 key)
{
    return active && key != 0 && key < 128 && held[key];
}

/*----- Function: shutdown_input -----
 PURPOSE: Give the keyboard back to TOS without leaving a partial report.
 INPUT: None. Caller has already waited for the exit key's release.
 OUTPUT: Normal 0x96 ACIA settings.
         Waits only for remaining bytes of a report already in progress.
*/
void shutdown_input(void)
{
    long previous;
    if (!active)
        return;
    while (packet_remaining != 0)
        poll_input();
    previous = Super(0L);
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
static bool set_keysound(bool enabled)
{
    volatile UINT8 *conterm;
    long previous;
    bool was_enabled;
    conterm = (volatile UINT8 *)0x484L;
    previous = Super(0L);
    was_enabled = (*conterm & 1) != 0;
    if (enabled)
        *conterm |= 1;
    else
        *conterm &= 0xFE;
    Super(previous);
    return was_enabled;
}
