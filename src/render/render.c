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
    if (!viewer->flashlight) return;
    distance = row-viewer->mapCoords.y;
    switch (viewer->lookDir) {
        case NORTH:
        case SOUTH:
            if ((viewer->lookDir == NORTH && distance > 0) ||
                (viewer->lookDir == SOUTH && distance < 0)) return;
            if (distance < 0) distance = -distance;
            *left = viewer->mapCoords.x-distance;
            *right = viewer->mapCoords.x+distance+1;
            break;
        case EAST:
            if (distance < 0) distance = -distance;
            *left = viewer->mapCoords.x+distance;
            *right = ROOM_WIDTH;
            break;
        case WEST:
            if (distance < 0) distance = -distance;
            *right = viewer->mapCoords.x-distance+1;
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
    if (room_is_lit(viewer)) {
        *left = 0;
        *right = ROOM_WIDTH;
        return;
    }
    distance = row-viewer->mapCoords.y;
    *left = *right = 0;
    if (distance >= -LOCAL_VIEW_TILES && distance <= LOCAL_VIEW_TILES) {
        *left = viewer->mapCoords.x-LOCAL_VIEW_TILES;
        *right = viewer->mapCoords.x+LOCAL_VIEW_TILES+1;
    }
    tile_cone_interval(viewer,row,&cone_left,&cone_right);
    if (cone_left < cone_right) {
        if (*left >= *right) { *left = cone_left; *right = cone_right; }
        else {
            if (cone_left < *left) *left = cone_left;
            if (cone_right > *right) *right = cone_right;
        }
    }
    if (*left < 0) *left = 0;
    if (*right > ROOM_WIDTH) *right = ROOM_WIDTH;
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
    if (!on_board(row,col) || !on_board(viewer->mapCoords.y,viewer->mapCoords.x))
        return false;
    tile_interval(viewer,row,&left,&right);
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
    default:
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
    if (!on_board(viewer->mapCoords.y,viewer->mapCoords.x)) return;
    top = 0;
    bottom = ROOM_HEIGHT;
    if (!viewer->flashlight && !room_is_lit(viewer)) {
        top = viewer->mapCoords.y-LOCAL_VIEW_TILES;
        bottom = viewer->mapCoords.y+LOCAL_VIEW_TILES+1;
        if (top < 0) top = 0;
        if (bottom > ROOM_HEIGHT) bottom = ROOM_HEIGHT;
    }
    for (row = top; row < bottom; row++)
    {
        tile_interval(viewer,row,&left,&right);
        for (col = left; col < right; col++)
        {
            render_tile(&board->room[row][col],row,col,base);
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
    if (!on_board(row,col)) return;
    plot_16bit_bitmap(base,MAP_TOP + row*TILE_SIZE,MAP_LEFT + col*TILE_SIZE,
                     sprites16[SPR_CAT_FRONT + actor_direction(cat->lookDir)],16);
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
    if (!copycat->render || !on_board(row,col)) return;
    facing = (int)copycat->lookDir;
    if (facing < NORTH || facing > WEST) facing = SOUTH;
    plot_32bit_bitmap(base,MAP_TOP + row*TILE_SIZE - TILE_SIZE/2,
                     MAP_LEFT + col*TILE_SIZE - TILE_SIZE/2,sprites32[facing],32);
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
    if (!copycat->render || !on_board(row,col)) return false;
    for (dy = -1; dy <= 1; dy++) {
        for (dx = -1; dx <= 1; dx++) {
            if (tile_visible(viewer,row+dy,col+dx)) return true;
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
    center_row = MAP_TOP + viewer->mapCoords.y*TILE_SIZE + TILE_SIZE/2;
    center_col = MAP_LEFT + viewer->mapCoords.x*TILE_SIZE + TILE_SIZE/2;
    distance = row - center_row;
    *left = *right = 0;
    if (!viewer->flashlight) return;
    if (distance < 0) distance = -distance;
    switch (viewer->lookDir) {
        case NORTH:
        case SOUTH:
            if ((viewer->lookDir == NORTH && row > center_row) ||
                (viewer->lookDir == SOUTH && row < center_row)) return;
            *left = center_col - distance;
            *right = center_col + distance;
            break;
        case EAST:
            *left = center_col + distance;
            *right = MAP_LEFT + ROOM_WIDTH*TILE_SIZE;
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
    square_top = MAP_TOP + (viewer->mapCoords.y-LOCAL_VIEW_TILES)*TILE_SIZE;
    square_left = MAP_LEFT + (viewer->mapCoords.x-LOCAL_VIEW_TILES)*TILE_SIZE;
    square_size = (LOCAL_VIEW_TILES*2+1)*TILE_SIZE;
    *left = *right = 0;
    if (row >= square_top && row < square_top+square_size) {
        *left = square_left;
        *right = square_left+square_size;
    }
    cone_interval(viewer,row,&cone_left,&cone_right);
    if (cone_left < cone_right) {
        if (*left >= *right) { *left = cone_left; *right = cone_right; }
        else {
            if (cone_left < *left) *left = cone_left;
            if (cone_right > *right) *right = cone_right;
        }
    }
    if (*left < MAP_LEFT) *left = MAP_LEFT;
    if (*right > MAP_LEFT+ROOM_WIDTH*TILE_SIZE)
        *right = MAP_LEFT+ROOM_WIDTH*TILE_SIZE;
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
    if (room_is_lit(viewer)) return;
    room_right = MAP_LEFT+ROOM_WIDTH*TILE_SIZE;
    if (!on_board(viewer->mapCoords.y,viewer->mapCoords.x)) {
        plot_rectangle(base,MAP_TOP,MAP_LEFT,ROOM_HEIGHT*TILE_SIZE,
                       ROOM_WIDTH*TILE_SIZE);
        return;
    }
    for (row = MAP_TOP; row < MAP_TOP+ROOM_HEIGHT*TILE_SIZE; row++) {
        light_interval(viewer,row,&left,&right);
        if (left >= right) {
            plot_horizontal_line(base,row,MAP_LEFT,ROOM_WIDTH*TILE_SIZE);
        } else {
            if (left > MAP_LEFT)
                plot_horizontal_line(base,row,MAP_LEFT,(UINT16)(left-MAP_LEFT));
            if (right < room_right)
                plot_horizontal_line(base,row,right,(UINT16)(room_right-right));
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
    state->room = map_room_at(&model->map,viewer->roomCoords);
    state->roomRevision = state->room ? state->room->pathRevision : 0;
    state->flashlight = viewer->flashlight && !room_is_lit(viewer);
    state->staminaBar = viewer->staminaBar;
    state->player = actor_state(viewer->mapCoords,viewer->roomCoords,viewer->lookDir,true);
    for (i = 0; i < CATS; i++) {
        visible = same_room(model->cats[i].roomCoords,viewer->roomCoords) &&
                  tile_visible(viewer,model->cats[i].mapCoords.y,model->cats[i].mapCoords.x);
        state->cats[i] = actor_state(model->cats[i].mapCoords,model->cats[i].roomCoords,
                                     model->cats[i].lookDir,visible);
    }
    visible = same_room(model->copycat.roomCoords,viewer->roomCoords) &&
              copycat_visible(viewer,&model->copycat);
    state->copycat = actor_state(model->copycat.position,model->copycat.roomCoords,
                                 model->copycat.lookDir,visible);
    state->valid = true;
}

/*----- Function: same_actor -----
 PURPOSE: Compare drawing properties, ignoring actors invisible in both states.
 INPUT: Previous and current actor snapshots.
 OUTPUT: true if this actor does not require a redraw.
*/
static bool same_actor(const RenderActor *first, const RenderActor *second)
{
    if (first->visible != second->visible) return false;
    if (!first->visible) return true;
    return same_room(first->position,second->position) &&
           same_room(first->roomCoords,second->roomCoords) &&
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
        !same_actor(&first->player,&second->player) ||
        !same_actor(&first->copycat,&second->copycat)) return false;
    for (i = 0; i < CATS; i++)
        if (!same_actor(&first->cats[i],&second->cats[i])) return false;
    return true;
}

/*----- Function: same_bar_geometry -----
 PURPOSE: Detect UI moves/resizes that also require restoring its old background.
 INPUT: Previous and current bar.
 OUTPUT: true if position and dimensions are unchanged. Cooldown is not visible.
*/
static bool same_bar_geometry(const StaminaBar *first, const StaminaBar *second)
{
    return same_room(first->position,second->position) &&
           first->staminaTotal == second->staminaTotal && first->height == second->height;
}

/*----- Function: render_frame_changed -----
 PURPOSE: Compare a captured frame against one buffer's last drawn state.
 INPUT: Current snapshot and the displayed buffer's own snapshot.
 OUTPUT: true if visible state differs.
*/
bool render_frame_changed(const RenderState *current, const RenderState *state)
{
    return !state->valid || !same_frame(state,current) ||
           !same_bar_geometry(&state->staminaBar,&current->staminaBar) ||
           state->staminaBar.stamina != current->staminaBar.stamina;
}

/*----- Function: render_state_changed -----
 PURPOSE: Check a model against one buffer's last drawn state.
 INPUT: Model and buffer snapshot. Use captured frames for interrupt-driven models.
 OUTPUT: true if visible room or stamina properties differ.
*/
bool render_state_changed(const Model *model, const RenderState *state)
{
    RenderState current;
    capture_render_state(model,&current);
    return render_frame_changed(&current,state);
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
    if (frame->room) {
        render_board(frame->room,&viewer,base);
        for (i = 0; i < CATS; i++) {
            actor = &frame->cats[i];
            if (actor->visible)
                plot_16bit_bitmap(base,MAP_TOP + actor->position.y*TILE_SIZE,
                    MAP_LEFT + actor->position.x*TILE_SIZE,
                    sprites16[SPR_CAT_FRONT + actor_direction(actor->lookDir)],16);
        }
        actor = &frame->copycat;
        if (actor->visible) {
            facing = (int)actor->lookDir;
            if (facing < NORTH || facing > WEST) facing = SOUTH;
            plot_32bit_bitmap(base,MAP_TOP + actor->position.y*TILE_SIZE - TILE_SIZE/2,
                MAP_LEFT + actor->position.x*TILE_SIZE - TILE_SIZE/2,sprites32[facing],32);
        }
        render_player(&viewer,base);
        render_darkness(&viewer,base);
    }
    draw_staminabar(base,frame->staminaBar);
}

/*----- Function: render_frame_if_changed -----
 PURPOSE: Prepare one buffer using the same snapshot compared against the front.
 INPUT: Captured frame, destination framebuffer and this buffer's drawn state.
 OUTPUT: true when pixels change.
*/
bool render_frame_if_changed(const RenderState *current, UINT8 *base, RenderState *state)
{
    bool world_changed = !state->valid || !same_frame(state,current) ||
        !same_bar_geometry(&state->staminaBar,&current->staminaBar);
    if (world_changed)
        render_frame(current,base);
    else if (state->staminaBar.stamina != current->staminaBar.stamina)
        redraw_staminabar(base,state->staminaBar,current->staminaBar);
    else
        return false;
    *state = *current;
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
    capture_render_state(model,&current);
    return render_frame_if_changed(&current,base,state);
}

/*----- Function: render -----
 PURPOSE: Render one model snapshot without changing game state.
 INPUT: Initialized model and framebuffer.
 OUTPUT: Centered map, visible actors, darkness, then stamina above the room.
*/
void render(const Model *model, UINT8 *base)
{
    RenderState current;
    capture_render_state(model,&current);
    render_frame(&current,base);
}
