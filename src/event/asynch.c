
#include "asynch.h"
#include "../sound/effects.h"

/*----- Function: movement_request -----
 PURPOSE: Publish held movement and direction together for the next VBL.
 INPUT: Whether movement is held, its direction and the game model.
 OUTPUT: One request byte. Does not move the player or restart its timer.
*/
void movement_request(bool moving, Direction moveDir, Model *modelPtr)
{
    modelPtr->player.move_request = moving ? (UINT8)(MOVE_REQUEST_ACTIVE | (UINT8)moveDir) : 0;
}

/*----- Function: sprint_request -----
 PURPOSE: Change speed while preserving elapsed time in the current step interval.
 INPUT: Player and whether either Shift key is held.
 OUTPUT: Speed 2 while held, otherwise 1. Starting sprint shortens the whole
         interval, including time already spent walking. An idle timer stays zero.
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

/*called in game loop if q depressed*/
void flashlight_toggle_request(Player *playerPtr)
{
    playerPtr->flashlight = !playerPtr->flashlight;
    play_click();
}

/*----- Function: stop_terminal_use -----
 PURPOSE: Cancel the previous terminal before releasing the movement lock.
 INPUT: Player, including the previously selected terminal or NULL.
 OUTPUT: Old progress reset and no active terminal.
*/
static void stop_terminal_use(Player *playerPtr)
{
    if (playerPtr->activeTerminal != NULL)
        terminalInteract(playerPtr->activeTerminal, false);
    playerPtr->activeTerminal = NULL;
}

/*----- Function: try_cat_interaction -----
 PURPOSE: Preserve cat pickup priority on a new interaction press.
 INPUT: Model with a valid player position.
 OUTPUT: true if an unfound cat on the player's tile was collected.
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
 PURPOSE: Locate the adjacent tile directly in front of the player.
 INPUT: Player and output position.
 OUTPUT: true for a tile within the current room.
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
 PURPOSE: Pick up cats once per press, or hold E facing an adjacent terminal.
 INPUT: Model and current held interaction state. Call once per VBL.
 OUTPUT: Timed terminal progress and movement lock. release/turning away cancels.
         Disposal interaction remains a placeholder.
*/
void interact_request(Model *modelPtr, bool hold)
{
    Player *playerPtr = &modelPtr->player;
    Room *roomPtr;
    Vec2 position;
    TileType type;
    bool pressed = hold && !playerPtr->interactHeld;
    playerPtr->interactHeld = hold;
    roomPtr = (Room *)map_room_at(&modelPtr->map, playerPtr->roomCoords);
    if (!hold || roomPtr == NULL || playerPtr->mapCoords.x < 0 ||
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
        if (pressed && type == DISPOSALBIN)
            disposalInteract(playerPtr, &roomPtr->bin);
    }
}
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
