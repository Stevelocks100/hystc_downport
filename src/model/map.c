#include "map.h"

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
const Room *map_room_at(const Map *map, Vec2 roomCoords)
{
    if (roomCoords.y == 3 && roomCoords.x == 1)
        return &map->rooms[9];
    if (roomCoords.x < 0 || roomCoords.x >= 3 ||
        roomCoords.y < 0 || roomCoords.y >= 3)
        return 0;
    return &map->rooms[roomCoords.y * 3 + roomCoords.x];
}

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
const Tile *tileAt(const Map *map, Vec2 roomCoords, Vec2 tileCoords)
{
    const Room *room;
    if (map == 0 || tileCoords.x < 0 || tileCoords.x >= ROOM_WIDTH ||
        tileCoords.y < 0 || tileCoords.y >= ROOM_HEIGHT)
    {
        return 0;
    }
    room = map_room_at(map, roomCoords);
    if (room == 0)
        return 0;
    return &room->room[tileCoords.y][tileCoords.x];
}

/*----- Function: getRoomCoords -----
 PURPOSE: Convert a room-array index into map-grid coordinates, placing room 9
          below the middle column at (1,3).
 INPUT: index(int): Room-array index from 0 through 9.
 OUTPUT: Vec2: Room column in x and room row in y. Index 9 returns (1,3).
 ASSUMPTIONS: index is from 0 through 9. Invalid indices are not checked.
*/
Vec2 getRoomCoords(int index)
{
    Vec2 roomCoords;
    roomCoords.y = index / 3;
    roomCoords.x = index % 3;
    if (index == 9)
    {
        roomCoords.x = 1;
        roomCoords.y = 3;
    }
    return roomCoords;
}
