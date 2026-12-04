#include "raster.h"

typedef struct {
    long top, bottom, left, right;
} Bounds;

/*----- Function: clip_region -----

 PURPOSE: Clip a rectangar area before calcating any frame buffer addresses.
 INPUT: Position and dimensions: updated in place to the visible intersection.
 OUTPUT: true if a nonempty area remains, otherwise false.

*/
static bool clip_region(int *row, int *col, UINT16 *length, UINT16 *width)
{
    long top, bottom, left, right;

    top = *row;
    left = *col;
    bottom = top + *length;
    right = left + *width;
    if (top < 0) top = 0;
    if (left < 0) left = 0;
    if (bottom > SCREEN_HEIGHT) bottom = SCREEN_HEIGHT;
    if (right > SCREEN_WIDTH) right = SCREEN_WIDTH;
    if (top >= bottom || left >= right) return false;
    *row = (int)top;
    *col = (int)left;
    *length = (UINT16)(bottom - top);
    *width = (UINT16)(right - left);
    return true;
}

/*----- Function: clip_bitmap_rows -----

 PURPOSE: Find visible source rows without changing the source bitmap's origin.
 INPUT: Destination coordinates, bitmap width and height, output row pointers.
 OUTPUT: true if visible.

*/
static bool clip_bitmap_rows(int row, int col, int width, UINT16 height,
                             long *first, long *last)
{
    if ((long)col + width <= 0 || col >= SCREEN_WIDTH) return false;
    *first = row < 0 ? -(long)row : 0;
    *last = height;
    if ((long)row + *last > SCREEN_HEIGHT) *last = SCREEN_HEIGHT - (long)row;
    return *first < *last;
}

/*----- Function: clip_bounds -----

 PURPOSE: Clip half-open drawing bounds.
 INPUT: Bounds pointer: updated to the screen intersection.
 OUTPUT: true if a visible area remains.

*/
static bool clip_bounds(Bounds *b)
{
    if (b->top < 0) b->top = 0;
    if (b->left < 0) b->left = 0;
    if (b->bottom > SCREEN_HEIGHT) b->bottom = SCREEN_HEIGHT;
    if (b->right > SCREEN_WIDTH) b->right = SCREEN_WIDTH;
    return b->top < b->bottom && b->left < b->right;
}

/*----- Function: byte_offset -----

 PURPOSE: Calcate a frame buffer byte offset.
 INPUT: Row and column, which must already be on screen.
 OUTPUT: Byte offset from base must be less than 32000.

*/
static int byte_offset(int row, int col)
{
    return (row << 6) + (row << 4) + (col >> 3);
}

/*----- Function: fill_bytes -----

 PURPOSE: Fill complete bytes longs.
 INPUT: Destination, byte count and set/clear flag.
 OUTPUT: Black or white bytes. An odd starting byte is handled separately.

*/
static void fill_bytes(UINT8 *base, UINT16 count, bool set)
{
    UINT32 *words;
    UINT32 pixels;
    if (count == 0) return;
    pixels = set ? 0xFFFFFFFF : 0;
    if (count != 0 && ((unsigned long)base & 1)) {
        *base++ = (UINT8)pixels;
        count--;
    }
    words = (UINT32 *)base;
    while (count >= 16) {
        *words++ = pixels;
        *words++ = pixels;
        *words++ = pixels;
        *words++ = pixels;
        count -= 16;
    }
    while (count >= 4) {
        *words++ = pixels;
        count -= 4;
    }
    base = (UINT8 *)words;
    while (count != 0) {
        *base++ = (UINT8)pixels;
        count--;
    }
}

/*----- Function: fill_rows -----

 PURPOSE: Fill clipped rows without testing every interior byte for edges.
 INPUT: First destination byte, row count, byte width, edge masks and colour.
 OUTPUT: Interior bytes replaced. neighbouring pixels in edge bytes are preserved.

*/
static void fill_rows(UINT8 *base, UINT16 rows, UINT16 bytes,
                      UINT8 first, UINT8 last, bool set)
{
    if (bytes == 1) {
        first &= last;
        do {
            if (set) *base |= first;
            else *base &= (UINT8)~first;
            base += SCREEN_WIDTH_BYTES;
        } while (--rows != 0);
    } else if (first == 0xFF && last == 0xFF) {
        do {
            fill_bytes(base,bytes,set);
            base += SCREEN_WIDTH_BYTES;
        } while (--rows != 0);
    } else {
        do {
            if (set) {
                base[0] |= first;
                base[bytes-1] |= last;
            } else {
                base[0] &= (UINT8)~first;
                base[bytes-1] &= (UINT8)~last;
            }
            fill_bytes(base+1,(UINT16)(bytes-2),set);
            base += SCREEN_WIDTH_BYTES;
        } while (--rows != 0);
    }
}

