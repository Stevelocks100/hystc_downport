#ifndef MAP_H
#define MAP_H

#include "room.h"
#include "vec2.h"
#include "../include/types.h"


/* Rooms 0..8 form three rows of three; room 9 is below the middle column.
 * Room coordinates: (0,0)..(2,2), plus (1,3). No cells at (0,3)/(2,3).
 */
typedef struct Map {
    Room rooms[ROOM_COUNT];
} Map;

/*----- Function: map_room_at -----
 PURPOSE: Locate one of the nine grid rooms or the extra bottom-middle room.
 INPUT: Map, and the 2d index of the room.
 OUTPUT: Pointer to the selected room, or zero if no room exists there.
*/
const Room *map_room_at(const Map *map, Vec2 roomCoords);

/*----- Function: tileAt -----
 PURPOSE: Look up a tile in any room without exposing unchecked array indexing.
 INPUT: Map, room coordinates, and room-local tile coordinates.
 OUTPUT: Read-only tile pointer, or NULL for invalid input. Does not wrap rooms.
*/
const Tile *tileAt(const Map *map, Vec2 roomCoords, Vec2 tileCoords);

/*----- Function: init_map -----
 PURPOSE: Populate all ten rooms using the spreadsheet as reference.
 INPUT: Destination map, where only one should exist.
 OUTPUT: Tile grids, reset terminal state and terminal-to-door pointers.
         Reinitializing restores closed doors.
*/
void init_map(Map *map);


/*----- Function: getRoomCoords -----
PURPOSE: returns roomcoords of the corresponding map index.
INPUT: index
OUTPUT: Vec2 roomCoords
*/
Vec2 getRoomCoords(int index);
#endif
