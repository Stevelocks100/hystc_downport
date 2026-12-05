#include "cat.h"

void wander(Cat *catPtr)
{
}

Vec2 follow(Vec2 nextPos, Cat *catPtr[CATS])
{
    int i = 0;
    Vec2 lastPos;
    while (i < CATS)
    {
        if (catPtr[i] == NULL || !catPtr[i]->found)
        {
            i++;
            continue;
        }
        lastPos.x = catPtr[i]->mapCoords.x;
        lastPos.y = catPtr[i]->mapCoords.y;
        catPtr[i]->mapCoords.x = nextPos.x;
        catPtr[i]->mapCoords.y = nextPos.y;
        nextPos.x = lastPos.x;
        nextPos.y = lastPos.y;
        i++;
    };
    return nextPos;
}
/*----- Function: initCat -----
 PURPOSE: Initializes cat coordinates outside the starting room, rerolling until a valid tile is found
 INPUT: Pointer to cat stored in model, Pointer to map stored in model
 OUTPUT: N/A
*/
void initCat(Cat *catPtr, Map *mapPtr)
{
    while (1)
    {                                         /*loops random rooms and coordinates until a valid tile is found*/
        int room = rand() % (ROOM_COUNT - 1); /* Rooms 0..8 and NOT IN THE STARTING ROOM lol */
        Vec2 mapCoords;
        mapCoords.y = rand() % ROOM_HEIGHT;
        mapCoords.x = rand() % ROOM_WIDTH;
        if (mapPtr->rooms[room].room[mapCoords.y][mapCoords.x].type == NORMAL ||
            mapPtr->rooms[room].room[mapCoords.y][mapCoords.x].type == NOISETRAP)
        {
            catPtr->mapCoords = mapCoords;
            catPtr->roomCoords = getRoomCoords(room);
            catPtr->found = false;
            catPtr->target = false;
            catPtr->moving = false;
            catPtr->moveTimer = CAT_SPEED;
            catPtr->lookDir = SOUTH;
            break;
        }
    }
}
