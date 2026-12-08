#include "render.h"
#include "raster.h"
#include "sprites.h"

/* main render code. */

static const UINT8 *render_font;

/*----- Function: set_render_font -----
 PURPOSE: Store the font used to draw gameplay messages.
 INPUT: font(const UINT8*): Address of a readable 4096-byte font table containing
        256 characters of 8 by 16 pixels in TOS row layout.
 OUTPUT: Nothing.
 ASSUMPTIONS: The font remains valid throughout gameplay. Set it before drawing
              the first frame. NULL disables message drawing.
*/
void set_render_font(const UINT8 *font)
{
    render_font = font;
}

/*----- Function: system_message_lines -----
 PURPOSE: Split a gameplay message into at most three left-aligned text lines
          and measure their longest width in characters.
 INPUT: message(const SystemMessage*): Address of the captured message text.
        lines(char[][80]): Storage for three null-terminated display lines.
 OUTPUT: Vec2: Longest line width in x and displayed line count in y.
*/
static Vec2 system_message_lines(const SystemMessage *message,
                                 char lines[][SYSTEM_MESSAGE_COLUMNS + 1])
{
    Vec2 size;
    int index, line = 0, column = 0;
    char character;
    size.x = 0;
    for (index = 0; index < SYSTEM_MESSAGE_LINES; index++)
        lines[index][0] = '\0';
    for (index = 0; message->text[index] != '\0' && line < SYSTEM_MESSAGE_LINES; index++)
    {
        character = message->text[index];
        if (character == '\r')
            continue;
        if (character == '\n')
        {
            line++;
            column = 0;
            continue;
        }
        if (column == SYSTEM_MESSAGE_COLUMNS)
        {
            line++;
            column = 0;
        }
        if (line == SYSTEM_MESSAGE_LINES)
            break;
        lines[line][column++] = character;
        lines[line][column] = '\0';
        if (column > size.x)
            size.x = column;
    }
    size.y = line < SYSTEM_MESSAGE_LINES ? line + 1 : SYSTEM_MESSAGE_LINES;
    return size;
}

/*----- Function: draw_system_message -----
 PURPOSE: Draw black gameplay text on a white patch aligned to the bottom-left
          screen corner, with four pixels of padding around the text.
 INPUT: message(const SystemMessage*): Address of the captured message to draw.
        base(UINT8*): Address of the start of a writable 32000-byte
        screen buffer.
 OUTPUT: Nothing.
 ASSUMPTIONS: Draw after gameplay darkness and other overlays. A font has been
              supplied. Text beyond three lines is not drawn.
*/
static void draw_system_message(const SystemMessage *message, UINT8 *base)
{
    char lines[SYSTEM_MESSAGE_LINES][SYSTEM_MESSAGE_COLUMNS + 1];
    Vec2 size;
    int row, top;
    if (!message->visible || render_font == 0)
        return;
    size = system_message_lines(message, lines);
    top = SCREEN_HEIGHT - size.y * 16 - 8;
    clear_region(base, top, 0, size.y * 16 + 8, size.x * 8 + 8);
    for (row = 0; row < size.y; row++)
        plot_string(base, render_font, top + 4 + row * 16, 4, lines[row]);
}

/*----- Function: same_system_message -----
 PURPOSE: Check whether two snapshots contain the same visible gameplay message.
 INPUT: first(const SystemMessage*): Address of the first message snapshot.
        second(const SystemMessage*): Address of the second message snapshot.
 OUTPUT: bool: true when visibility matches and any visible text revision
         matches, otherwise false.
*/
static bool same_system_message(const SystemMessage *first, const SystemMessage *second)
{
    return first->visible == second->visible &&
           (!first->visible || first->revision == second->revision);
}

/*----- Function: on_board -----
 PURPOSE: Check whether a room-local row and column identify a tile on the
          board.
 INPUT: row(int): Room-local tile row, measured downward from the top of the
        room.
        col(int): Room-local tile column, measured rightward from the left of
        the room.
 OUTPUT: bool: true for rows 0 through 24 and columns 0 through 39, otherwise
         false.
*/
static bool on_board(int row, int col)
{
    return row >= 0 && row < ROOM_HEIGHT && col >= 0 && col < ROOM_WIDTH;
}

/*----- Function: room_is_lit -----
 PURPOSE: Check whether the player is in the fully lit starting room at map
          coordinates (1,3).
 INPUT: viewer(const Player*): Address of the viewing player, including its
        room, local tile, facing and flashlight state.
 OUTPUT: bool: true in starting room (1,3), otherwise false.
*/
static bool room_is_lit(const Player *viewer)
{
    return viewer->roomCoords.x == 1 && viewer->roomCoords.y == 3;
}

/*----- Function: tile_cone_interval -----
 PURPOSE: Calculate the flashlight cone's potentially visible tile-column range
          for one room row.
 INPUT: viewer(const Player*): Address of the viewing player, including its
        room, local tile, facing and flashlight state.
        row(int): Room-local tile row, measured downward from the top of the
        room.
        left(int*): Address receiving the first visible tile column, included
        in the interval.
        right(int*): Address receiving the tile column just after the visible
        interval, excluded from the interval.
 OUTPUT: Nothing.
*/
static void tile_cone_interval(const Player *viewer, int row, int *left, int *right)
{
    int distance;
    *left = *right = 0;
    if (!viewer->flashlight)
        return;
    distance = row - viewer->mapCoords.y;
    switch (viewer->lookDir)
    {
    case NORTH:
    case SOUTH:
        if ((viewer->lookDir == NORTH && distance > 0) ||
            (viewer->lookDir == SOUTH && distance < 0))
            return;
        if (distance < 0)
            distance = -distance;
        *left = viewer->mapCoords.x - distance;
        *right = viewer->mapCoords.x + distance + 1;
        break;
    case EAST:
        if (distance < 0)
            distance = -distance;
        *left = viewer->mapCoords.x + distance;
        *right = ROOM_WIDTH;
        break;
    case WEST:
        if (distance < 0)
            distance = -distance;
        *right = viewer->mapCoords.x - distance + 1;
        break;
    }
}

/*----- Function: tile_interval -----
 PURPOSE: Calculate the visible tile-column range for one room row by combining
          the player's nearby square with the flashlight cone. Make the entire
          starting room visible.
 INPUT: viewer(const Player*): Address of the viewing player, including its
        room, local tile, facing and flashlight state.
        row(int): Room-local tile row, measured downward from the top of the
        room.
        left(int*): Address receiving the first visible tile column, included
        in the interval.
        right(int*): Address receiving the tile column just after the visible
        interval, excluded from the interval.
 OUTPUT: Nothing.
*/
static void tile_interval(const Player *viewer, int row, int *left, int *right)
{
    int distance, cone_left, cone_right;
    if (room_is_lit(viewer))
    {
        *left = 0;
        *right = ROOM_WIDTH;
        return;
    }
    distance = row - viewer->mapCoords.y;
    *left = *right = 0;
    if (distance >= -LOCAL_VIEW_TILES && distance <= LOCAL_VIEW_TILES)
    {
        *left = viewer->mapCoords.x - LOCAL_VIEW_TILES;
        *right = viewer->mapCoords.x + LOCAL_VIEW_TILES + 1;
    }
    tile_cone_interval(viewer, row, &cone_left, &cone_right);
    if (cone_left < cone_right)
    {
        if (*left >= *right)
        {
            *left = cone_left;
            *right = cone_right;
        }
        else
        {
            if (cone_left < *left)
                *left = cone_left;
            if (cone_right > *right)
                *right = cone_right;
        }
    }
    if (*left < 0)
        *left = 0;
    if (*right > ROOM_WIDTH)
        *right = ROOM_WIDTH;
}

