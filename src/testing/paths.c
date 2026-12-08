#include "common.h"
#include "../model/model.h"
#include "../event/events.h"
#include <stdio.h>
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
static Path path;

void play_door_open(void)
{
}

static void finish_path(void)
{
    int batch;

    batch = 0;
    while (!path_ready(&path) && batch < 200)
    {
        tick_path(&path, PATH_WORK_PER_TICK);
        batch++;
    }
    /* Data: Current requested path; PATH_WORK_PER_TICK work per batch; limit 200 batches. */
    show_number("Search finished within 200 batches", 1, path_ready(&path));
}

static void show_direction(int column, int row, Direction expected)
{
    Vec2 position;
    Direction direction;
    bool available;

    position.x = column;
    position.y = row;
    direction = NORTH;
    available = path_direction(&path, position, &direction);
    printf("Direction at tile (%d,%d)\n", column, row);
    /* Data: Query tile (column,row); expected direction is passed by the caller. */
    show_number("Direction is available", 1, available);
    if (available)
    {
        /* Data: Query tile (column,row); expected direction is passed by the caller. */
        show_number("Direction value", expected, direction);
    }
}

static void test_open_room(void)
{
    Vec2 target;
    Direction direction;

    begin_test_section("Path budget tests (P01)"); /* Data: Floor-only room 4; target (20,12); budgets 0, -1 and 1. */
    memset(&model, 0, sizeof(model));
    init_path(&path);
    show_number("New path is idle", PATH_IDLE, path.state); /* Data: Zeroed model; init_path(&path). */
    target.x = 20;
    target.y = 12;
    request_path(&path, &model.map.rooms[4], target);
    tick_path(&path, 0);
    /* Data: Requested target (20,12), room 4; work budget=0. */
    show_number("Zero budget clears no tiles", 0, path.cleared);
    tick_path(&path, -1);
    show_number("Negative budget clears no tiles", 0, path.cleared); /* Data: The same request; work budget=-1. */
    tick_path(&path, 1);
    show_number("One operation clears one tile", 1, path.cleared); /* Data: The same request; work budget=1. */
    finish_path();
    pause_tests();
    begin_test_section("Cardinal Lookups (P02)"); /* Data: Floor-only room 4; target (20,12); budgets 0, -1 and 1. */
    show_direction(19, 12, EAST); /* Data: Source (19,12); current target and field set immediately above. */
    show_direction(20, 11, SOUTH); /* Data: Source (20,11); current target and field set immediately above. */
    show_direction(21, 12, WEST); /* Data: Source (21,12); current target and field set immediately above. */
    show_direction(20, 13, NORTH); /* Data: Source (20,13); current target and field set immediately above. */
    /* Data: Query the target tile (20,12) after BFS completes. */
    show_number("Target has no next step", 0, path_direction(&path, target, &direction));
    pause_tests();
}

static void test_target_changes(void)
{
    Vec2 target;
    Terminal *terminal;

    /* Data: Room 4 targets (21,12), then (30,12); door close/open and room changes. */
    begin_test_section("Room updates and target changes (P03)");
    target.x = 21;
    target.y = 12;
    request_path(&path, &model.map.rooms[4], target);
    finish_path();
    show_direction(20, 12, EAST); /* Data: Source (20,12); current target and field set immediately above. */
    target.x = 30;
    request_path(&path, &model.map.rooms[4], target);
    finish_path();
    show_direction(29, 12, EAST); /* Data: Source (29,12); current target and field set immediately above. */
    terminal = &model.map.rooms[4].terminal;
    terminal->doors[0] = &model.map.rooms[4].room[1][1];
    terminal->doors[1] = &model.map.rooms[4].room[1][2];
    terminal->pathRevision = &model.map.rooms[4].pathRevision;
    doorClose(terminal);
    /* Data: Ready field; close door halves at (1,1)/(2,1). */
    show_number("Closing door invalidates field", 0, path_ready(&path));
    tick_path(&path, 1);
    /* Data: Door revision changed; tick_path budget=1. */
    show_number("Rebuild starts with one cleared tile", 1, path.cleared);
    finish_path();
    doorOpen(terminal);
    /* Data: Rebuilt field with closed door; call doorOpen(). */
    show_number("Opening door invalidates field", 0, path_ready(&path));
    finish_path();
    request_path(&path, &model.map.rooms[5], target);
    /* Data: Target (30,12); change from room 4 to room 5. */
    show_number("Room change requests clearing", PATH_CLEAR, path.state);
    request_path(&path, 0, target);
    /* Data: request_path room=NULL, target=(30,12). */
    show_number("Missing room returns to idle", PATH_IDLE, path.state);
    pause_tests();
}

