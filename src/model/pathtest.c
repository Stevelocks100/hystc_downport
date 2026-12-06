#include "path.h"
#include "model.h"
#include "../event/events.h"
#include "../sound/effects.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <osbind.h>

/* pathing tests. */

#define TIMING_RUNS 16
#define TICKS_PER_SECOND 70

static Room room;
static Path path;
static Model model;
static int distance[ROOM_HEIGHT][ROOM_WIDTH];
static Vec2 queue[PATH_TILES];
static unsigned long checks;

/*----- Function: play_door_open -----
 PURPOSE: Keep this standalone model test independent of PSG hardware.
 INPUT: None. Door events use the same entry point as the real sound module.
 OUTPUT: None; the game links the real implementation from effects.c.
*/
void play_door_open(void)
{
}

/*----- Function: get_time -----
 PURPOSE: Read the same TOS 70 Hz clock used by the game loop.
 INPUT: None.
 OUTPUT: Current tick count. Unsigned subtraction handles clock wraparound.
*/
static UINT32 get_time(void)
{
    long previous;
    UINT32 ticks;
    previous = Super(0);
    ticks = *(volatile UINT32 *)0x462;
    Super(previous);
    return ticks;
}

/*----- Function: check -----
 PURPOSE: Report a failed model expectation and stop the standalone test.
 INPUT: Condition and short explanation.
 OUTPUT: Successful check count, or a nonzero program exit.
*/
static void check(bool condition, const char *message)
{
    checks++;
    if (!condition) {
        printf("FAIL: %s\n", message);
        exit(1);
    }
}

/*----- Function: tile_at -----
 PURPOSE: Construct coordinates without C99 compound literals.
 INPUT: Tile column and row.
 OUTPUT: Coordinates.
*/
static Vec2 tile_at(int x, int y)
{
    Vec2 tile;
    tile.x = x;
    tile.y = y;
    return tile;
}

/*----- Function: step_tile -----
 PURPOSE: Apply a direction while checking stored direction values.
 INPUT: Coordinates and direction returned by the path module.
 OUTPUT: Next tile.
*/
static Vec2 step_tile(Vec2 tile, Direction direction)
{
    check(direction >= NORTH && direction <= WEST, "valid direction byte");
    if (direction == NORTH) tile.y--;
    if (direction == EAST) tile.x++;
    if (direction == SOUTH) tile.y++;
    if (direction == WEST) tile.x--;
    return tile;
}

/*----- Function: open_tile -----
 PURPOSE: Define expected copycat collision rules independently of BFS.
 INPUT: Room and coordinates.
 OUTPUT: true for traversable floor, open doors, traps and exits.
*/
static bool open_tile(const Room *board, Vec2 tile)
{
    TileType type;
    if (tile.x < 0 || tile.x >= ROOM_WIDTH || tile.y < 0 || tile.y >= ROOM_HEIGHT)
        return false;
    type = board->room[tile.y][tile.x].type;
    return type == NORMAL || type == OPENDOOR || type == NOISETRAP || type == EXIT;
}

/*----- Function: fill_room -----
 PURPOSE: Prepare a known room for isolated path tests.
 INPUT: Tile type to fill.
 OUTPUT: Reset doors, revision and initialized path metadata.
*/
static void fill_room(TileType type)
{
    int x, y;
    memset(&room, 0, sizeof(room));
    for (y = 0; y < ROOM_HEIGHT; y++)
        for (x = 0; x < ROOM_WIDTH; x++) room.room[y][x].type = type;
    init_path(&path);
}

/*----- Function: finish_path -----
 PURPOSE: Simulate game ticks with a finite work budget and completion guard.
 INPUT: Active path and tile-work budget per tick.
 OUTPUT: Completed path, or a test failure if progress stalls.
*/
static void finish_path(Path *field, int budget)
{
    int ticks = 0;
    while (!path_ready(field) && ticks++ < PATH_TILES * 4) tick_path(field, budget);
    check(path_ready(field), "bounded search eventually completes");
}

