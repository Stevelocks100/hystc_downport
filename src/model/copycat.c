#include "copycat.h"
#include <stdlib.h>

/*----- Function: initCopyCat -----
 PURPOSE: Reset the copycat to a hidden, idle encounter state with no selected
          cat or usable path field.
 INPUT: copycatPtr(CopyCat*): Address of the copycat object to initialize.
        mapPtr(Map*): Map pointer retained by the interface. The current
        initialization does not read it.
 OUTPUT: Nothing.
*/
void initCopyCat(CopyCat *copycatPtr, Map *mapPtr)
{
    (void)mapPtr;
    copycatPtr->targetCat = 0;
    copycatPtr->position.x = copycatPtr->position.y = 0;
    copycatPtr->roomCoords.x = copycatPtr->roomCoords.y = 0;
    copycatPtr->targetRoom = copycatPtr->roomCoords;
    copycatPtr->previousRoom = copycatPtr->roomCoords;
    copycatPtr->crossingRoom = copycatPtr->roomCoords;
    copycatPtr->state = CC_IDLE;
    copycatPtr->timer = copycatPtr->moveTimer = 0;
    copycatPtr->aggressiveness = copycatPtr->safeTicks = copycatPtr->eventGrace = 0;
    copycatPtr->screen = CC_SCREEN_NORMAL;
    copycatPtr->screenShown = copycatPtr->soundStarted = false;
    copycatPtr->roomKnown = copycatPtr->crossing = copycatPtr->roamKnown = false;
    copycatPtr->roamGoal = copycatPtr->position;
    copycatPtr->roomProtected = copycatPtr->routeActive = false;
    copycatPtr->moving = copycatPtr->caught = copycatPtr->render = false;
    copycatPtr->lookDir = SOUTH;
    init_path(&copycatPtr->path);
}

/*----- Function: setCopyCatTarget -----
 PURPOSE: Release the previous cat's target flag, retain the selected cat and
          request directions toward its current tile. Clear the path when no
          cat is selected.
 INPUT: copycatPtr(CopyCat*): Address of the initialized copycat and its
        encounter and path state.
        catPtr(Cat*): Address of the new target cat, or NULL to release the
        current target.
        mapPtr(const Map*): Address of the initialized map containing all ten
        rooms.
 OUTPUT: Nothing.
*/
void setCopyCatTarget(CopyCat *copycatPtr, Cat *catPtr, const Map *mapPtr)
{
    if (copycatPtr->targetCat != catPtr)
    {
        if (copycatPtr->targetCat != 0)
            copycatPtr->targetCat->target = false;
        copycatPtr->targetCat = catPtr;
        init_path(&copycatPtr->path);
    }
    if (catPtr == 0)
        return;
    catPtr->target = true;
    copycatPtr->targetRoom = catPtr->roomCoords;
    request_path(&copycatPtr->path, map_room_at(mapPtr, catPtr->roomCoords),
                 catPtr->mapCoords);
}

/*----- Function: copycat_direction -----
 PURPOSE: Read the next path direction for the copycat when it occupies the
          same room as its selected target.
 INPUT: copycatPtr(const CopyCat*): Address of the initialized copycat and its
        encounter and path state.
        direction(Direction*): Address receiving the next cardinal movement
        direction on success. The value is unchanged on failure.
 OUTPUT: bool: true if a usable next direction was stored, otherwise false.
*/
bool copycat_direction(const CopyCat *copycatPtr, Direction *direction)
{
    const Cat *catPtr = copycatPtr->targetCat;
    if (catPtr == 0 || copycatPtr->roomCoords.x != catPtr->roomCoords.x ||
        copycatPtr->roomCoords.y != catPtr->roomCoords.y ||
        copycatPtr->targetRoom.x != catPtr->roomCoords.x ||
        copycatPtr->targetRoom.y != catPtr->roomCoords.y ||
        copycatPtr->path.requested.x != catPtr->mapCoords.x ||
        copycatPtr->path.requested.y != catPtr->mapCoords.y)
        return false;
    return path_direction(&copycatPtr->path, copycatPtr->position, direction);
}

#include "model.h"
#include "../sound/sounds.h"

