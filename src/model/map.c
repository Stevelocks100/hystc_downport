#include "map.h"

/*----- Function: map_room_at -----
 PURPOSE: Locate one of the nine grid rooms or the extra bottom-middle room.
 INPUT: Map, and the 2d index of the room.
 OUTPUT: Pointer to the selected room, or zero if no room exists there.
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
 PURPOSE: Look up a tile in any room without exposing unchecked array indexing.
 INPUT: Map, room coordinates, and room-local tile coordinates.
 OUTPUT: Read-only tile pointer, or NULL for invalid input. Does not wrap rooms.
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
