#ifndef TILE_H
#define TILE_H

/* main part of the map. used for collision, certain events and yeah*/


/* Tile */
typedef enum {NORMAL, SAFE, WALL, OPENDOOR, CLOSEDDOOR, NOISETRAP, PROP, DISPOSALBIN, TERMINAL1, TERMINAL2, EXIT, ELEVATOR}TileType;
typedef enum {DOOR_LEFT, DOOR_RIGHT} DoorHalf;

typedef struct {
    TileType type;/*set upon loading room*/
    DoorHalf doorHalf; /* Applies to OPENDOOR/CLOSEDDOOR only. */
}Tile;
#endif