/* Encounter helpers use tiles for logic; only shaking has pixel offsets. */
/*----- Function: cc_same -----
 PURPOSE: Compare the two coordinates of two tile or room positions.
 INPUT: a(Vec2): First position, with column in x and row in y.
        b(Vec2): Second position, with column in x and row in y.
 OUTPUT: bool: true if both x and y coordinates match, otherwise false.
*/
static bool cc_same(Vec2 a, Vec2 b)
{
    return a.x == b.x && a.y == b.y;
}

/*----- Function: cc_floor -----
 PURPOSE: Check whether a tile is traversable by the copycat, including safe
          tiles and open doors.
 INPUT: tile(const Tile*): Address of the tile to check, or NULL if no tile
        exists.
 OUTPUT: bool: true if the tile exists and is traversable by the copycat,
         otherwise false.
*/
static bool cc_floor(const Tile *tile)
{
    return tile != 0 && (tile->type == NORMAL || tile->type == SAFE ||
           tile->type == NOISETRAP || tile->type == OPENDOOR || tile->type == EXIT ||
           (tile->type >= ELEVATOR_SIDE_TOP_LEFT && tile->type <= ELEVATOR_SIDE_BOTTOM_RIGHT));
}

/*----- Function: cc_neighbor -----
 PURPOSE: Calculate the position one cardinal step away without applying room
          wrapping or checking bounds.
 INPUT: p(Vec2): Starting tile position, with column in x and row in y.
        direction(int): Cardinal direction selected from NORTH, EAST, SOUTH or
        WEST.
 OUTPUT: Vec2: Adjacent tile position, without room wrapping. An invalid
         direction leaves the position unchanged.
*/
static Vec2 cc_neighbor(Vec2 p, int direction)
{
    if (direction == NORTH) p.y--;
    if (direction == EAST) p.x++;
    if (direction == SOUTH) p.y++;
    if (direction == WEST) p.x--;
    return p;
}

/*----- Function: cc_in_cone -----
 PURPOSE: Check whether a tile lies in the player's forward 90-degree
          flashlight cone, independently of whether the flashlight is on.
 INPUT: player(const Player*): Address of the player whose state is read or
        updated.
        tile(Vec2): Room-local tile position, with column in x and row in y.
 OUTPUT: bool: true if the tile is in the forward cone, including its
         boundaries, otherwise false.
 ASSUMPTIONS: The tile belongs to the player's room. This test does not check
              walls or the nearby visible square.
*/
static bool cc_in_cone(const Player *player, Vec2 tile)
{
    int dx = tile.x - player->mapCoords.x;
    int dy = tile.y - player->mapCoords.y;
    int forward, side;
    switch (player->lookDir)
    {
    case NORTH: forward = -dy; side = dx; break;
    case EAST: forward = dx; side = dy; break;
    case SOUTH: forward = dy; side = dx; break;
    default: forward = -dx; side = dy; break;
    }
    if (side < 0) side = -side;
    return forward >= 0 && side <= forward;
}

/*----- Function: cc_lit -----
 PURPOSE: Check whether a tile is inside the player's forward flashlight cone
          while the flashlight is on.
 INPUT: player(const Player*): Address of the player whose state is read or
        updated.
        tile(Vec2): Room-local tile position, with column in x and row in y.
 OUTPUT: bool: true if the flashlight is on and the tile is in its forward
         cone, otherwise false.
 ASSUMPTIONS: The tile belongs to the player's room. Walls do not cast shadows
              in this test.
*/
static bool cc_lit(const Player *player, Vec2 tile)
{
    return player->flashlight && cc_in_cone(player, tile);
}

/*----- Function: cc_exit -----
 PURPOSE: Find a walkable edge tile with a matching walkable entry tile in the
          adjacent room in the requested direction.
 INPUT: map(const Map*): Address of the initialized map containing all ten
        rooms.
        room(Vec2): Map-grid coordinates of the source room.
        direction(int): Cardinal direction selected from NORTH, EAST, SOUTH or
        WEST.
        edge(Vec2*): Address receiving a matching exit tile in the source room
        on success.
        next(Vec2*): Address receiving the adjacent map-grid room in the
        requested direction. A false return does not guarantee a usable
        entrance.
 OUTPUT: bool: true if a paired open entrance was found and the edge and
         destination room were stored, otherwise false.
*/
static bool cc_exit(const Map *map, Vec2 room, int direction, Vec2 *edge, Vec2 *next)
{
    int index, limit;
    Vec2 other;
    *next = cc_neighbor(room, direction);
    if (map_room_at(map, *next) == 0) return false;
    limit = direction == NORTH || direction == SOUTH ? ROOM_WIDTH : ROOM_HEIGHT;
    for (index = 0; index < limit; index++)
    {
        edge->x = direction == WEST ? 0 : direction == EAST ? ROOM_WIDTH - 1 : index;
        edge->y = direction == NORTH ? 0 : direction == SOUTH ? ROOM_HEIGHT - 1 : index;
        other = *edge;
        if (direction == WEST) other.x = ROOM_WIDTH - 1;
        if (direction == EAST) other.x = 0;
        if (direction == NORTH) other.y = ROOM_HEIGHT - 1;
        if (direction == SOUTH) other.y = 0;
        if (cc_floor(tileAt(map, room, *edge)) && cc_floor(tileAt(map, *next, other)))
            return true;
    }
    return false;
}

