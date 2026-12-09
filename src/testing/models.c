#include "common.h"
#include "../model/model.h"
#include "../event/events.h"
#include <stdio.h>
#include <stdlib.h>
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
static int door_sound_requests;
static int click_sound_requests;

void play_door_open(void)
{
    door_sound_requests++;
}

void play_click(void)
{
    click_sound_requests++;
}

void play_cat_meow(void)
{
    /* Pickup audio has a separate effects driver. */
}

static void reset_model(void)
{
    memset(&model, 0, sizeof(model));
    initPlayer(&model.player);
    model.player.roomCoords.x = 1;
    model.player.roomCoords.y = 1;
    model.player.mapCoords.x = 20;
    model.player.mapCoords.y = 12;
    door_sound_requests = 0;
    click_sound_requests = 0;
}

static void test_initialization(void)
{
    Vec2 coordinates;

    /* Data: Fresh initPlayer(); room 9 lookup and missing room coordinates. */
    begin_test_section("Player and room initialization (M01)");
    initPlayer(&model.player);
    show_number("Starting room column", 1, model.player.roomCoords.x); /* Data: Fresh initPlayer(). */
    show_number("Startup protects three room entries", 3, model.player.graceRooms); /* Data: Fresh initPlayer(). */
    show_number("Starting room row", 3, model.player.roomCoords.y); /* Data: Fresh initPlayer(). */
    show_number("Starting tile column", 22, model.player.mapCoords.x); /* Data: Fresh initPlayer(). */
    /* Data: Fresh initPlayer(); no movement requests. */
    show_number("Movement cooldown initially ready", 0, model.player.move_timer);
    /* Data: Fresh initPlayer() before any bin interaction. */
    show_number("Player initially has no active bin", 1, model.player.activeDispos == NULL);
    coordinates = getRoomCoords(9);
    /* Data: getRoomCoords(9), then map_room_at(). */
    show_number("Room 9 lookup", 1,
                map_room_at(&model.map, coordinates) == &model.map.rooms[9]);
    coordinates.x = 0;
    coordinates.y = 3;
    show_number("Missing bottom-left room", 1,
                map_room_at(&model.map, coordinates) == 0); /* Data: Room coordinates (0,3). */
    coordinates.x = -1;
    coordinates.y = 0;
    show_number("Negative room column", 1,
                map_room_at(&model.map, coordinates) == 0); /* Data: Room coordinates (-1,0). */
    pause_tests();
}

static void test_tile_lookup(void)
{
    Vec2 room;
    Vec2 position;
    /* Data: Room 4 corners, off-board coordinates, missing room and null map. */
    begin_test_section("Tile lookup Limits (M02)");
    initPlayer(&model.player);
    show_number("Player's current tile", 1,
                tileAt(&model.map, model.player.roomCoords, model.player.mapCoords) ==
                &model.map.rooms[9].room[12][22]); /* Data: Fresh player: room (1,3), tile (22,12). */
    room = getRoomCoords(4);
    position.x = 0;
    position.y = 0;
    /* Data: Room (1,1), tile (0,0). */
    show_number("First tile in room", 1,
                tileAt(&model.map, room, position) == &model.map.rooms[4].room[0][0]);
    position.x = ROOM_WIDTH - 1;
    position.y = ROOM_HEIGHT - 1;
    /* Data: Room (1,1), tile (39,24). */
    show_number("Last tile in room", 1,
                tileAt(&model.map, room, position) == &model.map.rooms[4].room[24][39]);
    position.x = ROOM_WIDTH;
    /* Data: Room (1,1), tile (40,24). */
    show_number("Column past right edge", 1, tileAt(&model.map, room, position) == 0);
    position.x = -1;
    show_number("Negative column", 1, tileAt(&model.map, room, position) == 0); /* Data: Room (1,1), tile (-1,24). */
    position.x = 0;
    position.y = ROOM_HEIGHT;
    /* Data: Room (1,1), tile (0,25). */
    show_number("Row past bottom edge", 1, tileAt(&model.map, room, position) == 0);
    position.y = 0;
    room.x = 0;
    room.y = 3;
    show_number("Missing room", 1, tileAt(&model.map, room, position) == 0); /* Data: Room (0,3), tile (0,0). */
    show_number("Null map", 1, tileAt(0, room, position) == 0); /* Data: map=NULL; room (0,3), tile (0,0). */
    pause_tests();
}

static void test_movement(void)
{
    Vec2 movement;
    TileType blocked_types[3] = {
        WALL,
        CLOSEDDOOR,
        ELEVATOR
    };
    int blocked_index;

    begin_test_section("Movement and collisions (M03)"); /* Data: Player (20,12), room (1,1); east step (1,0). */
    reset_model();
    movement.x = 1;
    movement.y = 0;
    /* Data: Player (20,12), room (1,1); east step (1,0). */
    show_number("Move east onto floor", 1,
                movePlayer(movement, &model.player, &model.map));
    /* Data: Successful east step from (20,12) onto NORMAL. */
    show_number("Player column after floor move", 21, model.player.mapCoords.x);
    for (blocked_index = 0; blocked_index < 3; blocked_index++)
    {
        model.map.rooms[4].room[12][22].type = blocked_types[blocked_index];
        printf("Destination tile type: %d\n", blocked_types[blocked_index]);
        /* Data: Player (21,12); destination (22,12) cycles WALL/CLOSEDDOOR/ELEVATOR. */
        show_number("Solid tile rejects movement", 0,
                    movePlayer(movement, &model.player, &model.map));
    }
    movement.y = 1;
    show_number("Diagonal vector rejected", 0,
                movePlayer(movement, &model.player, &model.map)); /* Data: Movement vector (1,1). */
    movement.x = 0;
    movement.y = 0;
    show_number("Zero vector rejected", 0,
                movePlayer(movement, &model.player, &model.map)); /* Data: Movement vector (0,0). */
    pause_tests();
}

static void test_room_edges(void)
{
    Vec2 movement;

    /* Data: Player at room (1,1) east edge, then a SAFE destination. */
    begin_test_section("Room transitions and safe tiles (M04)");
    reset_model();
    movement.x = 1;
    movement.y = 0;
    model.player.mapCoords.x = ROOM_WIDTH - 1;
    show_number("Cross east into next room", 1,
                movePlayer(movement, &model.player, &model.map)); /* Data: Tile (39,12), room (1,1); movement (1,0). */
    /* Data: East crossing from room (1,1), tile (39,12). */
    show_number("New room column", 2, model.player.roomCoords.x);
    /* Data: East crossing from room (1,1), tile (39,12). */
    show_number("Wrapped tile column", 0, model.player.mapCoords.x);
    model.player.mapCoords.x = ROOM_WIDTH - 1;
    show_number("Cannot cross beyond map", 0,
                movePlayer(movement, &model.player, &model.map)); /* Data: Tile (39,12), room (2,1); movement (1,0). */
    reset_model();
    model.map.rooms[4].room[12][21].type = SAFE;
    movePlayer(movement, &model.player, &model.map);
    /* Data: Player (20,12), flashlight off; move east onto SAFE at (21,12). */
    show_number("Safe flag on safe tile", 1, model.player.safe);
    movePlayer(movement, &model.player, &model.map);
    /* Data: Move east from SAFE (21,12) onto NORMAL (22,12). */
    show_number("Safe flag clears on floor", 0, model.player.safe);
    pause_tests();
}

