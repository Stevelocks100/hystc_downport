/* Splash renderer. Compressed image bytes are linked from spldata.s. */
#include "splash.h"

extern const UINT8 spldata[]; /* stored within a .S file. */

/*
 PackBits is a compression method suggested by AI after I ran out of space
 working with a list of 8000 long variables.

 How it works is it replaces long sequences of identical bytes with a
 "repeat this byte N times"
 Given that the image is mostly black, the compression was able to
 reduce a lot of the overall splash image size.

 PackBits uses two kinds of blocks, with each starting with a control byte
 directing the decoder on what to do.
 Control values 0-127 mean copy the next N+1 bytes directly
 128 is unused.
 129-255 will read one byte, then write it 257 - N times.

 Example for eight black bytes (FF FF FF FF ....):
 PackBits stores F9 (decimal 249) FF, which the decoder resolves as "257 - 249", aka 8 repitions of FF
 */

/*----- Function: render_splash -----
 PURPOSE: Decompress the PackBits splash image directly into the supplied
          monochrome screen buffer.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
 OUTPUT: Nothing.
*/
void render_splash(UINT8 *base)
{
    const UINT8 *source;
    UINT16 remaining, count;
    UINT8 control, value;

    source = spldata;
    remaining = SPLASH_BYTES;
    while (remaining != 0)
    {
        control = *source++;
        if (control == 128)
            continue;
        count = control < 128 ? control + 1 : 257 - control;
        if (count > remaining)
            return;
        remaining -= count;
        if (control < 128)
        {
            do
            {
                *base++ = *source++;
            } while (--count != 0);
        }
        else
        {
            value = *source++;
            do
            {
                *base++ = value;
            } while (--count != 0);
        }
    }
}
