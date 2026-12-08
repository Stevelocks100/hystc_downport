#include "common.h"
#include "../model/model.h"
#include "../vbl.h"
#include "../event/asynch.h"
#include "../event/cond.h"
#include <string.h>

/* Encounter audio stubs: these drivers inspect model state, not the PSG. */
static UINT32 encounter_sound_ticks;
void play_copycat_roar(void)
{
    encounter_sound_ticks = 10;
}
void play_copycat_run(void)
{
    encounter_sound_ticks = 48;
}
void play_copycat_jumpscare(void)
{
    encounter_sound_ticks = 12;
}
static int death_buzz_requests;
void play_death_buzz(void)
{
    death_buzz_requests++;
}
void play_copycat_step(void)
{
}
void start_ambient_music(void)
{
}
void start_chase_music(void)
{
}
void stop_music(void)
{
}
void stop_effects(void)
{
    encounter_sound_ticks = 0;
}
UINT32 effect_ticks_left(void)
{
    return encounter_sound_ticks;
}

static Model model;
static int footstep_requests;
static int noise_trap_requests;

/*----- Function: update_music -----
 PURPOSE: Isolate clock tests from sound hardware; music has its own driver.
 INPUT: Unused elapsed ticks.
 OUTPUT: None.
*/
void update_music(UINT32 elapsed)
{
    (void)elapsed;
}

/*----- Function: update_effects -----
 PURPOSE: Isolate clock tests from sound hardware; effects have their own driver.
 INPUT: Unused elapsed ticks.
 OUTPUT: None.
*/
void update_effects(UINT32 elapsed)
{
    (void)elapsed;
}

/*----- Function: play_player_step -----
 PURPOSE: Count successful timed moves without playing audio.
 INPUT: None.
 OUTPUT: Incremented footstep request count.
*/
void play_player_step(void)
{
    footstep_requests++;
}

/*----- Function: play_door_open -----
 PURPOSE: Supply the unused door-sound dependency of linked event code.
 INPUT: None.
 OUTPUT: None; door sound is tested in the effects driver.
*/
void play_door_open(void)
{
}

/*----- Function: play_click -----
 PURPOSE: Supply the unused flashlight-sound dependency of linked event code.
 INPUT: None.
 OUTPUT: None; actual click audio has a separate effects test.
*/
void play_click(void)
{
}

void play_cat_meow(void)
{
    /* Keep pickup audio separate from movement timing. */
}

/*----- Function: play_toy_trap -----
 PURPOSE: Count noise-trap requests from timed movement and cat conditions.
 INPUT: None.
 OUTPUT: Incremented request count; actual trap audio has a separate effects test.
*/
void play_toy_trap(void)
{
    noise_trap_requests++;
}

/*----- Function: prepare_player -----
 PURPOSE: Reset a floor-only fixture and register it with the C timing functions.
 INPUT: None.
 OUTPUT: Ready player at (20,12), with no custom VBL or keyboard takeover.
*/
static void prepare_player(void)
{
    int index;

    memset(&model, 0, sizeof(model));
    initPlayer(&model.player);
    model.player.roomCoords.x = 1;
    model.player.roomCoords.y = 1;
    model.player.mapCoords.x = 20;
    model.player.mapCoords.y = 12;
    model.player.lastMoveDir = EAST;
    for (index = 0; index < CATS; index++)
    {
        model.cats[index].moveTimer = CAT_WANDER_MAX_TICKS;
    }
    footstep_requests = 0;
    noise_trap_requests = 0;
    vbl_set_model(&model);
}

/*----- Function: advance_movement -----
 PURPOSE: Simulate zero, one or several VBL movement ticks.
 INPUT: Number of calls to the actual synchronous event function.
 OUTPUT: Updated player cooldown, position and stamina.
*/
static void advance_movement(int ticks)
{
    int tick;

    for (tick = 0; tick < ticks; tick++)
    {
        process_synch_events();
    }
}