static void test_requests(void)
{
    /* Data: Idle player at (20,12), facing NORTH, flashlight off. */
    begin_test_section("Movement requests only, without changes (M05)");
    reset_model();
    movement_request(true, EAST, &model);
    /* Data: movement_request(true, EAST), without ticking movement. */
    show_number("East request byte", 129, model.player.move_request);
    /* Data: Player column 20; publish an active EAST request only. */
    show_number("Request does not move the player", 20, model.player.mapCoords.x);
    movement_request(false, EAST, &model);
    show_number("Stop request byte", 0, model.player.move_request); /* Data: movement_request(false, EAST). */
    turn_request(&model.player, false);
    show_number("North turns left to west", WEST, model.player.lookDir); /* Data: NORTH facing; turn_request(false). */
    look_dir_request(&model.player, true);
    /* Data: WEST facing; look_dir_request(true). */
    show_number("West turns right to north", NORTH, model.player.lookDir);
    sprint_request(&model.player, true);
    /* Data: sprint_request(true), with full stamina. */
    show_number("Sprint divisor", SPRINT_SPEED, model.player.speed);
    sprint_request(&model.player, false);
    /* Data: sprint_request(false), after the sprint request. */
    show_number("Walking divisor", WALK_SPEED, model.player.speed);
    flashlight_toggle_request(&model.player);
    /* Data: Flashlight initially false; one toggle request. */
    show_number("Flashlight toggles on", 1, model.player.flashlight);
    /* Data: Click counter starts at zero; one flashlight toggle. */
    show_number("One click requested for toggle", 1, click_sound_requests);
    pause_tests();
}

static void test_following(void)
{
    Vec2 previous_position;
    Vec2 previous_room;

    /* Data: Empty list, then cat 0 and cat 1; pass previous player tiles. */
    begin_test_section("Cats following the player (M06)");
    reset_model();
    previous_position = model.player.mapCoords;
    previous_room = model.player.roomCoords;
    follow(previous_position, previous_room, model.player.playerCats);
    show_number("Empty following list remains empty", 1,
                model.player.playerCats[0] == 0); /* Data: All eight following pointers are NULL. */
    model.cats[0].found = true;
    model.cats[0].mapCoords.x = 18;
    model.cats[0].roomCoords.x = 0;
    model.player.playerCats[0] = &model.cats[0];
    follow(previous_position, previous_room, model.player.playerCats);
    /* Data: Found cat 0 at column 18; destination player tile (20,12). */
    show_number("First cat inherits player column", 20, model.cats[0].mapCoords.x);
    model.cats[1].found = true;
    model.player.playerCats[1] = &model.cats[1];
    previous_position.x = 0;
    previous_room.x = 2;
    follow(previous_position, previous_room, model.player.playerCats);
    /* Data: Destination column 0 in room (2,1). */
    show_number("First cat inherits new room", 2, model.cats[0].roomCoords.x);
    /* Data: Two found cats; pass cat 0's old (20,12) to cat 1. */
    show_number("Second cat inherits old first-cat column", 20, model.cats[1].mapCoords.x);
    /* Data: Cat 0 was in room (1,1) before the two-cat update. */
    show_number("Second cat inherits old first-cat room", 1, model.cats[1].roomCoords.x);
    pause_tests();
}

/*----- Function: test_following_directions -----
 PURPOSE: Inspect four movement directions, room crossings and stationary facing.
 INPUT: Known old/new tiles for one following cat.
 OUTPUT: Facing matches travel, including entry into the starting room.
*/
static void test_following_directions(void)
{
    static const Vec2 old_positions[8] = {
        {20, 12}, {20, 12}, {20, 12}, {20, 12},
        {20, 0}, {39, 12}, {20, 24}, {0, 12}
    };
    static const Vec2 next_positions[8] = {
        {20, 11}, {21, 12}, {20, 13}, {19, 12},
        {20, 24}, {0, 12}, {20, 0}, {39, 12}
    };
    static const Vec2 next_rooms[8] = {
        {1, 1}, {1, 1}, {1, 1}, {1, 1},
        {1, 0}, {2, 1}, {1, 2}, {0, 1}
    };
    Cat *cat;
    Vec2 destination, room;
    int case_index;
    /* Data: Eight old_positions/next_positions/next_rooms cases above. */
    begin_test_section("Following cat facing (M06b)");
    reset_model();
    cat = &model.cats[0];
    cat->found = true;
    model.player.playerCats[0] = cat;
    for (case_index = 0; case_index < 8; case_index++)
    {
        cat->mapCoords = old_positions[case_index];
        cat->roomCoords = model.player.roomCoords;
        cat->lookDir = SOUTH;
        follow(next_positions[case_index], next_rooms[case_index], model.player.playerCats);
        printf("Following case %d: 0=north, 1=east, 2=south, 3=west\n", case_index);
        /* Data: old_positions[case_index] -> next_positions[case_index]/next_rooms[case_index]. */
        show_number("Facing matches movement", case_index % 4, cat->lookDir);
    }
    follow(cat->mapCoords, cat->roomCoords, model.player.playerCats);
    /* Data: Call follow() again with the cat's unchanged tile and room. */
    show_number("Stationary cat retains west facing", WEST, cat->lookDir);
    show_number("Stationary cat is not moving", 0, cat->moving); /* Data: WEST-facing cat; unchanged destination. */
    cat->roomCoords = model.player.roomCoords;
    cat->roomCoords.y = 2;
    cat->mapCoords.x = 20;
    cat->mapCoords.y = 24;
    destination.x = 20;
    destination.y = 0;
    room = cat->roomCoords;
    room.y = 3;
    follow(destination, room, model.player.playerCats);
    /* Data: Found cat at (20,24), room (1,2); destination (20,0), room (1,3). */
    show_number("Following cat may enter starting room", 3, cat->roomCoords.y);
    /* Data: Found cat crosses south from room (1,2) to (1,3). */
    show_number("Starting-room entry faces south", SOUTH, cat->lookDir);
    pause_tests();
}

