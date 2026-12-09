#include "../sound/sounds.h"
#include "cond.h"
#include "../model/model.h"
#include "../model/message.h"
#include <stdlib.h>

/*----- Function: change_door -----
 PURPOSE: Set both linked door halves to the requested tile type and increase
          the room's path revision when their state changes.
 INPUT: terminalPtr(Terminal*): Address of the terminal containing pointers to
        both door halves and its room path revision.
        type(TileType): Tile type to check or assign.
 OUTPUT: Nothing.
*/
static void change_door(Terminal *terminalPtr, TileType type)
{
    int i;
    bool changed = false;
    for (i = 0; i < 2; i++)
    {
        if (terminalPtr->doors[i] == 0 || terminalPtr->doors[i]->type == type)
            continue;
        terminalPtr->doors[i]->type = type;
        changed = true;
    }
    if (changed)
        play_door_open();
    if (changed && terminalPtr->pathRevision != 0)
        (*terminalPtr->pathRevision)++;
}

/*----- Function: doorOpen -----
 PURPOSE: Open both halves of the terminal's linked door and invalidate paths
          if the door changes.
 INPUT: terminalPtr(Terminal*): Address of the terminal containing pointers to
        both door halves and its room path revision.
 OUTPUT: Nothing.
*/
void doorOpen(Terminal *terminalPtr)
{
    change_door(terminalPtr, OPENDOOR);
}

/*----- Function: doorClose -----
 PURPOSE: Close both halves of the terminal's linked door and invalidate paths
          if the door changes.
 INPUT: terminalPtr(Terminal*): Address of the terminal containing pointers to
        both door halves and its room path revision.
 OUTPUT: Nothing.
*/
void doorClose(Terminal *terminalPtr)
{
    change_door(terminalPtr, CLOSEDDOOR);
}

/*----- Function: cats_stepped_on_noise_trap -----
 PURPOSE: Record cats entering new tiles and detect noise-trap entries in the
          player's room or a cardinally adjacent room. Distant entries are
          recorded without being replayed later.
 INPUT: cats(Cat[CATS]): Array of CATS initialized cats whose positions and
        movement state are read or updated.
        map(const Map*): Address of the initialized map containing all ten
        rooms.
        playerRoom(Vec2): Player's map-grid room coordinates used to determine
        hearing range.
 OUTPUT: bool: true if at least one cat entered an audible noise-trap tile,
         otherwise false.
*/
bool cats_stepped_on_noise_trap(Cat cats[CATS], const Map *map, Vec2 playerRoom)
{
    int index, roomX, roomY;
    bool triggered = false;
    Cat *catPtr;
    const Tile *tile;
    for (index = 0; index < CATS; index++)
    {
        catPtr = &cats[index];
        if (catPtr->mapCoords.x == catPtr->lastNoiseCheckPosition.x &&
            catPtr->mapCoords.y == catPtr->lastNoiseCheckPosition.y &&
            catPtr->roomCoords.x == catPtr->lastNoiseCheckRoom.x &&
            catPtr->roomCoords.y == catPtr->lastNoiseCheckRoom.y)
            continue;
        catPtr->lastNoiseCheckPosition = catPtr->mapCoords;
        catPtr->lastNoiseCheckRoom = catPtr->roomCoords;
        roomX = catPtr->roomCoords.x - playerRoom.x;
        roomY = catPtr->roomCoords.y - playerRoom.y;
        if (roomX < 0) roomX = -roomX;
        if (roomY < 0) roomY = -roomY;
        if (roomX + roomY > 1)
            continue;
        tile = tileAt(map, catPtr->roomCoords, catPtr->mapCoords);
        if (!catPtr->missing && tile != 0 && tile->type == NOISETRAP)
            triggered = true;
    }
    return triggered;
}

/*----- Function: copycat_target_changed -----
 PURPOSE: Update the copycat's requested path target when its selected cat
          moves or the target room changes.
 INPUT: copycatPtr(CopyCat*): Address of the initialized copycat and its
        encounter and path state.
        mapPtr(const Map*): Address of the initialized map containing all ten
        rooms.
 OUTPUT: Nothing.
*/
void copycat_target_changed(CopyCat *copycatPtr, const Map *mapPtr)
{
    Cat *catPtr = copycatPtr->targetCat;
    if (catPtr == 0)
        return;
    copycatPtr->targetRoom = catPtr->roomCoords;
    request_path(&copycatPtr->path, map_room_at(mapPtr, catPtr->roomCoords),
                 catPtr->mapCoords);
}

