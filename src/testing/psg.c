#include "common.h"
#include "../sound/psg.h"
#include <stdio.h>

static UINT8 register_value(UINT8 register_number)
{
    UINT8 value;

    value = 0;
    read_psg(register_number, &value);
    return value;
}

static void test_register_access(void)
{
    UINT8 value;

    /* Data: Register indices 0, 15 and 16; byte values 0, 85, 123 and 255. */
    begin_test_section("Register access (G01)");
    value = 85;
    show_number("Register 15 can be read", 1, read_psg(15, &value)); /* Data: Register=15; initial output value=85. */
    value = 85;
    show_number("Register 16 rejected", 0, read_psg(16, &value)); /* Data: Register=16; initial output value=85. */
    /* Data: Previous read_psg(16,&value); output began at 85. */
    show_number("Invalid read preserves output", 85, value);
    show_number("Null output pointer rejected", 0, read_psg(0, 0)); /* Data: read_psg(0,NULL). */
    write_psg(0, 0);
    show_number("Write lowest byte", 0, register_value(0)); /* Data: write_psg(0,0). */
    write_psg(0, 255);
    show_number("Write highest byte", 255, register_value(0)); /* Data: write_psg(0,255). */
    write_psg(16, 123);
    /* Data: Register 0 holds 255; write_psg(16,123). */
    show_number("Invalid write preserves register zero", 255, register_value(0));
    pause_tests();
}

static void test_tone_and_volume(void)
{
    /* Data: Channels A/C and invalid channel 3; boundary tones and volumes. */
    begin_test_section("Tone and volume limits (G02)");
    set_tone(PSG_A, 0);
    show_number("Zero tone fine byte", 0, register_value(0)); /* Data: Channel A, tone period=0. */
    set_tone(PSG_A, 4095);
    show_number("Maximum tone fine byte", 255, register_value(0)); /* Data: Channel A, tone period=4095. */
    show_number("Maximum tone coarse byte", 15, register_value(1)); /* Data: Channel A, tone period=4095. */
    set_tone(PSG_A, 4096);
    set_tone(3, 100);
    /* Data: A period 4095; request period 4096, then channel 3 period 100. */
    show_number("Invalid tone/channel leave coarse byte", 15, register_value(1));
    set_volume(PSG_C, 0);
    show_number("Zero volume", 0, register_value(10)); /* Data: Channel C, volume=0. */
    set_volume(PSG_C, 15);
    show_number("Maximum fixed volume", 15, register_value(10)); /* Data: Channel C, volume=15. */
    set_volume(PSG_C, PSG_ENVELOPE);
    show_number("Envelope volume flag", 16, register_value(10)); /* Data: Channel C, volume=PSG_ENVELOPE (16). */
    set_volume(PSG_C, 17);
    set_volume(3, 5);
    /* Data: C volume=16; request volume 17, then channel 3 volume 5. */
    show_number("Invalid volume/channel leave envelope flag", 16, register_value(10));
    pause_tests();
}

static void test_mixer_and_noise(void)
{
    /* Data: Channel C tone/noise flags 0, 1 and 2; noise periods 0, 31 and 32. */
    begin_test_section("Mixer and noise (G03)");
    enable_channel(PSG_C, 1, 0);
    show_number("Tone only", 32, register_value(7) & 36); /* Data: Channel C: tone_on=1, noise_on=0. */
    enable_channel(PSG_C, 0, 1);
    show_number("Noise only", 4, register_value(7) & 36); /* Data: Channel C: tone_on=0, noise_on=1. */
    enable_channel(PSG_C, 1, 1);
    show_number("Tone and noise", 0, register_value(7) & 36); /* Data: Channel C: tone_on=1, noise_on=1. */
    enable_channel(PSG_C, 0, 0);
    enable_channel(PSG_C, 2, 0);
    enable_channel(3, 1, 1);
    /* Data: C disabled; request flag 2, then invalid channel 3. */
    show_number("Disabled C survives invalid requests", 36, register_value(7) & 36);
    set_noise(0);
    show_number("Lowest noise tuning", 0, register_value(6)); /* Data: Noise period=0. */
    set_noise(31);
    set_noise(32);
    /* Data: Set noise period 31, then request 32. */
    show_number("Maximum tuning survives invalid 32", 31, register_value(6));
    pause_tests();
}

static void test_envelope_and_stop(void)
{
    UINT8 port_direction;

    /* Data: Envelope shape/period (0,0), (15,65535), then invalid shape 16. */
    begin_test_section("Envelope and stop (G04)");
    set_envelope(0, 0);
    show_number("Zero envelope period", 0, register_value(11)); /* Data: Shape=0, period=0. */
    set_envelope(15, 0xFFFF);
    set_envelope(16, 100);
    /* Data: Set shape 15/period 65535, then request shape 16/period 100. */
    show_number("Invalid shape preserves shape 15", 15, register_value(13));
    /* Data: The same valid (15,65535) and invalid (16,100) envelope requests. */
    show_number("Envelope period low byte", 255, register_value(11));
    /* Data: The same valid (15,65535) and invalid (16,100) envelope requests. */
    show_number("Envelope period high byte", 255, register_value(12));
    port_direction = register_value(7) & 0xC0;
    stop_sound();
    show_number("Channel A muted", 0, register_value(8)); /* Data: Call stop_sound() after envelope/mixer setup. */
    show_number("Channel B muted", 0, register_value(9)); /* Data: Call stop_sound() after envelope/mixer setup. */
    show_number("Channel C muted", 0, register_value(10)); /* Data: Call stop_sound() after envelope/mixer setup. */
    /* Data: Save register 7 bits 6/7, then call stop_sound(). */
    show_number("Port directions preserved", port_direction, register_value(7) & 0xC0);
    pause_tests();
}

int main(void)
{
    stop_sound();
    test_register_access();
    test_tone_and_volume();
    test_mixer_and_noise();
    test_envelope_and_stop();
    stop_sound();
    return 0;
}