static void test_cat_initialization(void)
{
    const Room *room;
    TileType type;

    /* Data: Exported map; fresh player, cat and copycat; then pick up cat 0. */
    begin_test_section("Cat initialization (M07)");
    init_map(&model.map);
    initPlayer(&model.player);
    initCat(&model.cats[0], &model.map);
    room = map_room_at(&model.map, model.cats[0].roomCoords);
    type = room->room[model.cats[0].mapCoords.y][model.cats[0].mapCoords.x].type;
    /* Data: Fresh initCat() using the exported map. */
    show_number("Cat starts outside bunker", 1, model.cats[0].roomCoords.y < 3);
    /* Data: The randomly selected tile from initCat(). */
    show_number("Cat starts on allowed tile", 1, type == NORMAL || type == NOISETRAP);
    /* Data: Fresh initCat(), before picking the cat up. */
    show_number("Cat starts unfound", 0, model.cats[0].found);
    /* Data: The initial moveTimer chosen by initCat(). */
    show_number("Initial wandering wait is 5-20 seconds", 1,
                model.cats[0].moveTimer >= CAT_WANDER_MIN_TICKS &&
                model.cats[0].moveTimer <= CAT_WANDER_MAX_TICKS);
    initCopyCat(&model.copycat, &model.map);
    /* Data: Fresh initCopyCat() using the exported map. */
    show_number("Copycat initially hidden", 0, model.copycat.render);
    /* Data: Fresh initCopyCat(), before target selection. */
    show_number("Copycat initially has no target", 1, model.copycat.targetCat == 0);
    /* Data: Fresh unfound cat; empty playerCats; call catInteract(). */
    show_number("Pickup attaches cat to following list", 1,
                catInteract(&model.player, &model.cats[0]));
    show_number("Pickup marks cat found", 1, model.cats[0].found); /* Data: The same successful catInteract() pickup. */
    show_number("Following pointer selects picked-up cat", 1,
                model.player.playerCats[0] == &model.cats[0]); /* Data: The same pickup; inspect playerCats[0]. */
    pause_tests();
}

static void test_stamina(void)
{
    int tick;
    int maximum;

    /* Data: Full stamina, two active ticks, zero stamina and 69+1 recovery ticks. */
    begin_test_section("Stamina limits and timing (M08)");
    reset_model();
    maximum = model.player.staminaBar.staminaTotal;
    tick_staminabar(&model.player.staminaBar, true);
    /* Data: Fresh full stamina; active=true for one tick. */
    show_number("One active tick", maximum, model.player.staminaBar.stamina);
    tick_staminabar(&model.player.staminaBar, true);
    /* Data: Fresh full stamina; active=true for two ticks total. */
    show_number("Two active ticks", maximum - 1, model.player.staminaBar.stamina);
    model.player.staminaBar.stamina = 0;
    /* Data: Set stamina=0 after the active ticks. */
    show_number("Cannot run with empty stamina", 0, can_run(model.player.staminaBar));
    for (tick = 0; tick < 69; tick++)
    {
        tick_staminabar(&model.player.staminaBar, false);
    }
    /* Data: stamina=0; active=false for 69 ticks. */
    show_number("Still empty after 69 recovery ticks", 0, model.player.staminaBar.stamina);
    tick_staminabar(&model.player.staminaBar, false);
    /* Data: One more inactive tick after the 69-tick wait. */
    show_number("Recovery on tick 70", 1, model.player.staminaBar.stamina);
    model.player.staminaBar.stamina = maximum;
    tick_staminabar(&model.player.staminaBar, false);
    /* Data: stamina=staminaTotal; one inactive tick. */
    show_number("Recovery cannot exceed maximum", maximum, model.player.staminaBar.stamina);
    pause_tests();
}

static void test_doors(void)
{
    Terminal *terminal;

    /* Data: Room 4 doors (10,10)/(11,10); progress TERM_INTERACT-TERM_SPEED. */
    begin_test_section("Terminal and door events (M09)");
    reset_model();
    terminal = &model.map.rooms[4].terminal;
    terminal->doors[0] = &model.map.rooms[4].room[10][10];
    terminal->doors[1] = &model.map.rooms[4].room[10][11];
    terminal->pathRevision = &model.map.rooms[4].pathRevision;
    terminal->doors[0]->type = CLOSEDDOOR;
    terminal->doors[1]->type = CLOSEDDOOR;
    terminal->progress = TERM_INTERACT - TERM_SPEED;
    terminalInteract(terminal, true);
    /* Data: Closed door; progress=TERM_INTERACT-TERM_SPEED; hold for one tick. */
    show_number("Threshold opens left half", OPENDOOR, terminal->doors[0]->type);
    /* Data: The same threshold tick; inspect the second door half. */
    show_number("Threshold opens right half", OPENDOOR, terminal->doors[1]->type);
    /* Data: The same completed terminal interaction; inspect progress. */
    show_number("Completion stays full while held", TERM_INTERACT, terminal->progress);
    terminalInteract(terminal, true);
    /* Data: Terminal completed; call terminalInteract(true) again. */
    show_number("Continued hold does not toggle again", OPENDOOR, terminal->doors[0]->type);
    terminalInteract(terminal, false);
    /* Data: Completed terminal; terminalInteract(false). */
    show_number("Release resets progress", 0, terminal->progress);
    doorOpen(terminal);
    /* Data: Both door halves already OPENDOOR; call doorOpen(). */
    show_number("Opening an open door preserves revision", 1, model.map.rooms[4].pathRevision);
    toggleDoor(terminal);
    /* Data: Both halves OPENDOOR; call toggleDoor(). */
    show_number("Toggle closes door", CLOSEDDOOR, terminal->doors[0]->type);
    /* Data: Closed -> open at completion; release; open again; toggle closed. */
    show_number("Two actual changes request two sounds", 2, door_sound_requests);
    pause_tests();
}

static void test_terminal_use(void)
{
    Terminal *terminal;
    Vec2 movement;
    int tick;
    /* Data: Player (20,12), NORTH; terminal (20,11); hold/release interaction. */
    begin_test_section("Held terminal interaction (M10)");
    reset_model();
    terminal = &model.map.rooms[4].terminal;
    terminal->position.x = 20;
    terminal->position.y = 11;
    terminal->doors[0] = &model.map.rooms[4].room[8][10];
    terminal->doors[1] = &model.map.rooms[4].room[8][11];
    terminal->pathRevision = &model.map.rooms[4].pathRevision;
    terminal->doors[0]->type = CLOSEDDOOR;
    terminal->doors[1]->type = CLOSEDDOOR;
    model.map.rooms[4].room[11][20].type = TERMINAL;
    interact_request(&model, true);
    /* Data: Hold interaction for one tick, facing the adjacent terminal. */
    show_number("First tick advances once", TERM_SPEED, terminal->progress);
    /* Data: Player (20,12), NORTH; TERMINAL at (20,11); hold=true. */
    show_number("Terminal is selected", 1, model.player.activeTerminal == terminal);
    movement.x = 1;
    movement.y = 0;
    /* Data: Active terminal; attempt east movement (1,0). */
    show_number("Using terminal blocks movement", 0,
                movePlayer(movement, &model.player, &model.map));
    interact_request(&model, false);
    /* Data: Partial terminal progress; interact_request(false). */
    show_number("Release resets partial progress", 0, terminal->progress);
    model.player.lookDir = EAST;
    interact_request(&model, true);
    /* Data: Player faces EAST; terminal remains NORTH; hold=true. */
    show_number("Facing away does not select terminal", 1, model.player.activeTerminal == 0);
    interact_request(&model, false);
    model.player.lookDir = NORTH;
    for (tick = 0; tick < TERM_INTERACT; tick++)
    {
        interact_request(&model, true);
    }
    /* Data: NORTH-facing player; hold for TERM_INTERACT ticks. */
    show_number("Full hold opens the door", OPENDOOR, terminal->doors[0]->type);
    interact_request(&model, true);
    /* Data: Door already toggled by a complete hold; hold one extra tick. */
    show_number("Continued hold preserves revision", 1, model.map.rooms[4].pathRevision);
    model.player.lookDir = EAST;
    interact_request(&model, true);
    /* Data: Active terminal; turn EAST while still holding interaction. */
    show_number("Turning away clears movement lock", 1, model.player.activeTerminal == 0);
    pause_tests();
}