/*----- Function: tile_visible -----
 PURPOSE: Check whether a room tile lies inside the player's nearby visible
          square or flashlight cone, or belongs to the fully lit starting room.
 INPUT: viewer(const Player*): Address of the viewing player, including its
        room, local tile, facing and flashlight state.
        row(int): Room-local tile row, measured downward from the top of the
        room.
        col(int): Room-local tile column, measured rightward from the left of
        the room.
 OUTPUT: bool: true if the tile is on the board and within the visible area,
         otherwise false.
*/
static bool tile_visible(const Player *viewer, int row, int col)
{
    int left, right;
    if (!on_board(row, col) || !on_board(viewer->mapCoords.y, viewer->mapCoords.x))
        return false;
    tile_interval(viewer, row, &left, &right);
    return col >= left && col < right;
}

/*----- Function: tile_sprite -----
 PURPOSE: Select the atlas sprite for a tile's type and door-half state.
 INPUT: tile(const Tile*): Address of the tile whose type and door-half state
        are inspected or set.
 OUTPUT: int: Sprite-array index, or -1 when the tile has no sprite to draw.
*/
static int tile_sprite(const Tile *tile)
{
    switch (tile->type)
    {
    case WALL:
        return SPR_WALL;
    case CLOSEDDOOR:
        return tile->doorHalf == DOOR_RIGHT ? SPR_DOOR_RIGHT : SPR_DOOR_LEFT;
    case OPENDOOR:
        return tile->doorHalf == DOOR_RIGHT ? SPR_OPEN_RIGHT : SPR_OPEN_LEFT;
    case TERMINAL:
        return SPR_TERMINAL;
    case DISPOSALBIN:
        return SPR_BIN;
    case NOISETRAP:
        return SPR_NOISE;
    case SAFE:
        return SPR_SAFE;
    case ELEVATOR_WALL:
        return SPR_ELEVATOR_WALL;
    default:
        if (tile->type >= ELEVATOR_SIDE_TOP_LEFT &&
            tile->type <= ELEVATOR_SIDE_BOTTOM_RIGHT)
        {
            return SPR_ELEVATOR_SIDE_TOP_LEFT + tile->type - ELEVATOR_SIDE_TOP_LEFT;
        }
        return -1;
    }
}

/*----- Function: render_tile -----
 PURPOSE: Draw the tile's 16 by 16 sprite at its fixed position in the
          room-centred grid. Skip tiles without artwork and coordinates outside
          the board.
 INPUT: tile(const Tile*): Address of the tile whose type and door-half state
        are inspected or set.
        row(int): Room-local tile row, measured downward from the top of the
        room.
        col(int): Room-local tile column, measured rightward from the left of
        the room.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
 OUTPUT: Nothing.
*/
void render_tile(const Tile *tile, int row, int col, UINT8 *base)
{
    int sprite;
    if (!on_board(row, col))
        return;
    sprite = tile_sprite(tile);
    if (sprite >= 0)
        plot_16bit_bitmap(base, MAP_TOP + row * TILE_SIZE,
                          MAP_LEFT + col * TILE_SIZE, sprites16[sprite], 16);
}

/*----- Function: render_board -----
 PURPOSE: Draw only the visible tile ranges in the player's current room using
          a camera fixed to the room centre.
 INPUT: board(const Room*): Address of the room selected by the viewer's
        map-grid coordinates.
        viewer(const Player*): Address of the viewing player, including its
        room, local tile, facing and flashlight state.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
 OUTPUT: Nothing.
 ASSUMPTIONS: board is the current room and viewer is valid. Hidden tiles are
              skipped rather than cleared.
*/
void render_board(const Room *board, const Player *viewer, UINT8 *base)
{
    int row, col, left, right, top, bottom;
    if (!on_board(viewer->mapCoords.y, viewer->mapCoords.x))
        return;
    top = 0;
    bottom = ROOM_HEIGHT;
    if (!viewer->flashlight && !room_is_lit(viewer))
    {
        top = viewer->mapCoords.y - LOCAL_VIEW_TILES;
        bottom = viewer->mapCoords.y + LOCAL_VIEW_TILES + 1;
        if (top < 0)
            top = 0;
        if (bottom > ROOM_HEIGHT)
            bottom = ROOM_HEIGHT;
    }
    for (row = top; row < bottom; row++)
    {
        tile_interval(viewer, row, &left, &right);
        for (col = left; col < right; col++)
        {
            render_tile(&board->room[row][col], row, col, base);
        }
    }
}

/*----- Function: actor_direction -----
 PURPOSE: Convert a facing direction into the front, right, back or left atlas
          offset used by player and cat sprites.
 INPUT: facing(Direction): Facing direction selected from NORTH, EAST, SOUTH or
        WEST.
 OUTPUT: int: Sprite offset 2 for north, 1 for east, 3 for west and 0 for south
         or an invalid direction.
*/
static int actor_direction(Direction facing)
{
    switch (facing)
    {
    case NORTH:
        return 2;
    case EAST:
        return 1;
    case WEST:
        return 3;
    default:
        return 0; /* for south or any other values if that somehow happens. */
    }
}

/*----- Function: render_player -----
 PURPOSE: Draw the player's directional 16 by 16 sprite on its logical tile.
 INPUT: player(const Player*): Address of the player whose state is read or
        updated.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
 OUTPUT: Nothing.
 ASSUMPTIONS: The caller supplies the player in the room being drawn.
*/
void render_player(const Player *player, UINT8 *base)
{
    int row, col;
    row = player->mapCoords.y;
    col = player->mapCoords.x;
    if (!on_board(row, col))
        return;
    plot_16bit_bitmap(base, MAP_TOP + row * TILE_SIZE, MAP_LEFT + col * TILE_SIZE,
                      sprites16[SPR_PLAYER_FRONT + actor_direction(player->lookDir)], 16);
}

/*----- Function: render_cat -----
 PURPOSE: Draw a present cat's directional 16 by 16 sprite at its logical tile
          plus its pixel shaking offset.
 INPUT: cat(const Cat*): Address of the cat whose state is read or updated.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
 OUTPUT: Nothing.
 ASSUMPTIONS: The caller handles room visibility. Pixel offsets change artwork
              only, not tile coordinates.
*/
void render_cat(const Cat *cat, UINT8 *base)
{
    int row, col;
    if (cat->missing)
        return;
    row = cat->mapCoords.y;
    col = cat->mapCoords.x;
    if (!on_board(row, col))
        return;
    plot_16bit_bitmap(base, MAP_TOP + row * TILE_SIZE + cat->shakeY, MAP_LEFT + col * TILE_SIZE + cat->shakeX,
                      sprites16[SPR_CAT_FRONT + actor_direction(cat->lookDir)], 16);
}

