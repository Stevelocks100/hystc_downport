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

/*----- Function: vbl_isr -----
 PURPOSE: Save CPU registers, execute the game's VBL processing and restore the
          registers before returning from the interrupt.
 INPUT: Nothing.
 OUTPUT: Nothing.
 ASSUMPTIONS: Installed at the VBL vector and entered by the CPU. This assembly
              entry point must not be called as an ordinary C function.
*/
void vbl_isr(void);
/*----- Function: tick -----
 PURPOSE: Increase the game VBL counter and record one elapsed second after
          every 70 ticks.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void tick(void);

/*----- Function: do_vbl_isr -----
 PURPOSE: Advance timing, audio and gameplay events for one VBL and request a
          rendered frame. Keep gameplay frozen during the victory delay and
          the win screen.
 INPUT: Nothing.
 OUTPUT: Nothing.
 ASSUMPTIONS: Called by the assembly VBL wrapper in supervisor mode after game
              initialization. Full-frame drawing stays outside the interrupt.
*/
void do_vbl_isr(void);

/* Captured input is applied before the movement timer and stamina tick. */
/*----- Function: process_synch_events -----
 PURPOSE: Advance cat wandering, stamina and the player's movement cooldown by
          one tick. Move when a request is active and its cooldown expires,
          then request the appropriate step or trap sound. Leave gameplay frozen
          during the victory delay and win screen. Lock only player movement
          while disposal selection is open.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void process_synch_events(void);
/*----- Function: process_async_events -----
 PURPOSE: Apply queued keyboard actions and held controls to the model's
          requests. Route disposal selection keys to its display, suppress
          gameplay controls during encounter screens and accept confirmation
          after game over or victory is displayed.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void process_async_events(void);

/*----- Function: vbl_set_model -----
 PURPOSE: Store the model pointer used by the game VBL handler, or clear it to
          disable model updates.
 INPUT: model(Model*): Address of the initialized game model containing the
        player, map, cats and encounter state.
 OUTPUT: Nothing.
 ASSUMPTIONS: Set or clear the pointer while game model updates are stopped.
*/
void vbl_set_model(Model *model);

extern volatile UINT32 vbl_ticks;
extern volatile bool render_request;
extern volatile bool quit_request;

/*----- Function: start_vbl -----
 PURPOSE: Reset game timing and request flags, save the original VBL vector and
          install the game's interrupt handler.
 INPUT: Nothing.
 OUTPUT: Nothing.
 ASSUMPTIONS: Initialize model, sound and input first and supply the model
              pointer before installing the handler. Call from user mode.
*/
void start_vbl(void);

/*----- Function: stop_vbl -----
 PURPOSE: Restore the saved VBL vector, detach the game model and stop
          requesting rendered frames.
 INPUT: Nothing.
 OUTPUT: Nothing.
 ASSUMPTIONS: Restore the display before removing the handler. Call from user
              mode.
*/
void stop_vbl(void);

/*----- Function: install_vector -----
 PURPOSE: Replace an exception vector with the supplied handler and retain the
          previous handler address for restoration.
 INPUT: num(int): Exception vector number whose handler address is stored at
        memory address num multiplied by 4.
        vector(Vector): Address of the interrupt or exception handler to
        install.
 OUTPUT: Vector: Previous handler address, which must be restored before the
         program exits.
 ASSUMPTIONS: The vector number is valid and the caller is in user mode. Retain
              the returned handler for later restoration.
*/
Vector install_vector(int num, Vector vector);

#endif