/*----- Function: test_idle_and_restart -----
 PURPOSE: Check idle zero hold, immediate first movement and an active cooldown.
 INPUT: Known player fixture.
 OUTPUT: First move is immediate; later movement waits for the remaining interval.
*/
static void test_idle_and_restart(void)
{
    /* Data: Idle timer=0; 0 and 57 idle ticks; hold/release across the 52-tick interval. */
    begin_test_section("T01 Idle cooldown and restart");
    prepare_player();
    advance_movement(0);
    advance_movement(PLAYER_MOVE_TICKS + 5);
    /* Data: Player idle; advance 0 ticks, then PLAYER_MOVE_TICKS+5 (57). */
    show_number("Idle cooldown holds at zero", 0, model.player.move_timer);
    model.player.moving = true;
    advance_movement(1);
    /* Data: Idle timer=0; moving=true; advance one tick. */
    show_number("First movement is immediate", 21, model.player.mapCoords.x);
    advance_movement(PLAYER_MOVE_TICKS - 1);
    /* Data: After first step, advance 51 moving ticks. */
    show_number("No extra move before cooldown ends", 21, model.player.mapCoords.x);
    model.player.moving = false;
    advance_movement(1);
    /* Data: One tick left; moving=false; advance one tick. */
    show_number("Released key lets cooldown reach zero", 0, model.player.move_timer);
    model.player.moving = true;
    advance_movement(1);
    /* Data: Timer=0; moving=true; advance one tick. */
    show_number("Restart at zero moves immediately", 22, model.player.mapCoords.x);
    pause_tests();
}

/*----- Function: test_repeated_presses -----
 PURPOSE: Verify that repeated movement requests cannot reset the cooldown.
 INPUT: Alternating movement held/released on successive simulated ticks.
 OUTPUT: Only one move before the full interval, and a second at its boundary.
*/
static void test_repeated_presses(void)
{
    int tick;

    /* Data: Immediate east move; alternate moving true/false through ticks 1..51. */
    begin_test_section("T02 Repeated movement presses");
    prepare_player();
    model.player.moving = true;
    advance_movement(1);
    for (tick = 1; tick < PLAYER_MOVE_TICKS; tick++)
    {
        if (tick % 2 == 0)
        {
            model.player.moving = true;
        }
        else
        {
            model.player.moving = false;
        }
        advance_movement(1);
    }
    /* Data: First step, then alternate moving true/false for 51 ticks. */
    show_number("One footstep before the boundary", 1, footstep_requests);
    model.player.moving = true;
    advance_movement(1);
    /* Data: After those 51 ticks, moving=true for one more tick. */
    show_number("Second footstep at boundary", 2, footstep_requests);
    pause_tests();
}

/*----- Function: test_sprint_and_exhaustion -----
 PURPOSE: Check sprint cadence, half-rate drain and the live zero-stamina guard.
 INPUT: Seventy manually simulated VBL ticks, then an exhausted player.
 OUTPUT: Sprint interval is halved; 35 points drain over 70 ticks; empty means walk.
*/
static void test_sprint_and_exhaustion(void)
{
    int expected_steps;
    int initial_stamina;

    /* Data: Moving player, speed=2, full stamina; simulate 70 ticks, then set stamina=0. */
    begin_test_section("T03 Sprint timing and exhaustion");
    prepare_player();
    initial_stamina = model.player.staminaBar.stamina;
    model.player.moving = true;
    model.player.speed = SPRINT_SPEED;
    advance_movement(70);
    expected_steps = 1 + 69 / (PLAYER_MOVE_TICKS / SPRINT_SPEED);
    /* Data: Full stamina, moving=true, speed=2; advance 70 ticks. */
    show_number("Sprint footsteps including first move", expected_steps, footstep_requests);
    /* Data: The same 70 moving ticks at speed 2. */
    show_number("Half-rate stamina drain", initial_stamina - 35, model.player.staminaBar.stamina);
    model.player.staminaBar.stamina = 0;
    model.player.speed = SPRINT_SPEED;
    advance_movement(1);
    /* Data: Set stamina=0 and speed=2; advance one tick. */
    show_number("Empty stamina cancels cached sprint speed", WALK_SPEED, model.player.speed);
    pause_tests();
}

/*----- Function: test_clock_and_requests -----
 PURPOSE: Exercise the own tick counter and C VBL render request.
 INPUT: Model cleared before calling the complete C ISR body.
 OUTPUT: Seventy ticks count one second; the ISR body sets render_request.
*/
static void test_clock_and_requests(void)
{
    int tick_number;

    /* Data: vbl_ticks=seconds=0; call tick() 70 times, then C ISR with no model. */
    begin_test_section("T04 Clock and render requests");
    vbl_ticks = 0;
    seconds = 0;
    for (tick_number = 0; tick_number < 70; tick_number++)
    {
        tick();
    }
    show_number("Own VBL counter", 70, vbl_ticks); /* Data: vbl_ticks=0; call tick() 70 times. */
    show_number("One second elapsed", 1, seconds); /* Data: seconds=0; the same 70 tick() calls. */
    vbl_set_model(0);
    render_request = false;
    do_vbl_isr();
    /* Data: No model; render_request=false; call do_vbl_isr() once. */
    show_number("C ISR sets render request", 1, render_request);
    show_number("C ISR increments own counter", 71, vbl_ticks); /* Data: Counter already 70; call do_vbl_isr() once. */
    pause_tests();
}

