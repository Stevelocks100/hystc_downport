#ifndef SYNCH_H
#define SYNCH_H

#include "../model/model.h"

extern volatile UINT32 seconds;

/*----- Function: second -----
 PURPOSE: Increase the shared elapsed-seconds counter by one.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void second(void);

/*----- Function: tick_cats -----
 PURPOSE: Advance each cat's wandering timer by one game tick and attempt any
          wandering steps that become due.
 INPUT: cats(Cat[CATS]): Array of CATS initialized cats whose positions and
        movement state are read or updated.
        map(const Map*): Address of the initialized map containing all ten
        rooms.
 OUTPUT: Nothing.
*/
void tick_cats(Cat cats[CATS], const Map *map);

/*----- Function: tick_staminabar -----
 PURPOSE: Drain one stamina point every two active sprint ticks. After
          sprinting stops, count down the recovery delay and restore one point
          per tick until full.
 INPUT: stamBar(StaminaBar*): Address of the stamina bar whose level, recovery
        delay and drain accumulator are updated.
        active(bool): true for one active sprinting tick, or false for an idle
        or walking recovery tick.
 OUTPUT: Nothing.
 ASSUMPTIONS: The bar is initialized and this function is called once per game
              tick. Sprinting ticks may accumulate across short pauses.
*/
void tick_staminabar(StaminaBar *stamBar, bool active);

/*----- Function: tick_copycat_path -----
 PURPOSE: Retain a following cat as the path target, update its destination and
          process a limited amount of direction-field work.
 INPUT: model(Model*): Address of the initialized live game model. Its
        encounter and cat state are updated for one game tick.
 OUTPUT: Nothing.
*/
void tick_copycat_path(Model *model);

/*----- Function: tick_win -----
 PURPOSE: Count down the frozen victory delay and request the win screen when
          exactly 70 ticks have elapsed.
 INPUT: model(Model*): Address of the live game model and victory timer.
 OUTPUT: Nothing.
*/
void tick_win(Model *model);

#endif
