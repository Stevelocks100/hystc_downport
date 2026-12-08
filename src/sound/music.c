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
 PURPOSE: Set the selected music style's shared noise period when channel C is
          not using the noise generator.
 INPUT: Nothing.
 OUTPUT: Nothing.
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
 PURPOSE: Apply the ambient drone's current fading volume and detuned second
          layer on channels A and B.
 INPUT: Nothing.
 OUTPUT: Nothing.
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
 PURPOSE: Apply the current pitch and fading volume of the chase theme's noisy
          channel B impact.
 INPUT: Nothing.
 OUTPUT: Nothing.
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
 PURPOSE: Advance the channel B impact state or ambient fade by one timing
          step.
 INPUT: Nothing.
 OUTPUT: Nothing.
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
 PURPOSE: Apply the current ambient drone, chase note or rest to the music
          channels.
 INPUT: Nothing.
 OUTPUT: Nothing.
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
bool set_music(const MusicNote *notes, UINT16 count)
{
    UINT16 i;
    UINT32 total;
    if (notes == 0 || count == 0)
        return false;
    total = 0;
    for (i = 0; i < count; i++)
    {
        if (notes[i].ticks == 0 || notes[i].tuning > 4095 ||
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
 PURPOSE: Restart the selected song at its first note. Use ambience when no
          other song has been selected.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void start_music(void)
{
    current_note = 0;
    playing = true;
    play_note();
}

/*----- Function: start_ambient_music -----
 PURPOSE: Select and start the quiet low-pitched ambient loop on channels A and
          B, fading each drone over ten seconds.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void start_ambient_music(void)
{
    stop_music();
    ambient = true;
    set_music(ambient_song, sizeof(ambient_song) / sizeof(ambient_song[0]));
    start_music();
}

/*----- Function: start_chase_music -----
 PURPOSE: Select and start the noisy chase theme on channels A and B while
          leaving channel C effects active.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void start_chase_music(void)
{
    stop_music();
    ambient = false;
    set_music(chase_song, sizeof(chase_song) / sizeof(chase_song[0]));
    start_music();
}

/*----- Function: update_music -----
 PURPOSE: Advance the looping music and its fading layers by the supplied
          number of ticks without waiting for time to pass.
 INPUT: time_elapsed(UINT32): Elapsed time in 1/70-second ticks. Zero leaves
        playback unchanged.
 OUTPUT: Nothing.
 ASSUMPTIONS: The sound update owner supplies elapsed ticks once, without
              advancing the same interval twice.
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
 PURPOSE: Mute music channels A and B and stop advancing the song while leaving
          channel C effects active.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void stop_music(void)
{
    playing = false;
    set_volume(PSG_A, 0);
    set_volume(PSG_B, 0);
    enable_channel(PSG_A, false, false);
    enable_channel(PSG_B, false, false);
}