/*----- Function: test_sprint_transition -----
 PURPOSE: Check the first sprint step after walking and returning to walking speed.
 INPUT: Player 25 ticks into a walking interval, then Shift press/release requests.
 OUTPUT: Elapsed walking time counts toward sprint; idle changes do not add delay.
*/
static void test_sprint_transition(void)
{
    /* Data: East-moving player; 25 walking ticks, sprint request, then return to walking. */
    begin_test_section("T05 Sprint transition timing");
    prepare_player();
    model.player.moving = true;
    advance_movement(1);
    advance_movement(25);
    show_number("Before Shift, walking cooldown", PLAYER_MOVE_TICKS - 25,
                model.player.move_timer); /* Data: First walking step, then advance 25 walking ticks. */
    sprint_request(&model.player, true);
    advance_movement(1);
    /* Data: 25 walking ticks elapsed; request sprint; advance one tick. */
    show_number("First sprint step uses elapsed walking time", 22, model.player.mapCoords.x);
    advance_movement(PLAYER_MOVE_TICKS / SPRINT_SPEED - 1);
    /* Data: After the sprint step, advance 25 sprint ticks. */
    show_number("Following sprint step waits its interval", 22, model.player.mapCoords.x);
    advance_movement(1);
    /* Data: Advance the 26th sprint tick. */
    show_number("Following sprint step at boundary", 23, model.player.mapCoords.x);
    sprint_request(&model.player, false);
    advance_movement(PLAYER_MOVE_TICKS - 1);
    /* Data: Request walking; advance 51 walking ticks. */
    show_number("Releasing Shift restores walking interval", 23, model.player.mapCoords.x);
    advance_movement(1);
    /* Data: Advance the 52nd walking tick after releasing sprint. */
    show_number("Next walking step at boundary", 24, model.player.mapCoords.x);
    model.player.moving = false;
    advance_movement(PLAYER_MOVE_TICKS);
    sprint_request(&model.player, true);
    sprint_request(&model.player, false);
    /* Data: Idle for 52 ticks; request sprint then walking without moving. */
    show_number("Idle speed changes leave timer ready", 0, model.player.move_timer);
    pause_tests();
}

/*----- Function: test_cat_trap_requests -----
 PURPOSE: Run cat trap-entry checks through the actual C VBL body while idle.
 INPUT: One cat entering a trap, standing still, then two more cats entering.
 OUTPUT: One sound per tick containing an entry, including several simultaneous cats.
*/
static void test_cat_trap_requests(void)
{
    /* Data: Idle player; cat enters (22,12) trap in room (1,1), then two more cats enter. */
    begin_test_section("T06 Cat trap sound requests");
    prepare_player();
    model.cats[0].roomCoords = model.player.roomCoords;
    model.cats[0].mapCoords.x = 21;
    model.cats[0].mapCoords.y = 12;
    do_vbl_isr();
    /* Data: Cat moves to (21,12), room (1,1), on NORMAL; call C ISR. */
    show_number("Moving onto floor is quiet", 0, noise_trap_requests);
    model.map.rooms[4].room[12][22].type = NOISETRAP;
    model.cats[0].mapCoords.x = 22;
    do_vbl_isr();
    /* Data: Cat moves to NOISETRAP (22,12), room (1,1); call C ISR. */
    show_number("Cat trap entry requests sound", 1, noise_trap_requests);
    do_vbl_isr();
    do_vbl_isr();
    /* Data: Keep cat on the same trap for two additional C ISR calls. */
    show_number("Stationary cat does not repeat sound", 1, noise_trap_requests);
    model.cats[1].roomCoords = model.cats[0].roomCoords;
    model.cats[1].mapCoords = model.cats[0].mapCoords;
    model.cats[2].roomCoords = model.cats[0].roomCoords;
    model.cats[2].mapCoords = model.cats[0].mapCoords;
    do_vbl_isr();
    /* Data: Cats 1/2 enter cat 0's trap simultaneously; one C ISR call. */
    show_number("Two cat entries request one additional sound", 2, noise_trap_requests);
    pause_tests();
}

