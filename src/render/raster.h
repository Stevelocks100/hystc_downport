#ifndef RASTER_H
#define RASTER_H

#include "../include/types.h"
#include "../include/globals.h"

/*----- Function: get_video_base -----
 PURPOSE: Read the framebuffer address directly from the ST video hardware.
 INPUT: Nothing.
 OUTPUT: UINT8*: Address programmed for the physical screen.
 ASSUMPTIONS: Call from user mode outside an interrupt on Atari ST hardware.
*/
UINT8 *get_video_base(void);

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
void set_video_base(UINT8 *base);


/*----- Function: clear_screen -----
 PURPOSE: Clear all 32000 bytes of the supplied monochrome screen buffer to
          white.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
 OUTPUT: Nothing.
 ASSUMPTIONS: The buffer contains at least 32000 writable bytes. A set bit
              represents black and a cleared bit represents white.
*/
void clear_screen(UINT8 *base);

/*----- Function: clear_region -----
 PURPOSE: Clear a rectangular pixel region to white, using its top-left
          position, height in rows and width in columns. Clip the region to the
          screen.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        row(int): Screen row of the region's top-left pixel.
        col(int): Screen column of the region's top-left pixel.
        length(UINT16): Height of the rectangular region in pixel rows.
        width(UINT16): Width of the rectangular region in pixel columns.
 OUTPUT: Nothing.
*/
void clear_region(UINT8 *base, int row, int col, UINT16 length, UINT16 width);

/*----- Function: plot_pixel -----
 PURPOSE: Set one pixel to black if its coordinates are on the screen.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        row(int): Screen row of the drawing position in pixels, measured
        downward from the top edge.
        col(int): Screen column of the drawing position in pixels, measured
        rightward from the left edge.
 OUTPUT: Nothing.
*/
void plot_pixel(UINT8 *base, int row, int col);

/*----- Function: plot_horizontal_line -----
 PURPOSE: Draw a black horizontal line from its leftmost pixel for the
          specified length, clipped to the screen.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        row(int): Screen row of the horizontal line in pixels.
        col(int): Screen column of the leftmost pixel of the line.
        length(UINT16): Length of the line in pixel columns, extending
        rightward from (row,col).
 OUTPUT: Nothing.
*/
void plot_horizontal_line(UINT8 *base, int row, int col, UINT16 length);

/*----- Function: clear_horizontal_line -----
 PURPOSE: Clear a horizontal line to white from its leftmost pixel for the
          specified length, clipped to the screen.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        row(int): Screen row of the horizontal line in pixels.
        col(int): Screen column of the leftmost pixel of the line.
        length(UINT16): Length of the line in pixel columns, extending
        rightward from (row,col).
 OUTPUT: Nothing.
*/
void clear_horizontal_line(UINT8 *base, int row, int col, UINT16 length);

/*----- Function: plot_vertical_line -----
 PURPOSE: Draw a black vertical line from its topmost pixel for the specified
          length, clipped to the screen.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        row(int): Screen row of the topmost pixel of the line.
        col(int): Screen column of the vertical line in pixels.
        length(UINT16): Length of the line in pixel rows, extending downward
        from (row,col).
 OUTPUT: Nothing.
*/
void plot_vertical_line(UINT8 *base, int row, int col, UINT16 length);

/*----- Function: plot_line -----
 PURPOSE: Draw a black straight line between two pixel positions, including
          both endpoints. Draw only the pixels that lie on the screen.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        start_row(int): Screen row of the first endpoint in pixels.
        start_col(int): Screen column of the first endpoint in pixels.
        end_row(int): Screen row of the last endpoint in pixels.
        end_col(int): Screen column of the last endpoint in pixels.
 OUTPUT: Nothing.
*/
void plot_line(UINT8 *base, int start_row, int start_col, int end_row, int end_col);

/*----- Function: plot_rectangle -----
 PURPOSE: Draw a filled black rectangle from its top-left pixel, using the
          specified height in rows and width in columns. Clip the rectangle to
          the screen.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        row(int): Screen row of the region's top-left pixel.
        col(int): Screen column of the region's top-left pixel.
        length(UINT16): Height of the rectangular region in pixel rows.
        width(UINT16): Width of the rectangular region in pixel columns.
 OUTPUT: Nothing.
*/
void plot_rectangle(UINT8 *base, int row, int col, UINT16 length, UINT16 width);

/*----- Function: plot_square -----
 PURPOSE: Draw a filled black square from its top-left pixel, clipped to the
          screen.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        row(int): Screen row of the region's top-left pixel.
        col(int): Screen column of the region's top-left pixel.
        side(UINT16): Length of each side of the square in pixels.
 OUTPUT: Nothing.
*/
void plot_square(UINT8 *base, int row, int col, UINT16 side);