static void test_unreachable_tiles(void)
{
    Vec2 target;
    Vec2 position;
    Direction direction;
    int row;

    /* Data: Room 4: WALL column x=10; target (20,12); queries (5,12)/(10,12)/(-1,12). */
    begin_test_section("walls and unreachable tiles (P04)");
    for (row = 0; row < ROOM_HEIGHT; row++)
    {
        model.map.rooms[4].room[row][10].type = WALL;
    }
    init_path(&path);
    target.x = 20;
    target.y = 12;
    request_path(&path, &model.map.rooms[4], target);
    finish_path();
    position.x = 5;
    position.y = 12;
    /* Data: WALL column x=10; query (5,12), target (20,12). */
    show_number("Disconnected tile", 0, path_direction(&path, position, &direction));
    position.x = 10;
    /* Data: Query (10,12), on the dividing WALL column. */
    show_number("Wall tile", 0, path_direction(&path, position, &direction));
    position.x = -1;
    /* Data: Query source tile (-1,12). */
    show_number("Off-board source", 0, path_direction(&path, position, &direction));
    target.x = 10;
    request_path(&path, &model.map.rooms[4], target);
    /* Data: Request target (10,12), on the WALL column. */
    show_number("Blocked target is rejected", PATH_IDLE, path.state);
    pause_tests();
}

static void test_copycat_target(void)
{
    /* Data: Two found cats; reorder their pointers, remove the target, then empty the list. */
    begin_test_section("Copycat target ownership (P05)");
    memset(&model, 0, sizeof(model));
    init_path(&model.copycat.path);
    model.cats[0].found = true;
    model.cats[1].found = true;
    model.player.playerCats[0] = &model.cats[0];
    model.player.playerCats[1] = &model.cats[1];
    tick_copycat_path(&model);
    /* Data: Found cats 0/1 in that order; no previous copycat target. */
    show_number("First cat selected", 1, model.copycat.targetCat == &model.cats[0]);
    model.player.playerCats[0] = &model.cats[1];
    model.player.playerCats[1] = &model.cats[0];
    tick_copycat_path(&model);
    /* Data: Target is cat 0; swap the two following pointers. */
    show_number("Reordering preserves target", 1, model.copycat.targetCat == &model.cats[0]);
    model.player.playerCats[1] = 0;
    tick_copycat_path(&model);
    /* Data: Following list becomes [cat 1,NULL]; old target is cat 0. */
    show_number("Removed target replaced", 1, model.copycat.targetCat == &model.cats[1]);
    model.player.playerCats[0] = 0;
    tick_copycat_path(&model);
    /* Data: Clear the final following pointer. */
    show_number("Empty list clears target", 1, model.copycat.targetCat == 0);
    pause_tests();
}

static void test_copycat_lookup(void)
{
    Direction direction;
    int batch;

    /* Data: Copycat (1,0), target cat (0,0), initially both in room (0,0). */
    begin_test_section("Copycat direction lookup (P06)");
    memset(&model, 0, sizeof(model));
    init_path(&model.copycat.path);
    model.copycat.position.x = 1;
    setCopyCatTarget(&model.copycat, &model.cats[0], &model.map);
    batch = 0;
    while (!path_ready(&model.copycat.path) && batch < 200)
    {
        tick_path(&model.copycat.path, PATH_WORK_PER_TICK);
        batch++;
    }
    direction = NORTH;
    /* Data: Copycat (1,0), cat (0,0), room (0,0); completed field. */
    show_number("Same-room direction exists", 1, copycat_direction(&model.copycat, &direction));
    /* Data: The same successful direction lookup from (1,0) to (0,0). */
    show_number("Direction points west", WEST, direction);
    model.copycat.roomCoords.x = 1;
    /* Data: Keep the field; move copycat room column from 0 to 1. */
    show_number("Different-room direction rejected", 0, copycat_direction(&model.copycat, &direction));
    pause_tests();
}

int main(void)
{
    test_open_room();
    test_target_changes();
    test_unreachable_tiles();
    test_copycat_target();
    test_copycat_lookup();
    /* Encounter state transitions are covered by models.c; inspect movement in Steem. */
    return 0;
}