/*----- Function: test_cat_wandering_ticks -----
 PURPOSE: Check independent cat waits through the real timed event entry point.
 INPUT: Idle player and two unfound cats with different countdowns.
 OUTPUT: First cat attempts a step after two ticks; the other is still waiting.
*/
static void test_cat_wandering_ticks(void)
{
    /* Data: Idle player; two unfound cats at (20,12), with timers 2 and 3. */
    begin_test_section("T07 Independent wandering timers");
    prepare_player();
    model.cats[0].mapCoords = model.player.mapCoords;
    model.cats[0].roomCoords = model.player.roomCoords;
    model.cats[0].moveTimer = 2;
    model.cats[1] = model.cats[0];
    model.cats[1].moveTimer = 3;
    advance_movement(1);
    /* Data: First cat timer=2; advance one idle-player tick. */
    show_number("First cat countdown", 1, model.cats[0].moveTimer);
    /* Data: Second cat timer=3; the same one idle-player tick. */
    show_number("Second cat countdown", 2, model.cats[1].moveTimer);
    advance_movement(1);
    /* Data: First cat timer=2; advance two idle-player ticks total. */
    show_number("First cat takes a step while player is idle", 1, model.cats[0].moving);
    /* Data: Second cat timer=3; advance two ticks total. */
    show_number("Second cat still has one tick remaining", 1, model.cats[1].moveTimer);
    /* Data: Second cat timer=3; only two ticks have elapsed. */
    show_number("Waiting second cat has not moved", 0, model.cats[1].moving);
    pause_tests();
}

/*----- Function: main -----
 PURPOSE: Inspect timing decisions separately from graphics and real keyboard input.
 INPUT: Any key advances. No interrupt vectors are installed by this driver.
 OUTPUT: Manual expected/actual results; sound functions above are test stubs.
*/
/*----- Function: test_elevator_storage -----
 PURPOSE: Inspect real-cat storage, immediate fake transformation and one death
          buzz after game-over presentation.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
static void test_elevator_storage(void)
{
    int index;
    /* Data: Starting-room side area, two real followers, one fake and two empty interior tiles. */
    begin_test_section("T08 Elevator storage and fake follower");
    prepare_player();
    initCopyCat(&model.copycat, &model.map);
    model.player.roomCoords.y = 3;
    model.player.inElevatorSideArea = true;
    model.map.rooms[9].room[16][20].type = ELEVATOR;
    model.map.rooms[9].room[16][21].type = ELEVATOR;
    for (index = 0; index < 3; index++)
    {
        model.cats[index].found = true;
        model.cats[index].roomCoords = model.player.roomCoords;
        model.player.playerCats[index] = &model.cats[index];
    }
    model.cats[2].fake = true;
    model.cats[2].patience = 8400;
    do_vbl_isr();
    show_number("Two real cats stored", 2, model.storedCats);
    show_number("First elevator column", 20, model.cats[0].mapCoords.x);
    show_number("Second elevator column", 21, model.cats[1].mapCoords.x);
    show_number("Stored cat flagged", 1, model.cats[0].stored);
    show_number("Fake immediately roars despite grace", CC_ROAR, model.copycat.state);
    show_number("Following list emptied", 1, model.player.playerCats[0] == 0);
    wander(&model.cats[0], &model.map);
    show_number("Stored cat stays in place", 20, model.cats[0].mapCoords.x);
    /* Data: Confirmed game-over screen, two subsequent VBL updates. */
    model.copycat.state = CC_OVER;
    model.copycat.screen = CC_SCREEN_OVER;
    model.copycat.screenShown = true;
    model.copycat.soundStarted = false;
    death_buzz_requests = 0;
    do_vbl_isr();
    do_vbl_isr();
    show_number("Death buzz requested once", 1, death_buzz_requests);
    pause_tests();
}