static void test_disposal_model(void)
{
    int index;
    /* Data: All eight cats found; dispose cat 2 from the full following list. */
    begin_test_section("Disposal model and following order (M11)");
    reset_model();
    for (index = 0; index < CATS; index++)
    {
        model.cats[index].found = true;
        model.player.playerCats[index] = &model.cats[index];
    }
    disposalInteract(&model.player, &model.map.rooms[4].bin);
    /* Data: Room 4 bin; call disposalInteract() with eight following cats. */
    show_number("Bin requests selection display", 1, model.map.rooms[4].bin.visible);
    /* Data: Interact with the bin in room 4. */
    show_number("Player records the active bin", 1,
                model.player.activeDispos == &model.map.rooms[4].bin);
    dispose(&model.cats[2], &model.map, &model.player, &model.map.rooms[4].bin);
    show_number("Next cat shifts into removed slot", 1,
                model.player.playerCats[2] == &model.cats[3]); /* Data: Full following list; dispose cat index 2. */
    /* Data: Full following list; dispose cat index 2. */
    show_number("Final following slot is empty", 1, model.player.playerCats[CATS - 1] == 0);
    /* Data: Cat index 2 was found; call dispose(). */
    show_number("Removed cat is reinitialized unfound", 0, model.cats[2].found);
    init_map(&model.map);
    /* Data: Bin visible flag was set. Call init_map() again. */
    show_number("Map initialization resets bin display", 0, model.map.rooms[4].bin.visible);
    pause_tests();
}

/*----- Function: test_disposal_selection -----
 PURPOSE: Check empty, one-cat and full lists, selection limits, cancellation
          and fake-cat disposal through the confirmation behaviour.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
static void test_disposal_selection(void)
{
    int index;
    DisposalBin *bin;
    begin_test_section("M11b Disposal selection and confirmation");
    reset_model();
    bin = &model.map.rooms[4].bin;
    model.player.moving = true;
    model.player.move_request = MOVE_REQUEST_ACTIVE;
    model.player.speed = SPRINT_SPEED;
    disposalInteract(&model.player, bin);
    /* Data: Empty list, with movement and sprinting active before opening. */
    show_number("Opening stops movement", 0, model.player.moving);
    show_number("Opening clears movement request", 0, model.player.move_request);
    show_number("Opening stops sprinting", WALK_SPEED, model.player.speed);
    disposalSelect(&model.player, -1);
    disposalSelect(&model.player, 1);
    show_number("Empty list selects only Done", 0, bin->index);
    disposalConfirm(&model.player, &model.map);
    show_number("Empty-list Done closes display", 0, bin->visible);
    show_number("Closing clears active bin", 1, model.player.activeDispos == NULL);
    /* Data: One following fake, selection zero, confirm its disposal. */
    model.cats[0].found = true;
    model.cats[0].fake = true;
    model.player.playerCats[0] = &model.cats[0];
    disposalInteract(&model.player, bin);
    disposalSelect(&model.player, -1);
    show_number("Selection stops at first cat", 0, bin->index);
    disposalConfirm(&model.player, &model.map);
    show_number("Discarding last cat empties list", 1, model.player.playerCats[0] == NULL);
    show_number("Fake disposal grants four rooms", 4, model.player.graceRooms);
    show_number("Last cat removal selects Done", 0, bin->index);
    show_number("Display stays open after disposal", 1, bin->visible);
    disposalConfirm(&model.player, &model.map);
    /* Data: Full following list, select past the final Done entry. */
    for (index = 0; index < CATS; index++)
    {
        model.cats[index].found = true;
        model.player.playerCats[index] = &model.cats[index];
    }
    disposalInteract(&model.player, bin);
    for (index = 0; index <= CATS; index++)
    {
        disposalSelect(&model.player, 1);
    }
    show_number("Full list stops at Done", CATS, bin->index);
    disposalConfirm(&model.player, &model.map);
    show_number("Done preserves following cats", 1, model.player.playerCats[0] == &model.cats[0]);
    disposalInteract(&model.player, bin);
    show_number("Reopening resets selection", 0, bin->index);
    disposalClose(&model.player);
    show_number("Cancellation preserves last cat", 1, model.player.playerCats[CATS - 1] == &model.cats[CATS - 1]);
    pause_tests();
}

/*----- Function: test_disposal_release -----
 PURPOSE: Check that disposal opens on interaction release and preserves the
          selected cat until a separate confirmation.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
static void test_disposal_release(void)
{
    Vec2 movement;
    begin_test_section("M11c Disposal opens on release");
    reset_model();
    /* Data: One following cat, player facing the adjacent bin to the north. */
    model.cats[0].found = true;
    model.player.playerCats[0] = &model.cats[0];
    model.map.rooms[4].room[11][20].type = DISPOSALBIN;
    interact_request(&model, false);
    show_number("Release without a press stays closed", 0, model.map.rooms[4].bin.visible);
    interact_request(&model, true);
    interact_request(&model, true);
    show_number("Holding E does not open disposal", 0, model.map.rooms[4].bin.visible);
    interact_request(&model, false);
    show_number("Releasing E opens disposal", 1, model.map.rooms[4].bin.visible);
    show_number("Opening does not discard the first cat", 1,
                model.player.playerCats[0] == &model.cats[0]);
    movement.x = 1;
    movement.y = 0;
    show_number("Open disposal blocks direct movement", 0,
                movePlayer(movement, &model.player, &model.map));
    disposalClose(&model.player);
    /* Data: Press facing the bin, then turn east before releasing. */
    interact_request(&model, true);
    model.player.lookDir = EAST;
    interact_request(&model, false);
    show_number("Facing away on release stays closed", 0, model.map.rooms[4].bin.visible);
    pause_tests();
}

