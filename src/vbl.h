#ifndef VBL_H
#define VBL_H

#define VBL_ISR 28      /*Vector# for the VBL ISR*/


#include <stdio.h>
#include <osbind.h>
#include "include/types.h"
#include "event/synch.h"
#include "sound/effects.h"
#include "sound/music.h"

typedef void (*Vector)();


void vbl_isr();

void tick();

/*----- Function: install_vector -----
 PURPOSE: Installs our custom ISR at a chosen vector
 INPUT: num - vector #, vector - address of our ISR
 OUTPUT: address of original ISR, must be restored before quitting
 Implemented according to lab
*/
Vector install_vector(int num, Vector vector);

#endif