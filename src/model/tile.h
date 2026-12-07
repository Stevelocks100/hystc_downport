#ifndef TILE_H
#define TILE_H

/* main part of the map. used for collision, certain events and yeah*/


/* Tile */
typedef enum {
    NORMAL, SAFE, WALL, OPENDOOR, CLOSEDDOOR, NOISETRAP,
    DISPOSALBIN, TERMINAL, EXIT, ELEVATOR, ELEVATOR_WALL,
    /* Keep these nine parts consecutive, reading the atlas left to right. */
    /* I'm starting to wonder if it was remotely a good idea to use 3x3 instead of 2x2 :( */
    ELEVATOR_SIDE_TOP_LEFT,
    ELEVATOR_SIDE_TOP,
    ELEVATOR_SIDE_TOP_RIGHT,
    ELEVATOR_SIDE_LEFT,
    ELEVATOR_SIDE_CENTER,
    ELEVATOR_SIDE_RIGHT,
    ELEVATOR_SIDE_BOTTOM_LEFT,
    ELEVATOR_SIDE_BOTTOM,
    ELEVATOR_SIDE_BOTTOM_RIGHT
}TileType;
typedef enum {DOOR_LEFT, DOOR_RIGHT} DoorHalf;

typedef struct {
    TileType type;/*set upon loading room*/
    DoorHalf doorHalf; /* Applies to OPENDOOR/CLOSEDDOOR only. */
}Tile;
#endif
