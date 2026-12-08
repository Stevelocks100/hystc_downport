#include "common.h"
#include "../render/render.h"
#include "../render/raster.h"
#include <stdio.h>
#include <string.h>
#include <osbind.h>
#include <linea.h>

static Model model;
static RenderState drawn_state;
static UINT8 *screen;

/*----- Function: prepare_scene -----
 PURPOSE: Prepare reproducible actors using the real exported map.
 INPUT: None.
 OUTPUT: Player and two cats in the lit starting room, with a visible copycat.
*/
static void prepare_scene(void)
{
    memset(&model, 0, sizeof(model));
    init_map(&model.map);
    init_staminabar(&model.player.staminaBar);
    model.player.mapCoords.x = 22;
    model.player.mapCoords.y = 12;
    model.player.roomCoords.x = 1;
    model.player.roomCoords.y = 3;
    model.player.lookDir = SOUTH;
    model.cats[0].mapCoords.x = 20;
    model.cats[0].mapCoords.y = 12;
    model.cats[0].roomCoords = model.player.roomCoords;
    model.cats[0].lookDir = SOUTH;
    model.cats[1] = model.cats[0];
    model.cats[1].mapCoords.x = 24;
    model.cats[1].lookDir = EAST;
    model.copycat.position.x = 26;
    model.copycat.position.y = 12;
    model.copycat.roomCoords = model.player.roomCoords;
    model.copycat.lookDir = SOUTH;
    model.copycat.render = true;
}

/*----- Function: show_scene -----
 PURPOSE: Explain a static snapshot before showing its unmodified rendered image.
 INPUT: Description of the expected appearance.
 OUTPUT: Instruction page, then the actual frame; any key advances each page.
*/
static void show_scene(const char *description)
{
    /* Data: Current model snapshot; exported map; supplied description identifies the scene. */
    begin_test_section("Renderer snapshot");
    printf("%s\n", description);
    printf("Press a key to view; another key continues.\n");
    pause_tests();
    render(&model, screen);
    pause_tests();
}

/*----- Function: test_flashlight_views -----
 PURPOSE: Show local visibility and every flashlight direction outside the bunker.
 INPUT: Scene prepared by prepare_scene.
 OUTPUT: Local view without the light, then four directional cones.
*/
static void test_flashlight_views(void)
{
    model.player.roomCoords.y = 1;
    model.cats[0].roomCoords = model.player.roomCoords;
    model.cats[1].roomCoords.x = 0;
    model.copycat.roomCoords = model.player.roomCoords;
    model.copycat.position.x = 20;
    model.player.flashlight = false;
    /* Data: Player room (1,1), flashlight=false; cat 1 in room (0,3). */
    show_scene("D02: only the nearby area; cat in another room is hidden.");
    model.player.flashlight = true;
    model.player.lookDir = NORTH;
    show_scene("D03: north cone and nearby square."); /* Data: Player (22,12), room (1,1), flashlight=true, NORTH. */
    model.player.lookDir = EAST;
    show_scene("D04: east cone and nearby square."); /* Data: Same room and tile; flashlight=true, EAST. */
    model.player.lookDir = SOUTH;
    show_scene("D05: south cone and nearby square."); /* Data: Same room and tile; flashlight=true, SOUTH. */
    model.player.lookDir = WEST;
    show_scene("D06: west cone and nearby square."); /* Data: Same room and tile; flashlight=true, WEST. */
}

/*----- Function: test_individual_objects -----
 PURPOSE: Call the object renderers directly, including clipping of the large sprite.
 INPUT: Current framebuffer.
 OUTPUT: Player, cat, wall and a copycat clipped at the top-left corner.
*/
static void test_individual_objects(void)
{
    Tile wall;

    /* Data: Wall (18,12), player (22,12), cat (20,12), copycat tile (0,0). */
    begin_test_section("D07 Individual object renderers");
    printf("Expect player, cat and wall; copycat clips at top-left.\n");
    pause_tests();
    prepare_scene();
    wall.type = WALL;
    wall.doorHalf = DOOR_LEFT;
    model.copycat.position.x = 0;
    model.copycat.position.y = 0;
    clear_screen(screen);
    render_tile(&wall, 12, 18, screen); /* Data: WALL at tile (18,12). */
    render_player(&model.player, screen); /* Data: Player at tile (22,12), facing SOUTH. */
    render_cat(&model.cats[0], screen); /* Data: Cat at tile (20,12), facing SOUTH. */
    render_copycat(&model.copycat, screen); /* Data: Copycat tile (0,0), facing SOUTH; 32x32 sprite clips. */
    pause_tests();
}

