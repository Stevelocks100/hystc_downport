#ifndef MAP_H
#define MAP_H

#include "room.h"
#include "vec2.h"

#define MAP_ROOM_COUNT 10

/* Rooms 0..8 form three rows of three; room 9 is below the middle column.
 * Room coordinates: (0,0)..(2,2), plus (1,3). No cells at (0,3)/(2,3).
 */
typedef struct {
    Room rooms[MAP_ROOM_COUNT];
} Map;

/*----- Function: map_room_at -----
 PURPOSE: Locate one of the nine grid rooms or the extra bottom-middle room.
 INPUT: Map, and the 2d index of the room.
 OUTPUT: Pointer to the selected room, or zero if no room exists there.
*/
const Room *map_room_at(const Map *map, Vec2 roomCoords);

#endif
