#ifndef RENDER_H
#define RENDER_H

#include "../model/model.h"
#include "../include/types.h"
#include "../model/message.h"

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
    int offsetX, offsetY; /* Pixel-only fake-cat shake, never collision coordinates. */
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
    int playerCatsNum;
    const Room *room;
    UINT16 roomRevision;
    StaminaBar staminaBar; /* UI snapshot. value changes do not redraw the room. */
    RenderTerminal terminal;
    RenderDispos dispos;
    SystemMessage message;
    UINT8 terminalBackground[TERMINAL_BAR_BYTES]; /* Tiny save-under, owned by this buffer. */
    int presentation; /* Normal, blackout, capture or game over. */
    bool flashlight, valid; /* valid is whether the render state has a reliable previous state to work with */
    /* ^^ (either to only render things that changed if true, or just re-render the entire screen if false) */
} RenderState;

/*----- Function: set_render_font -----
 PURPOSE: Store the font used to draw gameplay messages.
 INPUT: font(const UINT8*): Address of a readable 4096-byte font table containing
        256 characters of 8 by 16 pixels in TOS row layout.
 OUTPUT: Nothing.
 ASSUMPTIONS: The font remains valid throughout gameplay. Set it before drawing
              the first frame. NULL disables message drawing.
*/
void set_render_font(const UINT8 *font);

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
void capture_render_state(const Model *model, RenderState *state);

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
bool render_frame_changed(const RenderState *current, const RenderState *state);

/*----- Function: render_frame_if_changed -----
 PURPOSE: Update a screen buffer only when its captured drawing properties
          change and save its new snapshot. Restore individual changed tiles in
          the starting room when possible and draw timed messages above overlays.
 INPUT: current(const RenderState*): Address of the captured frame to compare
        or draw.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        state(RenderState*): Address of this buffer's previous drawing state.
        Set valid to false before its first use.
 OUTPUT: bool: true if drawing was performed, or false if the supplied buffer
         already matches the captured frame.
 ASSUMPTIONS: The snapshot remains stable while drawing. Each screen buffer
              keeps its own state. For background edits other than linked
              doors, set state->valid to false.
*/
bool render_frame_if_changed(const RenderState *current, UINT8 *base, RenderState *state);

/*----- Function: render -----
 PURPOSE: Draw the current model's room, visible actors, darkness, stamina and
          terminal progress and gameplay messages without changing game state.
 INPUT: model(const Model*): Address of the initialized game model containing
        the player, map, cats and encounter state.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
 OUTPUT: Nothing.
 ASSUMPTIONS: The model remains stable during capture. All screen and model
              pointers are valid.
*/
void render(const Model *model, UINT8 *base);

/*----- Function: render_if_changed -----
 PURPOSE: Capture the model's drawing properties, update the supplied screen
          buffer when needed and store that buffer's resulting snapshot.
 INPUT: model(const Model*): Address of the initialized game model containing
        the player, map, cats and encounter state.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        state(RenderState*): Address of this buffer's previous drawing state.
        Set valid to false before its first use.
 OUTPUT: bool: true if drawing was performed, or false if the supplied buffer
         already matches the model's visible state.
 ASSUMPTIONS: The model remains stable while captured. This screen buffer owns
              the saved state and terminal background.
*/
bool render_if_changed(const Model *model, UINT8 *base, RenderState *state);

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
bool render_state_changed(const Model *model, const RenderState *state);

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
        monochrome screen buffer.
 OUTPUT: Nothing.
*/
void render_tile(const Tile *tile, int row, int col, UINT8 *base);

/*----- Function: render_board -----
 PURPOSE: Draw only the visible tile ranges in the player's current room using
          a camera fixed to the room centre.
 INPUT: board(const Room*): Address of the room selected by the viewer's
        map-grid coordinates.
        viewer(const Player*): Address of the viewing player, including its
        room, local tile, facing and flashlight state.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
 OUTPUT: Nothing.
 ASSUMPTIONS: board is the current room and viewer is valid. Hidden tiles are
              skipped rather than cleared.
*/
void render_board(const Room *board, const Player *viewer, UINT8 *base);

/*----- Function: render_player -----
 PURPOSE: Draw the player's directional 16 by 16 sprite on its logical tile.
 INPUT: player(const Player*): Address of the player whose state is read or
        updated.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
 OUTPUT: Nothing.
 ASSUMPTIONS: The caller supplies the player in the room being drawn.
*/
void render_player(const Player *player, UINT8 *base);

/*----- Function: render_cat -----
 PURPOSE: Draw a present cat's directional 16 by 16 sprite at its logical tile
          plus its pixel shaking offset.
 INPUT: cat(const Cat*): Address of the cat whose state is read or updated.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
 OUTPUT: Nothing.
 ASSUMPTIONS: The caller handles room visibility. Pixel offsets change artwork
              only, not tile coordinates.
*/
void render_cat(const Cat *cat, UINT8 *base);

/*----- Function: render_copycat -----
 PURPOSE: Draw the copycat's directional 32 by 32 sprite centred horizontally
          on its logical tile, with its bottom edge aligned to the tile's
          bottom edge, when rendering is enabled.
 INPUT: copycat(const CopyCat*): Address of the copycat whose position, facing
        and render flag describe its sprite.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
 OUTPUT: Nothing.
 ASSUMPTIONS: The caller handles room visibility. The artwork covers the
              occupied tile row and the row immediately above it.
*/
void render_copycat(const CopyCat *copycat, UINT8 *base);

/*----- Function: render_darkness -----
 PURPOSE: Draw black horizontal spans outside the player's nearby visible
          square and flashlight cone. Leave the starting room fully lit.
 INPUT: viewer(const Player*): Address of the viewing player, including its
        room, local tile, facing and flashlight state.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
 OUTPUT: Nothing.
 ASSUMPTIONS: Draw room objects first and overlays afterwards. Walls do not
              block the cone.
*/
void render_darkness(const Player *viewer, UINT8 *base);

/*----- Function: render_terminal_progress -----
 PURPOSE: Draw the terminal's progress bar above its tile when progress is
          positive.
 INPUT: terminal(const Terminal*): Address of the terminal whose tile position
        and interaction progress determine the overlay.
        base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
 OUTPUT: Nothing.
 ASSUMPTIONS: Draw after room darkness so the bar stays visible.
*/
void render_terminal_progress(const Terminal *terminal, UINT8 *base);

#endif