/*----- Function: time_path_work -----
 PURPOSE: Average full path-generation work without checks, output or tick waits.
 INPUT: Board and walkable target, with room initialization already completed.
 OUTPUT: Visited tiles, approximate milliseconds/build and required work batches.
         Timing includes initialization, clearing, BFS and loop overhead.
*/
static void time_path_work(const Room *board, Vec2 target)
{
    int run, batches = 0;
    UINT32 start, elapsed, tenths, scheduled;
    start = get_time();
    for (run = 0; run < TIMING_RUNS; run++) {
        init_path(&path);
        request_path(&path, board, target);
        batches = 0;
        while (!path_ready(&path) && batches < PATH_TILES * 4) {
            tick_path(&path, PATH_WORK_PER_TICK);
            batches++;
        }
        if (!path_ready(&path)) break;
    }
    elapsed = get_time() - start;
    check(run == TIMING_RUNS, "timed builds complete");
    tenths = elapsed * 10000 / (TICKS_PER_SECOND * TIMING_RUNS);
    scheduled = (unsigned long)batches * 1000 / TICKS_PER_SECOND;
    printf("%u tiles, ", (unsigned int)path.tail);
    if (elapsed == 0)
        printf("below clock resolution, ");
    else
        printf("~%lu.%lu ms work/build, ", tenths / 10, tenths % 10);
    printf("%d batches (~%lu ms at 70 Hz)\n", batches, scheduled);
}

/*----- Function: time_paced_path -----
 PURPOSE: Measure wall-clock completion when path work runs once per clock tick.
 INPUT: Board and walkable target.
 OUTPUT: Observed clock ticks, milliseconds and number of work batches.
         Busy-waits between ticks, matching the game's observed-tick policy.
*/
static void time_paced_path(const Room *board, Vec2 target)
{
    int batches = 0;
    UINT32 start, previous, now, elapsed;
    start = previous = get_time();
    init_path(&path);
    request_path(&path, board, target);
    while (!path_ready(&path) && batches < PATH_TILES * 4) {
        now = get_time();
        if (now == previous) continue;
        previous = now;
        tick_path(&path, PATH_WORK_PER_TICK);
        batches++;
    }
    elapsed = get_time() - start;
    check(path_ready(&path), "paced build completes");
    printf("Paced open room: %d batches, %lu ticks (~%lu ms elapsed)\n",
           batches, elapsed, elapsed * 1000 / TICKS_PER_SECOND);
}

/*----- Function: time_paths -----
 PURPOSE: Benchmark an open room and all ten exported room layouts.
 INPUT: None.
 OUTPUT: Timings before the slower regression checks. Checks are never timed.
*/
static void time_paths(void)
{
    int index, x, y;
    bool found;
    Vec2 target = tile_at(ROOM_WIDTH / 2, ROOM_HEIGHT / 2);
    const Room *board;
    printf("Path timing: %d builds/sample, %d operations/batch.\n",
           TIMING_RUNS, PATH_WORK_PER_TICK);
    printf("Work time excludes tick waits; 70 Hz clock, about 14 ms resolution.\n");
    fill_room(NORMAL);
    printf("Open room: ");
    time_path_work(&room, target);
    time_paced_path(&room, target);
    init_map(&model.map);
    for (index = 0; index < ROOM_COUNT; index++) {
        board = &model.map.rooms[index];
        found = false;
        for (y = 0; y < ROOM_HEIGHT && !found; y++) {
            for (x = 0; x < ROOM_WIDTH && !found; x++) {
                target = tile_at(x, y);
                found = open_tile(board, target);
            }
        }
        check(found, "timed room has a walkable target");
        printf("Room %d: ", index);
        time_path_work(board, target);
    }
    printf("Running route/model checks (not timed)...\n");
}

/*----- Function: reference_distances -----
 PURPOSE: Independently compute reachability/shortest lengths for comparison.
 INPUT: Board and target.
 OUTPUT: Distance grid used only by this standalone test program.
*/
static void reference_distances(const Room *board, Vec2 target)
{
    int x, y, head = 0, tail = 0;
    Direction direction;
    Vec2 tile, next;
    for (y = 0; y < ROOM_HEIGHT; y++)
        for (x = 0; x < ROOM_WIDTH; x++) distance[y][x] = -1;
    distance[target.y][target.x] = 0;
    queue[tail++] = target;
    while (head < tail) {
        tile = queue[head++];
        for (direction = NORTH; direction <= WEST; direction++) {
            next = step_tile(tile, direction);
            if (!open_tile(board, next) || distance[next.y][next.x] >= 0) continue;
            distance[next.y][next.x] = distance[tile.y][tile.x] + 1;
            queue[tail++] = next;
        }
    }
}