/*----- Function: test_win_condition -----
 PURPOSE: Inspect the rescue threshold, frozen 70-tick delay and win-screen state.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
static void test_win_condition(void)
{
    int tick;
    /* Data: One fewer than MAX_CATS stored, then exactly MAX_CATS. */
    begin_test_section("T09 Win threshold and one-second freeze");
    prepare_player();
    model.storedCats = MAX_CATS - 1;
    check_win_condition(&model);
    show_number("Below rescue goal does not win", WIN_NONE, model.winState);
    model.storedCats = MAX_CATS;
    model.cats[0].found = model.cats[0].fake = true;
    model.player.playerCats[0] = &model.cats[0];
    check_win_condition(&model);
    show_number("Fake follower prevents victory", WIN_NONE, model.winState);
    model.player.playerCats[0] = 0;
    model.cats[0].fake = false;
    model.copycat.state = CC_ROAR;
    check_win_condition(&model);
    show_number("Active transformation takes priority", WIN_NONE, model.winState);
    model.copycat.state = CC_IDLE;
    model.player.moving = true;
    model.player.move_timer = 7;
    model.cats[0].moveTimer = 2;
    death_buzz_requests = 0;
    check_win_condition(&model);
    show_number("Goal starts frozen delay", WIN_WAIT, model.winState);
    show_number("Delay begins at 70 ticks", 70, model.winTimer);
    show_number("Movement stopped", 0, model.player.moving);
    /* Data: 69 real C VBL calls during the victory delay. */
    for (tick = 0; tick < 69; tick++)
        do_vbl_isr();
    show_number("Still frozen after 69 ticks", WIN_WAIT, model.winState);
    show_number("One delay tick remains", 1, model.winTimer);
    show_number("Player position unchanged", 20, model.player.mapCoords.x);
    show_number("Movement cooldown frozen", 7, model.player.move_timer);
    show_number("Wandering timer frozen", 2, model.cats[0].moveTimer);
    do_vbl_isr();
    show_number("Tick 70 requests win screen", WIN_SCREEN, model.winState);
    show_number("End screen supports return to menu", 1, model.endScr.visible);
    show_number("Confirmation waits for display", 0, model.winScreenShown);
    do_vbl_isr();
    show_number("Completed delay stays at zero", 0, model.winTimer);
    show_number("Victory does not play death buzz", 0, death_buzz_requests);
    pause_tests();
}

/*----- Function: test_disposal_movement_lock -----
 PURPOSE: Check that disposal stops player movement while wandering, fake
          patience, stamina recovery and VBL timing continue.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
static void test_disposal_movement_lock(void)
{
    int tick;
    UINT32 previousTicks;
    begin_test_section("T10 Disposal movement lock without pausing");
    prepare_player();
    /* Data: A moving player with seven cooldown ticks and a following fake. */
    model.player.moving = true;
    model.player.move_timer = 7;
    model.player.speed = SPRINT_SPEED;
    model.cats[0].found = true;
    model.cats[0].fake = true;
    model.cats[0].patience = 100;
    model.cats[0].shakeTimer = 70;
    model.player.graceRooms = 0;
    model.player.staminaBar.stamina = 50;
    model.player.staminaBar.cooldown = 0;
    model.player.playerCats[0] = &model.cats[0];
    disposalInteract(&model.player, &model.map.rooms[4].bin);
    previousTicks = vbl_ticks;
    render_request = false;
    /* Data: The disposal screen remains open for 70 real C VBL calls. */
    for (tick = 0; tick < 70; tick++)
    {
        do_vbl_isr();
    }
    show_number("Player stays on original tile", 20, model.player.mapCoords.x);
    show_number("Movement stays stopped", 0, model.player.moving);
    show_number("Cooldown reaches ready while stationary", 0, model.player.move_timer);
    show_number("Fake patience continues counting", 30, model.cats[0].patience);
    show_number("Wandering continues counting", CAT_WANDER_MAX_TICKS - 70, model.cats[1].moveTimer);
    show_number("Stamina recovers while selecting", 120, model.player.staminaBar.stamina);
    show_number("VBL clock keeps running", 70, vbl_ticks - previousTicks);
    show_number("Display updates remain requested", 1, render_request);
    disposalClose(&model.player);
    model.player.moving = true;
    /* Data: Close the display and run one normal walking tick. */
    process_synch_events();
    show_number("Player can move after closing", 21, model.player.mapCoords.x);
    pause_tests();
}

int main(void)
{
    test_idle_and_restart();
    test_repeated_presses();
    test_sprint_and_exhaustion();
    test_clock_and_requests();
    test_sprint_transition();
    test_cat_trap_requests();
    test_cat_wandering_ticks();
    test_elevator_storage();
    test_win_condition();
    test_disposal_movement_lock();
    /* Test real interrupt entry/exit by running input.tos and the game in Steem. */
    return 0;
}
