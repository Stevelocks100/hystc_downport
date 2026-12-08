#include "common.h"
#include "../sound/effects.h"
#include "../sound/music.h"
#include <stdio.h>

static const EffectStep test_steps[2] = {
    {2, 400, 10, 8, 1, 1, EFFECT_KEEP_ENVELOPE, 0},
    {2, 600, 10, 4, 1, 1, EFFECT_KEEP_ENVELOPE, 0}};

static UINT8 channel_c_volume(void)
{
    UINT8 volume;

    read_psg(10, &volume);
    return volume;
}

static void listen_to_audio(UINT32 duration)
{
    UINT32 started;
    UINT32 previous;
    UINT32 current;
    UINT32 elapsed;

    started = get_test_ticks();
    previous = started;
    current = started;
    while (current - started < duration)
    {
        current = get_test_ticks();
        elapsed = current - previous;
        update_effects(elapsed);
        update_music(elapsed);
        previous = current;
    }
}

static void test_effect_requests(void)
{
    /* Data: test_steps: two 2-tick steps, periods 400/600, volumes 8/4. */
    begin_test_section("Effect sequences and priorities (E01)");
    stop_effects();
    show_number("Null sequence rejected", 0, play_effect(0, 1, 1)); /* Data: Steps=NULL, count=1, priority=1. */
    /* Data: test_steps, count=0, priority=1. */
    show_number("Empty sequence rejected", 0, play_effect(test_steps, 0, 1));
    /* Data: test_steps, count=2, priority=0. */
    show_number("Zero priority rejected", 0, play_effect(test_steps, 2, 0));
    /* Data: test_steps, count=2, priority=2; no active effect. */
    show_number("Valid sequence starts", 1, play_effect(test_steps, 2, 2));
    /* Data: Active priority 2; request test_steps at priority 1. */
    show_number("Lower priority rejected", 0, play_effect(test_steps, 2, 1));
    /* Data: Active priority 2; request test_steps at priority 2. */
    show_number("Equal priority restarts", 1, play_effect(test_steps, 2, 2));
    /* Data: Active priority 2; request test_steps at priority 3. */
    show_number("Higher priority starts", 1, play_effect(test_steps, 2, 3));
    stop_effects();
    pause_tests();
}

static void test_effect_values(void)
{
    EffectStep invalid_step;

    /* Data: Copy test_steps[0], changing one field to an invalid value. */
    begin_test_section("Effect value limits (E02)");
    invalid_step = test_steps[0];
    invalid_step.ticks = 0;
    show_number("Zero duration", 0, play_effect(&invalid_step, 1, 1)); /* Data: First test step with ticks=0. */
    invalid_step = test_steps[0];
    invalid_step.tuning = 4096;
    show_number("Tone above 4095", 0, play_effect(&invalid_step, 1, 1)); /* Data: First test step with tuning=4096. */
    invalid_step = test_steps[0];
    invalid_step.noise = 32;
    show_number("Noise above 31", 0, play_effect(&invalid_step, 1, 1)); /* Data: First test step with noise=32. */
    invalid_step = test_steps[0];
    invalid_step.volume = 17;
    /* Data: First test step with volume=17. */
    show_number("Volume above envelope flag", 0, play_effect(&invalid_step, 1, 1));
    pause_tests();
}

static void test_effect_flags(void)
{
    EffectStep invalid_step;

    begin_test_section("Effect flags (E03)"); /* Data: Copy test_steps[0], changing one enable/envelope flag. */
    invalid_step = test_steps[0];
    invalid_step.tone_on = 2;
    /* Data: First test step with tone_on=2. */
    show_number("Invalid tone-enable flag", 0, play_effect(&invalid_step, 1, 1));
    invalid_step = test_steps[0];
    invalid_step.noise_on = 2;
    /* Data: First test step with noise_on=2. */
    show_number("Invalid noise-enable flag", 0, play_effect(&invalid_step, 1, 1));
    invalid_step = test_steps[0];
    invalid_step.envelope_shape = 16;
    /* Data: First test step with envelope_shape=16. */
    show_number("Invalid envelope shape", 0, play_effect(&invalid_step, 1, 1));
    pause_tests();
}