/*----- Function: fill_region -----

 PURPOSE: Clip once and prepare masks shared by all rows of a filled region.
 INPUT: Screen base, top left, dimensions and set/clear flag.
 OUTPUT: Filled rectangle.

*/
static void fill_region(UINT8 *base, int row, int col, UINT16 length,
                        UINT16 width, bool set)
{
    int first, last;
    UINT8 mask1, mask2;
    if (!clip_region(&row,&col,&length,&width)) return;
    base += byte_offset(row,col);
    if (col == 0 && width == SCREEN_WIDTH) {
        fill_bytes(base,(UINT16)(length*SCREEN_WIDTH_BYTES),set);
        return;
    }
    first = col >> 3;
    last = (col+width-1) >> 3;
    mask1 = (UINT8)(0xFFU >> (col & 7));
    mask2 = (UINT8)(0xFFU << (7-((col+width-1) & 7)));
    fill_rows(base,length,(UINT16)(last-first+1),mask1,mask2,set);
}

/*----- Function: write_span -----

 PURPOSE: Set or clear a clipped horizontal span.
 INPUT: Base, row, left/right exclusive bounds, and set/clear flag.
 OUTPUT: None.

*/
static void write_span(UINT8 *base, long row, long left, long right, bool set)
{
    if (row < 0 || row >= SCREEN_HEIGHT || right <= 0 || left >= SCREEN_WIDTH)
        return;
    if (left < 0) left = 0;
    if (right > SCREEN_WIDTH) right = SCREEN_WIDTH;
    if (left >= right) return;
    fill_region(base,(int)row,(int)left,1,(UINT16)(right-left),set);
}

/*----- Function: magnitude -----

 PURPOSE: It's just abs()
 INPUT: Value: signed difference, no larger than +-65535.
 OUTPUT: Non-negative long magnitude.

*/
static long magnitude(long value)
{
    return value < 0 ? -value : value;
}

/*----- Function: clear_screen -----
 PURPOSE: Clears all 32000 bytes of the supplied frame buffer. No OS calls are used.

 INPUT: Address(UINT8*): to the start of the screen

 OUTPUT: None

*/
void clear_screen(UINT8 *base)
{
    fill_bytes(base,BYTES_PER_SCREEN,false);
}

/*----- Function: clear_region -----

 PURPOSE: Clear a region of the screen. The section is specified by the coordinates of the top left corner, and the height and width of the region.

 INPUT: Address(UINT8*): to the start of the screen
        Position(row,col): the coordinates of the top left pixel of the region
        Length: the length (number of rows) in pixels of the region
        Width: the width (number of columns) in pixels of the region

 OUTPUT: None

*/
void clear_region(UINT8 *base, int row, int col, UINT16 length, UINT16 width)
{
    fill_region(base,row,col,length,width,false);
}

/*----- Function: plot_pixel -----

 PURPOSE: Plots a single pixel on the screen.

 INPUT: Address(UINT8*): to the start of the screen
        Position(row,col): the location of the pixel to plot

 OUTPUT: None

*/
void plot_pixel(UINT8 *base, int row, int col)
{
    if (col >= 0 && col < SCREEN_WIDTH && row >= 0 && row < SCREEN_HEIGHT) {
        *(base + row * SCREEN_WIDTH_BYTES + (col >> 3)) |= 1 << (7 - (col & 7));
    /* this code is from an earlier tutorial or lecture */
    }
}

/*----- Function: plot_horizontal_line -----

 PURPOSE: Plot a horizontal line on the screen. The horizontal line is specified by the leftmost pixel of the line and the length of the line.

 INPUT: Address(UINT8*): to the start of the screen
        Position(row,col): the coordinates of the leftmost pixel of the horizontal line
        Length: the length in pixels of the line

 OUTPUT: None
*/
void plot_horizontal_line(UINT8 *base, int row, int col, UINT16 length)
{
    fill_region(base,row,col,1,length,true);
}

/*----- Function: clear_horizontal_line -----

 PURPOSE: The opposite of plot_horizontal_line. The horizontal line is specified by the leftmost pixel of the line and the length of the line.

 INPUT: Address(UINT8*): to the start of the screen
        Position(row,col): the coordinates of the leftmost pixel of the horizontal line
        Length: the length in pixels of the line

 OUTPUT: None
*/
void clear_horizontal_line(UINT8 *base, int row, int col, UINT16 length)
{
    fill_region(base,row,col,1,length,false);
}

