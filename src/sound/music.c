#include "music.h"
#include "psg.h"

#define MUSIC_NOISE_PERIOD 18
#define IMPACT_STEPS 8
#define AMBIENT_NOISE_PERIOD 31
#define AMBIENT_STEPS 64

/* Plays when the player is being chased. */
/* it just loops two notes. inspiration was Circuit's chase theme from a Minecraft mod "The Broken Script" */
static const MusicNote chase_song[] = {
    {3571, 36, 11}, {2530, 36, 11}, {3571, 36, 11}, {2530, 36, 11}, {3571, 36, 11}, {2530, 36, 11}, {3571, 36, 11}, {2530, 36, 11}, {3571, 36, 11}, {2530, 36, 11}, {3571, 36, 11}, {2530, 36, 11}, {3571, 36, 11}, {2530, 36, 11}, {3571, 36, 11}, {2530, 36, 11}};

/* Quiet cave-like background. Each low note lasts ten seconds and fades out.
 * The reference is CaveAmbience.ogg in source audio.
 */
static const MusicNote ambient_song[] = {
    {2440, 700, 6}, {3030, 700, 6}, {3571, 700, 6}};

/* Addition to the chase song. */
static const UINT16 impact_offsets[IMPACT_STEPS] = {120, 40, 0, 160, 320, 520, 760, 1000};
static const UINT8 impact_volumes[IMPACT_STEPS] = {15, 14, 12, 10, 8, 6, 4, 1};
static UINT16 impact_tuning;
static UINT8 impact_step;

static const MusicNote *song = ambient_song;
static UINT16 song_count = 3;
static UINT32 song_ticks = 2100;
static UINT16 current_note;
static UINT16 remaining;
static bool playing;
static bool ambient = true;

/*----- Function: tune_music_noise -----
 PURPOSE: Set the selected song's noise period when C is not using noise.
 INPUT: Current PSG mixer and noise register.
 OUTPUT: Music noise tuning. an enabled C noise effect keeps its own tuning.
*/
static void tune_music_noise(void)
{
    UINT8 mixer, tuning, target;
    target = ambient ? AMBIENT_NOISE_PERIOD : MUSIC_NOISE_PERIOD;
    if (read_psg(7, &mixer) && (mixer & 0x20) != 0 &&
        read_psg(6, &tuning) && tuning != target)
        set_noise(target);
}

/*----- Function: apply_ambient -----
 PURPOSE: Fade a quiet low drone, with a softer detuned layer on B.
 INPUT: Current note and fade step.
 OUTPUT: A/B fixed volumes and low tones; the shared envelope is untouched.
*/
static void apply_ambient(void)
{
    const MusicNote *note;
    UINT16 tuning, fade;
    UINT8 volume;
    note = &song[current_note];
    tuning = note->tuning + note->tuning / 32;
    if (tuning > 4095)
        tuning = 4095;
    fade = AMBIENT_STEPS - 1 - impact_step;
    volume = (UINT8)((note->volume * fade + AMBIENT_STEPS - 2) / (AMBIENT_STEPS - 1));
    tune_music_noise();
    set_tone(PSG_B, tuning);
    set_volume(PSG_A, volume);
    set_volume(PSG_B, volume > 2 ? volume - 2 : 0);
}

/*----- Function: apply_impact -----
 PURPOSE: Apply one state of the noisy B strike.
 INPUT: Current note tuning and impact step. Caller selects a valid step.
 OUTPUT: B pitch/volume and available noise tuning.
*/
static void apply_impact(void)
{
    UINT16 tuning;
    tuning = impact_tuning + impact_offsets[impact_step];
    if (tuning == 0)
        tuning = 1;
    if (tuning > 4095)
        tuning = 4095;
    tune_music_noise();
    set_tone(PSG_B, tuning);
    set_volume(PSG_B, impact_volumes[impact_step]);
}

/*----- Function: update_impact -----
 PURPOSE: Advance the chase strike or the quieter ambient fade.
 INPUT: Current note duration and its remaining ticks.
 OUTPUT: B state for the current fraction of the beat.
*/
static void update_impact(void)
{
    const MusicNote *note;
    UINT8 step, steps;
    note = &song[current_note];
    if (note->tuning == 0 || note->volume == 0)
        return;
    steps = ambient ? AMBIENT_STEPS : IMPACT_STEPS;
    step = (UINT8)((UINT32)(note->ticks - remaining) * steps / note->ticks);
    if (step != impact_step)
    {
        impact_step = step;
        if (ambient)
            apply_ambient();
        else
            apply_impact();
    }
}

