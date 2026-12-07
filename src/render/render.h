#ifndef RENDER_H
#define RENDER_H

#include "../model/model.h"
#include "../include/types.h"

/* Tile grid is centered. it is 640x400 with room dimension of 40x25. */
#define MAP_LEFT ((SCREEN_WIDTH - ROOM_WIDTH * TILE_SIZE) / 2)
#define MAP_TOP ((SCREEN_HEIGHT - ROOM_HEIGHT * TILE_SIZE) / 2)
#define LOCAL_VIEW_TILES 2
#define TERMINAL_BAR_WIDTH 32
#define TERMINAL_BAR_HEIGHT 8
#define TERMINAL_BAR_GAP 2
#define TERMINAL_BAR_BYTES 32 /* Four bytes per row, eight rows. */


/* Small snapshot of properties used by rendering, not a screen/model copy. */
typedef struct {
    Vec2 position, roomCoords;
    Direction lookDir;
    bool visible;
} RenderActor;

typedef struct {
    Vec2 position;
    int progress;
    bool visible;
} RenderTerminal;

typedef struct {
    int index;
    bool visible;
} RenderDispos;

typedef struct {
    RenderActor player, cats[CATS], copycat;
    const Room *room;
    UINT16 roomRevision;
    StaminaBar staminaBar; /* UI snapshot. value changes do not redraw the room. */
    RenderTerminal terminal;
    RenderDispos dispos;
    UINT8 terminalBackground[TERMINAL_BAR_BYTES]; /* Tiny save-under, owned by this buffer. */
    bool flashlight, valid;
} RenderState;

/*----- Function: capture_render_state -----
 PURPOSE: Read only the model fields that affect the current room's image.
 INPUT: Initialized model and snapshot destination.
 OUTPUT: Fully initialized state. invisible actors do not force future redraws.
*/
void capture_render_state(const Model *model, RenderState *state);

/*----- Function: render_frame_changed -----
 PURPOSE: Compare a captured frame against one buffer's last drawn state.
 INPUT: Current snapshot and the displayed buffer's own snapshot.
 OUTPUT: true if visible state differs.
*/
bool render_frame_changed(const RenderState *current, const RenderState *state);

/*----- Function: render_frame_if_changed -----
 PURPOSE: Prepare one buffer using the same snapshot compared against the front.
 INPUT: Captured frame, destination framebuffer and this buffer's drawn state.
 OUTPUT: true when pixels change. Starting-room actor/door changes restore only
         affected tiles, using this buffer's own old footprints. Room entry and
         UI geometry changes draw the whole frame. Other rooms keep flashlight rendering.
         For background edits other than linked doors, invalidate the buffer state.
         Terminal progress changes only its fill; hiding restores its 32-byte background.
*/
bool render_frame_if_changed(const RenderState *current, UINT8 *base, RenderState *state);

/*----- Function: render -----
 PURPOSE: Render one model snapshot without changing game state.
 INPUT: Initialized model and framebuffer.
 OUTPUT: Centered map, visible actors, darkness, then stamina and terminal progress.
*/
void render(const Model *model, UINT8 *base);

/*----- Function: render_if_changed -----
 PURPOSE: Render model changes for callers without concurrent actor updates.
 INPUT: Model, framebuffer and this buffer's previous state.
 OUTPUT: true when pixels change, with an updated buffer snapshot.
*/
bool render_if_changed(const Model *model, UINT8 *base, RenderState *state);

/*----- Function: render_state_changed -----
 PURPOSE: Check a model against one buffer's last drawn state.
 INPUT: Model and buffer snapshot. Use captured frames for interrupt-driven models.
 OUTPUT: true if visible room or stamina properties differ.
*/
bool render_state_changed(const Model *model, const RenderState *state);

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

/*----- Function: render_terminal_progress -----
 PURPOSE: Render a terminal's progress as an object-specific overlay.
 INPUT: Terminal and framebuffer. Zero progress does not draw a bar.
 OUTPUT: White border and black fill, centered above its tile.
*/
void render_terminal_progress(const Terminal *terminal, UINT8 *base);

#endif