/*----- Function: test_redraw_decisions -----
 PURPOSE: Inspect cache decisions without a pixel-comparison framework.
 INPUT: Initialized model and a framebuffer.
 OUTPUT: First draw is requested, unchanged data is skipped, stamina requests an update.
*/
static void test_redraw_decisions(void)
{
    RenderState current;

    prepare_scene();
    drawn_state.valid = false;
    capture_render_state(&model, &current);
    /* Data: Prepared scene; invalid cache, unchanged snapshots, hidden cat move and stamina -1. */
    begin_test_section("D08 Renderer cache decisions");
    show_number("Invalid previous frame needs drawing", 1,
                render_frame_changed(&current, &drawn_state)); /* Data: Prepared snapshot; drawn_state.valid=false. */
    pause_tests();
    /* Data: Prepared scene; invalid cache, unchanged snapshots, hidden cat move and stamina -1. */
    render_frame_if_changed(&current, screen, &drawn_state);
    pause_tests();
    /* Data: Prepared scene; invalid cache, unchanged snapshots, hidden cat move and stamina -1. */
    begin_test_section("D08 Unchanged model");
    /* Data: The same snapshot after render_frame_if_changed() stored it. */
    show_number("Matching snapshot does not need drawing", 0,
                render_frame_changed(&current, &drawn_state));
    show_number("Matching live model does not need drawing", 0,
                render_state_changed(&model, &drawn_state)); /* Data: Live model identical to the saved snapshot. */
    /* Data: Repeat render_frame_if_changed() with identical snapshots. */
    show_number("Unchanged frame call skips drawing", 0,
                render_frame_if_changed(&current, screen, &drawn_state));
    model.cats[7].mapCoords.x++;
    /* Data: Cat 7 remains in room (0,0); increment its tile column by one. */
    show_number("Hidden cat movement does not request a redraw", 0,
                render_state_changed(&model, &drawn_state));
    model.player.staminaBar.stamina--;
    show_number("Changed stamina needs an update", 1,
                render_state_changed(&model, &drawn_state)); /* Data: Same scene; decrement player stamina by one. */
    pause_tests();
}

/*----- Function: test_stamina_overlay -----
 PURPOSE: Show full, half, empty and restored UI using the delta renderer.
 INPUT: Framebuffer; no console output occurs between the four frames.
 OUTPUT: Only the stamina fill changes after the first complete frame.
*/
static void test_stamina_overlay(void)
{
    begin_test_section("D09 Stamina overlay"); /* Data: Starting-room scene; stamina full, half, zero, then full. */
    printf("Four frames: full, half, empty, full. Any key advances.\n");
    pause_tests();
    prepare_scene();
    drawn_state.valid = false;
    render_if_changed(&model, screen, &drawn_state); /* Data: Full stamina. */
    pause_tests();
    model.player.staminaBar.stamina /= 2;
    render_if_changed(&model, screen, &drawn_state); /* Data: Stamina=staminaTotal/2. */
    pause_tests();
    model.player.staminaBar.stamina = 0;
    render_if_changed(&model, screen, &drawn_state); /* Data: Stamina=0. */
    pause_tests();
    model.player.staminaBar.stamina = model.player.staminaBar.staminaTotal;
    render_if_changed(&model, screen, &drawn_state); /* Data: Stamina restored to staminaTotal. */
    pause_tests();
}

/*----- Function: test_starting_room_changes -----
 PURPOSE: Inspect tile restoration when actors overlap, turn, move and disappear.
 INPUT: Starting-room scene; any key advances each frame without console drawing.
 OUTPUT: No sprite trails; elevator/side-area backgrounds survive actors crossing them.
*/
static void test_starting_room_changes(void)
{
    /* Data: Starting-room actors; change facing, positions, visibility and door state. */
    begin_test_section("D10 Starting-room tile redraws");
    printf("Watch player turns/moves, copycat overlap/removal, then doors.\n");
    printf("Only damaged tiles should change; no old sprite trails.\n");
    pause_tests();
    prepare_scene();
    drawn_state.valid = false;
    render_if_changed(&model, screen, &drawn_state); /* Data: Prepared starting-room scene. */
    pause_tests();
    model.player.lookDir = EAST;
    render_if_changed(&model, screen, &drawn_state); /* Data: Player facing changes SOUTH -> EAST. */
    pause_tests();
    model.player.mapCoords.x = 20;
    render_if_changed(&model, screen, &drawn_state); /* Data: Player tile changes to (20,12). */
    pause_tests();
    model.copycat.position.x = 20;
    /* Data: Copycat tile changes to (20,12), overlapping the player. */
    render_if_changed(&model, screen, &drawn_state);
    pause_tests();
    model.copycat.render = false;
    model.player.mapCoords.x = 18;
    model.player.mapCoords.y = 17;
    render_if_changed(&model, screen, &drawn_state); /* Data: Copycat hidden; player moves to (18,17). */
    pause_tests();
    model.player.mapCoords.y = 15;
    render_if_changed(&model, screen, &drawn_state); /* Data: Player moves to (18,15). */
    pause_tests();
    model.map.rooms[9].terminal.doors[0]->type = OPENDOOR;
    model.map.rooms[9].terminal.doors[1]->type = OPENDOOR;
    model.map.rooms[9].pathRevision++;
    /* Data: Room 9 door halves become OPENDOOR; pathRevision increments. */
    render_if_changed(&model, screen, &drawn_state);
    pause_tests();
}