/*----- Function: render_copycat -----
 PURPOSE: Draw the copycat's directional 32 by 32 sprite centred horizontally
          on its logical tile, with its bottom edge aligned to the tile's
          bottom edge, when rendering is enabled.
 INPUT: copycat(const CopyCat*): Address of the copycat whose position, facing
        and render flag describe its sprite.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
 OUTPUT: Nothing.
 ASSUMPTIONS: The caller handles room visibility. The artwork covers the
              occupied tile row and the row immediately above it.
*/
void render_copycat(const CopyCat *copycat, UINT8 *base)
{
    int row, col, facing;
    row = copycat->position.y;
    col = copycat->position.x;
    if (!copycat->render || !on_board(row, col))
        return;
    facing = (int)copycat->lookDir;
    if (facing < NORTH || facing > WEST)
        facing = SOUTH;
    plot_32bit_bitmap(base, MAP_TOP + row * TILE_SIZE - TILE_SIZE,
                      MAP_LEFT + col * TILE_SIZE - TILE_SIZE / 2, sprites32[facing], 32);
}

/*----- Function: copycat_visible -----
 PURPOSE: Check whether the copycat is enabled and any tile touched by its
          bottom-aligned sprite could be visible to the player. Check its
          occupied tile row and the row immediately above it.
 INPUT: viewer(const Player*): Address of the viewing player, including its
        room, local tile, facing and flashlight state.
        copycat(const CopyCat*): Address of the copycat whose position, facing
        and render flag describe its sprite.
 OUTPUT: bool: true if rendering is enabled and any part of the copycat's tile
         footprint could be visible, otherwise false.
*/
static bool copycat_visible(const Player *viewer, const CopyCat *copycat)
{
    int row, col, dy, dx;
    row = copycat->position.y;
    col = copycat->position.x;
    if (!copycat->render || !on_board(row, col))
        return false;
    for (dy = -1; dy <= 0; dy++)
    {
        for (dx = -1; dx <= 1; dx++)
        {
            if (tile_visible(viewer, row + dy, col + dx))
                return true;
        }
    }
    return false;
}

/*----- Function: cone_interval -----
 PURPOSE: Calculate the flashlight cone's visible pixel-column range on one
          screen row.
 INPUT: viewer(const Player*): Address of the viewing player, including its
        room, local tile, facing and flashlight state.
        row(int): Screen row of the drawing position in pixels, measured
        downward from the top edge.
        left(int*): Address receiving the first visible pixel column, included
        in the interval.
        right(int*): Address receiving the pixel column just after the visible
        interval, excluded from the interval.
 OUTPUT: Nothing.
*/
static void cone_interval(const Player *viewer, int row, int *left, int *right)
{
    int center_row, center_col, distance;
    center_row = MAP_TOP + viewer->mapCoords.y * TILE_SIZE + TILE_SIZE / 2;
    center_col = MAP_LEFT + viewer->mapCoords.x * TILE_SIZE + TILE_SIZE / 2;
    distance = row - center_row;
    *left = *right = 0;
    if (!viewer->flashlight)
        return;
    if (distance < 0)
        distance = -distance;
    switch (viewer->lookDir)
    {
    case NORTH:
    case SOUTH:
        if ((viewer->lookDir == NORTH && row > center_row) ||
            (viewer->lookDir == SOUTH && row < center_row))
            return;
        *left = center_col - distance;
        *right = center_col + distance;
        break;
    case EAST:
        *left = center_col + distance;
        *right = MAP_LEFT + ROOM_WIDTH * TILE_SIZE;
        break;
    case WEST:
        *left = MAP_LEFT;
        *right = center_col - distance;
        break;
    }
}

/*----- Function: light_interval -----
 PURPOSE: Calculate the visible pixel-column range on one screen row by
          combining the nearby square and smooth flashlight cone, clipped to
          the room.
 INPUT: viewer(const Player*): Address of the viewing player, including its
        room, local tile, facing and flashlight state.
        row(int): Screen row of the drawing position in pixels, measured
        downward from the top edge.
        left(int*): Address receiving the first visible pixel column, included
        in the interval.
        right(int*): Address receiving the pixel column just after the visible
        interval, excluded from the interval.
 OUTPUT: Nothing.
*/
static void light_interval(const Player *viewer, int row, int *left, int *right)
{
    int square_top, square_left, square_size, cone_left, cone_right;
    square_top = MAP_TOP + (viewer->mapCoords.y - LOCAL_VIEW_TILES) * TILE_SIZE;
    square_left = MAP_LEFT + (viewer->mapCoords.x - LOCAL_VIEW_TILES) * TILE_SIZE;
    square_size = (LOCAL_VIEW_TILES * 2 + 1) * TILE_SIZE;
    *left = *right = 0;
    if (row >= square_top && row < square_top + square_size)
    {
        *left = square_left;
        *right = square_left + square_size;
    }
    cone_interval(viewer, row, &cone_left, &cone_right);
    if (cone_left < cone_right)
    {
        if (*left >= *right)
        {
            *left = cone_left;
            *right = cone_right;
        }
        else
        {
            if (cone_left < *left)
                *left = cone_left;
            if (cone_right > *right)
                *right = cone_right;
        }
    }
    if (*left < MAP_LEFT)
        *left = MAP_LEFT;
    if (*right > MAP_LEFT + ROOM_WIDTH * TILE_SIZE)
        *right = MAP_LEFT + ROOM_WIDTH * TILE_SIZE;
}

/*----- Function: render_darkness -----
 PURPOSE: Draw black horizontal spans outside the player's nearby visible
          square and flashlight cone. Leave the starting room fully lit.
 INPUT: viewer(const Player*): Address of the viewing player, including its
        room, local tile, facing and flashlight state.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
 OUTPUT: Nothing.
 ASSUMPTIONS: Draw room objects first and overlays afterwards. Walls do not
              block the cone.
*/
void render_darkness(const Player *viewer, UINT8 *base)
{
    int row, left, right, room_right;
    if (room_is_lit(viewer))
        return;
    room_right = MAP_LEFT + ROOM_WIDTH * TILE_SIZE;
    if (!on_board(viewer->mapCoords.y, viewer->mapCoords.x))
    {
        plot_rectangle(base, MAP_TOP, MAP_LEFT, ROOM_HEIGHT * TILE_SIZE,
                       ROOM_WIDTH * TILE_SIZE);
        return;
    }
    for (row = MAP_TOP; row < MAP_TOP + ROOM_HEIGHT * TILE_SIZE; row++)
    {
        light_interval(viewer, row, &left, &right);
        if (left >= right)
        {
            plot_horizontal_line(base, row, MAP_LEFT, ROOM_WIDTH * TILE_SIZE);
        }
        else
        {
            if (left > MAP_LEFT)
                plot_horizontal_line(base, row, MAP_LEFT, (UINT16)(left - MAP_LEFT));
            if (right < room_right)
                plot_horizontal_line(base, row, right, (UINT16)(room_right - right));
        }
    }
}

/*----- Function: same_room -----
 PURPOSE: Compare two map-grid room positions for equal column and row
          coordinates.
 INPUT: first(Vec2): First map-grid room position, with column in x and row in
        y.
        second(Vec2): Second map-grid room position, with column in x and row
        in y.
 OUTPUT: bool: true if both room coordinates match, otherwise false.
*/
static bool same_room(Vec2 first, Vec2 second)
{
    return first.x == second.x && first.y == second.y;
}

