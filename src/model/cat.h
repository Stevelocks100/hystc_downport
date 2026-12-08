#ifndef CAT_H
#define CAT_H

#include "../include/globals.h"
#include "vec2.h"
#include "../include/types.h"
#include <stdlib.h>
#include "map.h"

#define CAT_WANDER_MIN_TICKS (5 * 70)
#define CAT_WANDER_MAX_TICKS (20 * 70)
/* 5 to 20 seconds. */

struct Model;

/* Keep the tag: dispos.h forward-declares struct Cat to avoid circular includes. */
typedef struct Cat
{
    Vec2 mapCoords;
    Vec2 roomCoords; /* Room column/row */
    bool found;
    bool stored; /* Rescued cats remain stationary inside the elevator. */
    bool fake, missing;
    int patience, shakeTimer, shakeTicks;
    int shakeX, shakeY;
    bool target; /* true while this cat is the copycat's selected target. */
    bool moving;
    int moveTimer; /* VBL ticks until the next unfound-cat wandering attempt. */
    Direction lookDir; /* Facing, independent of the movement timer. */
    Vec2 lastNoiseCheckPosition; /* Last tile checked for trap-entry events. */
    Vec2 lastNoiseCheckRoom;
} Cat;

/*----- Function: wander -----
 PURPOSE: Advance an unfound cat's wandering timer by one tick. On expiry,
          attempt one random step and start a new wait even if the step is
          blocked. Stored cats remain stationary.
 INPUT: catPtr(Cat*): Address of the cat whose state is read or updated.
        mapPtr(const Map*): Address of the initialized map containing all ten
        rooms.
 OUTPUT: Nothing.
*/
void wander(Cat *catPtr, const Map *mapPtr);

/*----- Function: follow -----
 PURPOSE: Move each found cat into the previous position of the player or
          preceding cat and update its facing. Preserve the order of the
          following list across room changes.
 INPUT: nextPos(Vec2): Player's previous room-local tile, passed down the
        following chain.
        nextRoom(Vec2): Player's previous map-grid room, passed down the
        following chain.
        catPtr(Cat*[CATS]): Array of CATS following-cat pointers in following
        order. NULL entries and cats that are not found are skipped.
 OUTPUT: Vec2: Previous tile position of the last moved cat, or nextPos if no
         cat moved.
*/
Vec2 follow(Vec2 nextPos, Vec2 nextRoom, Cat *catPtr[CATS]);

/*----- Function: initCat -----
 PURPOSE: Place a cat on a random floor or noise-trap tile outside the starting
          room. Reset its storage, following, fake-cat, target, shaking and wandering
          state.
 INPUT: catPtr(Cat*): Address of the cat object to initialize or respawn.
        mapPtr(Map*): Address of the initialized map containing all ten rooms.
 OUTPUT: Nothing.
 ASSUMPTIONS: The map contains at least one floor or noise-trap tile in rooms 0
              through 8. Selection retries until it finds one.
*/
void initCat(Cat *catPtr, Map *mapPtr);
/*----- Function: store_cat -----
 PURPOSE: Place one real follower in an empty elevator tile and stop its movement.
 INPUT: model(Model*): Address of the live game model.
        cat(Cat*): Address of the real following cat to store.
 OUTPUT: bool: true if the cat was stored, or false if no tile was available.
*/
bool store_cat(struct Model *model, Cat *cat);

#endif
