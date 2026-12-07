#include "common.h"
#include "../sound/music.h"
#include "../sound/psg.h"
#include <stdio.h>

static const MusicNote test_song[3] = {
    {450, 35, 6},
    {600, 35, 6},
    {0, 35, 0}
};

static UINT16 channel_a_tone(void)
{
    UINT8 fine;
    UINT8 coarse;

    read_psg(0, &fine);
    read_psg(1, &coarse);
    return (UINT16)(fine | (coarse << 8));
}

static void listen_to_music(UINT32 duration)
{
    UINT32 started;
    UINT32 previous;
    UINT32 current;

    started = get_test_ticks();
    previous = started;
    current = started;
    while (current - started < duration)
    {
        current = get_test_ticks();
        update_music(current - previous);
        previous = current;
    }
}

static void test_song_validation(void)
{
    MusicNote invalid_note;

    /* Data: test_song: periods 450, 600, rest; each 35 ticks, volumes 6,6,0. */
    begin_test_section("Song data validation (U01)");
    stop_music();
    show_number("Null song rejected", 0, set_music(0, 1)); /* Data: Song=NULL, count=1. */
    show_number("Empty song rejected", 0, set_music(test_song, 0)); /* Data: test_song, count=0. */
    show_number("Three-note song accepted", 1, set_music(test_song, 3)); /* Data: test_song, count=3. */
    invalid_note = test_song[0];
    invalid_note.ticks = 0;
    /* Data: One note: period 450, ticks=0, volume 6. */
    show_number("Zero duration rejected", 0, set_music(&invalid_note, 1));
    invalid_note = test_song[0];
    invalid_note.tuning = 4096;
    /* Data: One note: period 4096, ticks=35, volume 6. */
    show_number("Tone above 4095 rejected", 0, set_music(&invalid_note, 1));
    invalid_note = test_song[0];
    invalid_note.volume = 16;
    /* Data: One note: period 450, ticks=35, volume 16. */
    show_number("Music volume above 15 rejected", 0, set_music(&invalid_note, 1));
    pause_tests();
}

static void test_note_timing(void)
{
    UINT8 volume;

    /* Data: Three 35-tick notes; elapsed updates 0,34,1,35,35,2100. */
    begin_test_section("Note timing and looping (U02)");
    start_music();
    update_music(0);
    show_number("Zero elapsed keeps first tone", 450, channel_a_tone()); /* Data: Start test_song; update_music(0). */
    update_music(34);
    /* Data: Advance 34 ticks into the 35-tick first note. */
    show_number("Before boundary still first tone", 450, channel_a_tone());
    update_music(1);
    /* Data: Advance one more tick, reaching elapsed tick 35. */
    show_number("Boundary reaches second tone", 600, channel_a_tone());
    update_music(35);
    read_psg(8, &volume);
    show_number("Rest mutes A", 0, volume); /* Data: Advance 35 more ticks, reaching elapsed tick 70. */
    update_music(35);
    /* Data: Advance 35 more ticks, completing the 105-tick song. */
    show_number("Song wraps to first tone", 450, channel_a_tone());
    update_music(2100);
    /* Data: Advance 2100 ticks from the start: 20 whole song loops. */
    show_number("Large elapsed update wraps correctly", 450, channel_a_tone());
    set_volume(PSG_C, 5);
    stop_music();
    read_psg(10, &volume);
    show_number("Stopping music preserves C volume", 5, volume); /* Data: Set channel C volume=5, then stop_music(). */
    stop_sound();
    pause_tests();
}

static void test_presets(void)
{
    /* Data: Ambient preset for 840 ticks; chase preset for 210 ticks. */
    begin_test_section("Ambience and chase music (listen) (U03)");
    printf("Ambience: quiet drone fades over ten seconds, then changes pitch.\n");
    start_ambient_music();
    listen_to_music(840); /* Data: Current music preset; elapsed duration=840 ticks. */
    stop_music();
    printf("Chase: alternating noisy tones with impacts on B.\n");
    start_chase_music();
    listen_to_music(210); /* Data: Current music preset; elapsed duration=210 ticks. */
    stop_music();
    listen_to_music(0); /* Data: Current music preset; elapsed duration=0 ticks. */
    printf("Music should now be silent. Press any key.\n");
    pause_tests();
}

int main(void)
{
    stop_sound();
    test_song_validation();
    test_note_timing();
    test_presets();
    /* TODO: automatic ambience/chase switching once gameplay states trigger it. */
    stop_music();
    stop_sound();
    return 0;
}