static void test_effect_timing(void)
{
    begin_test_section("Effect timing (E04)"); /* Data: Two 2-tick steps; elapsed updates 0,1,1,2,1000. */
    play_effect(test_steps, 2, 1);
    update_effects(0);
    show_number("Zero elapsed", 8, channel_c_volume()); /* Data: Start the two-step effect; update_effects(0). */
    update_effects(1);
    show_number("One tick within step", 8, channel_c_volume()); /* Data: Advance one tick into the first 2-tick step. */
    update_effects(1);
    /* Data: Advance one more tick, reaching elapsed tick 2. */
    show_number("Second step boundary", 4, channel_c_volume());
    update_effects(2);
    show_number("End of sequence", 0, channel_c_volume()); /* Data: Advance two more ticks, reaching elapsed tick 4. */
    update_effects(1000);
    show_number("Update while stopped", 0, channel_c_volume()); /* Data: Completed effect; update_effects(1000). */
    play_effect(test_steps, 2, 1);
    update_effects(1000);
    /* Data: Restart the four-tick effect; update_effects(1000). */
    show_number("Large update finishes all steps", 0, channel_c_volume());
    pause_tests();
}

static void finish_listening(const char *description)
{
    printf("%s\n", description);
    listen_to_audio(140);
    stop_effects();
}

static void test_presets(void)
{
    begin_test_section("All audios (E05)"); /* Data: Each built-in effect, followed by 140 ticks of audio updates. */
    play_click();
    finish_listening("Flashlight/menu click"); /* Data: Flashlight/menu click preset; listen/update for 140 ticks. */
    play_player_step();
    finish_listening("Player footstep"); /* Data: player step preset; listen/update for 140 ticks. */
    play_copycat_step();
    finish_listening("Heavy copycat step"); /* Data: Heavy copycat step preset; listen/update for 140 ticks. */
    play_copycat_run();
    finish_listening("Rapid copycat steps"); /* Data: Rapid copycat steps preset; listen/update for 140 ticks. */
    play_toy_trap();
    finish_listening("Toy bell"); /* Data: Toy bell preset; listen/update for 140 ticks. */
    play_copycat_roar();
    finish_listening("Copycat roar"); /* Data: Copycat roar preset; listen/update for 140 ticks. */
    play_cat_meow();
    finish_listening("Cat meow"); /* Data: Cat meow preset; listen/update for 140 ticks. */
    play_door_open();
    finish_listening("Metal door"); /* Data: Metal door preset; listen/update for 140 ticks. */
    play_copycat_jumpscare();
    finish_listening("Jumpscare"); /* Data: Jumpscare preset; listen/update for 140 ticks. */
    play_death_buzz();
    finish_listening("Death buzz"); /* Data: Death buzz preset; listen/update for 140 ticks. */
    pause_tests();
}