/*----- Function: actor_state -----
 PURPOSE: Create a rendering snapshot containing an actor's position, room,
          facing and visibility with zero pixel offsets.
 INPUT: position(Vec2): Room-local tile position, with column in x and row in
        y.
        roomCoords(Vec2): Map-grid room position, with column in x and row in
        y. Rooms occupy (0,0) through (2,2) and (1,3).
        lookDir(Direction): Facing direction selected from NORTH, EAST, SOUTH
        or WEST.
        visible(bool): true if the actor should be drawn in this snapshot, or
        false if it should be hidden.
 OUTPUT: RenderActor: Snapshot of the supplied drawing properties with zero
         shaking offsets.
*/
static RenderActor actor_state(Vec2 position, Vec2 roomCoords,
                               Direction lookDir, bool visible)
{
    RenderActor actor;
    actor.position = position;
    actor.roomCoords = roomCoords;
    actor.offsetX = actor.offsetY = 0;
    actor.lookDir = lookDir;
    actor.visible = visible;
    return actor;
}

/*----- Function: capture_render_state -----
 PURPOSE: Copy the model properties affecting the current room image into a
          rendering snapshot, including actor visibility, shaking, lighting and
          terminal progress and timed gameplay messages.
 INPUT: model(const Model*): Address of the initialized game model containing
        the player, map, cats and encounter state.
        state(RenderState*): Address of the rendering snapshot to populate. Its
        terminal-background storage is cleared.
 OUTPUT: Nothing.
 ASSUMPTIONS: The model and destination are valid. The caller prevents
              concurrent model changes or retries the copy if an update occurs.
*/
void capture_render_state(const Model *model, RenderState *state)
{
    int i;
    bool visible;
    const Player *viewer = &model->player;
    state->playerCatsNum = 0;
    state->presentation = model->winState == WIN_SCREEN ? GAME_SCREEN_WIN : model->copycat.screen;
    state->room = map_room_at(&model->map, viewer->roomCoords);
    state->roomRevision = state->room ? state->room->pathRevision : 0;
    state->flashlight = viewer->flashlight && !room_is_lit(viewer);
    state->staminaBar = viewer->staminaBar;
    capture_system_message(&state->message);
    state->player = actor_state(viewer->mapCoords, viewer->roomCoords, viewer->lookDir, true);
    for (i = 0; i < CATS; i++)
    {
        visible = !model->cats[i].missing && same_room(model->cats[i].roomCoords, viewer->roomCoords) &&
                  tile_visible(viewer, model->cats[i].mapCoords.y, model->cats[i].mapCoords.x);
        state->cats[i] = actor_state(model->cats[i].mapCoords, model->cats[i].roomCoords,
                                     model->cats[i].lookDir, visible);
        state->cats[i].offsetX = model->cats[i].shakeX;
        state->cats[i].offsetY = model->cats[i].shakeY;
    }
    visible = model->copycat.screen == CC_SCREEN_CAUGHT || (same_room(model->copycat.roomCoords, viewer->roomCoords) &&
                                                            copycat_visible(viewer, &model->copycat));
    state->copycat = actor_state(model->copycat.position, model->copycat.roomCoords,
                                 model->copycat.lookDir, visible);
    state->terminal.position.x = 0;
    state->terminal.position.y = 0;
    state->terminal.progress = 0;
    state->terminal.visible = false;

    if (state->room != NULL && viewer->activeTerminal == &state->room->terminal)
    {
        state->terminal.position = state->room->terminal.position;
        state->terminal.progress = state->room->terminal.progress;
        state->terminal.visible = on_board(state->terminal.position.y,
                                           state->terminal.position.x);
    }
    for (i = 0; i < TERMINAL_BAR_BYTES; i++)
        state->terminalBackground[i] = 0;

    state->dispos.index = 0;
    state->dispos.visible = false;
    while (state->playerCatsNum < CATS && viewer->playerCats[state->playerCatsNum] != NULL)
        state->playerCatsNum++;
    if (viewer->activeDispos != NULL)
    {
        state->dispos.index = viewer->activeDispos->index;
        state->dispos.visible = viewer->activeDispos->visible;
    }
    if (state->dispos.index > state->playerCatsNum)
        state->dispos.index = state->playerCatsNum;
    if (state->presentation == CC_SCREEN_NORMAL && state->dispos.visible)
        state->presentation = DISPO;

    state->valid = true;
}

/*----- Function: terminal_fill -----
 PURPOSE: Convert terminal interaction progress to a clamped fill width inside
          the progress bar.
 INPUT: progress(int): Terminal interaction progress, normally from 0 through
        TERM_INTERACT. Values outside this range are clamped.
 OUTPUT: int: Black fill width from 0 through 30 pixels.
*/
static int terminal_fill(int progress)
{
    if (progress <= 0)
        return 0;
    if (progress >= TERM_INTERACT)
        return TERMINAL_BAR_WIDTH - 2;
    return (int)((long)progress * (TERMINAL_BAR_WIDTH - 2) / TERM_INTERACT);
}

/*----- Function: terminal_bar_position -----
 PURPOSE: Calculate the top-left pixel position of the 32 by 8 progress bar
          centred two pixels above its terminal tile.
 INPUT: tile(Vec2): Room-local tile position, with column in x and row in y.
 OUTPUT: Vec2: Top-left screen pixel position, with column in x and row in y.
*/
static Vec2 terminal_bar_position(Vec2 tile)
{
    Vec2 position;
    position.x = MAP_LEFT + tile.x * TILE_SIZE + TILE_SIZE / 2 - TERMINAL_BAR_WIDTH / 2;
    position.y = MAP_TOP + tile.y * TILE_SIZE - TERMINAL_BAR_HEIGHT - TERMINAL_BAR_GAP;
    return position;
}

/*----- Function: draw_terminal_bar -----
 PURPOSE: Draw a 32 by 8 terminal progress bar with a white surround and black
          interior fill proportional to progress.
 INPUT: terminal(const RenderTerminal*): Address of the captured terminal
        position, progress and visibility state.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
 OUTPUT: Nothing.
 ASSUMPTIONS: Draw after room darkness so the bar stays visible.
*/
static void draw_terminal_bar(const RenderTerminal *terminal, UINT8 *base)
{
    Vec2 position = terminal_bar_position(terminal->position);
    int filled = terminal_fill(terminal->progress);
    clear_region(base, position.y, position.x, TERMINAL_BAR_HEIGHT, TERMINAL_BAR_WIDTH);
    if (filled > 0)
        plot_rectangle(base, position.y + 1, position.x + 1,
                       TERMINAL_BAR_HEIGHT - 2, (UINT16)filled);
}

/*----- Function: render_terminal_progress -----
 PURPOSE: Draw the terminal's progress bar above its tile when progress is
          positive.
 INPUT: terminal(const Terminal*): Address of the terminal whose tile position
        and interaction progress determine the overlay.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
 OUTPUT: Nothing.
 ASSUMPTIONS: Draw after room darkness so the bar stays visible.
*/
void render_terminal_progress(const Terminal *terminal, UINT8 *base)
{
    RenderTerminal current;
    if (terminal->progress <= 0 || !on_board(terminal->position.y, terminal->position.x))
        return;
    current.position = terminal->position;
    current.progress = terminal->progress;
    current.visible = true;
    draw_terminal_bar(&current, base);
}

/*----- Function: same_terminal_geometry -----
 PURPOSE: Compare whether two terminal bars have the same visibility and, when
          visible, the same position.
 INPUT: previous(const RenderTerminal*): Address of the previous terminal-bar
        snapshot.
        current(const RenderTerminal*): Address of the current terminal-bar
        snapshot.
 OUTPUT: bool: true if visibility matches and any visible bars share a
         position, otherwise false.
*/
static bool same_terminal_geometry(const RenderTerminal *previous, const RenderTerminal *current)
{
    return previous->visible == current->visible &&
           (!current->visible || same_room(previous->position, current->position));
}

