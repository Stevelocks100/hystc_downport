#ifndef COPYCAT_H
#define COPYCAT_H

#include "../include/types.h"
#include "../include/globals.h"
#include "vec2.h"
#include "map.h"
#include "cat.h"
#include "path.h"


#define CC_EVENT_PERCENT 40
#define CC_SNEAK_TICKS (PLAYER_MOVE_TICKS * 6 / 5)
#define CC_CHASE_TICKS (PLAYER_MOVE_TICKS / SPRINT_SPEED * 9 / 7)
#define CC_SAFE_TICKS (PLAYER_MOVE_TICKS / SPRINT_SPEED * 5 / 7)
#define CC_PATIENCE_TICKS (120 * 70)
#define CC_SPOTTED_TICKS (2 * 70)
#define CC_SAFE_WAIT_TICKS (15 * 70)

enum {CC_IDLE, CC_DELAY, CC_SNEAK, CC_SPOTTED, CC_FLEE, CC_ROAR,
      CC_CHASE, CC_VANISH, CC_CAUGHT, CC_OVER};
enum {CC_SCREEN_NORMAL, CC_SCREEN_BLACK, CC_SCREEN_CAUGHT, CC_SCREEN_OVER};
struct Model;
typedef struct {
    Vec2 position; /* Tile coordinates. */
    int state;
    int timer, moveTimer, aggressiveness, safeTicks, eventGrace;
    int screen;
    volatile bool screenShown;
    bool soundStarted, roomKnown;
    Vec2 previousRoom, crossingRoom, roamGoal;
    bool roamKnown, roomProtected, routeActive;
    Vec2 routeQueue[ROOM_COUNT], routeSource, routeTarget;
    int routeFirst[ROOM_COUNT], routeHead, routeTail;
    UINT16 routeRevision;
    bool crossing;
    bool moving;
    bool caught;
    bool render;
    Direction lookDir;
    Vec2 roomCoords; /* Room column/row; tile coordinates remain local. */
    Cat *targetCat; /* Kept until this cat is no longer following the player. */
    Vec2 targetRoom; /* Room used by the last target-location event. */
    Path path; /* Directions for the target's room, built across game ticks. */
}CopyCat;

/*----- Function: initCopyCat -----
 PURPOSE: Reset the copycat to a hidden, idle encounter state with no selected
          cat or usable path field.
 INPUT: copycatPtr(CopyCat*): Address of the copycat object to initialize.
        mapPtr(Map*): Map pointer retained by the interface. The current
        initialization does not read it.
 OUTPUT: Nothing.
*/
void initCopyCat(CopyCat *copycatPtr, Map *mapPtr);

/*----- Function: setCopyCatTarget -----
 PURPOSE: Release the previous cat's target flag, retain the selected cat and
          request directions toward its current tile. Clear the path when no
          cat is selected.
 INPUT: copycatPtr(CopyCat*): Address of the initialized copycat and its
        encounter and path state.
        catPtr(Cat*): Address of the new target cat, or NULL to release the
        current target.
        mapPtr(const Map*): Address of the initialized map containing all ten
        rooms.
 OUTPUT: Nothing.
*/
void setCopyCatTarget(CopyCat *copycatPtr, Cat *catPtr, const Map *mapPtr);

/*----- Function: copycat_direction -----
 PURPOSE: Read the next path direction for the copycat when it occupies the
          same room as its selected target.
 INPUT: copycatPtr(const CopyCat*): Address of the initialized copycat and its
        encounter and path state.
        direction(Direction*): Address receiving the next cardinal movement
        direction on success. The value is unchanged on failure.
 OUTPUT: bool: true if a usable next direction was stored, otherwise false.
*/
bool copycat_direction(const CopyCat *copycatPtr, Direction *direction);

/*----- Function: tick_copycat -----
 PURPOSE: Advance room encounter rolls, fake-cat timers, spawning, sneaking,
          chasing and screen transitions by one game tick. Process bounded path
          work as needed for movement.
 INPUT: model(struct Model*): Address of the initialized live game model. Its
        encounter and cat state are updated for one game tick.
 OUTPUT: Nothing.
 ASSUMPTIONS: One game-tick owner updates encounter and path state. Rendering
              acknowledges displayed encounter screens through screenShown.
*/
void tick_copycat(struct Model *model);

#endif
