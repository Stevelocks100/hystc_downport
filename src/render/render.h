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
 PURPOSE: Draw one tile in its fixed, centered grid position.
 INPUT: Tile, map row/column and framebuffer.
 OUTPUT: One sprite. Unknown types and out-of-board coordinates do nothing.
*/
void render_tile(const Tile *tile, int row, int col, UINT8 *base);

/*----- Function: render_board -----
 PURPOSE: Draw visible column ranges from the player's currently selected room.
 INPUT: Board object, viewing player and framebuffer.
 OUTPUT: Visible tile sprites with a room-centered camera.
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
 PURPOSE: Draw copycat. Account for it being larger when determining if it's out of view
 INPUT: Copycat object and framebuffer.
 OUTPUT: A centered 32x32 sprite.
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
