; VBL but for menu only

    xdef    _menu_vbl_isr
    xref    _tick_menu

;----- Function: menu_vbl_isr -----
; PURPOSE: Advance menu timing and audio, then return.
; INPUT: Nothing.
; OUTPUT: Nothing.
_menu_vbl_isr:
    movem.l d0-d2/a0-a2,-(sp)
    jsr     _tick_menu
    movem.l (sp)+,d0-d2/a0-a2
    rte