/*----- Function: cc_spawn -----
 PURPOSE: Place the copycat at a randomly selected open entrance outside the
          player's forward cone. Leave spawning pending when no such entrance
          is available.
 INPUT: model(Model*): Address of the initialized game model containing the
        player, map, cats and encounter state.
 OUTPUT: bool: true if the copycat spawned at a suitable entrance, otherwise
         false.
*/
static bool cc_spawn(Model *model)
{
    CopyCat *cc = &model->copycat;
    Vec2 edge, next, candidate;
    int direction, index, limit, count = 0;
    for (direction = 0; direction < 4; direction++)
    {
        if (!cc_exit(&model->map, model->player.roomCoords, direction, &edge, &next))
            continue;
        limit = direction == NORTH || direction == SOUTH ? ROOM_WIDTH : ROOM_HEIGHT;
        for (index = 0; index < limit; index++)
        {
            edge.x = direction == WEST ? 0 : direction == EAST ? ROOM_WIDTH - 1 : index;
            edge.y = direction == NORTH ? 0 : direction == SOUTH ? ROOM_HEIGHT - 1 : index;
            candidate = edge;
            if (direction == WEST) candidate.x = ROOM_WIDTH - 1;
            if (direction == EAST) candidate.x = 0;
            if (direction == NORTH) candidate.y = ROOM_HEIGHT - 1;
            if (direction == SOUTH) candidate.y = 0;
            if (!cc_floor(tileAt(&model->map, model->player.roomCoords, edge)) ||
                !cc_floor(tileAt(&model->map, next, candidate)) || cc_in_cone(&model->player, edge))
                continue;
            count++;
            if (rand() % count == 0) cc->position = edge;
        }
    }
    if (count == 0) return false;
    cc->roomCoords = model->player.roomCoords;
    cc->render = true;
    cc->moveTimer = 0;
    init_path(&cc->path);
    play_copycat_run(); /* i wanna know where the hell it is while testing :worriedface: */
    /* DEBUG: REMOVE THIS LATER ^^^ */
    return true;
}

/*----- Function: cc_screen -----
 PURPOSE: Request the specified encounter screen and clear its display
          acknowledgement and sound-start flag.
 INPUT: cc(CopyCat*): Address of the initialized copycat and its encounter and
        path state.
        screen(int): Encounter screen identifier selected from
        CC_SCREEN_NORMAL, CC_SCREEN_BLACK, CC_SCREEN_CAUGHT or CC_SCREEN_OVER.
 OUTPUT: Nothing.
*/
static void cc_screen(CopyCat *cc, int screen)
{
    cc->screen = screen;
    cc->screenShown = cc->soundStarted = false;
}

/*----- Function: cc_roar -----
 PURPOSE: Enter the aggressive roar state, stop current music and effects, and
          play the roar before chase movement can begin.
 INPUT: model(Model*): Address of the initialized game model containing the
        player, map, cats and encounter state.
 OUTPUT: Nothing.
*/
static void cc_roar(Model *model)
{
    CopyCat *cc = &model->copycat;
    cc->state = CC_ROAR;
    cc->render = true;
    cc->safeTicks = 0;
    cc->roamKnown = false;
    cc->moveTimer = 0;
    cc->screen = CC_SCREEN_NORMAL;
    stop_music();
    stop_effects();
    play_copycat_roar();
    init_path(&cc->path);
}

