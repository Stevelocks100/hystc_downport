#include "effects.h"

/* ticks, tone period, noise period, volume, tone on, noise on, envelope shape, envelope period */
/* features several sounds from the original game, but more or less used as reference for PSG versions. */

/* was created through the help of being able to view other information about source audio (hz, spectrogram, similar), which is why the sounds are probably significantly more complex than actually required. */

/* Short switch click: sharp attack, lower body, then a quiet tail (3/70 seconds). */
static const EffectStep click_steps[] = {
    {1, 120, 0, 11, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {1, 240, 0, 6, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {1, 360, 0, 2, 1, 0, EFFECT_KEEP_ENVELOPE, 0}};

/* bell cat toy. high metallic partials and three rattling strikes. */
static const EffectStep toy_steps[] = {
    {2, 45, 2, 4, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {3, 43, 2, 7, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {2, 45, 1, PSG_ENVELOPE, 1, 1, 0, 1000},
    {3, 48, 1, 11, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {4, 43, 1, 9, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {2, 45, 1, 7, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {2, 45, 2, PSG_ENVELOPE, 1, 1, 0, 900},
    {3, 43, 2, 10, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {2, 48, 2, 8, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {3, 45, 2, 6, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {2, 44, 1, PSG_ENVELOPE, 1, 1, 0, 750},
    {3, 48, 1, 8, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {3, 45, 1, 5, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {3, 43, 1, 2, 1, 0, EFFECT_KEEP_ENVELOPE, 0}};

/* copycat footsteps. one heavy low peak and a long quiet decay. */
static const EffectStep foot_steps[] = {
    {1, 2600, 31, 9, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {2, 2200, 31, 12, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {3, 2800, 28, 15, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {1, 3300, 26, 12, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {3, 2500, 31, PSG_ENVELOPE, 1, 1, 0, 700},
    {3, 2900, 29, 13, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {2, 3500, 31, 10, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {3, 3800, 26, 8, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {4, 3000, 23, 6, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {5, 3300, 20, 3, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {6, 3600, 24, 1, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {8, 3300, 23, 1, 1, 1, EFFECT_KEEP_ENVELOPE, 0}};

/* quicker footstep which mimics running away VERY quickly. play_copycat_run repeats it eight times. */
static const EffectStep run_steps[] = {
    {1, 2200, 31, 15, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {1, 2800, 28, 13, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {1, 2500, 30, 12, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {1, 3400, 26, 8, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {2, 3800, 23, 2, 1, 1, EFFECT_KEEP_ENVELOPE, 0}};

/* roar: pulsing growl, weaker middle, final bark and diffuse tail. */
static const EffectStep roar_steps[] = {
    {2, 800, 20, 8, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {3, 640, 18, 12, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {2, 720, 24, 6, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {5, 580, 16, 14, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {5, 530, 20, 15, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {6, 610, 18, 14, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {5, 490, 21, 15, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {6, 560, 17, 14, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {5, 520, 22, 15, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {6, 650, 18, 14, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {5, 570, 21, 15, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {6, 540, 16, 14, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {5, 620, 23, 15, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {6, 550, 18, 14, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {5, 680, 22, 15, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {6, 600, 20, 13, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {6, 720, 24, 12, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {10, 760, 24, 11, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {10, 700, 20, 10, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {10, 850, 26, 9, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {9, 780, 22, 10, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {10, 940, 28, 9, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {3, 820, 24, 5, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {3, 540, 16, PSG_ENVELOPE, 1, 1, 0, 900},
    {3, 650, 20, 13, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {3, 900, 26, 7, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {14, 900, 26, 3, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {21, 600, 23, 2, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {35, 250, 18, 1, 0, 1, EFFECT_KEEP_ENVELOPE, 0},
    {49, 170, 14, 1, 0, 1, EFFECT_KEEP_ENVELOPE, 0},
    {53, 140, 11, 1, 0, 1, EFFECT_KEEP_ENVELOPE, 0}};

/* footsteps (from the wood sfx). sharp knock, brief low resonance and quiet tail. */
static const EffectStep wood_steps[] = {
    {1, 460, 16, PSG_ENVELOPE, 1, 1, 0, 350},
    {1, 600, 22, 12, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {2, 970, 28, 9, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {3, 1100, 30, 6, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {4, 800, 24, 3, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {4, 390, 18, 2, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {3, 460, 22, 1, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {18, 1250, 26, 1, 1, 1, EFFECT_KEEP_ENVELOPE, 0}};

/* mewo: voiced rise from about 560 to 650 Hz, then a falling close. */
static const EffectStep meow_steps[] = {
    {2, 250, 12, 0, 0, 0, EFFECT_KEEP_ENVELOPE, 0},
    {3, 225, 8, 4, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {4, 209, 8, 7, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {4, 200, 8, 10, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {5, 195, 8, 12, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {4, 193, 8, 13, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {5, 195, 8, 12, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {5, 200, 8, 11, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {4, 210, 8, 10, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {3, 222, 8, 11, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {3, 239, 8, 9, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {3, 265, 8, 7, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {3, 292, 8, 4, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {4, 330, 12, 2, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {8, 360, 14, 1, 0, 1, EFFECT_KEEP_ENVELOPE, 0}};

/* door (uses door open from original). rising scrape and two louder clunks before silence. */
static const EffectStep door_steps[] = {
    {3, 1200, 22, 6, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {4, 1050, 26, 8, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {4, 1350, 25, 10, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {4, 900, 20, 9, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {4, 1200, 28, 11, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {3, 1050, 24, 10, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {4, 620, 16, PSG_ENVELOPE, 1, 1, 0, 600},
    {4, 1100, 26, 9, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {4, 1000, 24, 7, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {4, 520, 15, PSG_ENVELOPE, 1, 1, 0, 450},
    {3, 700, 22, 3, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {16, 750, 25, 1, 1, 1, EFFECT_KEEP_ENVELOPE, 0}};

/* Jumpscare. interrupted attack building into a higher noisy scream. */
/* basically mimicking the copycat eating the player, but not finishing the sound */
static const EffectStep scare_steps[] = {
    {1, 0, 3, 1, 0, 1, EFFECT_KEEP_ENVELOPE, 0},
    {3, 300, 9, 14, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {2, 0, 6, 1, 0, 1, EFFECT_KEEP_ENVELOPE, 0},
    {5, 250, 6, 15, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {3, 450, 16, 6, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {4, 520, 18, 11, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {5, 520, 14, 12, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {6, 220, 10, 13, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {6, 185, 8, 14, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {6, 170, 11, 14, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {6, 180, 7, 15, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {6, 165, 9, 14, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {6, 175, 6, 15, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {6, 160, 8, 14, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {6, 170, 5, 15, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {5, 165, 7, 15, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {4, 185, 11, 15, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {3, 200, 15, 8, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {1, 240, 20, 5, 1, 1, EFFECT_KEEP_ENVELOPE, 0}};

/* DeathScreenBuzz: roughly 440/355 Hz components. repeat this cycle 100 times. */
static const EffectStep buzz_steps[] = {
    {2, 283, 4, 8, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {1, 352, 4, 7, 1, 0, EFFECT_KEEP_ENVELOPE, 0},
    {2, 284, 3, 8, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {2, 351, 3, 7, 1, 0, EFFECT_KEEP_ENVELOPE, 0}};

static const EffectStep *sequence;
static UINT16 sequence_count;
static UINT16 current_step;
static UINT16 remaining;
static UINT8 current_priority;
static UINT16 repeats_remaining;

/*----- Function: apply_step -----
 PURPOSE: Apply one sequence entry without restarting an unchanged envelope.
 INPUT: The active sequence and step index.
 OUTPUT: Channel C configuration and the step's remaining ticks.
*/
static void apply_step(void)
{
    const EffectStep *step;
    step = &sequence[current_step];
    remaining = step->ticks;
    set_volume(PSG_C, 0);
    if (step->tone_on)
        set_tone(PSG_C, step->tuning);
    if (step->noise_on)
        set_noise(step->noise);
    enable_channel(PSG_C, step->tone_on, step->noise_on);
    if (step->envelope_shape != EFFECT_KEEP_ENVELOPE)
        set_envelope(step->envelope_shape, step->envelope_period);
    set_volume(PSG_C, step->volume);
}

/*----- Function: valid_step -----
 PURPOSE: Reject incorrect data before it plays.
 INPUT: One effect step.
 OUTPUT: true if every field is within the documented public ranges.
*/
static bool valid_step(const EffectStep *step)
{
    return step->ticks != 0 && step->tuning <= 4095 && step->noise <= 31 &&
           step->volume <= PSG_ENVELOPE && step->tone_on <= 1 &&
           step->noise_on <= 1 && (step->envelope_shape <= 15 || step->envelope_shape == EFFECT_KEEP_ENVELOPE);
}

/*----- Function: play_effect -----
 PURPOSE: Validate and start a sequence if it has sufficient priority.
 INPUT: Persistent array, count and nonzero priority.
 OUTPUT: true if started. false if a sound is already playing (with a higher priority)
*/
bool play_effect(const EffectStep *steps, UINT16 count, UINT8 priority)
{
    UINT16 i;
    if (steps == 0 || count == 0 || priority == 0)
        return false;
    if (sequence != 0 && priority < current_priority)
        return false;
    for (i = 0; i < count; i++)
    {
        if (!valid_step(&steps[i]))
            return false;
    }
    sequence = steps;
    sequence_count = count;
    current_step = 0;
    current_priority = priority;
    repeats_remaining = 1;
    apply_step();
    return true;
}

/*----- Function: update_effects -----
 PURPOSE: Consume elapsed ticks, handling late updates across several steps.
 INPUT: Tick delta. Zero does nothing.
 OUTPUT: Current step or silence at the end of the sequence.
*/
void update_effects(UINT32 time_elapsed)
{
    if (sequence == 0 || time_elapsed == 0)
        return;
    while (time_elapsed >= remaining)
    {
        time_elapsed -= remaining;
        current_step++;
        if (current_step >= sequence_count)
        {
            repeats_remaining--;
            if (repeats_remaining == 0)
            {
                stop_effects();
                return;
            }
            current_step = 0;
        }
        apply_step();
    }
    remaining = (UINT16)(remaining - time_elapsed);
}

/*----- Function: stop_effects -----
 PURPOSE: Stop C and clear the active effect.
 INPUT: None.
 OUTPUT: no sound from channel C. Allows for new sound effects to trigger.
*/
void stop_effects(void)
{
    sequence = 0;
    remaining = 0;
    current_priority = 0;
    repeats_remaining = 0;
    set_volume(PSG_C, 0);
    enable_channel(PSG_C, false, false);
}

/*----- Function: play_click -----
 PURPOSE: Play a short switch click without cutting off important gameplay cues.
 INPUT: None.
 OUTPUT: flashlight sfx and menu.
*/
void play_click(void)
{
    if (sequence != 0 && sequence != click_steps &&
        current_priority >= EFFECT_CLICK_PRIORITY)
        return;
    play_effect(click_steps, sizeof(click_steps) / sizeof(click_steps[0]),
                EFFECT_CLICK_PRIORITY);
}

/*----- Function: play_toy_trap -----
 PURPOSE: played when a noise trap is triggered.
 INPUT: None.
 OUTPUT: Medium-priority effect on C.
*/
void play_toy_trap(void)
{
    play_effect(toy_steps, sizeof(toy_steps) / sizeof(toy_steps[0]),
                EFFECT_TOY_PRIORITY);
}

/*----- Function: play_copycat_step -----
 PURPOSE: used when the copycat is chasing the player.
 INPUT: None.
 OUTPUT: Low-priority effect on C.
*/
void play_copycat_step(void)
{
    play_effect(foot_steps, sizeof(foot_steps) / sizeof(foot_steps[0]),
                EFFECT_STEP_PRIORITY);
}

/*----- Function: play_copycat_roar -----
 PURPOSE: used when the copycat becomes aggressive
 INPUT: None.
 OUTPUT: High-priority effect on C.
*/
void play_copycat_roar(void)
{
    play_effect(roar_steps, sizeof(roar_steps) / sizeof(roar_steps[0]),
                EFFECT_ROAR_PRIORITY);
}

/*----- Function: play_copycat_run -----
 PURPOSE: used when the copycat runs away
 INPUT: None. The burst lasts 48 ticks, about 0.69 seconds.
 OUTPUT: Low-priority effect on C, with a new attack every six ticks.
*/
void play_copycat_run(void)
{
    if (play_effect(run_steps, sizeof(run_steps) / sizeof(run_steps[0]),
                    EFFECT_STEP_PRIORITY))
        repeats_remaining = 8;
}

/*----- Function: play_player_step -----
 PURPOSE: when the player steps.
 INPUT: None. Game movement controls the cadence.
 OUTPUT: Low-priority knock and decay on C.
*/
void play_player_step(void)
{
    play_effect(wood_steps, sizeof(wood_steps) / sizeof(wood_steps[0]),
                EFFECT_STEP_PRIORITY);
}

/*----- Function: play_cat_meow -----
 PURPOSE: The cats occasionally play this sound.
 INPUT: None.
 OUTPUT: Medium-priority effect on C.
*/
void play_cat_meow(void)
{
    play_effect(meow_steps, sizeof(meow_steps) / sizeof(meow_steps[0]),
                EFFECT_TOY_PRIORITY);
}

/*----- Function: play_door_open -----
 PURPOSE: used when a door opens or closes
 INPUT: None.
 OUTPUT: Medium-priority effect on C.
*/
void play_door_open(void)
{
    play_effect(door_steps, sizeof(door_steps) / sizeof(door_steps[0]),
                EFFECT_TOY_PRIORITY);
}

/*----- Function: play_copycat_jumpscare -----
 PURPOSE: plays when the copycat catches the player.
 INPUT: None.
 OUTPUT: C effect with priority over ordinary effects and roars.
*/
void play_copycat_jumpscare(void)
{
    play_effect(scare_steps, sizeof(scare_steps) / sizeof(scare_steps[0]),
                EFFECT_SCARE_PRIORITY);
}

/*----- Function: play_death_buzz -----
 PURPOSE: plays on the death screen.
 INPUT: None. stop_effects may interrupt it before it finishes.
 OUTPUT: Highest-priority preset on C; lower-priority requests are ignored.
*/
void play_death_buzz(void)
{
    if (play_effect(buzz_steps, sizeof(buzz_steps) / sizeof(buzz_steps[0]),
                    EFFECT_DEATH_PRIORITY))
        repeats_remaining = 100;
}
