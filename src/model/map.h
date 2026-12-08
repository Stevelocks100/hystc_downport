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
 PURPOSE: Locate a room from its map-grid coordinates in the three by three
          layout or the extra room below the middle column.
 INPUT: map(const Map*): Address of the initialized map containing all ten
        rooms.
        roomCoords(Vec2): Map-grid room position, with column in x and row in
        y. Rooms occupy (0,0) through (2,2) and (1,3).
 OUTPUT: const Room*: Selected room, or NULL if no room exists at those
         coordinates.
 ASSUMPTIONS: map is not NULL.
*/
const Room *map_room_at(const Map *map, Vec2 roomCoords);

/*----- Function: tileAt -----
 PURPOSE: Locate a tile from map-grid room coordinates and room-local tile
          coordinates without wrapping into another room.
 INPUT: map(const Map*): Address of the initialized map containing all ten
        rooms.
        roomCoords(Vec2): Map-grid room position, with column in x and row in
        y. Rooms occupy (0,0) through (2,2) and (1,3).
        tileCoords(Vec2): Room-local tile position, with column 0 through 39 in
        x and row 0 through 24 in y.
 OUTPUT: const Tile*: Selected tile, or NULL if the map, room or local
         coordinates are invalid.
*/
const Tile *tileAt(const Map *map, Vec2 roomCoords, Vec2 tileCoords);

/*----- Function: init_map -----
 PURPOSE: Populate all ten rooms from the stored map layout, reset terminal
          progress and link terminals to their closed doors.
 INPUT: map(Map*): Address of the map object to populate with all ten rooms and
        linked objects.
 OUTPUT: Nothing.
*/
void init_map(Map *map);


/*----- Function: getRoomCoords -----
 PURPOSE: Convert a room-array index into map-grid coordinates, placing room 9
          below the middle column at (1,3).
 INPUT: index(int): Room-array index from 0 through 9.
 OUTPUT: Vec2: Room column in x and room row in y. Index 9 returns (1,3).
 ASSUMPTIONS: index is from 0 through 9. Invalid indices are not checked.
*/
Vec2 getRoomCoords(int index);
#endif