/*----- Function: verify_field -----
 PURPOSE: Check every reachable route for loops, collisions and target arrival.
 INPUT: Completed path; shortest flag is false after intentional trail updates.
 OUTPUT: All routes validated against independent reachability information.
*/
static void verify_field(const Path *field, bool shortest)
{
    int x, y, length;
    Vec2 tile;
    Direction direction;
    reference_distances(field->room, field->target);
    for (y = 0; y < ROOM_HEIGHT; y++) {
        for (x = 0; x < ROOM_WIDTH; x++) {
            tile = tile_at(x, y);
            if (distance[y][x] < 0) {
                check(!path_direction(field, tile, &direction), "unreachable tiles give no step");
                continue;
            }
            length = 0;
            while (tile.x != field->target.x || tile.y != field->target.y) {
                check(path_direction(field, tile, &direction), "reachable tile has a step");
                tile = step_tile(tile, direction);
                check(open_tile(field->room, tile), "route stays on walkable tiles");
                check(++length < PATH_TILES, "route cannot contain a loop");
            }
            check(!path_direction(field, tile, &direction), "target has no outgoing arrow");
            if (shortest) check(length == distance[y][x], "initial BFS routes are shortest");
        }
    }
}

/*----- Function: test_trail -----
 PURPOSE: Exercise two-byte updates, revisits and multi-tile rerooting.
 INPUT: None.
 OUTPUT: Validated routes before and after target movement.
*/
static void test_trail(void)
{
    UINT8 before[ROOM_HEIGHT][ROOM_WIDTH];
    int x, y, changed, i;
    Vec2 target = tile_at(20, 12);
    Direction direction;
    fill_room(NORMAL);
    request_path(&path, &room, target);
    tick_path(&path, 32);
    check(path.cleared == 32 && !path_ready(&path), "clearing is budgeted");
    check(!path_direction(&path, tile_at(0, 0), &direction), "partial field cannot be followed");
    tick_path(&path, 0);
    check(path.cleared == 32, "zero budget does no work");
    finish_path(&path, 32);
    check(path.tail == PATH_TILES, "full open room queued once per tile");
    verify_field(&path, true);
    memcpy(before, path.direction, sizeof(before));
    target.x++;
    request_path(&path, &room, target);
    changed = 0;
    for (y = 0; y < ROOM_HEIGHT; y++)
        for (x = 0; x < ROOM_WIDTH; x++)
            if (before[y][x] != path.direction[y][x]) changed++;
    check(changed == 2 && path_ready(&path), "adjacent movement changes exactly two bytes");
    target.x--;
    request_path(&path, &room, target);
    verify_field(&path, false);
    for (i = 0; i < 200; i++) {
        direction = (Direction)(rand() % 4);
        if (open_tile(&room, step_tile(target, direction))) {
            target = step_tile(target, direction);
            request_path(&path, &room, target);
            check(path_ready(&path), "adjacent trail update stays ready");
        }
    }
    verify_field(&path, false);
    request_path(&path, &room, tile_at(39, 24));
    check(!path_ready(&path), "long move waits for incremental reversal");
    tick_path(&path, 1);
    request_path(&path, &room, tile_at(0, 0));
    finish_path(&path, 1);
    check(path.target.x == 0 && path.target.y == 0, "movement during reversal retained");
    verify_field(&path, false);
}

/*----- Function: test_moving_search -----
 PURPOSE: Ensure a moving target does not continually restart initial BFS.
 INPUT: None.
 OUTPUT: Search finishes while the cat keeps moving, including during clearing.
*/
static void test_moving_search(void)
{
    int ticks = 0;
    Vec2 target = tile_at(10, 10);
    fill_room(NORMAL);
    request_path(&path, &room, target);
    do {
        target.x = target.x == 10 ? 11 : 10;
        request_path(&path, &room, target);
        tick_path(&path, 32);
        check(++ticks < 200, "moving cat cannot starve initial search");
    } while (!path_ready(&path));
    check(path.target.x == target.x, "search catches up to latest target");
    verify_field(&path, false);
}