/*----- Function: same_terminal_bar -----
 PURPOSE: Compare the visible position and pixel fill of two terminal bars.
 INPUT: previous(const RenderTerminal*): Address of the previous bar snapshot.
        current(const RenderTerminal*): Address of the current bar snapshot.
 OUTPUT: bool: true if both bars have the same visible appearance, otherwise
         false.
*/
static bool same_terminal_bar(const RenderTerminal *previous, const RenderTerminal *current)
{
    return same_terminal_geometry(previous, current) &&
           (!current->visible || terminal_fill(previous->progress) == terminal_fill(current->progress));
}

/*----- Function: terminal_background -----
 PURPOSE: Save or restore the screen bytes beneath a terminal progress bar
          using the buffer's own 32-byte background storage.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
        terminal(const RenderTerminal*): Address of the captured terminal
        position, progress and visibility state.
        background(UINT8*): Address of the 32-byte background storage belonging
        to this screen buffer.
        save(bool): true to save screen bytes into background, or false to
        restore the saved bytes to the screen.
 OUTPUT: Nothing.
 ASSUMPTIONS: The terminal bar starts on a byte boundary. Saved bytes belong to
              this framebuffer and bar position.
*/
static void terminal_background(UINT8 *base, const RenderTerminal *terminal,
                                UINT8 *background, bool save)
{
    Vec2 position = terminal_bar_position(terminal->position);
    int row, byte, screen_row, screen_byte, index;
    for (row = 0; row < TERMINAL_BAR_HEIGHT; row++)
    {
        screen_row = position.y + row;
        for (byte = 0; byte < TERMINAL_BAR_WIDTH / 8; byte++)
        {
            index = row * (TERMINAL_BAR_WIDTH / 8) + byte;
            screen_byte = position.x / 8 + byte;
            if (save)
                background[index] = 0;
            if (screen_row < 0 || screen_row >= SCREEN_HEIGHT ||
                screen_byte < 0 || screen_byte >= SCREEN_WIDTH_BYTES)
                continue;
            if (save)
                background[index] = base[screen_row * SCREEN_WIDTH_BYTES + screen_byte];
            else
                base[screen_row * SCREEN_WIDTH_BYTES + screen_byte] = background[index];
        }
    }
}

/*----- Function: redraw_terminal_bar -----
 PURPOSE: Change only the black or white interior strip between the previous
          and current terminal progress widths.
 INPUT: previous(const RenderTerminal*): Address of the previous terminal-bar
        snapshot.
        current(const RenderTerminal*): Address of the current terminal-bar
        snapshot.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
 OUTPUT: Nothing.
 ASSUMPTIONS: Both bars are visible at the same position and the previous bar
              is already drawn.
*/
static void redraw_terminal_bar(const RenderTerminal *previous,
                                const RenderTerminal *current, UINT8 *base)
{
    Vec2 position = terminal_bar_position(current->position);
    int before = terminal_fill(previous->progress);
    int after = terminal_fill(current->progress);
    if (after > before)
        plot_rectangle(base, position.y + 1, position.x + 1 + before,
                       TERMINAL_BAR_HEIGHT - 2, (UINT16)(after - before));
    else if (after < before)
        clear_region(base, position.y + 1, position.x + 1 + after,
                     TERMINAL_BAR_HEIGHT - 2, (UINT16)(before - after));
}

/*----- Function: same_actor -----
 PURPOSE: Compare an actor's visible drawing properties. Treat actors hidden in
          both snapshots as unchanged.
 INPUT: first(const RenderActor*): Address of the first actor snapshot to
        compare.
        second(const RenderActor*): Address of the second actor snapshot to
        compare.
 OUTPUT: bool: true if the actor would look unchanged, otherwise false.
*/
static bool same_actor(const RenderActor *first, const RenderActor *second)
{
    if (first->visible != second->visible)
        return false;
    if (!first->visible)
        return true;
    return same_room(first->position, second->position) &&
           same_room(first->roomCoords, second->roomCoords) &&
           first->lookDir == second->lookDir && first->offsetX == second->offsetX &&
           first->offsetY == second->offsetY;
}

/*----- Function: same_frame -----
 PURPOSE: Compare room identity, door revision, encounter presentation,
          flashlight and visible actor properties in two snapshots. Exclude
          stamina and terminal overlays.
 INPUT: first(const RenderState*): Address of the first captured frame to
        compare.
        second(const RenderState*): Address of the second captured frame to
        compare.
 OUTPUT: bool: true if room, presentation, lighting and visible actors match,
         otherwise false. Overlays are not compared.
*/
static bool same_frame(const RenderState *first, const RenderState *second)
{
    int i;
    if (first->presentation != second->presentation || first->room != second->room || first->roomRevision != second->roomRevision ||
        first->flashlight != second->flashlight ||
        !same_actor(&first->player, &second->player) ||
        !same_actor(&first->copycat, &second->copycat))
        return false;
    for (i = 0; i < CATS; i++)
        if (!same_actor(&first->cats[i], &second->cats[i]))
            return false;
    return true;
}

/*----- Function: same_bar_geometry -----
 PURPOSE: Compare the position, maximum width and height of two stamina bars.
 INPUT: first(const StaminaBar*): Address of the first stamina bar whose
        geometry is compared.
        second(const StaminaBar*): Address of the second stamina bar whose
        geometry is compared.
 OUTPUT: bool: true if position, maximum width and height match, otherwise
         false.
*/
static bool same_bar_geometry(const StaminaBar *first, const StaminaBar *second)
{
    return same_room(first->position, second->position) &&
           first->staminaTotal == second->staminaTotal && first->height == second->height;
}

/* Old/new player and cats, three copycat footprints, and two door halves. */
#define MAX_CHANGED_TILES (2 * (CATS + 1) + 18 + 2)

typedef struct
{
    Vec2 positions[MAX_CHANGED_TILES];
    int count;
} ChangedTiles;

/*----- Function: tile_changed -----
 PURPOSE: Check whether a room-local tile is listed for background restoration.
 INPUT: tiles(const ChangedTiles*): Address of the list of room-local tiles
        requiring background restoration.
        row(int): Room-local tile row, measured downward from the top of the
        room.
        col(int): Room-local tile column, measured rightward from the left of
        the room.
 OUTPUT: bool: true if the tile is in the restoration list, otherwise false.
*/
static bool tile_changed(const ChangedTiles *tiles, int row, int col)
{
    int index;
    for (index = 0; index < tiles->count; index++)
    {
        if (tiles->positions[index].x == col && tiles->positions[index].y == row)
            return true;
    }
    return false;
}

/*----- Function: mark_tile -----
 PURPOSE: Add an on-board tile to the background-restoration list if it is not
          already listed.
 INPUT: tiles(ChangedTiles*): Address of the list of room-local tiles requiring
        background restoration.
        row(int): Room-local tile row, measured downward from the top of the
        room.
        col(int): Room-local tile column, measured rightward from the left of
        the room.
 OUTPUT: Nothing.
 ASSUMPTIONS: The list has room for another tile. Its configured capacity
              covers the supported actor and door footprints.
*/
static void mark_tile(ChangedTiles *tiles, int row, int col)
{
    if (!on_board(row, col) || tile_changed(tiles, row, col))
        return;
    tiles->positions[tiles->count].x = col;
    tiles->positions[tiles->count].y = row;
    tiles->count++;
}