/*----- Function: cc_remove_cat -----
 PURPOSE: Remove a transformed cat from the player's following list, shift
          later cats up and mark the removed cat as missing.
 INPUT: player(Player*): Address of the player whose state is read or updated.
        cat(Cat*): Address of the cat whose state is read or updated.
 OUTPUT: Nothing.
*/
static void cc_remove_cat(Player *player, Cat *cat)
{
    int index, write = 0;
    for (index = 0; index < CATS; index++)
        if (player->playerCats[index] != 0 && player->playerCats[index] != cat)
            player->playerCats[write++] = player->playerCats[index];
    while (write < CATS) player->playerCats[write++] = 0;
    cat->missing = true;
    cat->found = cat->fake = cat->target = false;
    cat->shakeX = cat->shakeY = 0;
}

/*----- Function: cc_fake -----
 PURPOSE: Turn an existing cat into a fake while preserving its position and
          following-list identity. Reset its patience and shaking timers.
 INPUT: cat(Cat*): Address of the cat whose state is read or updated.
 OUTPUT: Nothing.
*/
static void cc_fake(Cat *cat)
{
    cat->fake = true;
    cat->patience = CC_PATIENCE_TICKS;
    cat->shakeTimer = 70;
    cat->shakeTicks = cat->shakeX = cat->shakeY = 0;
}

/*----- Function: cc_fake_ticks -----
 PURPOSE: Advance fake-cat patience and shaking timers, increase shaking
          frequency as patience falls and transform an expired following fake
          into an aggressive copycat. Transform fake followers immediately
          when the player enters the elevator side area.
 INPUT: model(Model*): Address of the initialized live game model. Its
        encounter and cat state are updated for one game tick.
 OUTPUT: Nothing.
*/
static void cc_fake_ticks(Model *model)
{
    int index, interval;
    Cat *cat;
    CopyCat *cc = &model->copycat;
    for (index = 0; index < CATS; index++)
    {
        cat = &model->cats[index];
        if (!cat->fake || cat->stored || cat->missing) continue;
        if (cat->found && model->player.graceRooms == 0 && !cc->roomProtected && cat->patience > 0)
            cat->patience--;
        if (cat->found && ((cat->patience == 0 && model->player.graceRooms == 0 && !cc->roomProtected) ||
            (model->player.roomCoords.x == 1 && model->player.roomCoords.y == 3 &&
             model->player.inElevatorSideArea)))
        {
            setCopyCatTarget(cc, 0, &model->map);
            cc->position = cat->mapCoords;
            cc->roomCoords = cat->roomCoords;
            cc_remove_cat(&model->player, cat);
            cc->aggressiveness = 6;
            model->player.graceRooms = 0;
            cc->roomProtected = false;
            cc_roar(model);
            return;
        }
        if (cat->shakeTicks > 0)
        {
            cat->shakeTicks--;
            if (cat->shakeTicks % 5 == 0)
            {
                cat->shakeX = cat->shakeTicks == 0 ? 0 : rand() % 7 - 3;
                cat->shakeY = cat->shakeTicks == 0 ? 0 : rand() % 7 - 3;
            }
        }
        else if (--cat->shakeTimer <= 0)
        {
            interval = 35 + cat->patience / 40;
            cat->shakeTimer = interval + rand() % 35;
            cat->shakeTicks = 20;
        }
    }
}

/*----- Function: cc_choose_cat -----
 PURPOSE: Select a random genuine cat in the player's room or a random eligible
          following cat, according to the requested selection mode.
 INPUT: model(Model*): Address of the initialized game model containing the
        player, map, cats and encounter state.
        real_only(bool): true to choose a genuine present cat in the player's
        room, or false to choose a present found cat from the following list.
 OUTPUT: Cat*: Selected eligible cat, or NULL if no cat qualifies.
*/
static Cat *cc_choose_cat(Model *model, bool real_only)
{
    Cat *chosen = 0, *cat;
    int index, count = 0;
    for (index = 0; index < CATS; index++)
    {
        cat = real_only ? &model->cats[index] : model->player.playerCats[index];
        if (cat == 0 || (!real_only && !cat->found)) continue;
        if (cat->stored || cat->missing || (real_only && (cat->fake ||
            !cc_same(cat->roomCoords, model->player.roomCoords)))) continue;
        count++;
        if (rand() % count == 0) chosen = cat;
    }
    return chosen;
}

