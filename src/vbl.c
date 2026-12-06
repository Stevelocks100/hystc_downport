#include "vbl.h"


/*----- Function: do_vbl_isr-----
 PURPOSE: This is the ISR, which is wrapped by vbl_isr in vbl.s. It must update effects, music, synchronous events, and the frame each tick
 INPUT: None
 OUTPUT: None
 Implemented according to lab
*/
void do_vbl_isr(){
    static int ticks = 0;
    ticks++;
    if(ticks >= 70){
        second();
        ticks = 0;
    }

    update_effects(1);
    update_music(1);
    process_synch_events();
    process_asynch_events();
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
/*setter for modelPtr, called at start of main game loop*/
void vbl_set_model(Model *model){
    modelPtr = model;
    return;
}