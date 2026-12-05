#ifndef RENDER_H
#define RENDER_H

#include "../model/model.h"
#include "../include/types.h"

/* Tile grid is centered. it is 640x400 with room dimension of 40x25. */
#define MAP_LEFT ((SCREEN_WIDTH - ROOM_WIDTH * TILE_SIZE) / 2)
#define MAP_TOP ((SCREEN_HEIGHT - ROOM_HEIGHT * TILE_SIZE) / 2)
#define LOCAL_VIEW_TILES 2

/* Small snapshot of properties used by rendering, not a screen/model copy. */
typedef struct {
    Vec2 position, roomCoords;
    Direction lookDir;
    bool visible;
} RenderActor;

typedef struct {
    RenderActor player, cats[CATS], copycat;
    const Room *room;
    UINT16 roomRevision;
    StaminaBar staminaBar; /* UI snapshot. value changes do not redraw the room. */
    bool flashlight, valid;
} RenderState;

/*----- Function: render -----
 PURPOSE: Render one model snapshot without changing game state.
 INPUT: Model object with initialized map and local actor/room positions.
 OUTPUT: Centered map, visible actors, darkness, then stamina above the room.
*/
void render(const Model *model, UINT8 *base);

/*----- Function: render_if_changed -----
 PURPOSE: Render the initial frame or a change to visible model state.
 INPUT: Model, destination framebuffer, and last drawn state (valid=false first).
 OUTPUT: true if room or stamina pixels changed, and saves a small property snapshot.
         Stamina-only changes do not clear/redraw the world. Full frames restore UI.
*/
bool render_if_changed(const Model *model, UINT8 *base, RenderState *state);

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
 PURPOSE: Render the player from its own model data.
 INPUT: Player object and framebuffer.
 OUTPUT: Directional sprite on exactly one tile.
*/
void render_player(const Player *player, UINT8 *base);

/*----- Function: render_cat -----
 PURPOSE: Render a cat from its own model data.
 INPUT: Cat object and framebuffer.
 OUTPUT: Directional sprite on exactly one tile.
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
         Room (1,3) has no darkness. Elsewhere walls do not block the cone.
*/
void render_darkness(const Player *viewer, UINT8 *base);

#endif