/*----- Function: plot_vertical_line -----

     PURPOSE: Plot a vertical line on the screen. The vertical line is specified by the topmost pixel of the line and the length of the line.

     INPUT: Address(UINT8*): to the start of the screen
            Position(row,col): the coordinates of the topmost pixel of the vertical line
            Length: the length in pixels of the line

     OUTPUT: None
    */
void plot_vertical_line(UINT8 *base, int row, int col, UINT16 length)
{
    int i;
    UINT16 width = 1;

    if (!clip_region(&row, &col, &length, &width))
        return;

    for (i = 0; i < (int)length; i++) {
        plot_pixel(base, row + i, col);
    }
}

/*----- Function: plot_line -----

 PURPOSE: Plots a line on the screen between the two given points.

 INPUT: Address(UINT8*): to the start of the screen
        Position(start_row,start_col): the coordinates of the start of the line
        Position(end_row,end_col): the coordinates of the end of the line

 OUTPUT: None
*/
void plot_line(UINT8 *base, int start_row, int start_col, int end_row, int end_col)
{
    long x, y, dx, dy, error, twice;
    int sx, sy;
    if ((start_row < 0 && end_row < 0) || (start_row >= SCREEN_HEIGHT && end_row >= SCREEN_HEIGHT)
        || (start_col < 0 && end_col < 0) || (start_col >= SCREEN_WIDTH && end_col >= SCREEN_WIDTH))
        return;
    x = start_col;
    y = start_row;
    dx = magnitude((long)end_col - start_col);
    dy = magnitude((long)end_row - start_row);
    sx = start_col < end_col ? 1 : -1;
    sy = start_row < end_row ? 1 : -1;
    error = dx - dy;
    for (;;) {
        if (x >= 0 && x < SCREEN_WIDTH && y >= 0 && y < SCREEN_HEIGHT)
            plot_pixel(base, (int)y, (int)x);
        if (x == end_col && y == end_row) break;
        twice = error + error;
        if (twice > -dy) { error -= dy; x += sx; }
        if (twice < dx) { error += dx; y += sy; }
    }
}

/*----- Function: plot_rectangle -----

 PURPOSE: Plots a rectangle on the screen given by the top left pixel, and the length and width of the rectangle.

 INPUT: Address(UINT8*): to the start of the screen
        Position(row,col): the coordinates of the top left pixel of the rectangle
        Length: the length (number of rows) in pixels of the rectangle
        Width: the width (number of columns) in pixels of the rectangle

 OUTPUT: None
*/
void plot_rectangle(UINT8 *base, int row, int col, UINT16 length, UINT16 width)
{
    fill_region(base,row,col,length,width,true);
}

/*----- Function: plot_square -----

 PURPOSE: Plots a square on the screen given by the top left pixel, and the length of the sides of the square.

 INPUT: Address(UINT8*): to the start of the screen
        Position(row,col): the coordinates of the top left pixel of the square
        Side: the length of each side, in pixels, of the square

 OUTPUT: None
*/
void plot_square(UINT8 *base, int row, int col, UINT16 side)
{
    plot_rectangle(base, row, col, side, side);
}

/*----- Function: plot_triangle -----

 PURPOSE: Plots a triangle on the screen given by the coordinate of the 90° angle, the length of the base, the length of the height, and the direction of the triangle.

 INPUT: Address(UINT8*): to the start of the screen
        Position(row,col): the coordinates of the pixel of the 90° angle of the triangle
        Base: the length (number of columns) of the base in pixels of the triangle
        Height: the length (number of rows) of the height in pixels of the triangle
        Direction: Describes where the coordinate is relative to the rest of the triangle
              0 - Coordinate is the top left point of the triangle
              1 - Coordinate is the top right point of the triangle
              2 - Coordinate is the bottom left point of the triangle
              3 - Coordinate is the bottom right point of the triangle


 OUTPUT: None. Zero sizes and invalid directions do nothing.
*/
void plot_triangle(UINT8 *base, int row, int col, UINT16 triangle_base,
                   UINT16 height, UINT8 direction)
{
    Bounds b;
    long y, i, width, left;
    UINT32 numerator;
    if (height == 0 || triangle_base == 0 || direction > 3) return;
    b.top = direction < 2 ? (long)row : (long)row - height + 1;
    b.bottom = b.top + height;
    b.left = (direction & 1) ? (long)col - triangle_base + 1 : (long)col;
    b.right = b.left + triangle_base;
    y = b.top;
    if (!clip_bounds(&b)) return;
    for (i = b.top - y; i < b.bottom - y; i++) {
        numerator = (UINT32)(direction < 2 ? height - 1L - i : i);
        numerator *= (UINT32)(triangle_base - 1U);
        width = height == 1 ? triangle_base : 1L + numerator / (height - 1U);
        left = (direction & 1) ? (long)col - width + 1 : (long)col;
        write_span(base, y + i, left, left + width, true);
    }
}

