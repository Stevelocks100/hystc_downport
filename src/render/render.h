#ifndef RENDER_H
#define RENDER_H

#include "../model/model.h"
#include "../include/types.h"

/* Tile grid is centered; it is 640x400 with the present 40x25 dimensions. */
#define MAP_LEFT ((SCREEN_WIDTH - ROOM_WIDTH * TILE_SIZE) / 2)
#define MAP_TOP ((SCREEN_HEIGHT - ROOM_HEIGHT * TILE_SIZE) / 2)
#define LOCAL_VIEW_TILES 2

/*----- Function: render -----
 PURPOSE: Draw the player's room, its actors, and finally scanline darkness.
 INPUT: Model snapshot and destination framebuffer (32000 bytes).
 OUTPUT: Full frame. Does not change the model or advance its behaviour.
         No demo layout, animation, elevator graphics or UI is generated.
*/
void render(const Model *model, UINT8 *base);

/*----- Function: render_tile -----
 PURPOSE: Draw a tile using its type and, for doors, its explicit half.
 INPUT: Tile object, zero-based map row/column, and framebuffer.
 OUTPUT: One 16x16 tile. Unassigned/unsupported types remain blank.
*/
void render_tile(const Tile *tile, int row, int col, UINT8 *base);

/*----- Function: render_board -----
 PURPOSE: Draw only tiles which can appear in the player's current view.
 INPUT: Tile grid, viewing player and framebuffer.
 OUTPUT: Centered tile graphics. Only the selected room's local tile grid is supplied.
*/
void render_board(const Room *board, const Player *viewer, UINT8 *base);

/*----- Function: render_player -----
 PURPOSE: Draw the player's single directional 16x16 sprite.
 INPUT: Player object with tile-based mapCoords and lookDir; framebuffer.
 OUTPUT: Player image. SOUTH is front, NORTH is back.
*/
void render_player(const Player *player, UINT8 *base);

/*----- Function: render_cat -----
 PURPOSE: Draw a cat's single directional 16x16 sprite.
 INPUT: Cat object with tile-based mapCoords and lookDir; framebuffer.
 OUTPUT: Cat image. SOUTH is front, NORTH is back.
*/
void render_cat(const Cat *cat, UINT8 *base);

/*----- Function: render_copycat -----
 PURPOSE: Center a 32x32 copycat image over its one logical tile.
 INPUT: Copycat; position[0] is column, position[1] is row; framebuffer.
 OUTPUT: Sprite shifted -8 pixels on each axis, with raster clipping.
         A false render flag hides the copycat. No larger collision is added.
*/
void render_copycat(const CopyCat *copycat, UINT8 *base);

/*----- Function: render_darkness -----
 PURPOSE: Cover darkness using horizontal lines around the visible square/cone.
 INPUT: Viewing player and framebuffer.
 OUTPUT: Smooth flashlight edges. Call after all room objects are drawn.
         Tile-based culling stays unchanged; walls do not block the cone.
*/
void render_darkness(const Player *viewer, UINT8 *base);

#endif