/*----- Function: test_terminal_overlay -----
 PURPOSE: Inspect the white 32x8 surround, black progress fill and background restore.
 INPUT: Real starting-room terminal and manual progress changes.
 OUTPUT: Stationary scene while the bar grows, then no leftover pixels on removal.
*/
static void test_terminal_overlay(void)
{
    Terminal *terminal;
    int progress;
    /* Data: Starting-room terminal; progress 7..TERM_INTERACT in steps of 7, then hide. */
    begin_test_section("D11 Terminal progress overlay");
    printf("Watch the 32x8 white patch and black fill above the terminal.\n");
    printf("Only its inner fill should grow; final key removes it cleanly.\n");
    pause_tests();
    prepare_scene();
    terminal = &model.map.rooms[9].terminal;
    model.player.mapCoords.x = terminal->position.x;
    model.player.mapCoords.y = terminal->position.y + 1;
    model.player.lookDir = NORTH;
    model.player.activeTerminal = terminal;
    drawn_state.valid = false;
    for (progress = 7; progress <= TERM_INTERACT; progress += 7)
    {
        terminal->progress = progress;
        /* Data: Active room 9 terminal; progress 7,14,... in increments of 7. */
        render_if_changed(&model, screen, &drawn_state);
        pause_tests();
    }
    terminal->progress = 0;
    model.player.activeTerminal = 0;
    render_if_changed(&model, screen, &drawn_state); /* Data: Terminal progress=0; player.activeTerminal=NULL. */
    pause_tests();
    model.player.roomCoords.x = 0;
    model.player.roomCoords.y = 0;
    terminal = &model.map.rooms[0].terminal;
    model.player.mapCoords.x = terminal->position.x;
    model.player.mapCoords.y = terminal->position.y + 1;
    model.player.flashlight = true;
    model.player.activeTerminal = terminal;
    terminal->progress = TERM_INTERACT / 2;
    /* Data: Room (0,0); NORTH-facing player below terminal; light on; progress=TERM_INTERACT/2. */
    show_scene("D11b: terminal bar is above room graphics and flashlight darkness.");
}

/*----- Function: test_cat_directions -----
 PURPOSE: Display all four directional cat sprites together.
 INPUT: Lit starting-room scene, with no overlapping copycat.
 OUTPUT: Cats face north, east, south and west from left to right.
*/
static void test_cat_directions(void)
{
    int index;
    prepare_scene();
    model.copycat.render = false;
    for (index = 0; index < 4; index++)
    {
        model.cats[index].roomCoords = model.player.roomCoords;
        model.cats[index].mapCoords.x = 16 + index * 4;
        model.cats[index].mapCoords.y = 12;
        model.cats[index].lookDir = (Direction)index;
    }
    /* Data: Room (1,3); cats at (16,12)/(20,12)/(24,12)/(28,12), facing N/E/S/W. */
    show_scene("D12: cats face north, east, south, west from left to right.");
}

/*----- Function: test_copycat_alignment -----
 PURPOSE: Display all four copycat directions with a line marking the bottom
          of each occupied tile to show horizontal centering and base alignment.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
static void test_copycat_alignment(void)
{
    int direction;
    begin_test_section("D13 Copycat tile alignment");
    printf("Expect north, east, south and west from left to right.\n");
    printf("Each sprite ends just above the line beneath its occupied tile.\n");
    pause_tests();
    prepare_scene();
    clear_screen(screen);
    model.copycat.position.y = 12;
    for (direction = 0; direction < 4; direction++)
    {
        /* Data: Tile row 12, columns 8/16/24/32, facing N/E/S/W. */
        model.copycat.position.x = 8 + direction * 8;
        model.copycat.lookDir = (Direction)direction;
        render_copycat(&model.copycat, screen);
        plot_horizontal_line(screen, MAP_TOP + 13 * TILE_SIZE,
                             MAP_LEFT + model.copycat.position.x * TILE_SIZE, TILE_SIZE);
    }
    pause_tests();
}

