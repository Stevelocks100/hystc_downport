#ifndef PSG_H
#define PSG_H

#include "../include/types.h"

#define PSG_A 0
#define PSG_B 1
#define PSG_C 2
#define PSG_ENVELOPE 16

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
bool read_psg(UINT8 reg, UINT8 *value);

/*----- Function: write_psg -----
 PURPOSE: Write a byte to a PSG register when the register number is valid.
 INPUT: reg(UINT8): PSG register number from 0 through 15.
        value(UINT8): Raw 8-bit register value to write.
 OUTPUT: Nothing.
 ASSUMPTIONS: Coordinate access with interrupt-driven audio so register
              selection and writing cannot be interleaved.
*/
void write_psg(UINT8 reg, UINT8 value);

/*----- Function: set_tone -----
 PURPOSE: Set a PSG channel's tone period by writing its fine and coarse tuning
          registers.
 INPUT: channel(UINT8): PSG channel number, using PSG_A for 0, PSG_B for 1 or
        PSG_C for 2.
        tuning(UINT16): 12-bit tone period from 0 through 4095. Larger periods
        produce lower pitches.
 OUTPUT: Nothing.
*/
void set_tone(UINT8 channel, UINT16 tuning);

/*----- Function: set_volume -----
 PURPOSE: Set a PSG channel's fixed volume or enable its envelope-controlled
          volume.
 INPUT: channel(UINT8): PSG channel number, using PSG_A for 0, PSG_B for 1 or
        PSG_C for 2.
        volume(UINT8): Fixed volume from 0 through 15, or PSG_ENVELOPE (16) to
        use the shared envelope.
 OUTPUT: Nothing.
*/
void set_volume(UINT8 channel, UINT8 volume);

/*----- Function: enable_channel -----
 PURPOSE: Enable or disable tone and noise independently for one PSG channel
          while preserving the other mixer bits.
 INPUT: channel(UINT8): PSG channel number, using PSG_A for 0, PSG_B for 1 or
        PSG_C for 2.
        tone_on(UINT8): 1 to enable the channel tone, or 0 to disable it.
        noise_on(UINT8): 1 to enable the channel noise, or 0 to disable it.
 OUTPUT: Nothing.
*/
void enable_channel(UINT8 channel, UINT8 tone_on, UINT8 noise_on);

/*----- Function: set_noise -----
 PURPOSE: Set the shared PSG noise generator's period when the supplied tuning
          is valid.
 INPUT: tuning(UINT8): Shared noise period from 0 through 31. Values above 31
        are ignored.
 OUTPUT: Nothing.
*/
void set_noise(UINT8 tuning);

/*----- Function: set_envelope -----
 PURPOSE: Set the shared PSG envelope period and restart it with the requested
          shape.
 INPUT: shape(UINT8): Shared PSG envelope shape from 0 through 15.
        sustain(UINT16): Shared PSG envelope period from 0 through 65535.
 OUTPUT: Nothing.
*/
void set_envelope(UINT8 shape, UINT16 sustain);

/*----- Function: stop_sound -----
 PURPOSE: Mute all PSG sound channels while preserving the I/O port directions
          and values.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void stop_sound(void);

#endif