/*----- Function: cc_fake_following -----
 PURPOSE: Check whether the player's following list contains a found fake cat
          that is not missing.
 INPUT: player(const Player*): Address of the player whose state is read or
        updated.
 OUTPUT: bool: true if a present, found fake cat is in the following list,
         otherwise false.
*/
static bool cc_fake_following(const Player *player)
{
    int index;
    const Cat *cat;
    for (index = 0; index < CATS; index++)
    {
        cat = player->playerCats[index];
        if (cat != 0 && cat->found && cat->fake && !cat->missing)
            return true;
    }
    return false;
}

/*----- Function: cc_clear_room_fakes -----
 PURPOSE: Restore uncollected fake cats left behind to normal cats and respawn
          them on random floor or noise-trap tiles in other rooms. Exclude the
          room being left, the player's current room and the starting room.
 INPUT: model(Model*): Address of the initialized game model containing the
        cats, map and player's current room.
        room(Vec2): Map-grid coordinates of the room the player is leaving.
 OUTPUT: Nothing.
 ASSUMPTIONS: At least one floor or noise-trap tile exists outside the excluded
              rooms. Random selection retries until it finds a suitable room.
*/
static void cc_clear_room_fakes(Model *model, Vec2 room)
{
    int index;
    Cat *cat;
    for (index = 0; index < CATS; index++)
    {
        cat = &model->cats[index];
        if (!cat->fake || cat->found || cat->missing ||
            !cc_same(cat->roomCoords, room))
            continue;
        do
        {
            initCat(cat, &model->map);
        } while (cc_same(cat->roomCoords, room) ||
                 cc_same(cat->roomCoords, model->player.roomCoords));
    }
}

/*----- Function: cc_room_event -----
 PURPOSE: Detect room entries, respawn uncollected fake cats left behind as
          normal cats in other rooms, cancel the previous room's pending spawn
          timer and consume room-based protection. On eligible entries, roll a
          40 percent encounter chance followed by a fake-cat replacement or a
          new 15 to 40 second spawn delay.
 INPUT: model(Model*): Address of the initialized game model containing the
        player, map, cats and encounter state.
 OUTPUT: Nothing.
*/
static void cc_room_event(Model *model)
{
    CopyCat *cc = &model->copycat;
    Cat *cat;
    if (!cc->roomKnown)
    {
        cc->previousRoom = model->player.roomCoords;
        cc->roomKnown = true;
        return;
    }
    if (cc_same(cc->previousRoom, model->player.roomCoords)) return;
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
    if (cc->state != CC_IDLE || rand() % 100 >= CC_EVENT_PERCENT) return;
    if (rand() % 3 < 2)
    {
        cat = cc_choose_cat(model, true);
        if (cat != 0) cc_fake(cat);
    }
    else if (cc_choose_cat(model, false) != 0)
    {
        cc->state = CC_DELAY;
        cc->timer = 15 * 70 + rand() % (25 * 70 + 1);
        play_copycat_run();
        /* DEBUG: REMOVE THIS LATER ^^^ */
    }
}

/*----- Function: cc_route -----
 PURPOSE: Advance a breadth-first search of connected rooms by one room node
          and locate the first open exit toward the destination room.
 INPUT: map(const Map*): Address of the initialized map containing all ten
        rooms.
        cc(CopyCat*): Address of the initialized copycat and its encounter and
        path state.
        target(Vec2): Map-grid coordinates of the destination room.
        goal(Vec2*): Address receiving the local exit tile when a route is
        found.
        next(Vec2*): Address receiving the adjacent map-grid room to enter when
        a route is found.
 OUTPUT: bool: true if an exit goal and next room were stored, or false if
         searching is unfinished or no route is available.
*/
static bool cc_route(const Map *map, CopyCat *cc, Vec2 target, Vec2 *goal, Vec2 *next)
{
    Vec2 edge, neighbor;
    const Room *room = map_room_at(map, cc->roomCoords);
    int direction, index, seen, step, head;
    if (room == 0) return false;
    if (!cc->routeActive || !cc_same(cc->routeSource, cc->roomCoords) ||
        !cc_same(cc->routeTarget, target) || cc->routeRevision != room->pathRevision)
    {
        cc->routeSource = cc->roomCoords;
        cc->routeTarget = target;
        cc->routeRevision = room->pathRevision;
        cc->routeQueue[0] = cc->roomCoords;
        cc->routeFirst[0] = -1;
        cc->routeHead = 0;
        cc->routeTail = 1;
        cc->routeActive = true;
    }
    head = cc->routeHead;
    if (head >= cc->routeTail) { cc->routeActive = false; return false; }
    for (direction = 0; direction < 4; direction++)
    {
        if (!cc_exit(map, cc->routeQueue[head], direction, &edge, &neighbor)) continue;
        seen = false;
        for (index = 0; index < cc->routeTail; index++)
            if (cc_same(cc->routeQueue[index], neighbor)) seen = true;
        if (seen) continue;
        step = head == 0 ? direction : cc->routeFirst[head];
        if (cc_same(neighbor, target))
        {
            cc->routeActive = false;
            return cc_exit(map, cc->roomCoords, step, goal, next);
        }
        if (cc->routeTail < ROOM_COUNT)
        {
            cc->routeQueue[cc->routeTail] = neighbor;
            cc->routeFirst[cc->routeTail++] = step;
        }
    }
    cc->routeHead++;
    return false;
}