/*----- Function: mark_actor -----
 PURPOSE: Add the tiles covered by a visible actor to the background-restoration
          list. The copycat covers up to three columns across its occupied
          tile row and the row immediately above it.
 INPUT: tiles(ChangedTiles*): Address of the list of room-local tiles requiring
        background restoration.
        actor(const RenderActor*): Address of the captured actor drawing state,
        including tile position and visibility.
        large(bool): true for the copycat footprint covering neighboring tiles,
        or false for a one-tile actor.
 OUTPUT: Nothing.
*/
static void mark_actor(ChangedTiles *tiles, const RenderActor *actor, bool large)
{
    int row, col, radius;
    if (!actor->visible)
        return;
    radius = large ? 1 : 0;
    for (row = actor->position.y - radius; row <= actor->position.y; row++)
    {
        for (col = actor->position.x - radius; col <= actor->position.x + radius; col++)
            mark_tile(tiles, row, col);
    }
}

/*----- Function: mark_changed_actors -----
 PURPOSE: Add the previous and current footprints of actors whose visible
          drawing properties changed to the background-restoration list.
 INPUT: tiles(ChangedTiles*): Address of the list of room-local tiles requiring
        background restoration.
        previous(const RenderState*): Address of the previous frame drawn in
        this screen buffer.
        current(const RenderState*): Address of the new captured frame to draw.
 OUTPUT: Nothing.
*/
static void mark_changed_actors(ChangedTiles *tiles, const RenderState *previous,
                                const RenderState *current)
{
    int index;
    if (!same_actor(&previous->player, &current->player))
    {
        mark_actor(tiles, &previous->player, false);
        mark_actor(tiles, &current->player, false);
    }
    for (index = 0; index < CATS; index++)
    {
        if (!same_actor(&previous->cats[index], &current->cats[index]))
        {
            mark_actor(tiles, &previous->cats[index], false);
            mark_actor(tiles, &current->cats[index], false);
        }
    }
    if (!same_actor(&previous->copycat, &current->copycat))
    {
        mark_actor(tiles, &previous->copycat, true);
        mark_actor(tiles, &current->copycat, true);
    }
}

/*----- Function: mark_changed_doors -----
 PURPOSE: Add the current room's linked door tiles to the
          background-restoration list.
 INPUT: tiles(ChangedTiles*): Address of the list of room-local tiles requiring
        background restoration.
        room(const Room*): Address of the room containing the tiles to inspect.
 OUTPUT: bool: true if at least one linked door tile was found and marked,
         otherwise false.
*/
static bool mark_changed_doors(ChangedTiles *tiles, const Room *room)
{
    int row, col;
    bool found = false;
    for (row = 0; row < ROOM_HEIGHT; row++)
    {
        for (col = 0; col < ROOM_WIDTH; col++)
        {
            if (&room->room[row][col] == room->terminal.doors[0] ||
                &room->room[row][col] == room->terminal.doors[1])
            {
                mark_tile(tiles, row, col);
                found = true;
            }
        }
    }
    return found;
}

/*----- Function: copycat_touches_tiles -----
 PURPOSE: Check whether the visible copycat sprite overlaps any tile in the
          background-restoration list across its occupied row and the row
          immediately above it.
 INPUT: actor(const RenderActor*): Address of the captured actor drawing state,
        including tile position and visibility.
        tiles(const ChangedTiles*): Address of the list of room-local tiles
        requiring background restoration.
 OUTPUT: bool: true if a visible copycat overlaps any listed tile, otherwise
         false.
*/
static bool copycat_touches_tiles(const RenderActor *actor, const ChangedTiles *tiles)
{
    int row, col;
    if (!actor->visible)
        return false;
    for (row = actor->position.y - 1; row <= actor->position.y; row++)
    {
        for (col = actor->position.x - 1; col <= actor->position.x + 1; col++)
        {
            if (tile_changed(tiles, row, col))
                return true;
        }
    }
    return false;
}

/*----- Function: draw_changed_actors -----
 PURPOSE: Redraw cats, the copycat and the player where restored background
          tiles overlap their sprites.
 INPUT: frame(const RenderState*): Address of the captured frame containing
        room, actor, lighting and overlay drawing properties.
        tiles(const ChangedTiles*): Address of the list of room-local tiles
        requiring background restoration.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
 OUTPUT: Nothing.
*/
static void draw_changed_actors(const RenderState *frame, const ChangedTiles *tiles,
                                UINT8 *base)
{
    int index, facing;
    const RenderActor *actor;
    for (index = 0; index < CATS; index++)
    {
        actor = &frame->cats[index];
        if (actor->visible && tile_changed(tiles, actor->position.y, actor->position.x))
            plot_16bit_bitmap(base, MAP_TOP + actor->position.y * TILE_SIZE + actor->offsetY,
                              MAP_LEFT + actor->position.x * TILE_SIZE + actor->offsetX,
                              sprites16[SPR_CAT_FRONT + actor_direction(actor->lookDir)], 16);
    }
    actor = &frame->copycat;
    if (copycat_touches_tiles(actor, tiles))
    {
        facing = (int)actor->lookDir;
        if (facing < NORTH || facing > WEST)
            facing = SOUTH;
        plot_32bit_bitmap(base, MAP_TOP + actor->position.y * TILE_SIZE - TILE_SIZE,
                          MAP_LEFT + actor->position.x * TILE_SIZE - TILE_SIZE / 2, sprites32[facing], 32);
    }
    actor = &frame->player;
    if (actor->visible && tile_changed(tiles, actor->position.y, actor->position.x))
        plot_16bit_bitmap(base, MAP_TOP + actor->position.y * TILE_SIZE,
                          MAP_LEFT + actor->position.x * TILE_SIZE,
                          sprites16[SPR_PLAYER_FRONT + actor_direction(actor->lookDir)], 16);
}

/*----- Function: bar_touches_tiles -----
 PURPOSE: Check whether any restored background tile overlaps the stamina bar,
          including its border.
 INPUT: bar(const StaminaBar*): Address of the stamina bar whose position,
        interior dimensions and border are checked.
        tiles(const ChangedTiles*): Address of the list of room-local tiles
        requiring background restoration.
 OUTPUT: bool: true if any listed tile overlaps the bar, otherwise false.
*/
static bool bar_touches_tiles(const StaminaBar *bar, const ChangedTiles *tiles)
{
    int index, top, left;
    if (bar->staminaTotal <= 0 || bar->height <= 0)
        return false;
    for (index = 0; index < tiles->count; index++)
    {
        top = MAP_TOP + tiles->positions[index].y * TILE_SIZE;
        left = MAP_LEFT + tiles->positions[index].x * TILE_SIZE;
        if (left < bar->position.x + bar->staminaTotal + 2 &&
            left + TILE_SIZE > bar->position.x &&
            top < bar->position.y + bar->height + 2 &&
            top + TILE_SIZE > bar->position.y)
            return true;
    }
    return false;
}

