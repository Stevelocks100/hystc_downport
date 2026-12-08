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

#endif