/*----- Function: test_disposal_exit_release -----
 PURPOSE: Check that the E release after selecting Done cannot reopen disposal
          and that a new press and release can open it again.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
static void test_disposal_exit_release(void)
{
    begin_test_section("M11d Disposal exit consumes E release");
    reset_model();
    /* Data: Empty list, adjacent bin to the north, Done is entry zero. */
    model.map.rooms[4].room[11][20].type = DISPOSALBIN;
    interact_request(&model, true);
    interact_request(&model, false);
    show_number("Initial press and release opens bin", 1, model.map.rooms[4].bin.visible);
    /* Data: A fresh E press confirms Done, then remains held. */
    model.player.interactHeld = true;
    disposalConfirm(&model.player, &model.map);
    interact_request(&model, true);
    show_number("Holding exit E keeps bin closed", 0, model.map.rooms[4].bin.visible);
    interact_request(&model, false);
    show_number("Releasing exit E keeps bin closed", 0, model.map.rooms[4].bin.visible);
    show_number("Release clears interaction block", 0, model.player.interactBlocked);
    /* Data: A separate new E press and release while still facing the bin. */
    interact_request(&model, true);
    interact_request(&model, false);
    show_number("Fresh interaction can reopen bin", 1, model.map.rooms[4].bin.visible);
    pause_tests();
}

static void test_following_cat_traps(void)
{
    Vec2 movement;
    /* Data: Player (20,12), followers (19,12)/(18,12), room (1,1). */
    begin_test_section("Following cats and noise traps (M12)");
    reset_model();
    model.cats[0].found = true;
    model.cats[0].roomCoords = model.player.roomCoords;
    model.cats[0].mapCoords.x = 19;
    model.cats[0].mapCoords.y = 12;
    model.cats[1] = model.cats[0];
    model.cats[1].mapCoords.x = 18;
    model.player.playerCats[0] = &model.cats[0];
    model.player.playerCats[1] = &model.cats[1];
    /* Data: Two followers at (19,12)/(18,12); all relevant tiles are NORMAL. */
    show_number("Floor-only baseline", 0, cats_stepped_on_noise_trap(model.cats, &model.map, model.player.roomCoords));
    model.map.rooms[4].room[12][19].type = NOISETRAP;
    movement.x = 1;
    movement.y = 0;
    movePlayer(movement, &model.player, &model.map);
    /* Data: Trap at (19,12); player moves east from (20,12). */
    show_number("Second following cat enters trap", 1,
                cats_stepped_on_noise_trap(model.cats, &model.map, model.player.roomCoords));
    /* Data: Repeat trap check without moving any cat. */
    show_number("Stationary follower does not repeat", 0,
                cats_stepped_on_noise_trap(model.cats, &model.map, model.player.roomCoords));
    model.map.rooms[4].room[12][22].type = WALL;
    /* Data: Player (21,12); WALL at (22,12); east step. */
    show_number("Player movement blocked", 0, movePlayer(movement, &model.player, &model.map));
    /* Data: Repeat trap check after the rejected player step. */
    show_number("Blocked followers do not repeat", 0,
                cats_stepped_on_noise_trap(model.cats, &model.map, model.player.roomCoords));
    pause_tests();
}

static void test_other_cat_traps(void)
{
    /* Data: Cat 2 at (3,5); move from room (1,1) to trap in room (1,0). */
    begin_test_section("Other cats and room changes (M13)");
    reset_model();
    model.cats[2].mapCoords.x = 3;
    model.cats[2].mapCoords.y = 5;
    model.cats[2].roomCoords.x = 1;
    model.cats[2].roomCoords.y = 1;
    /* Data: Cat 2 at (3,5), room (1,1); NORMAL destination. */
    show_number("Initial floor baseline", 0, cats_stepped_on_noise_trap(model.cats, &model.map, model.player.roomCoords));
    model.map.rooms[1].room[5][3].type = NOISETRAP;
    model.cats[2].roomCoords.x = 1;
    model.cats[2].roomCoords.y = 0;
    /* Data: Cat (3,5) moves into room (1,0); that tile is NOISETRAP. */
    show_number("Cat enters trap in its own room", 1,
                cats_stepped_on_noise_trap(model.cats, &model.map, model.player.roomCoords));
    /* Data: Repeat trap check with the same cat tile and room. */
    show_number("Stationary cat does not repeat", 0,
                cats_stepped_on_noise_trap(model.cats, &model.map, model.player.roomCoords));
    model.cats[2].mapCoords.x = -1;
    /* Data: Cat column=-1; tile lookup is outside the room. */
    show_number("Invalid destination is ignored", 0,
                cats_stepped_on_noise_trap(model.cats, &model.map, model.player.roomCoords));
    pause_tests();
}

static void test_elevator_tiles(void)
{
    /* Data: Exported starting room 9: elevator and nine dotted-area tiles. */
    begin_test_section("Confirm elevator tiles (M14)");
    init_map(&model.map);
    /* Data: Room 9, tile (20,15), from init_map(). */
    show_number("Elevator outline", ELEVATOR_WALL, model.map.rooms[9].room[15][20].type);
    /* Data: Room 9, tile (21,16), from init_map(). */
    show_number("Elevator interior", ELEVATOR, model.map.rooms[9].room[16][21].type);
    show_number("Side area top-left", ELEVATOR_SIDE_TOP_LEFT,
                model.map.rooms[9].room[16][17].type); /* Data: Room 9, tile (17,16), from init_map(). */
    show_number("Side area center", ELEVATOR_SIDE_CENTER,
                model.map.rooms[9].room[17][18].type); /* Data: Room 9, tile (18,17), from init_map(). */
    show_number("Side area bottom-right", ELEVATOR_SIDE_BOTTOM_RIGHT,
                model.map.rooms[9].room[18][19].type); /* Data: Room 9, tile (19,18), from init_map(). */
    pause_tests();
}

static void test_elevator_movement(void)
{
    Vec2 movement;
    /* Data: Starting room; player (16,16); east through dotted-area tiles. */
    begin_test_section("Can move in area beside elevator (M15)");
    initPlayer(&model.player);
    /* Data: Fresh initPlayer(), before moving into the dotted area. */
    show_number("Initial side-area flag", 0, model.player.inElevatorSideArea);
    model.player.mapCoords.x = 16;
    model.player.mapCoords.y = 16;
    movement.x = 1;
    movement.y = 0;
    movePlayer(movement, &model.player, &model.map);
    /* Data: Starting room; east step from (16,16) to (17,16). */
    show_number("Entering dotted area sets flag", 1, model.player.inElevatorSideArea);
    movePlayer(movement, &model.player, &model.map);
    movePlayer(movement, &model.player, &model.map);
    /* Data: Three east steps reach (19,16); attempt another east step. */
    show_number("Elevator outline blocks entry", 0,
                movePlayer(movement, &model.player, &model.map));
    /* Data: Player remains on dotted-area tile (19,16) after the rejected step. */
    show_number("Blocked step preserves area flag", 1, model.player.inElevatorSideArea);
    movement.x = 0;
    movement.y = -1;
    movePlayer(movement, &model.player, &model.map);
    /* Data: North step from (19,16) to (19,15). */
    show_number("Leaving dotted area clears flag", 0, model.player.inElevatorSideArea);
    pause_tests();
}

