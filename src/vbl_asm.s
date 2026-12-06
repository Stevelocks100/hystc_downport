; VBL/IKBD entry/exit only.
; Different basename from vbl.c since I GUESS cc68x generates vbl.s during C compilation. :sob:
    xdef    _vbl_isr
    xref    _do_vbl_isr
    xdef    _ikbd_isr
    xref    _do_ikbd_isr,_previous_input_vector


    _vbl_isr:
        movem.l d0-d2/a0-a2,-(sp)
        jsr     _do_vbl_isr
        movem.l (sp)+,d0-d2/a0-a2
        rte

    _ikbd_isr:
        movem.l d0-d2/a0-a2,-(sp)
        jsr     _do_ikbd_isr
        tst.b   d0
        beq     ikbd_chain
        movem.l (sp)+,d0-d2/a0-a2
        rte
    ikbd_chain:
        movem.l (sp)+,d0-d2/a0-a2
        move.l  _previous_input_vector,-(sp)
        rts
