#include "vbl.h"


/*----- Function: tick -----
 PURPOSE: Called by ISR every frame, records ticks and calls second() every second(70 ticks)
 INPUT: none
 OUTPUT: none
*/
void tick(){
    static int ticks = 0;
    ticks++;
    if(ticks >= 70){
        second();
        ticks = 0;
    }
}

/*----- Function: install_vector -----
 PURPOSE: Installs our custom ISR at a chosen vector
 INPUT: num - vector #, vector - address of our ISR
 OUTPUT: address of original ISR, must be restored before quitting
 Implemented according to lab
*/
Vector install_vector(int num, Vector vector){
    Vector orig;
    Vector *vecPtr = (Vector *)((long)num << 2);
    long old_ssp = Super(0);
    orig = *vecPtr;
    *vecPtr = vector;
    Super(old_ssp);
    return orig;
}