static void test_click(void)
{
    UINT8 noise_before;
    UINT8 noise_after;
    UINT8 fine;
    UINT8 coarse;
    UINT8 bell_volume;
    /* Data: Ambient music plus click; tick through its three steps and test competing effects. */
    begin_test_section("Clicking SFX and priority override testing (E06)");
    start_ambient_music();
    read_psg(6, &noise_before);
    play_click();
    play_player_step();
    /* Data: Start a click, then request a player footstep. */
    show_number("Click survives footstep request", 11, channel_c_volume());
    update_effects(1);
    show_number("Click body after one tick", 6, channel_c_volume()); /* Data: Click elapsed time=1 tick. */
    update_effects(1);
    show_number("Click tail after two ticks", 2, channel_c_volume()); /* Data: Click elapsed time=2 ticks. */
    update_effects(1);
    show_number("Click ends after three ticks", 0, channel_c_volume()); /* Data: Click elapsed time=3 ticks. */
    play_click();
    update_effects(1);
    play_click();
    /* Data: Start click, advance one tick, then request another click. */
    show_number("Next selection restarts the click", 11, channel_c_volume());
    stop_effects();
    read_psg(6, &noise_after);
    /* Data: Save ambient noise register; run/restart/stop the click. */
    show_number("Shared noise tuning preserved", noise_before, noise_after);
    read_psg(0, &fine);
    read_psg(1, &coarse);
    /* Data: Ambient music remains active while clicks play and stop. */
    show_number("Ambient A period preserved", 2440, fine | (coarse << 8));
    play_toy_trap();
    bell_volume = channel_c_volume();
    play_click();
    /* Data: Toy bell active; request a click before advancing time. */
    show_number("Playing bell is not replaced", bell_volume, channel_c_volume());
    stop_effects();
    stop_music();
    pause_tests();
}

static void test_music_overlap(void)
{
    UINT8 fine;
    UINT8 coarse;

    /* Data: Ambient music, toy bell, then footstep request; advance 70 ticks. */
    begin_test_section("Music and effects overlap tests (E07)");
    start_ambient_music();
    play_toy_trap();
    play_player_step();
    listen_to_audio(70);
    read_psg(0, &fine);
    read_psg(1, &coarse);
    /* Data: Ambient music plus toy bell and footstep request; advance 70 ticks. */
    show_number("Ambient A period after effect", 2440, fine | (coarse << 8));
    printf("Expected: bell with continuing quiet ambience.\n");
    stop_music();
    stop_effects();
    pause_tests();
}

/*----- Function: test_copycat_step_priority -----
 PURPOSE: Check that heavy copycat footsteps use roar priority, replace lower
          priority sounds and cannot replace a jumpscare.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
static void test_copycat_step_priority(void)
{
    UINT32 scare_ticks;
    begin_test_section("Heavy copycat footstep priority (E08)");
    stop_effects();
    play_click();
    play_copycat_step();
    /* Data: Request a priority-3 copycat footstep while a priority-2 click plays. */
    show_number("Copycat footstep replaces click", 9, channel_c_volume());
    play_toy_trap();
    play_player_step();
    /* Data: Copycat step active. Request priority-2 bell and priority-1 player step. */
    show_number("Lower priority sounds leave copycat step playing", 9, channel_c_volume());
    /* Data: Copycat step active. Request test_steps below and at roar priority. */
    show_number("Below roar priority rejected", 0,
                play_effect(test_steps, 2, EFFECT_ROAR_PRIORITY - 1));
    show_number("Equal roar priority accepted", 1,
                play_effect(test_steps, 2, EFFECT_ROAR_PRIORITY));
    play_copycat_roar();
    play_copycat_step();
    /* Data: Equal priority allows a newly requested footstep to replace a roar. */
    show_number("Copycat footstep can replace roar", 9, channel_c_volume());
    play_copycat_roar();
    /* Data: A new roar can replace the equal-priority copycat step. */
    show_number("Roar can replace copycat footstep", 8, channel_c_volume());
    play_copycat_jumpscare();
    scare_ticks = effect_ticks_left();
    play_copycat_step();
    /* Data: Priority-4 jumpscare active. Priority-3 step must preserve its remaining time. */
    show_number("Copycat footstep cannot replace jumpscare", scare_ticks, effect_ticks_left());
    stop_effects();
    pause_tests();
}

int main(void)
{
    stop_sound();
    test_effect_requests();
    test_effect_values();
    test_effect_flags();
    test_effect_timing();
    test_presets();
    test_music_overlap();
    test_click();
    test_copycat_step_priority();
    /* TODO: copycat attacks and disposal-triggered effects. */
    stop_music();
    stop_effects();
    stop_sound();
    return 0;
}
