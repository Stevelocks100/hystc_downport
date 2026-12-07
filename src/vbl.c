#include "vbl.h"
#include "render/raster.h"
#include "input/input.h"
#include "event/asynch.h"
#include "event/cond.h"

volatile UINT32 vbl_ticks = 0;
volatile bool render_request = false;
volatile bool quit_request = false;
static int frame_ticks;
static bool active;
static Vector original_vbl;
static Model *modelPtr;
static bool player_triggered_trap;

/*----- Function: request_held_movement -----
 PURPOSE: Publish continuous controls after queued turn/quit events are consumed.
 INPUT: Model and the interrupt-collected held-key state. W takes priority over S.
 OUTPUT: Speed divisor and one movement request, without resetting the timer.
*/
static void request_held_movement(Model *model)
{
    Direction direction = model->player.lookDir;
    bool forward = is_key_down(KEY_W);
    bool backward = is_key_down(KEY_S);
    bool is_sprinting = (is_key_down(KEY_LEFT_SHIFT) || is_key_down(KEY_RIGHT_SHIFT)) &&
                        can_run(model->player.staminaBar);
    sprint_request(&model->player, is_sprinting);
    if (!forward && backward)
        direction = (Direction)(((int)direction + 2) % 4);
    movement_request(forward || backward, direction, model);
}

/*----- Function: request_held_interact -----
 PURPOSE: Publish continuous interaction after initial interaction event is consumed.
 INPUT: Model and any queued E press, including a tap released before this VBL.
 OUTPUT: Exactly one held interaction update for this VBL.
*/
static void request_held_interact(Model *modelPtr, bool pressed)
{
    bool hold = pressed || is_key_down(KEY_E);
    interact_request(modelPtr, hold);
}

/*----- Function: tick -----
 PURPOSE: Count game VBLs and call second() once every 70 ticks.
 INPUT: None. Called by the C VBL handler.
 OUTPUT: Updated own tick counter without relying on TOS vbclock.
*/
void tick(void)
{
    vbl_ticks++;
    frame_ticks++;
    if (frame_ticks >= 70)
    {
        second();
        frame_ticks = 0;
    }
}

/*----- Function: do_vbl_isr -----
 PURPOSE: C VBL handler called by the small assembly entry/exit wrapper.
 INPUT: None. Game/sound state must be initialized before installing VBL.
 OUTPUT: Sound advances, event hooks run, then main is asked to process a frame.
         Full rendering and BFS remain in main, outside the interrupt handler.
*/
void do_vbl_isr(void)
{
    tick();
    update_effects(1);
    update_music(1);
    process_async_events();
    process_synch_events();
    if (modelPtr != 0 &&
        cats_stepped_on_noise_trap(modelPtr->cats, &modelPtr->map,
                                   modelPtr->player.roomCoords) &&
        !player_triggered_trap)
    {
        play_toy_trap();
    }
    render_request = true;
}

/*----- Function: process_synch_events -----
 PURPOSE: Run short timed model updates in VBL.
 INPUT: Model supplied through vbl_set_model before installing VBL.
 OUTPUT: Cooldown counts down to zero and waits there while idle.
         Releasing/repressing movement does not reset an active cooldown.
         Stamina advances once per VBL.
         Cats wander independently; successful player moves play footsteps.
*/
void process_synch_events(void)
{
    Player *player;
    Vec2 movement;
    int speed;
    const Tile *tile;
    player_triggered_trap = false;
    if (modelPtr == 0)
        return;
    tick_cats(modelPtr->cats, &modelPtr->map);
    player = &modelPtr->player;
    if (player->activeTerminal != NULL)
        player->moving = false;
    tick_staminabar(&player->staminaBar,
                    player->moving && player->speed > WALK_SPEED);
    if (player->speed > WALK_SPEED && !can_run(player->staminaBar))
        sprint_request(player, false);
    speed = player->speed;
    if (speed < 1)
        speed = WALK_SPEED;
    /* sprint_request credits elapsed time when changing the speed divisor. */
    if (player->move_timer > 0)
    {
        player->move_timer -= speed;
        if (player->move_timer < 0)
            player->move_timer = 0;
    }
    if (player->move_timer > 0 || !player->moving)
        return;
    player->move_timer = PLAYER_MOVE_TICKS;
    movement.x = movement.y = 0;
    switch (player->lastMoveDir)
    {
    case NORTH:
        movement.y = -1;
        break;
    case EAST:
        movement.x = 1;
        break;
    case SOUTH:
        movement.y = 1;
        break;
    case WEST:
        movement.x = -1;
        break;
    }
    if (movePlayer(movement, player, &modelPtr->map))
    {
        tile = tileAt(&modelPtr->map,
                      player->roomCoords,
                      player->mapCoords);

        if (tile != NULL && tile->type == NOISETRAP)
        {
            play_toy_trap();
            player_triggered_trap = true;
        }
        else
        {
            play_player_step();
        }
    }
}