/*----- Function: cc_move -----
 PURPOSE: Advance the copycat's local direction field and movement timer, then
          take at most one cardinal step toward the target. Cross matching room
          entrances when needed and play audible footsteps on actual movement.
 INPUT: model(Model*): Address of the initialized game model containing the
        player, map, cats and encounter state.
        target(Vec2): Room-local destination tile, with column in x and row in
        y.
        targetRoom(Vec2): Map-grid coordinates of the destination room, with
        column in x and row in y.
        interval(int): Number of game ticks between successful copycat steps.
 OUTPUT: Nothing.
 ASSUMPTIONS: The game-tick owner calls this function once per tick while
              movement is active. Local path work is limited to eight
              operations per call.
*/
static void cc_move(Model *model, Vec2 target, Vec2 targetRoom, int interval)
{
    CopyCat *cc = &model->copycat;
    Vec2 goal = target, nextRoom = cc->roomCoords, destination;
    Direction direction;
    bool cross = !cc_same(cc->roomCoords, targetRoom);
    if (cross)
    {
        if (cc->crossing && cc->path.room != 0 && cc_same(cc->targetRoom, targetRoom) &&
            cc->path.room == map_room_at(&model->map, cc->roomCoords) &&
            cc->path.revision == cc->path.room->pathRevision)
        { goal = cc->path.requested; nextRoom = cc->crossingRoom; }
        else if (!cc_route(&model->map, cc, targetRoom, &goal, &nextRoom)) return;
        cc->crossingRoom = nextRoom;
        cc->targetRoom = targetRoom;
    }
    cc->crossing = cross;
    if (!cross) cc->routeActive = false;
    request_path(&cc->path, map_room_at(&model->map, cc->roomCoords), goal);
    tick_path(&cc->path, 8);
    if (cc->moveTimer > 0) cc->moveTimer--;
    if (cc->moveTimer > 0 || !path_ready(&cc->path)) return;
    if (cross && cc_same(cc->position, goal))
    {
        destination = goal;
        if (nextRoom.x < cc->roomCoords.x) destination.x = ROOM_WIDTH - 1;
        if (nextRoom.x > cc->roomCoords.x) destination.x = 0;
        if (nextRoom.y < cc->roomCoords.y) destination.y = ROOM_HEIGHT - 1;
        if (nextRoom.y > cc->roomCoords.y) destination.y = 0;
        cc->lookDir = nextRoom.x < cc->roomCoords.x ? WEST : nextRoom.x > cc->roomCoords.x ? EAST :
                      nextRoom.y < cc->roomCoords.y ? NORTH : SOUTH;
        cc->roomCoords = nextRoom;
        cc->position = destination;
        init_path(&cc->path);
    }
    else
    {
        if (!path_direction(&cc->path, cc->position, &direction))
        { cc->roamKnown = false; return; }
        destination = cc_neighbor(cc->position, direction);
        if (!cc_floor(tileAt(&model->map, cc->roomCoords, destination))) return;
        cc->position = destination;
        cc->lookDir = direction;
    }
    cc->moveTimer = interval;
    cc->moving = true;
    if (cc_same(cc->roomCoords, model->player.roomCoords)) play_copycat_step();
}

/*----- Function: cc_capture -----
 PURPOSE: Freeze player movement, stop music and effects, and request the white
          capture screen with only the player and copycat.
 INPUT: model(Model*): Address of the initialized game model containing the
        player, map, cats and encounter state.
 OUTPUT: Nothing.
*/
static void cc_capture(Model *model)
{
    CopyCat *cc = &model->copycat;
    cc->state = CC_CAUGHT;
    cc->caught = true;
    model->player.moving = false;
    stop_music();
    stop_effects();
    cc_screen(cc, CC_SCREEN_CAUGHT);
}