/*----- Function: test_doors -----
 PURPOSE: Exercise opening/closing, disconnected areas and in-progress rebuilds.
 INPUT: None.
 OUTPUT: Door revisions trigger full searches and both door halves change.
*/
static void test_doors(void)
{
    int x, y;
    Terminal *terminal;
    Direction direction;
    fill_room(WALL);
    for (y = 10; y <= 11; y++)
        for (x = 0; x < ROOM_WIDTH; x++) room.room[y][x].type = NORMAL;
    terminal = &room.terminals[0];
    terminal->doors[0] = &room.room[10][20];
    terminal->doors[1] = &room.room[11][20];
    terminal->pathRevision = &room.pathRevision;
    doorOpen(terminal);
    request_path(&path, &room, tile_at(1, 10));
    finish_path(&path, 32);
    check(path_direction(&path, tile_at(39, 10), &direction), "open door connects room");
    doorClose(terminal);
    check(room.room[10][20].type == CLOSEDDOOR &&
          room.room[11][20].type == CLOSEDDOOR, "both halves close");
    check(!path_ready(&path), "door change immediately invalidates field");
    tick_path(&path, 1);
    check(path.state == PATH_CLEAR && path.cleared == 1, "door rebuild is incremental");
    finish_path(&path, 32);
    check(!path_direction(&path, tile_at(39, 10), &direction), "closed door disconnects room");
    verify_field(&path, true);
    doorOpen(terminal);
    tick_path(&path, 1);
    doorClose(terminal);
    tick_path(&path, 1);
    check(path.cleared == 1, "door change restarts an unfinished rebuild");
    doorOpen(terminal);
    finish_path(&path, 32);
    verify_field(&path, true);
    doorOpen(terminal);
    check(path_ready(&path), "opening an already open door does not rebuild");
    request_path(&path, &room, tile_at(39, 11));
    tick_path(&path, 1);
    doorClose(terminal);
    finish_path(&path, 32);
    verify_field(&path, true);
    request_path(&path, &room, tile_at(1, 10));
    check(path.state == PATH_CLEAR, "target entering disconnected component rebuilds");
    finish_path(&path, 32);
    verify_field(&path, true);
}

/*----- Function: test_targets -----
 PURPOSE: Check stable cat selection, location events, room changes and removal.
 INPUT: None.
 OUTPUT: Exactly one cat target flag, and a field for the selected cat's room.
*/
static void test_targets(void)
{
    int i;
    Direction direction;
    memset(&model, 0, sizeof(model));
    init_map(&model.map);
    initCat(&model.cats[0], &model.map);
    check(!model.cats[0].target, "cat initialization clears target flag");
    initCopyCat(&model.copycat, &model.map);
    check(model.copycat.targetCat == 0 && model.copycat.path.state == PATH_IDLE,
          "copycat initialization resets path and target");
    for (i = 0; i < 2; i++) {
        model.cats[i].found = true;
        model.cats[i].mapCoords = tile_at(22, 12);
        model.cats[i].roomCoords = tile_at(1, 3);
        model.player.playerCats[i] = &model.cats[i];
    }
    init_path(&model.copycat.path);
    tick_copycat_path(&model);
    check(model.copycat.targetCat == &model.cats[0] && model.cats[0].target,
          "first following cat selected and marked");
    model.player.playerCats[0] = &model.cats[1];
    model.player.playerCats[1] = &model.cats[0];
    tick_copycat_path(&model);
    check(model.copycat.targetCat == &model.cats[0] && !model.cats[1].target,
          "reordering cats does not change the target");
    model.cats[0].mapCoords = tile_at(23, 12);
    tick_copycat_path(&model);
    check(model.copycat.path.requested.x == 23, "cat movement requests location update");
    check(model.copycat.path.cleared == PATH_WORK_PER_TICK * 3,
          "tick handler budgets work without restarting on movement");
    finish_path(&model.copycat.path, 32);
    model.copycat.roomCoords = tile_at(1, 3);
    model.copycat.position = tile_at(22, 12);
    check(copycat_direction(&model.copycat, &direction), "copycat can read completed route");
    model.copycat.roomCoords = tile_at(0, 0);
    check(!copycat_direction(&model.copycat, &direction), "no cross-room field lookup");
    model.cats[0].roomCoords = tile_at(0, 0);
    check(!copycat_direction(&model.copycat, &direction),
          "room transition cannot read previous room's field before its event");
    model.cats[0].mapCoords = tile_at(1, 1);
    model.map.rooms[0].room[1][1].type = NORMAL;
    tick_copycat_path(&model);
    check(model.copycat.path.room == &model.map.rooms[0] && !path_ready(&model.copycat.path),
          "cat room change schedules full rebuild");
    model.player.playerCats[1] = 0;
    tick_copycat_path(&model);
    check(!model.cats[0].target && model.cats[1].target, "removed cat releases target lock");
    model.player.playerCats[0] = 0;
    tick_copycat_path(&model);
    check(model.copycat.targetCat == 0 && !model.cats[1].target &&
          model.copycat.path.state == PATH_IDLE, "no following cats cancels path");
}

