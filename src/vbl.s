    xdef    _vbl_isr
    xref    _update_effects,_update_music,_tick


    _vbl_isr:
        movem.l d0-d2/a0-a2,-(sp)
        addq.l  #1,$462
        move.l  #1,-(sp)
        jsr     _update_effects
        addq.l  #4,sp
        move.l  #1,-(sp)
        jsr     _update_music
        addq.l  #4,sp
        jsr     _tick
        ;TODO set render_request = 1
        movem.l (sp)+,d0-d2/a0-a2
        rte