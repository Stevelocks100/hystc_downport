; well, i believe that's all the functions that need replacing. what a relief.
    xdef    _write_video_base

;----- Function: write_video_base -----
; PURPOSE: Write address bits 23..8 to the ST video-base register with movep.
; INPUT: base(UINT8*): Address of a screen buffer aligned to 256 bytes.
; OUTPUT: Nothing.

_write_video_base:
    move.l  4(sp),d0
    lsr.l   #8,d0
    lea     $ffff8200,a0
    .dc.w   $0188,$0001
    rts
; wow i love bombs! two bomb errors are my favorite!!!1