/*----- Function: render_starting_changes -----
 PURPOSE: Restore changed actor and door tiles in an already drawn starting
          room, redraw affected actors and update the stamina overlay.
 INPUT: current(const RenderState*): Address of the new captured frame to draw.
        previous(const RenderState*): Address of the previous frame drawn in
        this screen buffer.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
 OUTPUT: bool: true after completing the incremental update, or false when a
         room revision cannot be explained by linked doors.
 ASSUMPTIONS: Both snapshots describe the same fully lit starting room and have
              matching stamina-bar geometry. The previous frame is already in
              base.
*/
static bool render_starting_changes(const RenderState *current, const RenderState *previous,
                                    UINT8 *base)
{
    ChangedTiles tiles;
    int index, row, col;
    tiles.count = 0;
    mark_changed_actors(&tiles, previous, current);
    if (previous->roomRevision != current->roomRevision &&
        !mark_changed_doors(&tiles, current->room))
        return false;
    /* An opaque copycat redraw can affect actors on its neighboring tiles. */
    if (copycat_touches_tiles(&current->copycat, &tiles))
        mark_actor(&tiles, &current->copycat, true);
    for (index = 0; index < tiles.count; index++)
    {
        row = tiles.positions[index].y;
        col = tiles.positions[index].x;
        clear_region(base, MAP_TOP + row * TILE_SIZE, MAP_LEFT + col * TILE_SIZE,
                     TILE_SIZE, TILE_SIZE);
        render_tile(&current->room->room[row][col], row, col, base);
    }
    draw_changed_actors(current, &tiles, base);
    if (bar_touches_tiles(&current->staminaBar, &tiles))
        draw_staminabar(base, current->staminaBar);
    else if (previous->staminaBar.stamina != current->staminaBar.stamina)
        redraw_staminabar(base, previous->staminaBar, current->staminaBar);
    return true;
}

/*----- Function: render_frame_changed -----
 PURPOSE: Compare a captured frame with a screen buffer's previous snapshot to
          determine whether any visible properties changed.
 INPUT: current(const RenderState*): Address of the captured frame to compare
        or draw.
        state(const RenderState*): Address of this buffer's previous drawing
        state. Set valid to false before its first use.
 OUTPUT: bool: true if the buffer state is invalid or visible drawing
         properties differ, otherwise false.
*/
bool render_frame_changed(const RenderState *current, const RenderState *state)
{
    if (state->valid && current->presentation == DISPO && state->presentation == DISPO)
        return state->dispos.index != current->dispos.index ||
               state->playerCatsNum != current->playerCatsNum;
    return !state->valid || !same_frame(state, current) ||
           !same_bar_geometry(&state->staminaBar, &current->staminaBar) ||
           state->staminaBar.stamina != current->staminaBar.stamina ||
           !same_terminal_bar(&state->terminal, &current->terminal) ||
           !same_system_message(&state->message, &current->message);
}

/*----- Function: render_state_changed -----
 PURPOSE: Capture the model's current drawing properties and compare them with
          a screen buffer's previous snapshot.
 INPUT: model(const Model*): Address of the initialized game model containing
        the player, map, cats and encounter state.
        state(const RenderState*): Address of this buffer's previous drawing
        state. Set valid to false before its first use.
 OUTPUT: bool: true if the buffer state is invalid or the model's visible
         drawing properties differ, otherwise false.
 ASSUMPTIONS: The model remains stable while its rendering snapshot is
              captured.
*/
bool render_state_changed(const Model *model, const RenderState *state)
{
    RenderState current;
    capture_render_state(model, &current);
    return render_frame_changed(&current, state);
}

/*----- Function: render_frame -----
 PURPOSE: Draw a complete captured room frame with visible actors, darkness and
          stamina in layer order.
 INPUT: frame(const RenderState*): Address of the captured frame containing
        room, actor, lighting and overlay drawing properties.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
 OUTPUT: Nothing.
*/
static void render_frame(const RenderState *frame, UINT8 *base)
{
    int i, facing;
    Player viewer;
    const RenderActor *actor;
    viewer.mapCoords = frame->player.position;
    viewer.roomCoords = frame->player.roomCoords;
    viewer.lookDir = frame->player.lookDir;
    viewer.flashlight = frame->flashlight;
    clear_screen(base);
    if (frame->room)
    {
        render_board(frame->room, &viewer, base);
        for (i = 0; i < CATS; i++)
        {
            actor = &frame->cats[i];
            if (actor->visible)
                plot_16bit_bitmap(base, MAP_TOP + actor->position.y * TILE_SIZE + actor->offsetY,
                                  MAP_LEFT + actor->position.x * TILE_SIZE + actor->offsetX,
                                  sprites16[SPR_CAT_FRONT + actor_direction(actor->lookDir)], 16);
        }
        actor = &frame->copycat;
        if (actor->visible)
        {
            facing = (int)actor->lookDir;
            if (facing < NORTH || facing > WEST)
                facing = SOUTH;
            plot_32bit_bitmap(base, MAP_TOP + actor->position.y * TILE_SIZE - TILE_SIZE,
                              MAP_LEFT + actor->position.x * TILE_SIZE - TILE_SIZE / 2, sprites32[facing], 32);
        }
        render_player(&viewer, base);
        render_darkness(&viewer, base);
    }
    draw_staminabar(base, frame->staminaBar);
}

/*----- Function: render_dispo -----
 PURPOSE: Draw a white disposal screen with the player above the following
          cats, a selection marker and a final Done entry.
 INPUT: frame(const RenderState*): Address of the captured cat count and bin
        selection. Cats appear in their following-list order.
        base(UINT8*): Address of the start of the writable screen buffer.
 OUTPUT: Nothing.
*/
static void render_dispo(const RenderState *frame, UINT8 *base)
{
    int i = 0;
    int selectionY;
    int colHeight = (2 * frame->playerCatsNum + 3) * 16;
    int startingY = (SCREEN_HEIGHT - colHeight) / 2;
    int col = SCREEN_WIDTH / 2 - 8;
    int titleCol = (SCREEN_WIDTH - 25 * 8) / 2;

    plot_16bit_bitmap(base, startingY, col, sprites16[SPR_PLAYER_FRONT], 16);
    startingY += 32;
    selectionY = startingY + frame->dispos.index * 32;
    while (i < frame->playerCatsNum)
    {
        plot_16bit_bitmap(base, startingY, col, sprites16[SPR_CAT_FRONT], 16);
        startingY += 32;
        i++;
    }
    if (render_font != NULL)
    {
        plot_string(base, render_font, 16, titleCol, "CAT DISPOSAL SYSTEM (CDS)");
        plot_string(base, render_font, startingY, col - 8, "DONE");
        plot_string(base, render_font, startingY, col - 8, "DONE");
        plot_character(base, render_font, selectionY, col - 24, '>');
        plot_character(base, render_font, selectionY, col + 24, '<');
        plot_string(base, render_font, SCREEN_HEIGHT - 32, 152,
                    "W/S OR ARROWS: SELECT   E/ENTER: CONFIRM");
        plot_string(base, render_font, SCREEN_HEIGHT - 16, 280, "ESC: BACK");
    }
}