/*----- Function: cc_screens -----
 PURPOSE: Advance an escape, disappearance or capture only after its screen is
          displayed. Coordinate sound completion, blackout duration and the
          next encounter state.
 INPUT: model(Model*): Address of the initialized game model containing the
        player, map, cats and encounter state.
 OUTPUT: Nothing.
*/
static void cc_screens(Model *model)
{
    CopyCat *cc = &model->copycat;
    int index;
    if (!cc->screenShown) return;
    if (!cc->soundStarted)
    {
        cc->soundStarted = true;
        if (cc->state == CC_CAUGHT) play_copycat_jumpscare();
        else if (cc->state == CC_FLEE)
        {
            stop_effects();
            play_copycat_run();
        }
    }
    if (cc->state == CC_CAUGHT)
    {
        if (effect_ticks_left() <= 4)
        {
            cc->state = CC_OVER;
            cc_screen(cc, CC_SCREEN_OVER);
            model->endScr.visible = true;
        }
        return;
    }
    if (cc->state == CC_FLEE && effect_ticks_left() != 0) return;
    if (cc->state == CC_VANISH && --cc->timer > 0) return;
    cc->screen = CC_SCREEN_NORMAL;
    cc->render = false;
    setCopyCatTarget(cc, 0, &model->map);
    if (cc->state == CC_FLEE && cc->aggressiveness >= 6)
        cc_roar(model);
    else
    {
        if (cc->state == CC_VANISH)
        {
            cc->aggressiveness = 0;
            for (index = 0; index < CATS; index++)
                if (model->cats[index].missing) initCat(&model->cats[index], &model->map);
        }
        cc->state = CC_IDLE;
    }
}

/*----- Function: cc_following -----
 PURPOSE: Check whether a selected cat is still a found, present member of the
          player's following list.
 INPUT: player(const Player*): Address of the player whose state is read or
        updated.
        cat(const Cat*): Address of the cat whose state is read or updated.
 OUTPUT: bool: true if the cat is present, found and still in the following
         list, otherwise false.
*/
static bool cc_following(const Player *player, const Cat *cat)
{
    int index;
    if (cat == 0 || cat->missing || !cat->found) return false;
    for (index = 0; index < CATS; index++)
        if (player->playerCats[index] == cat) return true;
    return false;
}

/*----- Function: cc_tick_sneak -----
 PURPOSE: Move the sneaking copycat toward its retained following cat, replace
          that cat on contact or begin the spotted pause when directly lit.
 INPUT: model(Model*): Address of the initialized game model containing the
        player, map, cats and encounter state.
 OUTPUT: Nothing.
*/
static void cc_tick_sneak(Model *model)
{
    CopyCat *cc = &model->copycat;
    Cat *cat;

    cat = cc->targetCat;
    if (!cc_following(&model->player, cat) || !cat->target)
    {
        cc->render = false;
        cc->state = CC_IDLE;
        setCopyCatTarget(cc, 0, &model->map);
        return;
    }
    if (cc_same(cc->roomCoords, model->player.roomCoords) && cc_lit(&model->player, cc->position))
    {
        cc->state = CC_SPOTTED;
        cc->timer = CC_SPOTTED_TICKS;
        return;
    }
    if (!model->player.safe && cc_same(cc->roomCoords, model->player.roomCoords) &&
        cc_same(cc->position, model->player.mapCoords))
    { cc_capture(model); return; }
    cc_move(model, cat->mapCoords, cat->roomCoords, CC_SNEAK_TICKS);
    if (!model->player.safe && cc_same(cc->roomCoords, model->player.roomCoords) &&
        cc_same(cc->position, model->player.mapCoords))
    { cc_capture(model); return; }
    if (cc_same(cc->roomCoords, cat->roomCoords) && cc_same(cc->position, cat->mapCoords))
    {
        cc_fake(cat);
        setCopyCatTarget(cc, 0, &model->map);
        cc->render = false;
        cc->state = CC_IDLE;
    }

}