/*----- Function: plot_8bit_bitmap -----

 PURPOSE: Plots a bitmap to the screen given by the top left pixel of the bitmap and the height of bitmap.

 INPUT: Address(UINT8*): to the start of the screen
        Position(row,col): the coordinates of the top left pixel of the bitmap
        Height: the length (number of rows) of the height in pixels of the bitmap

 OUTPUT: None
*/
void plot_8bit_bitmap(UINT8 *base, int row, int col, const UINT8 *bitmap, UINT16 height)
{

    int byte1;
    int bit1;
    long i;
    long first;
    long last;
    UINT8 mask;
    UINT8 *dest;
    UINT8 pixels;
    UINT8 mask1;
    UINT8 mask2; /* left/right mask */

    if (!clip_bitmap_rows(row, col, 8, height, &first, &last))
        return;

    byte1 = col < 0 ? 0 : col >> 3;
    bit1 = col < 0 ? 0 : col & 7;

    if (height == 0) {
        return; /* if the size happens to be 0, don't make it do anything */
    }

    for (i = first; i < last; i++) {
        dest = base + (int)((long)row + i) * SCREEN_WIDTH_BYTES + byte1;
        pixels = bitmap[(UINT16)i];

        if (col < 0) {
            /* Only the rightmost source pixels remain visible. */
            mask = (UINT8)(0xFFU << -col);
            *dest = (UINT8)((*dest & (UINT8)~mask) | (pixels << -col));
        } else if (bit1 == 0) {
            *dest = pixels;
        } else {
            mask1 = (UINT8)(0xFF >> bit1);
            mask2 = (UINT8)(0xFF << (8 - bit1));

            *dest = (UINT8)((*dest & (UINT8)~mask1) | (pixels >> bit1));

            if (byte1 + 1 < SCREEN_WIDTH_BYTES)
                *(dest + 1) = (UINT8)((*(dest + 1) & (UINT8)~mask2) | (pixels << (8 - bit1)));
        }
    }
}

/*----- Function: copy_bitmap16 -----

 PURPOSE: In the case the bitmap is byte-aligned, it just copies the data directly.
 INPUT: Visible destination, source rows and row count.
 OUTPUT: A 16 bit sprite that is byte-aligned. If it's not byte-aligned, it splits into bytes.

*/
static void copy_bitmap16(UINT8 *base, const UINT16 *bitmap, UINT16 rows)
{
    UINT16 pixels;
    if (((unsigned long)base & 1) == 0) {
        do {
            *(UINT16 *)base = *bitmap++;
            base += SCREEN_WIDTH_BYTES;
        } while (--rows != 0);
    } else {
        do {
            pixels = *bitmap++;
            base[0] = (UINT8)(pixels >> 8);
            base[1] = (UINT8)pixels;
            base += SCREEN_WIDTH_BYTES;
        } while (--rows != 0);
    }
}

/*----- Function: copy_bitmap32 -----

 PURPOSE: Copy byte-aligned 32 bit rows directly.
 INPUT: Visible destination, source rows and row count.
 OUTPUT:  16 bit sprite that is byte-aligned. If it's not byte-aligned, it splits into bytes.

*/
static void copy_bitmap32(UINT8 *base, const UINT32 *bitmap, UINT16 rows)
{
    UINT32 pixels;
    if (((unsigned long)base & 1) == 0) {
        do {
            *(UINT32 *)base = *bitmap++;
            base += SCREEN_WIDTH_BYTES;
        } while (--rows != 0);
    } else {
        do {
            pixels = *bitmap++;
            base[0] = (UINT8)(pixels >> 24);
            base[1] = (UINT8)(pixels >> 16);
            base[2] = (UINT8)(pixels >> 8);
            base[3] = (UINT8)pixels;
            base += SCREEN_WIDTH_BYTES;
        } while (--rows != 0);
    }
}

