#ifndef COND_H
#define COND_H

#include "../model/tile.h"
#include "../model/terminal.h"
#include "../model/copycat.h"

/*----- Function: doorOpen -----
 PURPOSE: Open both halves of the terminal's linked door and invalidate paths
          if the door changes.
 INPUT: terminalPtr(Terminal*): Address of the terminal containing pointers to
        both door halves and its room path revision.
 OUTPUT: Nothing.
*/
void doorOpen(Terminal *terminalPtr);

/*----- Function: doorClose -----
 PURPOSE: Close both halves of the terminal's linked door and invalidate paths
          if the door changes.
 INPUT: terminalPtr(Terminal*): Address of the terminal containing pointers to
        both door halves and its room path revision.
 OUTPUT: Nothing.
*/
void doorClose(Terminal *terminalPtr);

/*----- Function: cats_stepped_on_noise_trap -----
 PURPOSE: Record cats entering new tiles and detect noise-trap entries in the
          player's room or a cardinally adjacent room. Distant entries are
          recorded without being replayed later.
 INPUT: cats(Cat[CATS]): Array of CATS initialized cats whose positions and
        movement state are read or updated.
        map(const Map*): Address of the initialized map containing all ten
        rooms.
        playerRoom(Vec2): Player's map-grid room coordinates used to determine
        hearing range.
 OUTPUT: bool: true if at least one cat entered an audible noise-trap tile,
         otherwise false.
*/
bool cats_stepped_on_noise_trap(Cat cats[CATS], const Map *map, Vec2 playerRoom);

/*----- Function: copycat_target_changed -----
 PURPOSE: Update the copycat's requested path target when its selected cat
          moves or the target room changes.
 INPUT: copycatPtr(CopyCat*): Address of the initialized copycat and its
        encounter and path state.
        mapPtr(const Map*): Address of the initialized map containing all ten
        rooms.
 OUTPUT: Nothing.
*/
void copycat_target_changed(CopyCat *copycatPtr, const Map *mapPtr);

/*----- Function: store_following_cats -----
 PURPOSE: Store real followers when the player stands beside the elevator,
          compact the following list and display the remaining rescue count.
 INPUT: model(Model*): Address of the live game model.
 OUTPUT: Nothing.
 ASSUMPTIONS: Fake followers remain in the list for immediate transformation.
              MAX_CATS is the rescue goal and does not exceed nine.
*/
void store_following_cats(struct Model *model);

/*----- Function: show_gameplay_hints -----
 PURPOSE: Display each room-entry tutorial once and record its bit in the model.
 INPUT: model(Model*): Address of the live game model and displayed-message flags.
 OUTPUT: Nothing.
*/
void show_gameplay_hints(struct Model *model);

/*----- Function: cc_room_event -----
 PURPOSE: Detect room entries, respawn uncollected fake cats left behind as
          normal cats in other rooms, cancel the previous room's pending spawn
          timer and consume room-based protection. On eligible entries, roll a
          40 percent encounter chance followed by a fake-cat replacement or a
          new 15 to 40 second spawn delay.
 INPUT: model(Model*): Address of the initialized game model containing the
        player, map, cats and encounter state.
 OUTPUT: Nothing.
*/
void cc_room_event(struct Model *model);

/*----- Function: check_win_condition -----
 PURPOSE: Freeze gameplay when the required real cats have been stored and
          start a one-second delay before the win screen.
 INPUT: model(Model*): Address of the live game model and rescue count.
 OUTPUT: Nothing.
 ASSUMPTIONS: Called after elevator storage and fake-cat transformation. An
              aggressive copycat or a following fake takes priority over winning.
*/
void check_win_condition(struct Model *model);

#endif