/*----- Function: test_system_messages -----
 PURPOSE: Display bottom-left messages over darkness and inspect clean removal,
          replacement and multiline alignment using simulated game ticks.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
static void test_system_messages(void)
{
    int tick;
    /* Data: Dark room (1,1), flashlight off, message duration 210 ticks. */
    begin_test_section("D14 Timed gameplay messages");
    printf("Expect black text on white at bottom-left, even outside the light.\n");
    printf("Keys advance: original, still visible at tick 209, removed at 210.\n");
    printf("Then two lines, a shorter replacement and a clean manual clear.\n");
    pause_tests();
    prepare_scene();
    model.player.roomCoords.y = 1;
    model.player.flashlight = false;
    drawn_state.valid = false;
    show_system_message("Messages remain visible outside the flashlight.", 210);
    render_if_changed(&model, screen, &drawn_state);
    pause_tests();
    for (tick = 0; tick < 209; tick++)
        tick_system_message();
    render_if_changed(&model, screen, &drawn_state);
    pause_tests();
    tick_system_message();
    render_if_changed(&model, screen, &drawn_state);
    pause_tests();
    /* Data: A two-line message, replaced by one short line before it expires. */
    show_system_message("1/8 cats\nHold E while facing a terminal to use it.", 210);
    render_if_changed(&model, screen, &drawn_state);
    pause_tests();
    show_system_message("2/8 cats", 210);
    render_if_changed(&model, screen, &drawn_state);
    pause_tests();
    clear_system_message();
    render_if_changed(&model, screen, &drawn_state);
    pause_tests();
}

/*----- Function: main -----
 PURPOSE: Present static model states and manual cache/UI checks.
 INPUT: Any key advances.
 OUTPUT: Cleared screen and restored text cursor on exit.
*/
/*----- Function: test_win_screen -----
 PURPOSE: Display the victory scan lines, clear central panel and confirmation text.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
static void test_win_screen(void)
{
    prepare_scene();
    model.winState = WIN_SCREEN;
    /* Data: A completed victory, independent of copycat state. */
    show_scene("D15: YOU WIN appears in the clear scan-line panel, with menu confirmation below.");
}

/*----- Function: test_disposal_screen -----
 PURPOSE: Display empty and full disposal lists, a changed selection and the
          restored room after closing the display.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
static void test_disposal_screen(void)
{
    int index;
    begin_test_section("D16 Disposal selection screen");
    printf("Expect white background, player above cats, arrows and Done.\n");
    printf("Keys advance: empty list, eight cats, Done selected, room restored.\n");
    pause_tests();
    prepare_scene();
    /* Data: Empty following list, selection zero means Done. */
    model.player.activeDispos = &model.map.rooms[9].bin;
    model.map.rooms[9].bin.index = 0;
    model.map.rooms[9].bin.visible = true;
    drawn_state.valid = false;
    render_if_changed(&model, screen, &drawn_state);
    pause_tests();
    /* Data: Eight following cats, first entry selected. */
    for (index = 0; index < CATS; index++)
    {
        model.cats[index].found = true;
        model.player.playerCats[index] = &model.cats[index];
    }
    render_if_changed(&model, screen, &drawn_state);
    pause_tests();
    /* Data: Full list with index CATS selects Done. */
    model.map.rooms[9].bin.index = CATS;
    render_if_changed(&model, screen, &drawn_state);
    pause_tests();
    /* Data: Done closes selection, so the full starting room returns. */
    model.map.rooms[9].bin.visible = false;
    model.player.activeDispos = NULL;
    render_if_changed(&model, screen, &drawn_state);
    pause_tests();
}

int main(void)
{
    screen = (UINT8 *)Physbase();
    linea0();
    set_render_font((const UINT8 *)V_FNT_AD);
    clear_system_message();
    Cconws("\033f");
    prepare_scene();
    /* Data: Room (1,3); player (22,12), cats (20,12)/(24,12), copycat (26,12). */
    show_scene("D01: lit starting room, outlined elevator and dotted area to its left.");
    model.player.flashlight = true;
    model.player.lookDir = NORTH;
    /* Data: Same starting room; flashlight=true; player faces NORTH. */
    show_scene("D01b: starting room stays fully lit with flashlight enabled.");
    test_flashlight_views();
    test_individual_objects();
    test_redraw_decisions();
    test_stamina_overlay();
    test_starting_room_changes();
    test_terminal_overlay();
    test_cat_directions();
    test_copycat_alignment();
    test_system_messages();
    test_win_screen();
    test_disposal_screen();
    /* TODO: game-over rendering and shaking-cat animation. */
    clear_screen(screen);
    Cconws("\033e");
    return 0;
}
