#ifndef SPRITES_H
#define SPRITES_H

#include "../include/types.h"

/* Sprites are extracted from srpites.png. Black pixels are stored as one bits. */
typedef enum {
    SPR_PLAYER_FRONT, SPR_PLAYER_RIGHT, SPR_PLAYER_BACK, SPR_PLAYER_LEFT,
    SPR_CAT_FRONT, SPR_CAT_RIGHT, SPR_CAT_BACK, SPR_CAT_LEFT,
    SPR_WALL, SPR_DOOR_LEFT, SPR_DOOR_RIGHT,
    SPR_OPEN_LEFT, SPR_OPEN_RIGHT, SPR_TERMINAL, SPR_BIN, SPR_NOISE,
    SPR_SAFE, SPR_ELEVATOR_WALL,
    SPR_ELEVATOR_SIDE_TOP_LEFT, SPR_ELEVATOR_SIDE_TOP, SPR_ELEVATOR_SIDE_TOP_RIGHT,
    SPR_ELEVATOR_SIDE_LEFT, SPR_ELEVATOR_SIDE_CENTER, SPR_ELEVATOR_SIDE_RIGHT,
    SPR_ELEVATOR_SIDE_BOTTOM_LEFT, SPR_ELEVATOR_SIDE_BOTTOM, SPR_ELEVATOR_SIDE_BOTTOM_RIGHT,
    SPRITE16_COUNT
} Sprite16;

/* Copycat order equals Direction: NORTH(back), EAST, SOUTH(front), WEST. */
extern const UINT16 sprites16[SPRITE16_COUNT][16];
extern const UINT32 sprites32[4][32];
/* cursor, but also featuring white. Must be able to stand out from the mainly black art (and inside of the white areas too)*/
extern const UINT16 cursor_bits[16];
extern const UINT16 cursor_mask[16];

#endif