/*----- Function: play_note -----
 PURPOSE: Apply an ambient drone or chase note, or play a rest.
 INPUT: The sequencer's current note index.
 OUTPUT: A/B tone and noise, with fixed volumes.
*/
static void play_note(void)
{
    const MusicNote *note;
    note = &song[current_note];
    remaining = note->ticks;
    set_volume(PSG_A, 0);
    set_volume(PSG_B, 0);
    impact_step = 0;
    enable_channel(PSG_A, note->tuning != 0, note->tuning != 0);
    enable_channel(PSG_B, note->tuning != 0 && note->volume != 0,
                   note->tuning != 0 && note->volume != 0);
    if (note->tuning == 0 || note->volume == 0)
        return;
    set_tone(PSG_A, note->tuning);
    if (ambient)
        apply_ambient();
    else
    {
        set_volume(PSG_A, note->volume);
        impact_tuning = note->tuning / 2;
        apply_impact();
    }
}

/*----- Function: set_music -----
 PURPOSE: Validate and select a persistent, looping note array.
 INPUT: Notes and count.
 OUTPUT: true on success; invalid input preserves the selected song.
*/
bool set_music(const MusicNote *notes, UINT16 count)
{
    UINT16 i;
    UINT32 total;
    if (notes == 0 || count == 0)
        return false;
    total = 0;
    for (i = 0; i < count; i++)
    {
        if (notes[i].ticks == 0 || notes[i].tuning > 4095U ||
            notes[i].volume > 15)
            return false;
        total += notes[i].ticks;
    }
    song = notes;
    song_count = count;
    song_ticks = total;
    if (playing)
        start_music();
    return true;
}

/*----- Function: start_music -----
 PURPOSE: Restart the chosen song. Ambience is selected initially.
 INPUT: None.
 OUTPUT: A/B ambience or chase sound, according to the selected style.
*/
void start_music(void)
{
    current_note = 0;
    playing = true;
    play_note();
}

/*----- Function: start_ambient_music -----
 PURPOSE: Start the quiet background for when the player is not being chased.
 INPUT: None. Call on a change to the non-chase state, not every frame.
 OUTPUT: Three fading ten-second tones loop on A/B. C effects continue.
*/
void start_ambient_music(void)
{
    stop_music();
    ambient = true;
    set_music(ambient_song, sizeof(ambient_song) / sizeof(ambient_song[0]));
    start_music();
}

/*----- Function: start_chase_music -----
 PURPOSE: Switch from ambience to the existing chase loop.
 INPUT: None. Call when a chase starts, not every frame.
 OUTPUT: Chase bass and impacts on A/B. C effects continue.
*/
void start_chase_music(void)
{
    stop_music();
    ambient = false;
    set_music(chase_song, sizeof(chase_song) / sizeof(chase_song[0]));
    start_music();
}

/*----- Function: update_music -----
 PURPOSE: Advance notes and strikes while preserving their remaining ticks.
 INPUT: Tick delta.
 OUTPUT: Current A/B state, with no busy waiting.
*/
void update_music(UINT32 time_elapsed)
{
    if (!playing || time_elapsed == 0)
        return;
    if (time_elapsed >= song_ticks)
        time_elapsed %= song_ticks;
    while (time_elapsed >= remaining)
    {
        time_elapsed -= remaining;
        current_note++;
        if (current_note >= song_count)
            current_note = 0;
        play_note();
    }
    remaining = (UINT16)(remaining - time_elapsed);
    update_impact();
}

/*----- Function: stop_music -----
 PURPOSE: Mute music channels A/B and stop advancing the song.
 INPUT: None.
 OUTPUT: CHannel A and B stop. C isn't used for music so nothing changes there.
*/
void stop_music(void)
{
    playing = false;
    set_volume(PSG_A, 0);
    set_volume(PSG_B, 0);
    enable_channel(PSG_A, false, false);
    enable_channel(PSG_B, false, false);
}