/*----- Function: test_cat_wandering -----
 PURPOSE: Inspect a wait ending and the next random step on an empty floor.
 INPUT: Unfound cat at (20,12) with two ticks remaining.
 OUTPUT: No early move, one cardinal tile at expiry, then a fresh bounded wait.
*/
static void test_cat_wandering(void)
{
    Cat *cat;
    int distance_x;
    int distance_y;
    /* Data: Unfound cat (20,12), room (1,1); moveTimer=2; floor neighbours. */
    begin_test_section("Cat wandering countdown (M16)");
    reset_model();
    cat = &model.cats[0];
    cat->mapCoords = model.player.mapCoords;
    cat->roomCoords = model.player.roomCoords;
    cat->moveTimer = 2;
    wander(cat, &model.map);
    show_number("Wait counts down one tick", 1, cat->moveTimer); /* Data: moveTimer=2; call wander() once. */
    /* Data: First wander() call with moveTimer=2. */
    show_number("Waiting cat column stays the same", 20, cat->mapCoords.x);
    /* Data: First wander() call with moveTimer=2. */
    show_number("Waiting cat row stays the same", 12, cat->mapCoords.y);
    wander(cat, &model.map);
    distance_x = cat->mapCoords.x - 20;
    distance_y = cat->mapCoords.y - 12;
    if (distance_x < 0) distance_x = -distance_x;
    if (distance_y < 0) distance_y = -distance_y;
    /* Data: Second wander() call; all four neighbours are floor. */
    show_number("Expiry moves exactly one cardinal tile", 1, distance_x + distance_y);
    /* Data: The same expired wandering attempt on an empty floor. */
    show_number("Successful step marks movement", 1, cat->moving);
    /* Data: Random cardinal step from (20,12); inspect its resulting lookDir. */
    show_number("Wandering facing matches its step", 1,
                (cat->mapCoords.x == 21 && cat->lookDir == EAST) ||
                (cat->mapCoords.x == 19 && cat->lookDir == WEST) ||
                (cat->mapCoords.y == 11 && cat->lookDir == NORTH) ||
                (cat->mapCoords.y == 13 && cat->lookDir == SOUTH));
    /* Data: The same completed wandering attempt; inspect the reset timer. */
    show_number("Next wandering wait is 5-20 seconds", 1,
                cat->moveTimer >= CAT_WANDER_MIN_TICKS &&
                cat->moveTimer <= CAT_WANDER_MAX_TICKS);
    pause_tests();
}

/*----- Function: test_blocked_wandering -----
 PURPOSE: Check that collision consumes an attempt, and found cats do not wander.
 INPUT: Cat surrounded by four walls, then picked up with one tick remaining.
 OUTPUT: Position unchanged, blocked attempt rescheduled, found-cat timer frozen.
*/
static void test_blocked_wandering(void)
{
    Cat *cat;
    /* Data: Cat (20,12), moveTimer=1; four adjacent WALL tiles, then found=true. */
    begin_test_section("Blocked and following cats (M16b)");
    reset_model();
    cat = &model.cats[0];
    cat->mapCoords = model.player.mapCoords;
    cat->roomCoords = model.player.roomCoords;
    model.map.rooms[4].room[11][20].type = WALL;
    model.map.rooms[4].room[12][21].type = WALL;
    model.map.rooms[4].room[13][20].type = WALL;
    model.map.rooms[4].room[12][19].type = WALL;
    cat->moveTimer = 1;
    wander(cat, &model.map);
    /* Data: Unfound cat (20,12), moveTimer=1; all four neighbours are WALL. */
    show_number("Blocked cat column", 20, cat->mapCoords.x);
    /* Data: The same blocked wandering attempt; inspect the row. */
    show_number("Blocked cat row", 12, cat->mapCoords.y);
    /* Data: The same blocked wandering attempt; inspect moving. */
    show_number("Blocked attempt is not movement", 0, cat->moving);
    /* Data: The same blocked wandering attempt; inspect moveTimer. */
    show_number("Blocked attempt starts another wait", 1,
                cat->moveTimer >= CAT_WANDER_MIN_TICKS &&
                cat->moveTimer <= CAT_WANDER_MAX_TICKS);
    cat->found = true;
    cat->moveTimer = 1;
    wander(cat, &model.map);
    /* Data: found=true, moveTimer=1; call wander() once. */
    show_number("Found cat does not spend its wandering timer", 1, cat->moveTimer);
    pause_tests();
}

/*----- Function: test_starting_room_wandering -----
 PURPOSE: Check the open southern exit into the starting room.
 INPUT: Unfound cat in room (1,2), surrounded by walls except for that exit.
 OUTPUT: A southward wandering attempt stays outside and starts another wait.
*/
static void test_starting_room_wandering(void)
{
    Cat *cat;
    int attempt;
    /* Data: Cat (20,24), room (1,2); north/east/west walls; up to 64 attempts. */
    begin_test_section("Starting room excludes wandering (M16c)");
    reset_model();
    cat = &model.cats[0];
    cat->roomCoords.x = 1;
    cat->roomCoords.y = 2;
    cat->mapCoords.x = 20;
    cat->mapCoords.y = ROOM_HEIGHT - 1;
    model.map.rooms[7].room[23][20].type = WALL;
    model.map.rooms[7].room[24][19].type = WALL;
    model.map.rooms[7].room[24][21].type = WALL;
    for (attempt = 0; attempt < 64; attempt++)
    {
        cat->moveTimer = 1;
        wander(cat, &model.map);
        if (cat->lookDir == SOUTH)
            break;
    }
    /* Data: Cat (20,24), room (1,2); north/east/west walls; up to 64 attempts. */
    show_number("A southward attempt was exercised", 1, cat->lookDir == SOUTH);
    /* Data: Cat (20,24), room (1,2); north/east/west walls; up to 64 attempts. */
    show_number("Wandering cat remains in room row two", 2, cat->roomCoords.y);
    /* Data: Cat (20,24), room (1,2); north/east/west walls; up to 64 attempts. */
    show_number("Wandering cat remains at the exit tile", 24, cat->mapCoords.y);
    /* Data: Cat (20,24), room (1,2); north/east/west walls; up to 64 attempts. */
    show_number("Rejected entry starts another wait", 1,
                cat->moveTimer >= CAT_WANDER_MIN_TICKS);
    pause_tests();
}

