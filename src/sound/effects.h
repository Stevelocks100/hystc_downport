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
 PURPOSE: Validate and start a sequence if it has sufficient priority.
 INPUT: Persistent array, count and nonzero priority.
 OUTPUT: true if started. false if a sound is already playing (with a higher priority)
*/
bool play_effect(const EffectStep *steps, UINT16 count, UINT8 priority);

/*----- Function: update_effects -----
 PURPOSE: Consume elapsed ticks, handling late updates across several steps.
 INPUT: Tick delta. Zero does nothing.
 OUTPUT: Current step or silence at the end of the sequence.
*/
void update_effects(UINT32 time_elapsed);

/*----- Function: stop_effects -----
 PURPOSE: Stop C and clear the active effect.
 INPUT: None.
 OUTPUT: no sound from channel C. Allows for new sound effects to trigger.
*/
void stop_effects(void);

/*----- Function: play_click -----
 PURPOSE: Play a short switch click without cutting off important gameplay cues.
 INPUT: None.
 OUTPUT: flashlight sfx and menu.
*/
void play_click(void);

/*----- Function: play_toy_trap -----
 PURPOSE: played when a noise trap is triggered.
 INPUT: None.
 OUTPUT: Medium-priority effect on C.
*/
void play_toy_trap(void);

/*----- Function: play_copycat_step -----
 PURPOSE: used when the copycat is chasing the player.
 INPUT: None.
 OUTPUT: Low-priority effect on C.
*/
void play_copycat_step(void);

/*----- Function: play_copycat_roar -----
 PURPOSE: used when the copycat becomes aggressive
 INPUT: None.
 OUTPUT: High-priority effect on C.
*/
void play_copycat_roar(void);

/*----- Function: play_copycat_run -----
 PURPOSE: used when the copycat runs away
 INPUT: None. The burst lasts 48 ticks, about 0.69 seconds.
 OUTPUT: Low-priority effect on C, with a new attack every six ticks.
*/
void play_copycat_run(void);

/*----- Function: play_player_step -----
 PURPOSE: when the player steps.
 INPUT: None. Game movement controls the cadence.
 OUTPUT: Low-priority knock and decay on C.
*/
void play_player_step(void);

/*----- Function: play_cat_meow -----
 PURPOSE: The cats occasionally play this sound.
 INPUT: None.
 OUTPUT: Medium-priority effect on C.
*/
void play_cat_meow(void);

/*----- Function: play_door_open -----
 PURPOSE: used when a door opens or closes
 INPUT: None.
 OUTPUT: Medium-priority effect on C.
*/
void play_door_open(void);

/*----- Function: play_copycat_jumpscare -----
 PURPOSE: plays when the copycat catches the player.
 INPUT: None.
 OUTPUT: C effect with priority over ordinary effects and roars.
*/
void play_copycat_jumpscare(void);

/*----- Function: play_death_buzz -----
 PURPOSE: plays on the death screen.
 INPUT: None. stop_effects may interrupt it before it finishes.
 OUTPUT: Highest-priority preset on C; lower-priority requests are ignored.
*/
void play_death_buzz(void);

#endif
