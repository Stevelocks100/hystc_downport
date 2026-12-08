#include "vbl.h"
#include "render/raster.h"
#include "input/input.h"
#include "event/asynch.h"
#include "event/cond.h"
#include "model/message.h"

volatile UINT32 vbl_ticks = 0;
volatile bool render_request = false;
volatile bool quit_request = false;
static int frame_ticks;
static bool active;
static Vector original_vbl;
static Model *modelPtr;
static bool player_triggered_trap;

/*----- Function: request_held_movement -----
 PURPOSE: Store movement requests from held keys and request sprinting while
          either Shift key or Space is held with stamina available. Give forward
          movement priority when forward and backward are both held.
 INPUT: model(Model*): Address of the initialized game model containing the
        player, map, cats and encounter state.
 OUTPUT: Nothing.
*/
static void request_held_movement(Model *model)
{
    Direction direction = model->player.lookDir;
    bool forward = is_key_down(KEY_W);
    bool backward = is_key_down(KEY_S);
    bool is_sprinting = (is_key_down(KEY_LEFT_SHIFT) || is_key_down(KEY_RIGHT_SHIFT) ||
                         is_key_down(KEY_SPACE)) &&
                        can_run(model->player.staminaBar);
    sprint_request(&model->player, is_sprinting);
    if (!forward && backward)
        direction = (Direction)(((int)direction + 2) % 4);
    movement_request(forward || backward, direction, model);
}

/*----- Function: request_held_interact -----
 PURPOSE: Store interaction as active when E is held or was pressed since the
          previous game tick.
 INPUT: modelPtr(Model*): Address of the initialized game model containing the
        player, map, cats and encounter state.
        pressed(bool): true if an E press was queued this tick, even when the
        key has already been released.
 OUTPUT: Nothing.
*/
static void request_held_interact(Model *modelPtr, bool pressed)
{
    bool hold = pressed || is_key_down(KEY_E);
    interact_request(modelPtr, hold);
}

/*----- Function: tick -----
 PURPOSE: Increase the game VBL counter and record one elapsed second after
          every 70 ticks.
 INPUT: Nothing.
 OUTPUT: Nothing.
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

/*----- Function: elevator_tile_free -----
 PURPOSE: Check whether an elevator interior tile is unoccupied by a present cat.
 INPUT: model(const Model*): Address of the live game model.
        row(int): Starting-room tile row to inspect.
        column(int): Starting-room tile column to inspect.
 OUTPUT: bool: true for an empty elevator interior tile, otherwise false.
*/
static bool elevator_tile_free(const Model *model, int row, int column)
{
    int index;
    const Cat *cat;
    if (model->map.rooms[9].room[row][column].type != ELEVATOR)
        return false;
    for (index = 0; index < CATS; index++)
    {
        cat = &model->cats[index];
        if (!cat->missing && cat->roomCoords.x == 1 && cat->roomCoords.y == 3 &&
            cat->mapCoords.x == column && cat->mapCoords.y == row)
            return false;
    }
    return true;
}

/*----- Function: store_cat -----
 PURPOSE: Place one real follower in an empty elevator tile and stop its movement.
 INPUT: model(Model*): Address of the live game model.
        cat(Cat*): Address of the real following cat to store.
 OUTPUT: bool: true if the cat was stored, or false if no tile was available.
*/
static bool store_cat(Model *model, Cat *cat)
{
    int row, column;
    for (row = 0; row < ROOM_HEIGHT; row++)
        for (column = 0; column < ROOM_WIDTH; column++)
            if (elevator_tile_free(model, row, column))
            {
                if (model->copycat.targetCat == cat)
                    setCopyCatTarget(&model->copycat, 0, &model->map);
                cat->mapCoords.x = column;
                cat->mapCoords.y = row;
                cat->roomCoords = model->player.roomCoords;
                cat->stored = true;
                cat->moving = cat->target = false;
                cat->moveTimer = 0;
                cat->lastNoiseCheckPosition = cat->mapCoords;
                cat->lastNoiseCheckRoom = cat->roomCoords;
                model->storedCats++;
                return true;
            }
    return false;
}

/*----- Function: store_following_cats -----
 PURPOSE: Store real followers when the player stands beside the elevator,
          compact the following list and display the remaining rescue count.
 INPUT: model(Model*): Address of the live game model.
 OUTPUT: Nothing.
 ASSUMPTIONS: Fake followers remain in the list for immediate transformation.
              MAX_CATS is the rescue goal and does not exceed nine.
*/
static void store_following_cats(Model *model)
{
    int index, write = 0, before = model->storedCats;
    int remaining;
    Cat *cat;
    char text[] = "0 cats remaining";
    if (model->copycat.screen != CC_SCREEN_NORMAL ||
        model->player.roomCoords.x != 1 || model->player.roomCoords.y != 3 ||
        !model->player.inElevatorSideArea)
        return;
    for (index = 0; index < CATS; index++)
    {
        cat = model->player.playerCats[index];
        if (cat == 0) continue;
        if (!cat->found || cat->fake || cat->missing || cat->stored || !store_cat(model, cat))
            model->player.playerCats[write++] = cat;
    }
    while (write < CATS) model->player.playerCats[write++] = 0;
    if (model->storedCats == before) return;
    remaining = MAX_CATS - model->storedCats;
    if (remaining < 0) remaining = 0;
    text[0] = '0' + remaining;
    show_system_message(text, 5 * 70);
}

