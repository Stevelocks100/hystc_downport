#include "map.h"

/*----- Function: map_room_at -----
 PURPOSE: Locate one of the nine grid rooms or the extra bottom-middle room.
 INPUT: Map, and the 2d index of the room.
 OUTPUT: Pointer to the selected room, or zero if no room exists there.
*/
const Room *map_room_at(const Map *map, Vec2 roomCoords)
{
    if (roomCoords.y == 3 && roomCoords.x == 1) return &map->rooms[9];
    if (roomCoords.x < 0 || roomCoords.x >= 3 ||
        roomCoords.y < 0 || roomCoords.y >= 3) return 0;
    return &map->rooms[roomCoords.y * 3 + roomCoords.x];
}

Vec2 getRoomCoords(int index) {
    Vec2 roomCoords;   
    switch(index){
        case 0:
            roomCoords.x = 0;
            roomCoords.y = 0;
            break;
        case 1:
            roomCoords.x = 1;
            roomCoords.y = 0;
            break;
        case 2:
            roomCoords.x = 2;
            roomCoords.y = 0;
            break;
        case 3:
            roomCoords.x = 0;
            roomCoords.y = 1;
            break;
        case 4:
            roomCoords.x = 1;
            roomCoords.y = 1;
            break;
        case 5:
            roomCoords.x = 2;
            roomCoords.y = 1;
            break;
        case 6:
            roomCoords.x = 0;
            roomCoords.y = 2;
            break;
        case 7:
            roomCoords.x = 1;
            roomCoords.y = 2;
            break;
        case 8:
            roomCoords.x = 2;
            roomCoords.y = 2;
            break;
        case 9:
            roomCoords.x = 1;
            roomCoords.y = 3;
            break;
    }
    return roomCoords;
}
