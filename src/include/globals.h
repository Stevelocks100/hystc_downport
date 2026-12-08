#ifndef GLOBALS_H
#define GLOBALS_H

#define BYTES_PER_SCREEN 32000
#define LONG_PER_SCREEN 8000

#define SCREEN_WIDTH_BYTES 80
#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 400
#define ROOM_WIDTH 40
#define ROOM_HEIGHT 25
#define TILE_SIZE 16

#define SPRINT_SPEED 2
#define WALK_SPEED 1
#define PLAYER_MOVE_TICKS 52 /* Walking interval. approximately 0.75 seconds? */
#define CAT_SPEED 1

#define ROOM_COUNT 10

#define LOOKING_PENALTY 1

#define TERM_SPEED 1 /* Progress per VBL while E is held. */
#define TERM_INTERACT 100 /* little more than a second at 70 Hz. Release before using again. */
#define TERM_NUM 5

#define DISPOS_NUM 4

#define PATH_WORK_PER_TICK 32 /* adjust depending on the overall lag caused */

typedef enum
{
    NORTH,
    EAST,
    SOUTH,
    WEST
} Direction;

#define CATS 8
/* 8 instead of 5. i want rooms to have cats more often than not. */
#define MAX_CATS 5
/* number of cats required to complete the game */

/* #define CC_DEBUG */ /* if defined, then a sound will play. */
/* ^^ as soon as the copycat schedules that it will spawn in the room the player is in */
/* ^^ as soon as the copycat actually spawns in the room */

#endif
