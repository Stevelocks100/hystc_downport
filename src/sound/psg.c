#include "psg.h"
#include <osbind.h>

#define PSG_SELECT ((volatile UINT8 *)0xFF8800L)
#define PSG_DATA ((volatile UINT8 *)0xFF8802L)

/*----- Function: enter_super -----
 PURPOSE: Enter supervisor mode only when the caller is in user mode.
 INPUT: None.
 OUTPUT: Previous supervisor stack, or zero if already in supervisor mode.
*/
static long enter_super(void)
{
    if (Super(1)) /* if supervisor mode is on, do nothing. */
        return 0;
    return Super(0); /* otherwise super. */
}

/*----- Function: leave_super -----
 PURPOSE: Restore user mode only if this operation entered supervisor mode.
 INPUT: Stack value from enter_super.
 OUTPUT: None.
*/
static void leave_super(long previous)
{
    if (previous != 0)
        Super(previous);
}

/*----- Function: read_register -----
 PURPOSE: Read the PSG register selected through the address port.
 INPUT: Valid register. Caller must already have supervisor access.
 OUTPUT: reads use 0xFF8800 and returns that.
*/
static UINT8 read_register(UINT8 reg)
{
    *PSG_SELECT = reg;
    return *PSG_SELECT;
}

/*----- Function: write_register -----
 PURPOSE: Write a selected PSG register.
 INPUT: Valid register and value. Caller must already have supervisor access.
 OUTPUT: None.
*/
static void write_register(UINT8 reg, UINT8 value)
{
    *PSG_SELECT = reg;
    *PSG_DATA = value;
}

/*----- Function: read_psg -----
 PURPOSE: Read a valid register without changing the output on invalid input.
 INPUT: Register and output pointer.
 OUTPUT: true on success, false on invalid input.
*/
bool read_psg(UINT8 reg, UINT8 *value)
{
    long previous;
    if (reg > 15 || value == 0)
        return false;
    previous = enter_super();
    *value = read_register(reg);
    leave_super(previous);
    return true;
}

/*----- Function: write_psg -----
 PURPOSE: Write a raw register byte.
 INPUT: Register 0..15 and value. Rejects values outside of that
 OUTPUT: None.
*/
void write_psg(UINT8 reg, UINT8 value)
{
    long previous;
    if (reg > 15)
        return;
    previous = enter_super();
    write_register(reg, value);
    leave_super(previous);
}

/*----- Function: set_tone -----
 PURPOSE: Update a channel's fine and coarse period registers together.
 INPUT: Channel and 12-bit period.
 OUTPUT: None.
*/
void set_tone(UINT8 channel, UINT16 tuning)
{
    long previous;
    UINT8 reg;
    if (channel > PSG_C || tuning > 4095U)
        return;
    reg = (UINT8)(channel << 1);
    previous = enter_super();
    write_register(reg, (UINT8)tuning);
    write_register((UINT8)(reg + 1), (UINT8)(tuning >> 8));
    leave_super(previous);
}

/*----- Function: set_volume -----
 PURPOSE: Set a fixed channel volume or enable envelope-controlled volume.
 INPUT: Channel and volume 0..16.
 OUTPUT: None.
*/
void set_volume(UINT8 channel, UINT8 volume)
{
    if (channel > PSG_C || volume > PSG_ENVELOPE)
        return;
    write_psg((UINT8)(8 + channel), volume);
}

/*----- Function: enable_channel -----
 PURPOSE: Change only one channel's active-low tone/noise mixer bits.
 INPUT: Channel and Boolean tone/noise flags.
 OUTPUT: None.
*/
void enable_channel(UINT8 channel, UINT8 tone_on, UINT8 noise_on)
{
    long previous;
    UINT8 mixer, tone_bit, noise_bit;
    if (channel > PSG_C || tone_on > 1 || noise_on > 1)
        return;
    tone_bit = (UINT8)(1U << channel);
    noise_bit = (UINT8)(1U << (channel + 3));
    previous = enter_super();
    mixer = read_register(7);
    if (tone_on)
        mixer &= (UINT8)~tone_bit;
    else
        mixer |= tone_bit;
    if (noise_on)
        mixer &= (UINT8)~noise_bit;
    else
        mixer |= noise_bit;
    write_register(7, mixer);
    leave_super(previous);
}

/*----- Function: set_noise -----
 PURPOSE: Set the one shared noise generator's tuning.
 INPUT: Five-bit period.
 OUTPUT: None.
*/
void set_noise(UINT8 tuning)
{
    if (tuning > 31)
        return;
    write_psg(6, tuning);
}

/*----- Function: set_envelope -----
 PURPOSE: Set envelope period before writing its shape to restart it.
 INPUT: Shape 0..15 and a 16-bit period.
 OUTPUT: None.
*/
void set_envelope(UINT8 shape, UINT16 sustain)
{
    long previous;
    if (shape > 15)
        return;
    previous = enter_super();
    write_register(11, (UINT8)sustain);
    write_register(12, (UINT8)(sustain >> 8));
    write_register(13, shape);
    leave_super(previous);
}

/*----- Function: stop_sound -----
 PURPOSE: Mute all audio without changing PSG I/O directions or port values.
 INPUT: None.
 OUTPUT: None.
*/
void stop_sound(void)
{
    long previous;
    UINT8 mixer;
    previous = enter_super();
    mixer = read_register(7);
    write_register(8, 0);
    write_register(9, 0);
    write_register(10, 0);
    write_register(7, (UINT8)(mixer | 0x3F));
    leave_super(previous);
}
