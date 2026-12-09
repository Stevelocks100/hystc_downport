
#include "asynch.h"
#include "../sound/effects.h"

/*----- Function: movement_request -----
 PURPOSE: Store whether movement is requested and the requested direction in
          the player's movement request byte.
 INPUT: moving(bool): true while movement is requested, or false to clear the
        active movement request.
        moveDir(Direction): Requested movement direction selected from NORTH,
        EAST, SOUTH or WEST.
        modelPtr(Model*): Address of the initialized game model containing the
        player, map, cats and encounter state.
 OUTPUT: Nothing.
*/
void movement_request(bool moving, Direction moveDir, Model *modelPtr)
{
    modelPtr->player.move_request = moving ? (UINT8)(MOVE_REQUEST_ACTIVE | (UINT8)moveDir) : 0;
}

/*----- Function: sprint_request -----
 PURPOSE: Set the player's speed divisor for walking or sprinting and adjust
          the remaining movement interval to preserve time already elapsed.
 INPUT: playerPtr(Player*): Address of the player whose state is read or
        updated.
        sprint(bool): true to select sprint speed, or false to select walking
        speed.
 OUTPUT: Nothing.
*/
void sprint_request(Player *playerPtr, bool sprint)
{
    int new_speed = sprint ? SPRINT_SPEED : WALK_SPEED;
    int old_speed = playerPtr->speed;
    int elapsed, remaining;
    if (old_speed < WALK_SPEED)
        old_speed = WALK_SPEED;
    if (new_speed != old_speed && playerPtr->move_timer > 0)
    {
        elapsed = (PLAYER_MOVE_TICKS - playerPtr->move_timer) / old_speed;
        remaining = PLAYER_MOVE_TICKS / new_speed - elapsed;
        if (remaining > 0)
            playerPtr->move_timer = remaining * new_speed;
        else
            playerPtr->move_timer = 0;
    }
    playerPtr->speed = new_speed;
}

/*----- Function: turn_request -----
 PURPOSE: Rotate the player's facing direction by 90 degrees to the left or
          right.
 INPUT: playerPtr(Player*): Address of the player whose state is read or
        updated.
        right(bool): true to turn clockwise by 90 degrees, or false to turn
        counterclockwise.
 OUTPUT: Nothing.
*/
void turn_request(Player *playerPtr, bool right)
{
    switch (playerPtr->lookDir)
    {
    case NORTH:
        if (right)
            playerPtr->lookDir = EAST;
        else
            playerPtr->lookDir = WEST;
        break;

    case WEST:
        if (right)
            playerPtr->lookDir = NORTH;
        else
            playerPtr->lookDir = SOUTH;
        break;

    case SOUTH:
        if (right)
            playerPtr->lookDir = WEST;
        else
            playerPtr->lookDir = EAST;
        break;

    case EAST:
        if (right)
            playerPtr->lookDir = SOUTH;
        else
            playerPtr->lookDir = NORTH;
        break;
    }
}

/*----- Function: flashlight_toggle_request -----
 PURPOSE: Toggle the player's flashlight between on and off and request a
          switch click sound.
 INPUT: playerPtr(Player*): Address of the player whose state is read or
        updated.
 OUTPUT: Nothing.
*/
void flashlight_toggle_request(Player *playerPtr)
{
    playerPtr->flashlight = !playerPtr->flashlight;
    play_click();
}

/*----- Function: stop_terminal_use -----
 PURPOSE: Reset the active terminal's progress and clear the player's terminal
          movement lock.
 INPUT: playerPtr(Player*): Address of the player whose state is read or
        updated.
 OUTPUT: Nothing.
*/
static void stop_terminal_use(Player *playerPtr)
{
    if (playerPtr->activeTerminal != NULL)
        terminalInteract(playerPtr->activeTerminal, false);
    playerPtr->activeTerminal = NULL;
}

/*----- Function: try_cat_interaction -----
 PURPOSE: Collect the first available cat on the player's current tile and add
          it to the following list.
 INPUT: modelPtr(Model*): Address of the initialized game model containing the
        player, map, cats and encounter state.
 OUTPUT: bool: true if a cat was collected, otherwise false.
*/
static bool try_cat_interaction(Model *modelPtr)
{
    Vec2 roomCoords = modelPtr->player.roomCoords;
    Vec2 playerCoords = modelPtr->player.mapCoords;
    Vec2 catCoords;
    int i = 0;
    while (i < CATS)
    {
        catCoords = modelPtr->cats[i].roomCoords;
        if (roomCoords.x == catCoords.x && roomCoords.y == catCoords.y)
        {
            catCoords = modelPtr->cats[i].mapCoords;
            if ((playerCoords.x == catCoords.x && playerCoords.y == catCoords.y) &&
                catInteract(&modelPtr->player, &modelPtr->cats[i]))
                return true;
        }
        i++;
    }
    return false;
}