/*----- Function: plot_triangle -----
 PURPOSE: Draw a filled black right-angled triangle from the pixel at its right
          angle, using the specified orientation and dimensions. Clip drawing
          to the screen and ignore zero sizes or invalid directions.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        row(int): Screen row in pixels of the triangle's right-angle vertex.
        col(int): Screen column in pixels of the triangle's right-angle vertex.
        triangle_base(UINT16): Length of the horizontal triangle base in pixel
        columns.
        height(UINT16): Height of the triangle in pixel rows.
        direction(UINT8): Position of the right-angle vertex relative to the
        triangle. Use 0 for top left, 1 for top right, 2 for bottom left or 3
        for bottom right.
 OUTPUT: Nothing.
*/
void plot_triangle(UINT8 *base, int row, int col, UINT16 triangle_base,
                   UINT16 height, UINT8 direction);

/*----- Function: plot_8bit_bitmap -----
 PURPOSE: Draw an 8-pixel-wide bitmap at its top-left pixel position for the
          specified height. Replace both black and white bitmap pixels and clip
          drawing to the screen.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        row(int): Screen row of the bitmap's top-left pixel.
        col(int): Screen column of the bitmap's top-left pixel.
        bitmap(const UINT8*): Address of the source bitmap. Each array element
        holds one row with the leftmost pixel in the most significant bit. The
        array contains at least height rows.
        height(UINT16): Height of the bitmap in pixel rows.
 OUTPUT: Nothing.
 ASSUMPTIONS: Source and destination pointers are valid. The bitmap is opaque
              rather than masked.
*/
void plot_8bit_bitmap(UINT8 *base, int row, int col, const UINT8 *bitmap, UINT16 height);

/*----- Function: plot_16bit_bitmap -----
 PURPOSE: Draw a 16-pixel-wide bitmap at its top-left pixel position for the
          specified height. Replace both black and white bitmap pixels and clip
          drawing to the screen.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        row(int): Screen row of the bitmap's top-left pixel.
        col(int): Screen column of the bitmap's top-left pixel.
        bitmap(const UINT16*): Address of the source bitmap. Each array element
        holds one row with the leftmost pixel in the most significant bit. The
        array contains at least height rows.
        height(UINT16): Height of the bitmap in pixel rows.
 OUTPUT: Nothing.
 ASSUMPTIONS: Source and destination pointers are valid. Source UINT16 elements
              are correctly aligned for the 68000. The bitmap is opaque rather
              than masked.
*/
void plot_16bit_bitmap(UINT8 *base, int row, int col, const UINT16 *bitmap, UINT16 height);

/*----- Function: plot_32bit_bitmap -----
 PURPOSE: Draw a 32-pixel-wide bitmap at its top-left pixel position for the
          specified height. Replace both black and white bitmap pixels and clip
          drawing to the screen.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        row(int): Screen row of the bitmap's top-left pixel.
        col(int): Screen column of the bitmap's top-left pixel.
        bitmap(const UINT32*): Address of the source bitmap. Each array element
        holds one row with the leftmost pixel in the most significant bit. The
        array contains at least height rows.
        height(UINT16): Height of the bitmap in pixel rows.
 OUTPUT: Nothing.
 ASSUMPTIONS: Source and destination pointers are valid. Source UINT32 elements
              are correctly aligned for the 68000. The bitmap is opaque rather
              than masked.
*/
void plot_32bit_bitmap(UINT8 *base, int row, int col, const UINT32 *bitmap, UINT16 height);

/*----- Function: plot_character -----
 PURPOSE: Draw one 8 by 16 character from the supplied font at its top-left
          pixel position, clipped to the screen.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        font(const UINT8*): Address of a readable 4096-byte font table
        containing 256 characters of 8 by 16 pixels in TOS row layout.
        row(int): Screen row of the character's top-left pixel.
        col(int): Screen column of the character's top-left pixel.
        ch(char): Character whose unsigned byte value selects a glyph from the
        font table.
 OUTPUT: Nothing.
 ASSUMPTIONS: Font and screen storage are valid. Font bytes use character + 256
              multiplied by glyph row as their index.
*/
void plot_character(UINT8 *base, const UINT8 *font, int row, int col, char ch);

/*----- Function: plot_string -----
 PURPOSE: Draw a null-terminated string as consecutive 8 by 16 characters from
          the supplied font, clipped to the screen.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        font(const UINT8*): Address of a readable 4096-byte font table
        containing 256 characters of 8 by 16 pixels in TOS row layout.
        row(int): Screen row of the first character's top-left pixel.
        col(int): Screen column of the first character's top-left pixel.
        text(const char*): Address of the null-terminated character string to
        draw.
 OUTPUT: Nothing.
 ASSUMPTIONS: Font and screen storage are valid and text is null-terminated.
              Characters advance horizontally by 8 pixels without line
              wrapping.
*/
void plot_string(UINT8 *base, const UINT8 *font, int row, int col, const char *text);

/* Bitmaps replace visible zero/one pixels and preserve surrounding pixels.
 * Byte-aligned 16/32-bit bitmaps use direct row copies when fully on screen
 * horizontally. Odd destinations use bytes to avoid 68000 alignment faults.
 * Glyphs use TOS layout: font[ASCII + 256 * glyph_row].
 * Lines include both endpoints. Triangles draw exactly height rows.
 * Callers provide valid source/destination storage, not NULL pointers.
 */
#endif
