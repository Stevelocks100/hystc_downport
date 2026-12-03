#ifndef MUSIC_H
#define MUSIC_H

#include "../include/types.h"

/* One noisy note on A, with a detuned strike on B fading over its duration.
 * Tuning 0 means a rest, ticks are 1/70 seconds. Both use fixed volume.
 * C noise effects take priority over the shared noise generator's tuning.
 */

typedef struct {
    UINT16 tuning;
    UINT16 ticks;
    UINT8 volume;
} MusicNote;

/*----- Function: set_music -----
 PURPOSE: Validate and select a persistent, looping note array.
 INPUT: Notes and count.
 OUTPUT: true on success, false if there's already a song.
*/
bool set_music(const MusicNote *notes, UINT16 count);

/*----- Function: start_music -----
 PURPOSE: Restart the chosen melody at its first note.
 INPUT: None.
 OUTPUT: Channel A begins immediately with a channel B strike.
*/
void start_music(void);

/*----- Function: update_music -----
 PURPOSE: Advance notes and strikes while preserving their remaining ticks.
 INPUT: Tick delta.
 OUTPUT: Current A/B state, with no busy waiting.
*/
void update_music(UINT32 time_elapsed);

/*----- Function: stop_music -----
 PURPOSE: Mute music channels A/B and stop advancing the song.
 INPUT: None.
 OUTPUT: CHannel A and B stop. C isn't used for music so nothing changes there.
*/
void stop_music(void);

#endif