/*----- Function: interaction_tile -----
 PURPOSE: Store the coordinates of the tile immediately in front of the player
          and check that it is inside the current room.
 INPUT: playerPtr(const Player*): Address of the player whose state is read or
        updated.
        position(Vec2*): Address receiving the tile immediately in front of the
        player, even if that position is outside the room.
 OUTPUT: bool: true if the tile ahead is inside the current room, otherwise
         false.
*/
static bool interaction_tile(const Player *playerPtr, Vec2 *position)
{
    *position = playerPtr->mapCoords;
    switch (playerPtr->lookDir)
    {
    case NORTH:
        position->y--;
        break;
    case EAST:
        position->x++;
        break;
    case SOUTH:
        position->y++;
        break;
    case WEST:
        position->x--;
        break;
    default:
        return false;
    }
    return position->x >= 0 && position->x < ROOM_WIDTH &&
           position->y >= 0 && position->y < ROOM_HEIGHT;
}

/*----- Function: interact_request -----
 PURPOSE: Collect cats on a new interaction press or advance an adjacent
          terminal while interaction is held. Terminal use locks movement and
          ends on release or when facing away. Releasing interaction while
          facing a disposal bin opens its display and stops player movement.
          Ignore interaction after disposal closes until E is released.
 INPUT: modelPtr(Model*): Address of the initialized game model containing the
        player, map, cats and encounter state.
        hold(bool): true while interaction is held, or false to release the
        current interaction.
 OUTPUT: Nothing.
*/
void interact_request(Model *modelPtr, bool hold)
{
    Player *playerPtr = &modelPtr->player;
    Room *roomPtr;
    Vec2 position;
    TileType type;
    bool pressed = hold && !playerPtr->interactHeld;
    bool released = !hold && playerPtr->interactHeld;
    playerPtr->interactHeld = hold;
    if (playerPtr->interactBlocked)
    {
        playerPtr->interactHeld = false;
        if (!hold)
            playerPtr->interactBlocked = false;
        return;
    }
    if (playerPtr->activeDispos != NULL && playerPtr->activeDispos->visible)
    {
        movement_request(false, playerPtr->lookDir, modelPtr);
        playerPtr->moving = false;
        return;
    }
    roomPtr = (Room *)map_room_at(&modelPtr->map, playerPtr->roomCoords);
    if (roomPtr == NULL || playerPtr->mapCoords.x < 0 ||
        playerPtr->mapCoords.x >= ROOM_WIDTH || playerPtr->mapCoords.y < 0 ||
        playerPtr->mapCoords.y >= ROOM_HEIGHT)
    {
        stop_terminal_use(playerPtr);
        return;
    }
    if (pressed && try_cat_interaction(modelPtr))
    {
        stop_terminal_use(playerPtr);
        return;
    }
    if (!interaction_tile(playerPtr, &position))
    {
        stop_terminal_use(playerPtr);
        return;
    }
    type = roomPtr->room[position.y][position.x].type;
    if (!hold)
    {
        stop_terminal_use(playerPtr);
        if (released && type == DISPOSALBIN)
            disposalInteract(playerPtr, &roomPtr->bin);
        return;
    }
    if (type == TERMINAL && roomPtr->terminal.doors[0] != NULL &&
        roomPtr->terminal.doors[1] != NULL)
    {
        if (playerPtr->activeTerminal != &roomPtr->terminal)
            stop_terminal_use(playerPtr);
        playerPtr->activeTerminal = &roomPtr->terminal;
        terminalInteract(playerPtr->activeTerminal, true);
        movement_request(false, playerPtr->lookDir, modelPtr);
        playerPtr->moving = false;
        sprint_request(playerPtr, false);
    }
    else
    {
        stop_terminal_use(playerPtr);
    }
}
/*----- Function: look_dir_request -----
 PURPOSE: Rotate the player's facing direction by 90 degrees to the left or
          right.
 INPUT: playerPtr(Player*): Address of the player whose state is read or
        updated.
        right(bool): true to turn clockwise by 90 degrees, or false to turn
        counterclockwise.
 OUTPUT: Nothing.
*/
void look_dir_request(Player *playerPtr, bool right)
{
    switch (playerPtr->lookDir)
    {
    case NORTH:
        if (right)
        {
            playerPtr->lookDir = EAST;
        }
        else
        {
            playerPtr->lookDir = WEST;
        }
        break;
    case EAST:
        if (right)
        {
            playerPtr->lookDir = SOUTH;
        }
        else
        {
            playerPtr->lookDir = NORTH;
        }
        break;
    case SOUTH:
        if (right)
        {
            playerPtr->lookDir = WEST;
        }
        else
        {
            playerPtr->lookDir = EAST;
        }
        break;
    case WEST:
        if (right)
        {
            playerPtr->lookDir = NORTH;
        }
        else
        {
            playerPtr->lookDir = SOUTH;
        }
        break;
    };
}