/*----- Function: store_following_cats -----
 PURPOSE: Store real followers when the player stands beside the elevator,
          compact the following list and display the remaining rescue count.
 INPUT: model(Model*): Address of the live game model.
 OUTPUT: Nothing.
 ASSUMPTIONS: Fake followers remain in the list for immediate transformation.
              MAX_CATS is the rescue goal and does not exceed nine.
*/
void store_following_cats(Model *model)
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
    show_system_message(text, 7 * 70);
}


/*----- Function: show_gameplay_hints -----
 PURPOSE: Display each room-entry tutorial once and record its bit in the model.
 INPUT: model(Model*): Address of the live game model and displayed-message flags.
 OUTPUT: Nothing.
*/
void show_gameplay_hints(Model *model)
{

    if (!(model->messagesShown & MESSAGE_UNUSUAL_CATS) &&
        (model->player.roomCoords.x != 1 || model->player.roomCoords.y != 3))
    {
        show_system_message("Do not grab unusual cats", 7 * 70);
        model->messagesShown |= MESSAGE_UNUSUAL_CATS;
    }
    if (!(model->messagesShown & MESSAGE_SAFE_TILES) && model->player.graceRooms == 0)
    {
        show_system_message("You are safe in outlined tiles with your light off", 10 * 70);
        model->messagesShown |= MESSAGE_SAFE_TILES;
    }
    if (!(model->messagesShown & MESSAGE_AGGRESSIVE) && model->player.roomCoords.y != 3 && model->storedCats >= MAX_CATS - 2)
    {
        show_system_message("The copycat is now more aggressive...", 7 * 70);
        model->messagesShown |= MESSAGE_AGGRESSIVE;
        model->copycat.aggressiveness = 10;
    }
}


/*----- Function: cc_room_event -----
 PURPOSE: Detect room entries, respawn uncollected fake cats left behind as
          normal cats in other rooms, cancel the previous room's pending spawn
          timer and consume room-based protection. On eligible entries, roll a
          60 percent encounter chance followed by a fake-cat replacement or a
          new 10 to 20 second spawn delay.
 INPUT: model(Model*): Address of the initialized game model containing the
        player, map, cats and encounter state.
 OUTPUT: Nothing.
*/
void cc_room_event(Model *model)
{
    CopyCat *cc = &model->copycat;
    Cat *cat;
    bool cc_aggressive = model->storedCats >= MAX_CATS - 2;
    if (!cc->roomKnown)
    {
        cc->previousRoom = model->player.roomCoords;
        cc->roomKnown = true;
        return;
    }
    if (cc->previousRoom.x == model->player.roomCoords.x &&
        cc->previousRoom.y == model->player.roomCoords.y) return;
    cc_clear_room_fakes(model, cc->previousRoom);
    cc->previousRoom = model->player.roomCoords;
    if (cc->state == CC_DELAY)
    {
        cc->state = CC_IDLE;
        cc->timer = 0;
    }
    cc->roomProtected = false;
    if (model->player.roomCoords.x == 1 && model->player.roomCoords.y == 3) return;
    if (model->player.graceRooms > 0)
    {
        model->player.graceRooms--;
        cc->roomProtected = true;
        return;
    }
    if (cc->eventGrace > 0) { cc->eventGrace--; return; }
    if (cc_fake_following(&model->player)) return;
    if ((cc->state != CC_IDLE || rand() % 100 >= CC_EVENT_PERCENT) && !cc_aggressive) return;
    if (rand() % 3 < 2)
    {
        cat = cc_choose_cat(model, true);
        if (cat != 0) cc_fake(cat);
    }
    else if (cc_choose_cat(model, false) != 0)
    {
        cc->state = CC_DELAY;
        cc->timer = 10 * 70 + rand() % (10 * 70 + 1) / (cc_aggressive ? 2 : 1);

        #ifdef CC_DEBUG
        play_copycat_run();
        #endif

    }
}

/*----- Function: check_win_condition -----
 PURPOSE: Freeze gameplay when the required real cats have been stored and
          start a one-second delay before the win screen.
 INPUT: model(Model*): Address of the live game model and rescue count.
 OUTPUT: Nothing.
 ASSUMPTIONS: Called after elevator storage and fake-cat transformation. An
              aggressive copycat or a following fake takes priority over winning.
*/
void check_win_condition(Model *model)
{
    if (model->winState != WIN_NONE || model->storedCats < MAX_CATS ||
        model->copycat.screen != CC_SCREEN_NORMAL ||
        model->copycat.state == CC_ROAR || model->copycat.state == CC_CHASE ||
        cc_fake_following(&model->player))
        return;
    model->winState = WIN_WAIT;
    model->winTimer = WIN_PAUSE_TICKS;
    model->winScreenShown = false;
    model->player.moving = false;
    model->player.move_request = 0;
    model->player.activeTerminal = 0;
    stop_music();
    stop_effects();
}