/*----- Function: show_gameplay_hints -----
 PURPOSE: Display each room-entry tutorial once and record its bit in the model.
 INPUT: model(Model*): Address of the live game model and displayed-message flags.
 OUTPUT: Nothing.
*/
static void show_gameplay_hints(Model *model)
{
    if (!(model->messagesShown & MESSAGE_UNUSUAL_CATS) &&
        (model->player.roomCoords.x != 1 || model->player.roomCoords.y != 3))
    {
        show_system_message("Do not grab unusual cats", 5 * 70);
        model->messagesShown |= MESSAGE_UNUSUAL_CATS;
    }
    if (!(model->messagesShown & MESSAGE_SAFE_TILES) && model->player.graceRooms == 0)
    {
        show_system_message("You are safe in outlined tiles with your light off", 5 * 70);
        model->messagesShown |= MESSAGE_SAFE_TILES;
    }
}

/*----- Function: do_vbl_isr -----
 PURPOSE: Advance game timing, message duration, audio, input requests, movement, cat
          encounters and trap sounds for one VBL, then request a rendered
          frame.
 INPUT: Nothing.
 OUTPUT: Nothing.
 ASSUMPTIONS: Called by the assembly VBL wrapper in supervisor mode after game
              initialization. Full-frame drawing stays outside the interrupt.
*/
void do_vbl_isr(void)
{
    tick();
    tick_system_message();
    update_effects(1);
    update_music(1);
    process_async_events();
    process_synch_events();
    if (modelPtr != 0)
    {
        store_following_cats(modelPtr);
        tick_copycat(modelPtr);
        if (modelPtr->copycat.screen == CC_SCREEN_NORMAL)
            show_gameplay_hints(modelPtr);
        if (modelPtr->copycat.state == CC_OVER && modelPtr->copycat.screenShown &&
            !modelPtr->copycat.soundStarted)
        {
            modelPtr->copycat.soundStarted = true;
            stop_effects();
            play_death_buzz();
        }
    }
    if (modelPtr != 0 && modelPtr->copycat.screen == CC_SCREEN_NORMAL &&
        cats_stepped_on_noise_trap(modelPtr->cats, &modelPtr->map,
                                   modelPtr->player.roomCoords) &&
        !player_triggered_trap)
    {
        play_toy_trap();
    }
    render_request = true;
}

/*----- Function: process_synch_events -----
 PURPOSE: Advance cat wandering, stamina and the player's movement cooldown by
          one tick. Move when a request is active and its cooldown expires,
          then request the appropriate step or trap sound.
 INPUT: Nothing.
 OUTPUT: Nothing.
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
    if (modelPtr->copycat.screen != CC_SCREEN_NORMAL) return;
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
 PURPOSE: Consume queued keyboard events, apply new turn and flashlight
          presses, record interaction presses and request quitting on Escape.
          Ignore release events.
 INPUT: Nothing.
 OUTPUT: bool: true if an E press was consumed during this call, otherwise
         false.
 ASSUMPTIONS: The stored model pointer and interrupt-collected input state are
              valid. At most INPUT_QUEUE_SIZE events are consumed.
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
 PURPOSE: Apply queued keyboard actions and held controls to the model's
          requests. Suppress gameplay controls during encounter screens and
          accept confirmation after game over is displayed.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void process_async_events(void)
{
    UINT8 request;
    bool interact_pressed = false;
    if (modelPtr == 0)
        return;
    if (modelPtr->copycat.screen != CC_SCREEN_NORMAL)
    {
        modelPtr->player.moving = false;
        while (has_input())
        {
            request = get_input();
            if (modelPtr->copycat.state == CC_OVER && modelPtr->copycat.screenShown &&
                (request == KEY_RETURN || request == KEY_ESCAPE))
                quit_request = true;
        }
        return;
    }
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
 PURPOSE: Store the model pointer used by the game VBL handler, or clear it to
          disable model updates.
 INPUT: model(Model*): Address of the initialized game model containing the
        player, map, cats and encounter state.
 OUTPUT: Nothing.
 ASSUMPTIONS: Set or clear the pointer while game model updates are stopped.
*/
void vbl_set_model(Model *model)
{
    modelPtr = model;
}

/*----- Function: start_vbl -----
 PURPOSE: Reset game timing and request flags, save the original VBL vector and
          install the game's interrupt handler.
 INPUT: Nothing.
 OUTPUT: Nothing.
 ASSUMPTIONS: Initialize model, sound and input first and supply the model
              pointer before installing the handler. Call from user mode.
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
 PURPOSE: Restore the saved VBL vector, detach the game model and stop
          requesting rendered frames.
 INPUT: Nothing.
 OUTPUT: Nothing.
 ASSUMPTIONS: Restore the display before removing the handler. Call from user
              mode.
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
 PURPOSE: Replace an exception vector with the supplied handler and retain the
          previous handler address for restoration.
 INPUT: num(int): Exception vector number whose handler address is stored at
        memory address num multiplied by 4.
        vector(Vector): Address of the interrupt or exception handler to
        install.
 OUTPUT: Vector: Previous handler address, which must be restored before the
         program exits.
 ASSUMPTIONS: The vector number is valid and the caller is in user mode. Retain
              the returned handler for later restoration.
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
 PURPOSE: Select the supplied buffer as the physical display screen while
          retaining the logical screen and current resolution.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
 OUTPUT: Nothing.
 ASSUMPTIONS: The screen is 256-byte aligned. Call from the main program rather
              than an interrupt. The current implementation uses the OS screen
              call.
*/
void set_video_base(UINT8 *base)
{
    Setscreen(-1, base, -1);
}