/*----- Function: test_maps -----
 PURPOSE: Validate all exported rooms and randomized complex/disconnected rooms.
 INPUT: None; random seed fixed by main.
 OUTPUT: Initial BFS reachability and shortest paths match the reference.
*/
static void test_maps(void)
{
    int index, x, y;
    Vec2 target = tile_at(1, 1);
    const Room *board;
    init_map(&model.map);
    for (index = 0; index < ROOM_COUNT + 30; index++) {
        if (index < ROOM_COUNT) {
            board = &model.map.rooms[index];
            for (y = 0; y < ROOM_HEIGHT; y++)
                for (x = 0; x < ROOM_WIDTH; x++)
                    if (open_tile(board, tile_at(x, y))) target = tile_at(x, y);
        } else {
            fill_room(NORMAL);
            for (y = 0; y < ROOM_HEIGHT; y++)
                for (x = 0; x < ROOM_WIDTH; x++)
                    room.room[y][x].type = (rand() % 3 == 0) ? WALL : NORMAL;
            target = tile_at(rand() % ROOM_WIDTH, rand() % ROOM_HEIGHT);
            room.room[target.y][target.x].type = NORMAL;
            board = &room;
        }
        init_path(&path);
        request_path(&path, board, target);
        finish_path(&path, 32);
        verify_field(&path, true);
    }
}

/*----- Function: test_bounds -----
 PURPOSE: Check invalid targets, collision types and rejected direction queries.
 INPUT: None.
 OUTPUT: No out-of-room accesses and no steps onto protected/solid tiles.
*/
static void test_bounds(void)
{
    Direction direction = WEST;
    int x;
    fill_room(NORMAL);
    for (x = 0; x < 10; x++) room.room[0][x].type = (TileType)x;
    request_path(&path, &room, tile_at(10, 0));
    finish_path(&path, 32);
    verify_field(&path, true);
    check(!path_direction(&path, tile_at(-1, 0), &direction), "negative coordinate rejected");
    check(!path_direction(&path, tile_at(40, 0), &direction), "right edge rejected");
    check(!path_direction(&path, tile_at(0, 25), &direction), "bottom edge rejected");
    check(!path_direction(&path, tile_at(10, 1), 0), "null output rejected");
    request_path(&path, &room, tile_at(1, 0));
    check(path.state == PATH_IDLE, "safe tile cannot be a copycat target");
    request_path(&path, 0, tile_at(0, 0));
    tick_path(&path, 32);
    check(!path_ready(&path), "missing room safely cancels field");
    request_path(&path, &room, tile_at(-1, 0));
    check(path.state == PATH_IDLE, "invalid target safely cancels field");
}

/*----- Function: main -----
 PURPOSE: Time path generation, then run standalone pathfinding/model tests.
 INPUT: None.
 OUTPUT: Check count and success status, or first failure.
*/
int main(void)
{
    srand(1234);
    time_paths();
    test_trail();
    test_moving_search();
    test_doors();
    test_targets();
    test_maps();
    test_bounds();
    printf("Path checks passed: %lu\n", checks);
    return 0;
}
