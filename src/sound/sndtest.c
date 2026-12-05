#include "psg.h"
#include "music.h"
#include "effects.h"
#include "../input/input.h"
#include <osbind.h>
#include <stdio.h>


/*----- Function: get_ticks -----
 PURPOSE: Read the protected TOS 70 Hz VBL counter in monochrome mode.
 INPUT: None. Called by this user-mode test program, not an ISR.
 OUTPUT: Current longword tick count.
*/
static UINT32 get_ticks(void)
{
    long previous;
    UINT32 ticks;
    previous = Super(0L);
    ticks = *(volatile UINT32 *)0x462L;
    Super(previous);
    return ticks;
}

/*----- Function: handle_effect_key -----
 PURPOSE: Audition every recreated effect, including the rapid footstep burst.
 INPUT: Number make code; zero-key stops the effect. Other keys do nothing.
 OUTPUT: Effect on C; music continues on A/B.
*/
static void handle_effect_key(int key)
{
    switch (key) {
        case KEY_1: play_toy_trap(); break;
        case KEY_2: play_copycat_step(); break;
        case KEY_3: play_copycat_roar(); break;
        case KEY_4: play_player_step(); break;
        case KEY_5: play_cat_meow(); break;
        case KEY_6: play_door_open(); break;
        case KEY_7: play_copycat_jumpscare(); break;
        case KEY_8: play_death_buzz(); break;
        case KEY_9: play_copycat_run(); break;
        case KEY_0: stop_effects(); break;
    }
}

/*----- Function: handle_key -----
 PURPOSE: Trigger individual sounds or toggle the music loop.
 INPUT: Press/release event and pointer to the audition's music switch.
 OUTPUT: true to quit; other keys leave the program running.
*/
static bool handle_key(int key, bool *music_on)
{
    if (key & RELEASE) return false;
    switch (key) {
        case KEY_A:
            start_ambient_music();
            *music_on = true;
            break;
        case KEY_C:
            start_chase_music();
            *music_on = true;
            break;
        case KEY_M:
            *music_on = !*music_on;
            if (*music_on) start_music();
            else stop_music();
            break;
        case KEY_Q:
        case KEY_ESCAPE: return true;
        default: handle_effect_key(key); break;
    }
    return false;
}

/*----- Function: main -----
 PURPOSE: Audition effects and looping music without running the game.
 INPUT: 1..9=effects, 0=stop effect, A=ambience, C=chase, M=toggle music.
 OUTPUT: Sound is stopped on exit. Run in monochrome mode for 70 Hz timing.
*/
int main(void)
{
    UINT32 previous, now, elapsed;
    bool quit, music_on, keyclick_on;
    keyclick_on = set_keysound(false);
    printf("YM2149 audition - use monochrome mode for 70 Hz timing\n");
    printf("1 Toy bell   2 Copycat step   3 Copycat roar\n");
    printf("4 Wooden step   5 Meow   6 Metal door\n");
    printf("7 Jumpscare   8 Death buzz   9 Rapid copycat steps\n");
    printf("0 Stop effect\n");
    printf("A Quiet ambience   C Chase music   M Toggle music\n");
    printf("Q or Escape Exit\n");
    init_input();
    stop_sound();
    quit = false;
    music_on = false;
    previous = get_ticks();
    while (!quit) {
        now = get_ticks();
        elapsed = now-previous;
        previous = now;
        if (elapsed != 0) {
            update_music(elapsed);
            update_effects(elapsed);
        }
        while (has_input() && !quit) quit = handle_key(get_input(),&music_on);
    }
    stop_music();
    stop_effects();
    stop_sound();
    while (is_key_down(KEY_ESCAPE) || is_key_down(KEY_Q)) poll_input();
    shutdown_input();
    set_keysound(keyclick_on);
    return 0;
}