/*----- Function: test_cat_hearing_range -----
 PURPOSE: Check same-room, four cardinal neighbours, diagonals and farther rooms.
 INPUT: One cat enters a trap in each of the ten rooms; player starts in (1,1).
 OUTPUT: Only rooms 1,3,4,5,7 are audible. Entering range later replays nothing.
*/
static void test_cat_hearing_range(void)
{
    Cat *cat;
    int room;
    bool audible;
    /* Data: Cat (3,5)->(4,5) on traps in rooms 0..9; player room (1,1). */
    begin_test_section("Cat noise-trap hearing range (M17)");
    reset_model();
    cat = &model.cats[0];
    cat->mapCoords.y = 5;
    for (room = 0; room < ROOM_COUNT; room++)
    {
        cat->roomCoords = getRoomCoords(room);
        cat->lastNoiseCheckRoom = cat->roomCoords;
        cat->lastNoiseCheckPosition = cat->mapCoords;
        cat->lastNoiseCheckPosition.x = 3;
        cat->mapCoords.x = 4;
        model.map.rooms[room].room[5][4].type = NOISETRAP;
        audible = room == 1 || room == 3 || room == 4 || room == 5 || room == 7;
        printf("Cat enters a trap in room %d\n", room);
        /* Data: Source room=loop index 0..9; trap tile (4,5); player room (1,1). */
        show_number("Trap is in hearing range", audible,
                    cats_stepped_on_noise_trap(model.cats, &model.map, model.player.roomCoords));
    }
    model.player.roomCoords.y = 2;
    /* Data: Last source room (1,3); cat stays still; player moves to room (1,2). */
    show_number("Entering range does not replay a distant entry", 0,
                cats_stepped_on_noise_trap(model.cats, &model.map, model.player.roomCoords));
    pause_tests();
}

/* Data: Floor-only room (1,1), idle player (20,12), hidden idle copycat. */
static void prepare_encounter(void)
{
    reset_model();
    model.player.graceRooms = 0; /* Data: Encounter cases run after startup protection is spent. */
    initCopyCat(&model.copycat, &model.map);
    stop_effects();
    tick_copycat(&model);
}

static void test_fake_transformation(void)
{
    Cat *cat;
    begin_test_section("M18 Fake patience, transformation and capture");
    prepare_encounter();
    cat = &model.cats[0];
    cat->mapCoords = model.player.mapCoords;
    cat->roomCoords = model.player.roomCoords;
    cat->fake = true;
    cat->patience = 2;
    tick_copycat(&model); /* Data: Unfound fake; patience must not count down. */
    show_number("Unfound fake patience unchanged", 2, cat->patience);
    catInteract(&model.player, cat);
    show_number("Pickup starts two minutes of patience", 120 * 70, cat->patience);
    model.cats[1].found = true;
    model.player.playerCats[1] = &model.cats[1];
    cat->patience = 2;
    tick_copycat(&model);
    show_number("Found fake spends one patience tick", 1, cat->patience);
    tick_copycat(&model); /* Data: Last patience tick; sound stub holds roar for ten ticks. */
    show_number("Transformation starts roar", CC_ROAR, model.copycat.state);
    show_number("Transformed cat slot is missing", 1, cat->missing);
    show_number("Following pointers compact upwards", 1, model.player.playerCats[0] == &model.cats[1]);
    encounter_sound_ticks = 0;
    tick_copycat(&model);
    show_number("Chase begins only after roar finishes", CC_CHASE, model.copycat.state);
    tick_copycat(&model); /* Data: Copycat and unsafe player share tile (20,12). */
    show_number("Collision requests white capture screen", CC_SCREEN_CAUGHT, model.copycat.screen);
    tick_copycat(&model);
    show_number("Capture waits for screen presentation", 0, model.copycat.soundStarted);
    model.copycat.screenShown = true;
    tick_copycat(&model);
    encounter_sound_ticks = 4;
    tick_copycat(&model); /* Data: Four jumpscare ticks remain. */
    show_number("Jumpscare tail requests game over", CC_OVER, model.copycat.state);
    pause_tests();
}

static void test_copycat_escape(void)
{
    int tick;
    begin_test_section("M19 Spotting and escape blackout");
    prepare_encounter();
    model.player.flashlight = true;
    model.player.lookDir = WEST;
    model.cats[0].found = true;
    model.cats[0].mapCoords.x = 19;
    model.cats[0].mapCoords.y = 12;
    model.cats[0].roomCoords = model.player.roomCoords;
    model.player.playerCats[0] = &model.cats[0];
    setCopyCatTarget(&model.copycat, &model.cats[0], &model.map);
    model.copycat.roomCoords = model.player.roomCoords;
    model.copycat.position.x = 18;
    model.copycat.position.y = 12;
    model.copycat.state = CC_SNEAK;
    model.copycat.render = true;
    tick_copycat(&model); /* Data: Copycat two tiles west, directly in the flashlight. */
    show_number("Flashlight stops sneaking", CC_SPOTTED, model.copycat.state);
    for (tick = 0; tick < 140; tick++)
    {
        tick_copycat(&model);
    }
    show_number("Two seconds later screen goes black", CC_SCREEN_BLACK, model.copycat.screen);
    show_number("Escape adds aggression", 1, model.copycat.aggressiveness);
    show_number("Escape grants one event-free room", 1, model.copycat.eventGrace);
    model.copycat.screenShown = true;
    tick_copycat(&model);
    show_number("Escape starts running effect", 48, effect_ticks_left());
    encounter_sound_ticks = 0;
    tick_copycat(&model);
    show_number("Finished escape restores room", CC_SCREEN_NORMAL, model.copycat.screen);
    show_number("Escaped copycat hidden", 0, model.copycat.render);
    pause_tests();
}

static void test_copycat_safety(void)
{
    int tick;
    begin_test_section("M20 Disposal protection and safe retreat");
    prepare_encounter();
    model.cats[0].found = model.cats[0].fake = true;
    model.player.playerCats[0] = &model.cats[0];
    dispose(&model.cats[0], &model.map, &model.player, NULL); /* Data: A following fake cat, no active bin. */
    show_number("Disposing fake grants four rooms", 4, model.player.graceRooms);
    prepare_encounter();
    model.map.rooms[4].room[12][20].type = SAFE;
    model.copycat.state = CC_CHASE;
    model.copycat.render = true;
    model.copycat.roomCoords = model.player.roomCoords;
    model.copycat.position = model.player.mapCoords;
    model.copycat.aggressiveness = 6;
    model.copycat.safeTicks = CC_SAFE_WAIT_TICKS - 2;
    model.cats[2].missing = true;
    show_number("Safe search lasts fifteen seconds", 15 * 70, CC_SAFE_WAIT_TICKS);
    tick_copycat(&model); /* Data: Safe player, one tick before the 15-second boundary. */
    show_number("Safe search continues before the boundary", CC_CHASE, model.copycat.state);
    tick_copycat(&model); /* Data: Safe player, final tick of the 15-second search. */
    show_number("Safe player cannot be caught", 0, model.copycat.caught);
    show_number("Safe retreat requests blackout", CC_VANISH, model.copycat.state);
    for (tick = 0; tick < 10; tick++)
    {
        tick_copycat(&model);
    }
    show_number("Blackout waits for displayed frame", 70, model.copycat.timer);
    model.copycat.screenShown = true;
    for (tick = 0; tick < 70; tick++)
    {
        tick_copycat(&model);
    }
    show_number("Safe retreat resets aggression", 0, model.copycat.aggressiveness);
    show_number("Missing cats are respawned", 0, model.cats[2].missing);
    pause_tests();
}

