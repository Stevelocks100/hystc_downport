#ifndef PSG_H
#define PSG_H

#include "../include/types.h"

#define PSG_A 0
#define PSG_B 1
#define PSG_C 2
#define PSG_ENVELOPE 16

/*----- Function: read_psg -----
 PURPOSE: Read a valid register without changing the output on invalid input.
 INPUT: Register and output pointer.
 OUTPUT: true on success, false on invalid input.
*/
bool read_psg(UINT8 reg, UINT8 *value);

/*----- Function: write_psg -----
 PURPOSE: Write a raw register byte.
 INPUT: Register 0..15 and value. Rejects values outside of that
 OUTPUT: None.
*/
void write_psg(UINT8 reg, UINT8 value);

/*----- Function: set_tone -----
 PURPOSE: Update a channel's fine and coarse period registers together.
 INPUT: Channel and 12-bit period.
 OUTPUT: None.
*/
void set_tone(UINT8 channel, UINT16 tuning);

/*----- Function: set_volume -----
 PURPOSE: Set a fixed channel volume or enable envelope-controlled volume.
 INPUT: Channel and volume 0..16.
 OUTPUT: None.
*/
void set_volume(UINT8 channel, UINT8 volume);

/*----- Function: enable_channel -----
 PURPOSE: Change only one channel's active-low tone/noise mixer bits.
 INPUT: Channel and Boolean tone/noise flags.
 OUTPUT: None.
*/
void enable_channel(UINT8 channel, UINT8 tone_on, UINT8 noise_on);

/*----- Function: set_noise -----
 PURPOSE: Set the one shared noise generator's tuning.
 INPUT: Five-bit period.
 OUTPUT: None.
*/
void set_noise(UINT8 tuning);

/*----- Function: set_envelope -----
 PURPOSE: Set envelope period before writing its shape to restart it.
 INPUT: Shape 0..15 and a 16-bit period.
 OUTPUT: None.
*/
void set_envelope(UINT8 shape, UINT16 sustain);

/*----- Function: stop_sound -----
 PURPOSE: Mute all audio without changing PSG I/O directions or port values.
 INPUT: None.
 OUTPUT: None.
*/
void stop_sound(void);

#endif
