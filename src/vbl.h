#ifndef VBL_H
#define VBL_H

#define VBL_ISR 28      /*Vector# for the VBL ISR*/

#include <stdio.h>
#include <osbind.h>
#include "include/types.h"
#include "event/synch.h"
#include "sound/effects.h"
#include "sound/music.h"
#include "model/model.h"

typedef void (*Vector)(void);

void vbl_isr(void);
void tick(void);

/*----- Function: do_vbl_isr -----
 PURPOSE: C VBL handler wrapped by vbl_isr in vbl_asm.s.
 INPUT: None. Runs in supervisor mode with the model/sound already initialized.
 OUTPUT: Sound and event hooks advance, then a render request is set.
         Drawing and pathfinding are performed by the main loop.
*/
void do_vbl_isr(void);

/* Captured input is applied before the movement timer and stamina tick. */
void process_synch_events(void);
void process_async_events(void);

/*----- Function: vbl_set_model -----
 PURPOSE: Supply the model used by the incoming VBL event hooks.
 INPUT: Initialized model, or zero to clear it. Call before installing VBL.
 OUTPUT: Stored model pointer.
*/
void vbl_set_model(Model *model);

extern volatile UINT32 vbl_ticks;
extern volatile bool render_request;
extern volatile bool quit_request;

/*----- Function: start_vbl -----
 PURPOSE: Begin custom timing after game initialization and retain the old vector.
 INPUT: None. model and sound must already be initialized.
 OUTPUT: Own tick counter and main-loop request flag, without using TOS vbclock.
*/
void start_vbl(void);

/*----- Function: stop_vbl -----
 PURPOSE: Return VBL handling to the saved owner after the display is restored.
 INPUT: None.
 OUTPUT: Custom VBLs no longer run.
*/
void stop_vbl(void);

/*----- Function: install_vector -----
 PURPOSE: Installs our custom ISR at a chosen vector
 INPUT: num - vector #, vector - address of our ISR
 OUTPUT: address of original ISR, must be restored before quitting
 Implemented according to lab
*/
Vector install_vector(int num, Vector vector);

#endif
