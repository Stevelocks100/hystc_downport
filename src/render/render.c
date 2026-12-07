#include "render.h"
#include "raster.h"
#include "sprites.h"

/* main render code. */

/*----- Function: on_board -----
 PURPOSE: Determine whether a logical tile lies in the board.
 INPUT: Map row and column.
 OUTPUT: true for valid tile coordinates.
*/
static bool on_board(int row, int col)
{
    return row >= 0 && row < ROOM_HEIGHT && col >= 0 && col < ROOM_WIDTH;
}

/*----- Function: room_is_lit -----
 PURPOSE: Exempt the starting room from flashlight culling and darkness.
 INPUT: Viewing player, including room coordinates.
 OUTPUT: true only in room (1,3). The player's flashlight setting is preserved.
*/
static bool room_is_lit(const Player *viewer)
{
    return viewer->roomCoords.x == 1 && viewer->roomCoords.y == 3;
}

/*----- Function: tile_cone_interval -----
 PURPOSE: Find the flashlight's visible tile columns on one room row.
 INPUT: Viewer, local room row and pointers receiving half-open bounds.
 OUTPUT: Cone interval.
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
 PURPOSE: Combine the local visible square and flashlight once per room row.
 INPUT: Valid viewer, local room row and pointers receiving column bounds.
 OUTPUT: Half-open interval clipped to this room. Camera offsets stay fixed.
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
 PURPOSE: Describe the player's local area plus a 90-degree forward cone.
 INPUT: Viewer and a tile position.
 OUTPUT: Visibility of the whole tile. Two tiles behind the player remain
         locally visible.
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
 PURPOSE: Select the sprite for a tile's current model state.
 INPUT: Tile object.
 OUTPUT: Sprite index, or -1 for normal floor and deferred graphics.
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
 PURPOSE: Draw one tile in its fixed, centered grid position.
 INPUT: Tile, map row/column and framebuffer.
 OUTPUT: One sprite. Unknown types and out-of-board coordinates do nothing.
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
 PURPOSE: Draw visible column ranges from the player's currently selected room.
 INPUT: Board object, viewing player and framebuffer.
 OUTPUT: Visible tile sprites with a room-centered camera.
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
 PURPOSE: Convert Direction to the player/cat order in the sprite sheet.
 INPUT: NORTH/EAST/SOUTH/WEST facing.
 OUTPUT: Front/right/back/left sprite offset.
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
 PURPOSE: Render the player from its own model data.
 INPUT: Player object and framebuffer.
 OUTPUT: Directional sprite on exactly one tile.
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
 PURPOSE: Render a cat from its own model data.
 INPUT: Cat object and framebuffer.
 OUTPUT: Directional sprite on exactly one tile.
*/
void render_cat(const Cat *cat, UINT8 *base)
{
    int row, col;
    row = cat->mapCoords.y;
    col = cat->mapCoords.x;
    if (!on_board(row, col))
        return;
    plot_16bit_bitmap(base, MAP_TOP + row * TILE_SIZE, MAP_LEFT + col * TILE_SIZE,
                      sprites16[SPR_CAT_FRONT + actor_direction(cat->lookDir)], 16);
}



