#include "render.h"
#include "raster.h"
#include "sprites.h"
#include <math.h>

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

/*----- Function: tile_visible -----
 PURPOSE: Describe the player's local area plus a 90-degree forward cone.
 INPUT: Viewer and a tile position. The flashlight flag enables the cone.
 OUTPUT: Visibility of the whole tile. Two tiles behind the player remain
         locally visible. Walls do not stop the flashlight cone.
*/
static bool tile_visible(const Player *viewer, int row, int col)
{
    long dx, dy, forward, side;
    if (!on_board(row, col) || !on_board(viewer->mapCoords.y, viewer->mapCoords.x))
        return false;
    dx = (long)col - viewer->mapCoords.x;
    dy = (long)row - viewer->mapCoords.y;
    if (dx >= -LOCAL_VIEW_TILES && dx <= LOCAL_VIEW_TILES &&
        dy >= -LOCAL_VIEW_TILES && dy <= LOCAL_VIEW_TILES)
        return true;
    if (!viewer->flashlight)
        return false;        /* if flashlight is off, then nothing. */
    switch (viewer->lookDir) /* outside of that, it renders anything that's in view. */
    {
    case NORTH:
        forward = -dy;
        side = dx;
        break;

    case EAST:
        forward = dx;
        side = dy;
        break;

    case SOUTH:
        forward = dy;
        side = dx;
        break;
    case WEST:
        forward = -dx;
        side = dy;
        break;
    default:
        return false;
    }
    if (side < 0) side = -side;
    return forward >= 0 && side <= forward;
}

/*----- Function: tile_sprite -----
 PURPOSE: Select the exported art for a tile's current model state.
 INPUT: Tile object, including the half of an open or closed door.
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
    case TERMINAL1:
    case TERMINAL2:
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
 PURPOSE: Draw the visible portion of the model's tile grid.
 INPUT: Board object, viewing player and framebuffer.
 OUTPUT: Visible tile sprites; invisible tiles are never plotted here.
*/
void render_board(const Room *board, const Player *viewer, UINT8 *base)
{
    int row, col;
    for (row = 0; row < ROOM_HEIGHT; row++)
    {
        for (col = 0; col < ROOM_WIDTH; col++)
        {
            if (tile_visible(viewer, row, col))
                render_tile(&board->room[row][col], row, col, base);
        }
    }
}

/*----- Function: actor_direction -----
 PURPOSE: Convert Direction to the player/cat order in the sprite sheet.
 INPUT: NORTH/EAST/SOUTH/WEST facing.
 OUTPUT: Front/right/back/left sprite offset; invalid values use front.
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
        return 0;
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
 PURPOSE: Draw the larger copycat, while still making invisible when out of view.
 INPUT: Copycat object and framebuffer.
 OUTPUT: A centered 32x32 sprite; screen edges are clipped by the raster.
*/
void render_copycat(const CopyCat *copycat, UINT8 *base)
{
    int row, col, facing;
    row = copycat->position[1];
    col = copycat->position[0];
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
         It still remains in a single tile, but just appears larger.
*/
static bool copycat_visible(const Player *viewer, const CopyCat *copycat)
{
    int row, col, dy, dx;
    row = copycat->position[1];
    col = copycat->position[0];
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
         The local square still covers exactly the same five-by-five tiles.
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
 PURPOSE: Cover darkness with horizontal lines after drawing room objects.
 INPUT: Viewing player and framebuffer.
 OUTPUT: Smooth cone edges without erasing any illuminated scene pixels.
         Tile-based object culling is unchanged. Bounds are right-exclusive
         so the opening never exposes a neighbouring tile skipped by culling.
*/
void render_darkness(const Player *viewer, UINT8 *base)
{
    int row, left, right, room_right;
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

/*----- Function: render -----
 PURPOSE: Render one model snapshot without changing game state.
 INPUT: Model object with initialized map and local actor/room positions.
 OUTPUT: Centered map, visible actors, then the final darkness mask.
*/
void render(const Model *model, UINT8 *base)
{
    int i;
    const Room *board;
    clear_screen(base);
    board = map_room_at(&model->map,model->player.roomCoords);
    if (!board) return;
    render_board(board,&model->player,base);
    for (i = 0; i < CATS; i++) {
        if (same_room(model->cats[i].roomCoords,model->player.roomCoords) &&
            tile_visible(&model->player,model->cats[i].mapCoords.y,
                         model->cats[i].mapCoords.x))
            render_cat(&model->cats[i],base);
    }
    if (same_room(model->copycat.roomCoords,model->player.roomCoords) &&
        copycat_visible(&model->player,&model->copycat))
        render_copycat(&model->copycat,base);
    render_player(&model->player,base);
    render_darkness(&model->player,base);
}
