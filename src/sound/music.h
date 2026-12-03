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
 PURPOSE: Validate and select a persistent, looping note array.
 INPUT: Persistent notes and count. Durations must be nonzero, tuning 0..4095,
        volume 0..15. The selected ambient/chase style is retained.
 OUTPUT: true on success; invalid data preserves the old song.
*/
bool set_music(const MusicNote *notes, UINT16 count);

/*----- Function: start_music -----
 PURPOSE: Restart the chosen song. Ambience is selected initially.
 INPUT: None.
 OUTPUT: A/B ambience or chase sound, according to the selected style.
*/
void start_music(void);

/*----- Function: start_ambient_music -----
 PURPOSE: Start quiet cave-like ambience outside a chase.
 INPUT: None. Call once when a chase ends or normal gameplay starts.
 OUTPUT: Three low tones, each fading over ten seconds, loop on A/B.
*/
void start_ambient_music(void);

/*----- Function: start_chase_music -----
 PURPOSE: Switch to the existing chase theme.
 INPUT: None. Call once when a chase starts.
 OUTPUT: A/B chase music; C effects continue.
*/
void start_chase_music(void);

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
