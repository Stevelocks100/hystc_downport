#ifndef MUSIC_H
#define MUSIC_H

#include "../include/types.h"

/* One noisy note on A, with a softer ambient layer or chase impact on B.
 * Tuning 0 means a rest, ticks are 1/70 seconds. Both use fixed volume.
 * C noise effects take priority over the shared noise generator's tuning.
 */

typedef struct
{
    UINT16 tuning;
    UINT16 ticks;
    UINT8 volume;
} MusicNote;

/*----- Function: set_music -----
 PURPOSE: Validate and select a looping note sequence while retaining the
          current ambient or chase style.
 INPUT: notes(const MusicNote*): Address of the music-note array. It must
        remain readable while selected for playback.
        count(UINT16): Number of notes in the sequence. Must be greater than 0.
 OUTPUT: bool: true if the sequence was accepted, or false if its data is
         invalid. Invalid data leaves the selected song unchanged.
 ASSUMPTIONS: Notes have positive duration, tone periods from 0 through 4095
              and volumes from 0 through 15. Tone period 0 represents a rest.
*/
bool set_music(const MusicNote *notes, UINT16 count);

/*----- Function: start_music -----
 PURPOSE: Restart the selected song at its first note. Use ambience when no
          other song has been selected.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void start_music(void);

/*----- Function: start_ambient_music -----
 PURPOSE: Select and start the quiet low-pitched ambient loop on channels A and
          B, fading each drone over ten seconds.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void start_ambient_music(void);

/*----- Function: start_chase_music -----
 PURPOSE: Select and start the noisy chase theme on channels A and B while
          leaving channel C effects active.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void start_chase_music(void);

/*----- Function: update_music -----
 PURPOSE: Advance the looping music and its fading layers by the supplied
          number of ticks without waiting for time to pass.
 INPUT: time_elapsed(UINT32): Elapsed time in 1/70-second ticks. Zero leaves
        playback unchanged.
 OUTPUT: Nothing.
 ASSUMPTIONS: The sound update owner supplies elapsed ticks once, without
              advancing the same interval twice.
*/
void update_music(UINT32 time_elapsed);

/*----- Function: stop_music -----
 PURPOSE: Mute music channels A and B and stop advancing the song while leaving
          channel C effects active.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void stop_music(void);

#endif