/* Data: A fake cat follows alongside one real cat; startup grace is already spent. */
static void test_following_fake_suppression(void)
{
    begin_test_section("M21 Following fake suppresses encounters");
    prepare_encounter();
    model.cats[0].found = model.cats[0].fake = true;
    model.cats[0].patience = CC_PATIENCE_TICKS;
    model.cats[0].shakeTimer = 70;
    model.player.playerCats[0] = &model.cats[0];
    model.copycat.state = CC_DELAY;
    model.copycat.timer = 1;
    tick_copycat(&model); /* Data: A spawn was due on this tick. */
    show_number("Following fake cancels pending spawn", CC_IDLE, model.copycat.state);
    show_number("Cancelled copycat stays hidden", 0, model.copycat.render);
    show_number("Fake patience continues normally", CC_PATIENCE_TICKS - 1, model.cats[0].patience);
    model.cats[1].found = true;
    model.cats[1].roomCoords = model.player.roomCoords;
    model.player.playerCats[1] = &model.cats[1];
    setCopyCatTarget(&model.copycat, &model.cats[1], &model.map);
    model.copycat.state = CC_SNEAK;
    model.copycat.render = true;
    tick_copycat(&model); /* Data: Fake was picked up while a copycat was already sneaking. */
    show_number("Following fake cancels sneaking", CC_IDLE, model.copycat.state);
    show_number("Cancelled target ownership cleared", 0, model.cats[1].target);
    pause_tests();
}

/* Data: Fresh player, three non-starting room entries, with a starting-room visit between. */
static void test_startup_grace(void)
{
    int entry;
    begin_test_section("M22 Startup room protection");
    prepare_encounter();
    model.player.graceRooms = 3;
    for (entry = 0; entry < 3; entry++)
    {
        model.player.roomCoords.x = entry % 2 == 0 ? 2 : 1;
        model.player.roomCoords.y = 1;
        tick_copycat(&model);
        show_number("Remaining protected entries", 2 - entry, model.player.graceRooms);
        show_number("Entered room stays protected", 1, model.copycat.roomProtected);
        show_number("Protected entry starts no event", CC_IDLE, model.copycat.state);
        if (entry == 0)
        {
            model.player.roomCoords.x = 1;
            model.player.roomCoords.y = 3;
            tick_copycat(&model);
            show_number("Starting room does not spend protection", 2, model.player.graceRooms);
        }
    }
    pause_tests();
}

/* Data: A pending 500-tick spawn belongs to the room being left. */
static void test_spawn_timer_room_change(void)
{
    begin_test_section("M23 Room changes discard pending spawn timers");
    prepare_encounter();
    model.copycat.state = CC_DELAY;
    model.copycat.timer = 500;
    model.player.roomCoords.y = 3;
    tick_copycat(&model); /* Data: Enter starting room (1,3); no replacement roll. */
    show_number("Starting room cancels delayed encounter", CC_IDLE, model.copycat.state);
    show_number("Starting room clears countdown", 0, model.copycat.timer);
    model.copycat.state = CC_DELAY;
    model.copycat.timer = 500;
    model.player.graceRooms = 1;
    model.player.roomCoords.y = 1;
    tick_copycat(&model); /* Data: New room is protected by its final grace entry. */
    show_number("Protected room cancels delayed encounter", CC_IDLE, model.copycat.state);
    show_number("Protected room clears countdown", 0, model.copycat.timer);
    pause_tests();
}

/*----- Function: test_left_behind_fake -----
 PURPOSE: Check that leaving a room respawns uncollected fake cats as normal
          cats in different rooms while preserving fake cats following the player.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
static void test_left_behind_fake(void)
{
    Cat *cat;
    const Tile *tile;
    begin_test_section("M24 Fake cats left behind become normal");
    prepare_encounter();
    cat = &model.cats[0];
    cat->roomCoords = model.player.roomCoords;
    cat->fake = true;
    cat->patience = 100;
    cat->shakeTicks = 10;
    cat->shakeX = 3;
    cat->shakeY = -3;
    tick_copycat(&model); /* Data: Uncollected fake while the player stays in the room. */
    show_number("Fake remains fake before leaving", 1, cat->fake);
    model.cats[1].found = model.cats[1].fake = true;
    model.cats[1].roomCoords = model.player.roomCoords;
    model.cats[1].patience = CC_PATIENCE_TICKS;
    model.cats[1].shakeTimer = 70;
    model.player.playerCats[0] = &model.cats[1];
    model.player.graceRooms = 1;
    model.player.roomCoords.y = 3;
    tick_copycat(&model); /* Data: Leave for starting room with one fake left behind and one following. */
    show_number("Uncollected fake becomes normal", 0, cat->fake);
    show_number("Respawn leaves the previous room", 1,
                cat->roomCoords.x != 1 || cat->roomCoords.y != 1);
    show_number("Respawn excludes the starting room", 1,
                cat->roomCoords.x != 1 || cat->roomCoords.y != 3);
    tile = tileAt(&model.map, cat->roomCoords, cat->mapCoords);
    /* Data: New random tile must be a valid floor or noise-trap spawn. */
    show_number("Respawn is on a valid spawn tile", 1,
                tile != NULL && (tile->type == NORMAL || tile->type == NOISETRAP));
    show_number("Left-behind patience resets", CC_PATIENCE_TICKS, cat->patience);
    show_number("Shaking duration clears", 0, cat->shakeTicks);
    show_number("Shaking delay clears", 0, cat->shakeTimer);
    show_number("Horizontal shaking clears", 0, cat->shakeX);
    show_number("Vertical shaking clears", 0, cat->shakeY);
    show_number("Respawn starts a fresh wandering wait", 1,
                cat->moveTimer >= CAT_WANDER_MIN_TICKS && cat->moveTimer <= CAT_WANDER_MAX_TICKS);
    show_number("Following fake stays fake", 1, model.cats[1].fake);
    pause_tests();
}

int main(void)
{
    test_initialization();
    test_tile_lookup();
    test_movement();
    test_room_edges();
    test_requests();
    test_following();
    test_following_directions();
    test_cat_initialization();
    test_stamina();
    test_doors();
    test_elevator_tiles();
    test_elevator_movement();
    test_terminal_use();
    test_disposal_model();
    test_disposal_selection();
    test_disposal_release();
    test_disposal_exit_release();
    test_following_cat_traps();
    test_other_cat_traps();
    test_cat_wandering();
    test_blocked_wandering();
    test_starting_room_wandering();
    test_cat_hearing_range();
    test_fake_transformation();
    test_copycat_escape();
    test_copycat_safety();
    test_following_fake_suppression();
    test_startup_grace();
    test_spawn_timer_room_change();
    test_left_behind_fake();
    /* Fake cats and encounter state transitions are exercised by M18-M20. */
    /* TODO: copycat reactions to noise and win/loss behaviour. */
    return 0;
}
