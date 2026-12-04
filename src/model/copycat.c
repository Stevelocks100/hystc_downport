#include "copycat.h"

void initCopyCat(CopyCat *copycatPtr, Map *mapPtr){
        
    copycatPtr->roomCoords.x = rand() % 3;
    copycatPtr->roomCoords.y = 0;
    copycatPtr->caught = false;
    copycatPtr->render = false;
    copycatPtr->lookDir = SOUTH;

    int room;
    switch(copycatPtr->roomCoords.x){
        case 0:
            room = 0;
            break;
        case 1:
            room = 1;
            break;
        case 2:
            room = 2;
            break;
    }
    while(true){
        Vec2 mapCoords;
        mapCoords.y = rand() % ROOM_HEIGHT;
        mapCoords.x = rand() % ROOM_WIDTH;        
        if(mapPtr->rooms[room].room[mapCoords.y][mapCoords.x].type == NORMAL ||
        mapPtr->rooms[room].room[mapCoords.y][mapCoords.x].type == NOISETRAP ) {
            copycatPtr->position = mapCoords;
            break;
        }
    }
}