/*----- Function: plot_16bit_bitmap -----

 PURPOSE: Plots a bitmap to the screen given by the top left pixel of the bitmap and the height of bitmap.

 INPUT: Address(UINT8*): to the start of the screen
        Position(row,col): the coordinates of the top left pixel of the bitmap
        Height: the length (number of rows) of the height in pixels of the bitmap

 OUTPUT: None
*/
void plot_16bit_bitmap(UINT8 *base, int row, int col, const UINT16 *bitmap, UINT16 height)
{
    long i, first, last;
    UINT16 pixels;
    UINT8 part1, part2;

    if (!clip_bitmap_rows(row,col,16,height,&first,&last)) return;
    if (col >= 0 && col <= SCREEN_WIDTH-16 && (col & 7) == 0) {
        copy_bitmap16(base+byte_offset((int)((long)row+first),col),
                      bitmap+(UINT16)first,(UINT16)(last-first));
        return;
    }
    for (i = first; i < last; i++) {
        pixels = bitmap[(UINT16)i];
        part1 = (UINT8)(pixels >> 8);
        part2 = (UINT8)pixels;
        plot_8bit_bitmap(base,(int)((long)row+i),col,&part1,1);
        plot_8bit_bitmap(base,(int)((long)row+i),col+8,&part2,1);
    }
}

/*----- Function: plot_32bit_bitmap -----

 PURPOSE: Plots a bitmap to the screen given by the top left pixel of the bitmap and the height of bitmap.

 INPUT: Address(UINT8*): to the start of the screen
        Position(row,col): the coordinates of the top left pixel of the bitmap
        Height: the length (number of rows) of the height in pixels of the bitmap

 OUTPUT: None
*/
void plot_32bit_bitmap(UINT8 *base, int row, int col, const UINT32 *bitmap, UINT16 height)
{
    long i, first, last;
    UINT32 pixels;
    UINT8 part1, part2, part3, part4;

    if (!clip_bitmap_rows(row,col,32,height,&first,&last)) return;
    if (col >= 0 && col <= SCREEN_WIDTH-32 && (col & 7) == 0) {
        copy_bitmap32(base+byte_offset((int)((long)row+first),col),
                      bitmap+(UINT16)first,(UINT16)(last-first));
        return;
    }
    for (i = first; i < last; i++) {
        pixels = bitmap[(UINT16)i];
        part1 = (UINT8)(pixels >> 24);
        part2 = (UINT8)(pixels >> 16);
        part3 = (UINT8)(pixels >> 8);
        part4 = (UINT8)pixels;
        plot_8bit_bitmap(base,(int)((long)row+i),col,&part1,1);
        plot_8bit_bitmap(base,(int)((long)row+i),col+8,&part2,1);
        plot_8bit_bitmap(base,(int)((long)row+i),col+16,&part3,1);
        plot_8bit_bitmap(base,(int)((long)row+i),col+24,&part4,1);
    }
}

/*----- Function: plot_character -----

 PURPOSE: Plots a single character, as a bitmap from a font table, to the screen.

 INPUT: Address(UINT8*): to the start of the screen
        Address(UINT8*): to a 4096-byte TOS font map (ASCII + row * 256)
        Position(row,col): the coordinates of the top left pixel of the character
        ch(char): the character to be written to the screen

 OUTPUT: None
*/
void plot_character(UINT8 *base, const UINT8 *font, int row, int col, char ch)
{
    long i;
    long first;
    long last;
    const UINT8 *glyph;

    if (!clip_bitmap_rows(row, col, 8, 16, &first, &last))
        return;

    glyph = font + (UINT8)ch;
    for (i = first; i < last; i++) {
        plot_8bit_bitmap(base, (int)((long)row + i), col,
                         glyph + ((int)i << 8), 1);
    }
}

/*----- Function: plot_string -----

 PURPOSE: Plots a string, as a sequence of bitmaps from a font table, to the screen.

 INPUT: Address(UINT8*): to the start of the screen
        Address(UINT8*): to a font map
        Position(row,col): the coordinates of the top left pixel of the string
        ch(c-string): the string to be written to the screen

 OUTPUT: None
*/
void plot_string(UINT8 *base, const UINT8 *font, int row, int col, const char *text)
{
    long x;
    if (row >= SCREEN_HEIGHT || (long)row + 16 <= 0) return;
    x = col;
    while (*text != '\0' && x < SCREEN_WIDTH) {
        if (x > -8) plot_character(base, font, row, (int)x, *text);
        x += 8;
        text++;
    }
}