/*----- Function: cc_tick_chase -----
 PURPOSE: Chase and catch an unsafe player. While the player is safe, roam
          faster without killing them and end the chase after 15 continuous
          safe seconds.
 INPUT: model(Model*): Address of the initialized game model containing the
        player, map, cats and encounter state.
 OUTPUT: Nothing.
*/
static void cc_tick_chase(Model *model)
{
    CopyCat *cc = &model->copycat;
    Vec2 randomTile;

    if (model->player.safe)
    {
        if (++cc->safeTicks >= CC_SAFE_WAIT_TICKS)
        {
            start_ambient_music();
            stop_effects();
            cc->state = CC_VANISH;
            cc->timer = 70;
            cc_screen(cc, CC_SCREEN_BLACK);
            return;
        }
        if (!cc->roamKnown || (cc_same(cc->roomCoords, model->player.roomCoords) && cc_same(cc->position, cc->roamGoal)))
        {
            randomTile.x = rand() % ROOM_WIDTH;
            randomTile.y = rand() % ROOM_HEIGHT;
            if (cc_floor(tileAt(&model->map, model->player.roomCoords, randomTile)))
            {
                cc->targetRoom = model->player.roomCoords;
                cc->roamGoal = randomTile;
                cc->roamKnown = true;
            }
        }
        if (!cc->roamKnown) return;
        randomTile = cc->roamGoal;
        cc_move(model, randomTile, model->player.roomCoords, CC_SAFE_TICKS);
    }
    else
    {
        cc->safeTicks = 0;
        if (cc_same(cc->roomCoords, model->player.roomCoords) && cc_same(cc->position, model->player.mapCoords))
        { cc_capture(model); return; }
        cc_move(model, model->player.mapCoords, model->player.roomCoords, CC_CHASE_TICKS);
        if (cc_same(cc->roomCoords, model->player.roomCoords) && cc_same(cc->position, model->player.mapCoords))
            cc_capture(model);
    }

}

/*----- Function: tick_copycat -----
 PURPOSE: Advance room encounter rolls, fake-cat timers, spawning, sneaking,
          chasing and screen transitions by one game tick. Process bounded path
          work as needed for movement.
 INPUT: model(Model*): Address of the initialized live game model. Its
        encounter and cat state are updated for one game tick.
 OUTPUT: Nothing.
 ASSUMPTIONS: One game-tick owner updates encounter and path state. Rendering
              acknowledges displayed encounter screens through screenShown.
*/
void tick_copycat(Model *model)
{
    CopyCat *cc = &model->copycat;
    Cat *cat;
    const Tile *tile;
    cc->moving = false;
    if (cc->state == CC_OVER) return;
    if (cc->screen != CC_SCREEN_NORMAL) { cc_screens(model); return; }
    tile = tileAt(&model->map, model->player.roomCoords, model->player.mapCoords);
    model->player.safe = tile != 0 && tile->type == SAFE && !model->player.flashlight;
    if ((model->player.graceRooms > 0 || cc->roomProtected) && cc->state != CC_IDLE)
    {
        cc->state = CC_IDLE;
        cc->timer = 0;
        cc->render = false;
        setCopyCatTarget(cc, 0, &model->map);
        start_ambient_music();
    }
    cc_room_event(model);
    if (cc_fake_following(&model->player) &&
        (cc->state == CC_DELAY || cc->state == CC_SNEAK || cc->state == CC_SPOTTED))
    {
        cc->state = CC_IDLE;
        cc->timer = cc->moveTimer = 0;
        cc->render = false;
        setCopyCatTarget(cc, 0, &model->map);
    }
    cc_fake_ticks(model);
    if (cc->state == CC_DELAY)
    {
        if (cc->timer > 0) cc->timer--;
        if (cc->timer > 0 || (model->player.roomCoords.x == 1 && model->player.roomCoords.y == 3)) return;
        cat = cc_choose_cat(model, false);
        if (cat == 0 || !cc_spawn(model)) return;
        setCopyCatTarget(cc, cat, &model->map);
        cc->state = CC_SNEAK;
    }
    if (cc->state == CC_ROAR)
    {
        if (effect_ticks_left() == 0)
        {
            cc->state = CC_CHASE;
            start_chase_music();
        }
        return;
    }
    if (cc->state == CC_SPOTTED)
    {
        if (--cc->timer <= 0)
        {
            cc->aggressiveness++;
            cc->eventGrace = 1;
            cc->state = CC_FLEE;
            cc_screen(cc, CC_SCREEN_BLACK);
        }
        return;
    }
    if (cc->state == CC_SNEAK) cc_tick_sneak(model);
    if (cc->state == CC_CHASE) cc_tick_chase(model);
}