/*----- Function: render_presentation -----
 PURPOSE: Draw a black encounter screen, a white capture screen containing only
          the player and copycat, or horizontal game-over scan lines with a clear
          central text panel for game over or victory. Draw the full-screen
          cat selection when disposal is open.
 INPUT: frame(const RenderState*): Address of the captured frame containing
        room, actor, lighting and overlay drawing properties.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
 OUTPUT: Nothing.
*/
static void render_presentation(const RenderState *frame, UINT8 *base)
{
    const RenderActor *actor;
    int facing, row;
    clear_screen(base);
    if (frame->presentation == DISPO)
    {
        render_dispo(frame, base);
        return;
    }
    if (frame->presentation == CC_SCREEN_BLACK)
        plot_rectangle(base, 0, 0, SCREEN_HEIGHT, SCREEN_WIDTH);
    if (frame->presentation == CC_SCREEN_OVER || frame->presentation == GAME_SCREEN_WIN)
    {
        for (row = 0; row < SCREEN_HEIGHT; row += 2)
            plot_horizontal_line(base, row, 0, SCREEN_WIDTH);
        clear_region(base, 144, 176, 96, 288);
        if (render_font != 0)
        {
            if (frame->presentation == GAME_SCREEN_WIN)
                plot_string(base, render_font, 168, 292, "YOU WIN");
            else
                plot_string(base, render_font, 168, 284, "NO SIGNAL");
            plot_string(base, render_font, 208, 208, "ENTER / ESC: RETURN TO MENU");
        }
    }
    if (frame->presentation != CC_SCREEN_CAUGHT)
        return;
    actor = &frame->copycat;
    facing = (int)actor->lookDir;
    if (facing < NORTH || facing > WEST)
        facing = SOUTH;
    plot_32bit_bitmap(base, MAP_TOP + actor->position.y * TILE_SIZE - TILE_SIZE,
                      MAP_LEFT + actor->position.x * TILE_SIZE - TILE_SIZE / 2, sprites32[facing], 32);
    actor = &frame->player;
    plot_16bit_bitmap(base, MAP_TOP + actor->position.y * TILE_SIZE,
                      MAP_LEFT + actor->position.x * TILE_SIZE,
                      sprites16[SPR_PLAYER_FRONT + actor_direction(actor->lookDir)], 16);
}

/*----- Function: shaking_frame -----
 PURPOSE: Check whether any visible cat has a nonzero pixel shaking offset in
          the captured frame.
 INPUT: frame(const RenderState*): Address of the captured frame containing
        room, actor, lighting and overlay drawing properties.
 OUTPUT: bool: true if a visible cat has a nonzero horizontal or vertical pixel
         offset, otherwise false.
*/
static bool shaking_frame(const RenderState *frame)
{
    int index;
    for (index = 0; index < CATS; index++)
        if (frame->cats[index].visible && (frame->cats[index].offsetX != 0 || frame->cats[index].offsetY != 0))
            return true;
    return false;
}

/*----- Function: render_frame_if_changed -----
 PURPOSE: Update a screen buffer only when its captured drawing properties
          change and save its new snapshot. Restore individual changed tiles in
          the starting room when possible and draw timed messages above overlays.
 INPUT: current(const RenderState*): Address of the captured frame to compare
        or draw.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
        state(RenderState*): Address of this buffer's previous drawing state.
        Set valid to false before its first use.
 OUTPUT: bool: true if drawing was performed, or false if the supplied buffer
         already matches the captured frame.
 ASSUMPTIONS: The snapshot remains stable while drawing. Each screen buffer
              keeps its own state. For background edits other than linked
              doors, set state->valid to false.
*/
bool render_frame_if_changed(const RenderState *current, UINT8 *base, RenderState *state)
{
    UINT8 background[TERMINAL_BAR_BYTES];
    bool world_changed, stamina_changed, overlay_reset, message_changed;
    int index;
    if (!render_frame_changed(current, state))
        return false;
    if (current->presentation != CC_SCREEN_NORMAL)
    {
        render_presentation(current, base);
        *state = *current;
        return true;
    }
    if (state->valid && (state->presentation != CC_SCREEN_NORMAL || shaking_frame(current) || shaking_frame(state)))
    {
        render_frame(current, base);
        *state = *current;
        if (current->terminal.visible)
        {
            terminal_background(base, &current->terminal, state->terminalBackground, true);
            draw_terminal_bar(&current->terminal, base);
        }
        draw_system_message(&current->message, base);
        return true;
    }
    message_changed = !state->valid ||
                      !same_system_message(&state->message, &current->message);
    world_changed = !state->valid || !same_frame(state, current) ||
                    !same_bar_geometry(&state->staminaBar, &current->staminaBar) || message_changed;
    stamina_changed = !state->valid || state->staminaBar.stamina != current->staminaBar.stamina;
    overlay_reset = world_changed || stamina_changed ||
                    !same_terminal_geometry(&state->terminal, &current->terminal);
    if (overlay_reset && state->valid && state->terminal.visible)
        terminal_background(base, &state->terminal, state->terminalBackground, false);

    if (world_changed)
    {
        if (!state->valid || message_changed || current->room == 0 || state->room != current->room ||
            current->player.roomCoords.x != 1 || current->player.roomCoords.y != 3 ||
            !same_room(state->player.roomCoords, current->player.roomCoords) ||
            !on_board(state->player.position.y, state->player.position.x) ||
            !on_board(current->player.position.y, current->player.position.x) ||
            !same_bar_geometry(&state->staminaBar, &current->staminaBar) ||
            !render_starting_changes(current, state, base))
        {
            render_frame(current, base);
        }
    }
    else if (stamina_changed)
        redraw_staminabar(base, state->staminaBar, current->staminaBar);
    if (current->terminal.visible)
    {
        if (overlay_reset)
        {
            terminal_background(base, &current->terminal, background, true);
            draw_terminal_bar(&current->terminal, base);
        }
        else
        {
            for (index = 0; index < TERMINAL_BAR_BYTES; index++)
                background[index] = state->terminalBackground[index];
            redraw_terminal_bar(&state->terminal, &current->terminal, base);
        }
    }
    draw_system_message(&current->message, base);
    *state = *current;
    if (current->terminal.visible)
    {
        for (index = 0; index < TERMINAL_BAR_BYTES; index++)
            state->terminalBackground[index] = background[index];
    }
    return true;
}

/*----- Function: render_if_changed -----
 PURPOSE: Capture the model's drawing properties, update the supplied screen
          buffer when needed and store that buffer's resulting snapshot.
 INPUT: model(const Model*): Address of the initialized game model containing
        the player, map, cats and encounter state.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
        state(RenderState*): Address of this buffer's previous drawing state.
        Set valid to false before its first use.
 OUTPUT: bool: true if drawing was performed, or false if the supplied buffer
         already matches the model's visible state.
 ASSUMPTIONS: The model remains stable while captured. This screen buffer owns
              the saved state and terminal background.
*/
bool render_if_changed(const Model *model, UINT8 *base, RenderState *state)
{
    RenderState current;
    capture_render_state(model, &current);
    return render_frame_if_changed(&current, base, state);
}

/*----- Function: render -----
 PURPOSE: Draw the current model's room, visible actors, darkness, stamina and
          terminal progress and gameplay messages without changing game state.
 INPUT: model(const Model*): Address of the initialized game model containing
        the player, map, cats and encounter state.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        screen buffer.
 OUTPUT: Nothing.
 ASSUMPTIONS: The model remains stable during capture. All screen and model
              pointers are valid.
*/
void render(const Model *model, UINT8 *base)
{
    RenderState current;
    capture_render_state(model, &current);
    if (current.presentation != CC_SCREEN_NORMAL)
    {
        render_presentation(&current, base);
        return;
    }
    render_frame(&current, base);
    if (current.terminal.visible)
        draw_terminal_bar(&current.terminal, base);
    draw_system_message(&current.message, base);
}