/*----- Function: process_key_events -----
 PURPOSE: Apply queued turn/interact/quit presses once, even if main is still rendering.
 INPUT: None.
 OUTPUT: Facing/quit changes and whether E was pressed. Held use advances later,
         once per VBL. Releases and held-key repeats do not turn.
*/
static bool process_key_events(void)
{
    UINT8 event;
    int remaining = INPUT_QUEUE_SIZE;
    bool interact_pressed = false;
    while (remaining-- > 0 && has_input())
    {
        event = get_input();
        if (event & RELEASE)
            continue;
        switch (event & MASK8)
        {
        case KEY_ESCAPE:
            quit_request = true;
            return interact_pressed;
        case KEY_A:
            turn_request(&modelPtr->player, false);
            break;
        case KEY_D:
            turn_request(&modelPtr->player, true);
            break;
        case KEY_Q:
            flashlight_toggle_request(&modelPtr->player);
            break;
        case KEY_E:
            interact_pressed = true;
            break;
        }
    }
    return interact_pressed;
}

/*----- Function: process_async_events -----
 PURPOSE: Apply captured key events and current held controls each VBL.
 INPUT: Initialized model and interrupt-mode input.
 OUTPUT: Turns, movement, sprint and quit apply while main renders a frozen snapshot.
*/
void process_async_events(void)
{
    UINT8 request;
    bool interact_pressed = false;
    if (modelPtr == 0)
        return;
    if (!quit_request)
        interact_pressed = process_key_events();
    if (quit_request)
    {
        movement_request(false, modelPtr->player.lookDir, modelPtr);
        sprint_request(&modelPtr->player, false);
        interact_request(modelPtr, false);
    }
    else
    {
        request_held_movement(modelPtr);
        request_held_interact(modelPtr, interact_pressed);
    }
    request = modelPtr->player.move_request;
    modelPtr->player.moving = (request & MOVE_REQUEST_ACTIVE) != 0;
    if (modelPtr->player.moving)
        modelPtr->player.lastMoveDir = (Direction)(request & 3);
}

/*----- Function: vbl_set_model -----
 PURPOSE: Supply the model used by the incoming VBL event hooks.
 INPUT: Initialized model, or zero to clear it. Call before installing VBL.
 OUTPUT: Stored model pointer.
*/
void vbl_set_model(Model *model)
{
    modelPtr = model;
}

/*----- Function: start_vbl -----
 PURPOSE: Begin custom timing after game initialization and retain the old vector.
 INPUT: None. model and sound must already be initialized.
 OUTPUT: Own tick counter and main-loop request flag, without using TOS vbclock.
*/
void start_vbl(void)
{
    if (active)
        return;
    vbl_ticks = 0;
    frame_ticks = 0;
    render_request = false;
    quit_request = false;
    original_vbl = install_vector(VBL_ISR, vbl_isr);
    active = true;
}

/*----- Function: stop_vbl -----
 PURPOSE: Return VBL handling to the saved owner after the display is restored.
 INPUT: None.
 OUTPUT: Custom VBLs no longer run.
*/
void stop_vbl(void)
{
    if (!active)
        return;
    install_vector(VBL_ISR, original_vbl);
    active = false;
    modelPtr = 0;
    render_request = false;
}

/*----- Function: install_vector -----
 PURPOSE: Installs our custom ISR at a chosen vector
 INPUT: num - vector #, vector - address of our ISR
 OUTPUT: address of original ISR, must be restored before quitting
 Implemented according to lab
*/
Vector install_vector(int num, Vector vector)
{
    Vector orig;
    Vector *vecPtr = (Vector *)((long)num << 2);
    long old_ssp = Super(0);
    orig = *vecPtr;
    *vecPtr = vector;
    Super(old_ssp);
    return orig;
}

/*----- Function: set_video_base -----
 PURPOSE: Select the physical screen from C while retaining the logical screen.
 INPUT: Screen base, called from main rather than an interrupt handler.
 OUTPUT: Physical screen selected through the OS Setscreen function.
*/
void set_video_base(UINT8 *base)
{
    Setscreen(-1, base, -1);
}