/*----- Function: render_copycat -----
 PURPOSE: Draw copycat. Account for it being larger when determining if it's out of view
 INPUT: Copycat object and framebuffer.
 OUTPUT: A centered 32x32 sprite.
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
    plot_32bit_bitmap(base, MAP_TOP + row * TILE_SIZE - TILE_SIZE / 2,
                      MAP_LEFT + col * TILE_SIZE - TILE_SIZE / 2, sprites32[facing], 32);
}

/*----- Function: copycat_visible -----
 PURPOSE: Account for the larger sprite before skipping a hidden copycat.
 INPUT: Viewing player and copycat.
 OUTPUT: true if any tile overlapped by its artwork could be visible.
*/
static bool copycat_visible(const Player *viewer, const CopyCat *copycat)
{
    int row, col, dy, dx;
    row = copycat->position.y;
    col = copycat->position.x;
    if (!copycat->render || !on_board(row, col))
        return false;
    for (dy = -1; dy <= 1; dy++)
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
 PURPOSE: Find the flashlight's horizontal opening on one pixel row.
 INPUT: Player, pixel row and output pointers for half-open column bounds.
 OUTPUT: Visible cone interval, or an empty interval when outside the cone.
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
 PURPOSE: Combine the nearby visible square and smooth flashlight cone.
 INPUT: Player, pixel row and pointers receiving visible column bounds.
 OUTPUT: Clipped half-open interval inside the room, or an empty interval.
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
 PURPOSE: Cover darkness using horizontal lines around the visible square/cone.
 INPUT: Viewing player and framebuffer.
 OUTPUT: Smooth flashlight edges. Call after all room objects are drawn.
         Room (1,3) has no darkness. Elsewhere walls do not block the cone.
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
 PURPOSE: Keep actors in other rooms out of the current frame.
 INPUT: Two room positions, each containing a column and row.
 OUTPUT: true if both positions select the same room.
*/
static bool same_room(Vec2 first, Vec2 second)
{
    return first.x == second.x && first.y == second.y;
}

/*----- Function: actor_state -----
 PURPOSE: Capture an actor's drawing properties without behaviour/path data.
 INPUT: Tile position, room, facing and current visibility.
 OUTPUT: Small rendering snapshot.
*/
static RenderActor actor_state(Vec2 position, Vec2 roomCoords,
                               Direction lookDir, bool visible)
{
    RenderActor actor;
    actor.position = position;
    actor.roomCoords = roomCoords;
    actor.lookDir = lookDir;
    actor.visible = visible;
    return actor;
}

/*----- Function: capture_render_state -----
 PURPOSE: Read only the model fields that affect the current room's image.
 INPUT: Initialized model and snapshot destination.
 OUTPUT: Fully initialized state. invisible actors do not force future redraws.
*/
void capture_render_state(const Model *model, RenderState *state)
{
    int i;
    bool visible;
    const Player *viewer = &model->player;
    state->room = map_room_at(&model->map, viewer->roomCoords);
    state->roomRevision = state->room ? state->room->pathRevision : 0;
    state->flashlight = viewer->flashlight && !room_is_lit(viewer);
    state->staminaBar = viewer->staminaBar;
    state->player = actor_state(viewer->mapCoords, viewer->roomCoords, viewer->lookDir, true);
    for (i = 0; i < CATS; i++)
    {
        visible = same_room(model->cats[i].roomCoords, viewer->roomCoords) &&
                  tile_visible(viewer, model->cats[i].mapCoords.y, model->cats[i].mapCoords.x);
        state->cats[i] = actor_state(model->cats[i].mapCoords, model->cats[i].roomCoords,
                                     model->cats[i].lookDir, visible);
    }
    visible = same_room(model->copycat.roomCoords, viewer->roomCoords) &&
              copycat_visible(viewer, &model->copycat);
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


    state->valid = true;
}

/*----- Function: terminal_fill -----
 PURPOSE: Map bounded terminal progress to the bar's thirty inner pixels.
 INPUT: Progress, including values outside its normal range.
 OUTPUT: Clamped black fill width. Sub-pixel progress does not request a redraw.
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
 PURPOSE: Center the entire bar above its terminal, with a two-pixel gap.
 INPUT: Terminal's room-local tile coordinates.
 OUTPUT: Top-left pixel position. X is always byte-aligned.
*/
static Vec2 terminal_bar_position(Vec2 tile)
{
    Vec2 position;
    position.x = MAP_LEFT + tile.x * TILE_SIZE + TILE_SIZE / 2 - TERMINAL_BAR_WIDTH / 2;
    position.y = MAP_TOP + tile.y * TILE_SIZE - TERMINAL_BAR_HEIGHT - TERMINAL_BAR_GAP;
    return position;
}

/*----- Function: draw_terminal_bar -----
 PURPOSE: Draw the complete white surround and black inner progress fill.
 INPUT: Captured terminal state and framebuffer.
 OUTPUT: Exactly 32x8 before screen clipping. Call after room darkness.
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
 PURPOSE: Render a terminal's progress as an object-specific overlay.
 INPUT: Terminal and framebuffer. Zero progress does not draw a bar.
 OUTPUT: White border and black fill, centered above its tile.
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
 PURPOSE: Detect bar appearance, removal or relocation independently of its fill.
 INPUT: Two captured terminal states.
 OUTPUT: true if progress can be changed without restoring the saved background.
*/
static bool same_terminal_geometry(const RenderTerminal *previous, const RenderTerminal *current)
{
    return previous->visible == current->visible &&
           (!current->visible || same_room(previous->position, current->position));
}

/*----- Function: same_terminal_bar -----
 PURPOSE: Skip redraws when tick progress has not crossed a visible pixel boundary.
 INPUT: Previous and current terminal snapshots.
 OUTPUT: true if the overlay's appearance is unchanged.
*/
static bool same_terminal_bar(const RenderTerminal *previous, const RenderTerminal *current)
{
    return same_terminal_geometry(previous, current) &&
           (!current->visible || terminal_fill(previous->progress) == terminal_fill(current->progress));
}

/*----- Function: terminal_background -----
 PURPOSE: Save or restore only the pixels hidden by one terminal progress bar.
 INPUT: Framebuffer, captured bar, 32-byte storage and save/restore choice.
 OUTPUT: Clipped byte copy. Each framebuffer owns its own saved background.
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
 PURPOSE: Change only the inner strip between old and new progress widths.
 INPUT: Two visible bars at the same position and the framebuffer.
 OUTPUT: It just redraws the main progress bar part.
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
 PURPOSE: Compare drawing properties, ignoring actors invisible in both states.
 INPUT: Previous and current actor snapshots.
 OUTPUT: true if this actor does not require a redraw.
*/
static bool same_actor(const RenderActor *first, const RenderActor *second)
{
    if (first->visible != second->visible)
        return false;
    if (!first->visible)
        return true;
    return same_room(first->position, second->position) &&
           same_room(first->roomCoords, second->roomCoords) &&
           first->lookDir == second->lookDir;
}

/*----- Function: same_frame -----
 PURPOSE: Compare snapshots without scanning tile grids or the BFS workspace.
 INPUT: Two initialized snapshots.
 OUTPUT: true if the room, lighting and visible actors are unchanged.
*/
static bool same_frame(const RenderState *first, const RenderState *second)
{
    int i;
    if (first->room != second->room || first->roomRevision != second->roomRevision ||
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
 PURPOSE: Detect UI moves/resizes that also require restoring its old background.
 INPUT: Previous and current bar.
 OUTPUT: true if position and dimensions are unchanged. Cooldown is not visible.
*/
static bool same_bar_geometry(const StaminaBar *first, const StaminaBar *second)
{
    return same_room(first->position, second->position) &&
           first->staminaTotal == second->staminaTotal && first->height == second->height;
}

/* Old/new player and cats, three copycat footprints, and two door halves. */
#define MAX_CHANGED_TILES (2 * (CATS + 1) + 27 + 2)

typedef struct
{
    Vec2 positions[MAX_CHANGED_TILES];
    int count;
} ChangedTiles;

/*----- Function: tile_changed -----
 PURPOSE: Look up a tile in the small list of damaged background tiles.
 INPUT: Changed tile list and room-local row/column.
 OUTPUT: true if the tile needs restoring.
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
 PURPOSE: Add an on-screen tile once, without scanning the whole room.
 INPUT: Changed tile list and room-local row/column.
 OUTPUT: Updated list. Its capacity covers every actor footprint and both doors.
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
 PURPOSE: Restore a visible actor's old or new tile footprint.
 INPUT: Changed tiles, actor snapshot and whether it is the larger copycat.
 OUTPUT: One tile for player/cats, and up to nine for the centered copycat (M E G A C H O N K).
*/
static void mark_actor(ChangedTiles *tiles, const RenderActor *actor, bool large)
{
    int row, col, radius;
    if (!actor->visible)
        return;
    radius = large ? 1 : 0;
    for (row = actor->position.y - radius; row <= actor->position.y + radius; row++)
    {
        for (col = actor->position.x - radius; col <= actor->position.x + radius; col++)
            mark_tile(tiles, row, col);
    }
}

/*----- Function: mark_changed_actors -----
 PURPOSE: Find old/new footprints for actors that moved, turned or changed visibility.
 INPUT: This buffer's previous state and the captured frame.
 OUTPUT: Small changed-tile list. Hidden actors do not damage the background.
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
 PURPOSE: Locate a room's two door halves after its door revision changes.
 INPUT: Room and changed tile list. Called only for a new revision.
 OUTPUT: Door tiles marked. false if no linked door could explain the revision.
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
 PURPOSE: Detect background damage underneath any part of the large sprite.
 INPUT: Visible copycat snapshot and changed tiles.
 OUTPUT: true if the entire copycat footprint must be restored/redrawn together.
*/
static bool copycat_touches_tiles(const RenderActor *actor, const ChangedTiles *tiles)
{
    int row, col;
    if (!actor->visible)
        return false;
    for (row = actor->position.y - 1; row <= actor->position.y + 1; row++)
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
 PURPOSE: Redraw every actor affected by the restored tiles in normal layer order.
 INPUT: Captured frame, expanded changed tiles and framebuffer.
 OUTPUT: Cats, copycat, then player. Unaffected actors are left alone.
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
            plot_16bit_bitmap(base, MAP_TOP + actor->position.y * TILE_SIZE,
                              MAP_LEFT + actor->position.x * TILE_SIZE,
                              sprites16[SPR_CAT_FRONT + actor_direction(actor->lookDir)], 16);
    }
    actor = &frame->copycat;
    if (copycat_touches_tiles(actor, tiles))
    {
        facing = (int)actor->lookDir;
        if (facing < NORTH || facing > WEST)
            facing = SOUTH;
        plot_32bit_bitmap(base, MAP_TOP + actor->position.y * TILE_SIZE - TILE_SIZE / 2,
                          MAP_LEFT + actor->position.x * TILE_SIZE - TILE_SIZE / 2, sprites32[facing], 32);
    }
    actor = &frame->player;
    if (actor->visible && tile_changed(tiles, actor->position.y, actor->position.x))
        plot_16bit_bitmap(base, MAP_TOP + actor->position.y * TILE_SIZE,
                          MAP_LEFT + actor->position.x * TILE_SIZE,
                          sprites16[SPR_PLAYER_FRONT + actor_direction(actor->lookDir)], 16);
}

/*----- Function: bar_touches_tiles -----
 PURPOSE: Keep the UI above any room tiles being restored beneath it.
 INPUT: Current stamina bar geometry and changed tiles.
 OUTPUT: true if background restoration damaged any part of the bar.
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
 PURPOSE: Restore only changed tiles in an already drawn, fully lit starting room.
 INPUT: Current snapshot, this framebuffer's previous snapshot and framebuffer.
 OUTPUT: Patched frame. false requests a full draw for an unexplained map revision.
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
 PURPOSE: Compare a captured frame against one buffer's last drawn state.
 INPUT: Current snapshot and the displayed buffer's own snapshot.
 OUTPUT: true if visible state differs.
*/
bool render_frame_changed(const RenderState *current, const RenderState *state)
{
    return !state->valid || !same_frame(state, current) ||
           !same_bar_geometry(&state->staminaBar, &current->staminaBar) ||
           state->staminaBar.stamina != current->staminaBar.stamina ||
           !same_terminal_bar(&state->terminal, &current->terminal);
}

/*----- Function: render_state_changed -----
 PURPOSE: Check a model against one buffer's last drawn state.
 INPUT: Model and buffer snapshot. Use captured frames for interrupt-driven models.
 OUTPUT: true if visible room or stamina properties differ.
*/
bool render_state_changed(const Model *model, const RenderState *state)
{
    RenderState current;
    capture_render_state(model, &current);
    return render_frame_changed(&current, state);
}

/*----- Function: render_frame -----
 PURPOSE: Draw a captured frame while VBL continues updating the live model.
 INPUT: Small property snapshot and framebuffer.
 OUTPUT: Room, captured actors, darkness and stamina.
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
                plot_16bit_bitmap(base, MAP_TOP + actor->position.y * TILE_SIZE,
                                  MAP_LEFT + actor->position.x * TILE_SIZE,
                                  sprites16[SPR_CAT_FRONT + actor_direction(actor->lookDir)], 16);
        }
        actor = &frame->copycat;
        if (actor->visible)
        {
            facing = (int)actor->lookDir;
            if (facing < NORTH || facing > WEST)
                facing = SOUTH;
            plot_32bit_bitmap(base, MAP_TOP + actor->position.y * TILE_SIZE - TILE_SIZE / 2,
                              MAP_LEFT + actor->position.x * TILE_SIZE - TILE_SIZE / 2, sprites32[facing], 32);
        }
        render_player(&viewer, base);
        render_darkness(&viewer, base);
    }
    draw_staminabar(base, frame->staminaBar);
}

/*----- Function: render_frame_if_changed -----
 PURPOSE: Prepare one buffer using the same snapshot compared against the front.
 INPUT: Captured frame, destination framebuffer and this buffer's drawn state.
 OUTPUT: true when pixels change.
*/
bool render_frame_if_changed(const RenderState *current, UINT8 *base, RenderState *state)
{
    UINT8 background[TERMINAL_BAR_BYTES];
    bool world_changed, stamina_changed, overlay_reset;
    int index;
    if (!render_frame_changed(current, state))
        return false;
    world_changed = !state->valid || !same_frame(state, current) ||
                    !same_bar_geometry(&state->staminaBar, &current->staminaBar);
    stamina_changed = !state->valid || state->staminaBar.stamina != current->staminaBar.stamina;
    overlay_reset = world_changed || stamina_changed ||
                    !same_terminal_geometry(&state->terminal, &current->terminal);
    if (overlay_reset && state->valid && state->terminal.visible)
        terminal_background(base, &state->terminal, state->terminalBackground, false);

    
    if (world_changed)
    {
        if (!state->valid || current->room == 0 || state->room != current->room ||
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
    *state = *current;
    if (current->terminal.visible)
    {
        for (index = 0; index < TERMINAL_BAR_BYTES; index++)
            state->terminalBackground[index] = background[index];
    }
    return true;
}

/*----- Function: render_if_changed -----
 PURPOSE: Render model changes for callers without concurrent actor updates.
 INPUT: Model, framebuffer and this buffer's previous state.
 OUTPUT: true when pixels change, with an updated buffer snapshot.
*/
bool render_if_changed(const Model *model, UINT8 *base, RenderState *state)
{
    RenderState current;
    capture_render_state(model, &current);
    return render_frame_if_changed(&current, base, state);
}

/*----- Function: render -----
 PURPOSE: Render one model snapshot without changing game state.
 INPUT: Initialized model and framebuffer.
 OUTPUT: Centered map, visible actors, darkness, then stamina above the room.
*/
void render(const Model *model, UINT8 *base)
{
    RenderState current;
    capture_render_state(model, &current);
    render_frame(&current, base);
    if (current.terminal.visible)
        draw_terminal_bar(&current.terminal, base);
}
