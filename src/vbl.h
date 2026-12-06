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

typedef void (*Vector)();


void vbl_isr();

/*----- Function: do_vbl_isr-----
 PURPOSE: This is the ISR, which is wrapped by vbl_isr in vbl.s. It must update effects, music, synchronous events, and the frame each tick
 INPUT: None
 OUTPUT: None
 Implemented according to lab
*/
void do_vbl_isr();

void process_synch_events();
void process_async_events();

void tick();

/*----- Function: install_vector -----
 PURPOSE: Installs our custom ISR at a chosen vector
 INPUT: num - vector #, vector - address of our ISR
 OUTPUT: address of original ISR, must be restored before quitting
 Implemented according to lab
*/
Vector install_vector(int num, Vector vector);


#endif