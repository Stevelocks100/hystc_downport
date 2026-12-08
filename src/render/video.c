#include "raster.h"
#include <osbind.h>

/* for replacing the system call. */

/*----- Function: write_video_base -----
 PURPOSE: Write the framebuffer address to both video-base bytes using one
          68000 movep instruction.
 INPUT: base(UINT8*): Address of a screen buffer aligned to 256 bytes.
 OUTPUT: Nothing.
*/
void write_video_base(UINT8 *base);

/*----- Function: set_video_base -----
 PURPOSE: Program the ST video-base register for the next refresh without
          changing the display resolution or logical screen address. Ignore
          NULL or unaligned addresses.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte monochrome
        framebuffer aligned to 256 bytes.
 OUTPUT: Nothing.
 ASSUMPTIONS: Call from user mode outside an interrupt. The buffer belongs to
              ST RAM and remains valid while displayed. Wait for the next VBL
              before reusing the previously displayed buffer.
*/
void set_video_base(UINT8 *base)
{
    long previous;
    if (base == 0 || ((unsigned long)base & 255) != 0)
        return;
    previous = Super(0);
    write_video_base(base);
    Super(previous);
}

/*----- Function: get_video_base -----
 PURPOSE: Read the framebuffer address directly from the ST video hardware.
 INPUT: Nothing.
 OUTPUT: UINT8*: Address programmed for the physical screen.
 ASSUMPTIONS: Call from user mode outside an interrupt on Atari ST hardware.
*/
UINT8 *get_video_base(void)
{
    long previous;
    unsigned long address;
    previous = Super(0);
    address = (unsigned long)*(volatile const UINT8 *)0xFF8201 << 16;
    address |= (unsigned long)*(volatile const UINT8 *)0xFF8203 << 8;
    Super(previous);
    return (UINT8 *)address;
}
