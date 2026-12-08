#ifndef EFFECTS_H
#define EFFECTS_H

#include "../include/types.h"
#include "psg.h"

#define EFFECT_KEEP_ENVELOPE 255
#define EFFECT_STEP_PRIORITY 1
#define EFFECT_CLICK_PRIORITY 2
#define EFFECT_TOY_PRIORITY 2
#define EFFECT_ROAR_PRIORITY 3
#define EFFECT_SCARE_PRIORITY 4
#define EFFECT_DEATH_PRIORITY 5

/* One timed sound state on C. Ticks are 1/70 seconds. Envelope shape 255
 * leaves the hardware envelope running; a shape 0..15 restarts it.
 */
typedef struct
{
    UINT16 ticks;
    UINT16 tuning;
    UINT8 noise;
    UINT8 volume;
    UINT8 tone_on;
    UINT8 noise_on;
    UINT8 envelope_shape;
    UINT16 envelope_period;
} EffectStep;

/*----- Function: play_effect -----
 PURPOSE: Validate and start a sound-effect sequence on channel C when no
          higher-priority effect prevents it.
 INPUT: steps(const EffectStep*): Address of the sound-effect step array. It
        must remain readable until playback finishes.
        count(UINT16): Number of steps in the sequence. Must be greater than 0.
        priority(UINT8): Nonzero effect priority. An active effect with a
        higher priority rejects the new request.
 OUTPUT: bool: true if playback started, or false for invalid sequence data or
         insufficient priority.
 ASSUMPTIONS: Step storage remains valid until playback ends. Ticks are 1/70
              second. Invalid sequences leave the current effect unchanged.
*/
bool play_effect(const EffectStep *steps, UINT16 count, UINT8 priority);

/*----- Function: update_effects -----
 PURPOSE: Advance the active sound effect by the supplied tick count, crossing
          sequence steps as needed and stopping when playback ends.
 INPUT: time_elapsed(UINT32): Elapsed time in 1/70-second ticks. Zero leaves
        playback unchanged.
 OUTPUT: Nothing.
 ASSUMPTIONS: The sound update owner supplies elapsed ticks once, without
              advancing the same interval twice.
*/
void update_effects(UINT32 time_elapsed);

/*----- Function: stop_effects -----
 PURPOSE: Mute channel C and clear the active sound-effect sequence and
          repetition state.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void stop_effects(void);

/*----- Function: play_click -----
 PURPOSE: Request a brief switch click on channel C for flashlight toggles or
          menu selection changes without interrupting more important cues.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void play_click(void);

/*----- Function: play_toy_trap -----
 PURPOSE: Request the noisy cat-toy trap sound effect on channel C.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void play_toy_trap(void);

/*----- Function: play_copycat_step -----
 PURPOSE: Request a deep copycat footstep sound effect on channel C at the same
          priority as the copycat roar.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void play_copycat_step(void);

/*----- Function: play_copycat_roar -----
 PURPOSE: Request the distorted copycat roar sound effect on channel C.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void play_copycat_roar(void);

/*----- Function: play_copycat_run -----
 PURPOSE: Request a rapid repeated copycat footstep burst on channel C.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void play_copycat_run(void);

/*----- Function: play_player_step -----
 PURPOSE: Request a short player footstep sound effect on channel C.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void play_player_step(void);

/*----- Function: play_cat_meow -----
 PURPOSE: Request the cat meow sound effect on channel C.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void play_cat_meow(void);

/*----- Function: play_door_open -----
 PURPOSE: Request the door movement sound effect on channel C for opening or
          closing a door.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void play_door_open(void);

/*----- Function: play_copycat_jumpscare -----
 PURPOSE: Request the high-priority copycat capture sound effect on channel C.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void play_copycat_jumpscare(void);

/*----- Function: play_death_buzz -----
 PURPOSE: Request the highest-priority death buzz sound effect on channel C.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void play_death_buzz(void);

/* Remaining ticks in the active effect, including repetitions; zero means silent. */
/*----- Function: effect_ticks_left -----
 PURPOSE: Calculate the remaining duration of the active sound effect,
          including the current step, later steps and repetitions.
 INPUT: Nothing.
 OUTPUT: UINT32: Remaining effect duration in 1/70-second ticks, or 0 when no
         effect is active.
 ASSUMPTIONS: Read consistently with the sound update owner when synchronizing
              timed encounter states.
*/
UINT32 effect_ticks_left(void);
#endif
