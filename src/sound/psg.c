#include "psg.h"
#include <osbind.h>

#define PSG_SELECT ((volatile UINT8 *)0xFF8800)
#define PSG_DATA ((volatile UINT8 *)0xFF8802)

/*----- Function: enter_super -----
 PURPOSE: Enter supervisor mode only if the caller is currently in user mode
          and record whether restoration is needed.
 INPUT: Nothing.
 OUTPUT: long: Saved supervisor stack pointer for restoring user mode, or 0 if
         already in supervisor mode.
*/
static long enter_super(void)
{
    if (Super(1)) /* if supervisor mode is on, do nothing. */
        return 0;
    return Super(0); /* otherwise super. */
}

/*----- Function: leave_super -----
 PURPOSE: Restore the caller's user mode if the saved state indicates that this
          operation entered supervisor mode.
 INPUT: previous(long): Saved supervisor stack pointer, or 0 when no mode
        restoration is needed.
 OUTPUT: Nothing.
*/
static void leave_super(long previous)
{
    if (previous != 0)
        Super(previous);
}

/*----- Function: read_register -----
 PURPOSE: Read a PSG register directly through the hardware address and data
          ports.
 INPUT: reg(UINT8): PSG register number from 0 through 15.
 OUTPUT: UINT8: Current byte value of the selected PSG register.
 ASSUMPTIONS: The register is valid and the caller already has supervisor
              access. PSG port access must not be interrupted by another PSG
              user.
*/
static UINT8 read_register(UINT8 reg)
{
    *PSG_SELECT = reg;
    return *PSG_SELECT;
}

/*----- Function: write_register -----
 PURPOSE: Write a byte directly to a PSG register through the hardware ports.
 INPUT: reg(UINT8): PSG register number from 0 through 15.
        value(UINT8): Raw 8-bit register value to write.
 OUTPUT: Nothing.
 ASSUMPTIONS: The register is valid and the caller already has supervisor
              access. PSG port access must not be interrupted by another PSG
              user.
*/
static void write_register(UINT8 reg, UINT8 value)
{
    *PSG_SELECT = reg;
    *PSG_DATA = value;
}

/*----- Function: read_psg -----
 PURPOSE: Read a valid PSG register into the supplied byte storage. Preserve
          that byte when the register or pointer is invalid.
 INPUT: reg(UINT8): PSG register number from 0 through 15.
        value(UINT8*): Address receiving the register byte on success. NULL is
        rejected and invalid input leaves the stored byte unchanged.
 OUTPUT: bool: true if the register byte was stored, or false if the register
         number or value pointer is invalid.
 ASSUMPTIONS: Coordinate access with interrupt-driven audio so register
              selection and reading cannot be interleaved.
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
 PURPOSE: Write a byte to a PSG register when the register number is valid.
 INPUT: reg(UINT8): PSG register number from 0 through 15.
        value(UINT8): Raw 8-bit register value to write.
 OUTPUT: Nothing.
 ASSUMPTIONS: Coordinate access with interrupt-driven audio so register
              selection and writing cannot be interleaved.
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
 PURPOSE: Set a PSG channel's tone period by writing its fine and coarse tuning
          registers.
 INPUT: channel(UINT8): PSG channel number, using PSG_A for 0, PSG_B for 1 or
        PSG_C for 2.
        tuning(UINT16): 12-bit tone period from 0 through 4095. Larger periods
        produce lower pitches.
 OUTPUT: Nothing.
*/
void set_tone(UINT8 channel, UINT16 tuning)
{
    long previous;
    UINT8 reg;
    if (channel > PSG_C || tuning > 4095)
        return;
    reg = (UINT8)(channel << 1);
    previous = enter_super();
    write_register(reg, (UINT8)tuning);
    write_register((UINT8)(reg + 1), (UINT8)(tuning >> 8));
    leave_super(previous);
}

/*----- Function: set_volume -----
 PURPOSE: Set a PSG channel's fixed volume or enable its envelope-controlled
          volume.
 INPUT: channel(UINT8): PSG channel number, using PSG_A for 0, PSG_B for 1 or
        PSG_C for 2.
        volume(UINT8): Fixed volume from 0 through 15, or PSG_ENVELOPE (16) to
        use the shared envelope.
 OUTPUT: Nothing.
*/
void set_volume(UINT8 channel, UINT8 volume)
{
    if (channel > PSG_C || volume > PSG_ENVELOPE)
        return;
    write_psg((UINT8)(8 + channel), volume);
}

/*----- Function: enable_channel -----
 PURPOSE: Enable or disable tone and noise independently for one PSG channel
          while preserving the other mixer bits.
 INPUT: channel(UINT8): PSG channel number, using PSG_A for 0, PSG_B for 1 or
        PSG_C for 2.
        tone_on(UINT8): 1 to enable the channel tone, or 0 to disable it.
        noise_on(UINT8): 1 to enable the channel noise, or 0 to disable it.
 OUTPUT: Nothing.
*/
void enable_channel(UINT8 channel, UINT8 tone_on, UINT8 noise_on)
{
    long previous;
    UINT8 mixer, tone_bit, noise_bit;
    if (channel > PSG_C || tone_on > 1 || noise_on > 1)
        return;
    tone_bit = (UINT8)(1 << channel);
    noise_bit = (UINT8)(1 << (channel + 3));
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
 PURPOSE: Set the shared PSG noise generator's period when the supplied tuning
          is valid.
 INPUT: tuning(UINT8): Shared noise period from 0 through 31. Values above 31
        are ignored.
 OUTPUT: Nothing.
*/
void set_noise(UINT8 tuning)
{
    if (tuning > 31)
        return;
    write_psg(6, tuning);
}

/*----- Function: set_envelope -----
 PURPOSE: Set the shared PSG envelope period and restart it with the requested
          shape.
 INPUT: shape(UINT8): Shared PSG envelope shape from 0 through 15.
        sustain(UINT16): Shared PSG envelope period from 0 through 65535.
 OUTPUT: Nothing.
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
 PURPOSE: Mute all PSG sound channels while preserving the I/O port directions
          and values.
 INPUT: Nothing.
 OUTPUT: Nothing.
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
