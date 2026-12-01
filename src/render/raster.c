#include "raster.h"

typedef struct {
    long top, bottom, left, right;
} Bounds;

/*----- Function: clip_region -----

 PURPOSE: Clip a rectangular area before calculating any frame buffer addresses.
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
 OUTPUT: true if visible; first/last delimit the source rows to read.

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

 PURPOSE: Calculate a frame buffer byte offset.
 INPUT: Row and column: must already be on screen.
 OUTPUT: Byte offset from base; at most 31999.

*/
static int byte_offset(int row, int col)
{
    return (row << 6) + (row << 4) + (col >> 3);
}

/*----- Function: write_span -----

 PURPOSE: Set or clear a clipped horizontal span.
 INPUT: Base, row, left/right exclusive bounds, and set/clear flag.
 OUTPUT: None. Pixels outside the span are preserved.

*/
static void write_span(UINT8 *base, long row, long left, long right, bool set)
{
    int first, last, j;
    UINT8 mask;
    if (row < 0 || row >= SCREEN_HEIGHT || right <= 0 || left >= SCREEN_WIDTH)
        return;
    if (left < 0) left = 0;
    if (right > SCREEN_WIDTH) right = SCREEN_WIDTH;
    if (left >= right) return;
    first = (int)left >> 3;
    last = ((int)right - 1) >> 3;
    base += byte_offset((int)row, 0);
    for (j = first; j <= last; j++) {
        mask = 0xFF;
        if (j == first) mask &= (UINT8)(0xFFU >> ((int)left & 7));
        if (j == last) mask &= (UINT8)(0xFFU << (7 - (((int)right - 1) & 7)));
        if (set) base[j] |= mask;
        else base[j] &= (UINT8)~mask;
    }
}

/*----- Function: magnitude -----

 PURPOSE: Return the magnitude of a coordinate difference.
 INPUT: Value: signed difference, no larger than 65535 in magnitude.
 OUTPUT: Nonnegative magnitude, represented as long.

*/
static long magnitude(long value)
{
    return value < 0 ? -value : value;
}

/*----- Function: square_span -----

 PURPOSE: Find the visible-square interval on one flashlight mask row.
 INPUT: Scanline, square center/size, and interval output pointers.
 OUTPUT: Half-open interval, or an empty interval.

*/
static void square_span(long y, int row, int col, int size, long *l, long *r)
{
    long top, left;
    top = (long)row - size / 2;
    left = (long)col - size / 2;
    *l = *r = 0;
    if (size > 0 && y >= top && y < top + size) {
        *l = left;
        *r = left + size;
    }
}

/*----- Function: cone_span -----

 PURPOSE: Find the flashlight cone interval on one mask row.
 INPUT: Scanline, center, direction and interval output pointers.
 OUTPUT: Half-open interval; clipping happens when it is drawn.

*/
static void cone_span(long y, int row, int col, Direction dir, long *l, long *r)
{
    long distance;
    *l = *r = 0;
    distance = magnitude(y - row);
    if ((dir == NORTH && y <= row) || (dir == SOUTH && y >= row)) {
        *l = (long)col - distance;
        *r = (long)col + distance + 1;
    } else if (dir == EAST) {
        *l = (long)col + distance;
        *r = SCREEN_WIDTH;
    } else if (dir == WEST) {
        *l = 0;
        *r = (long)col - distance + 1;
    }
}

/*----- Function: clear_screen -----
 PURPOSE: Clears all 32000 bytes of the supplied frame buffer. No OS calls are used.

 INPUT: Address(UINT8*): to the start of the screen

 OUTPUT: None

*/
void clear_screen(UINT8 *base)
{
    int i;
    for (i = 0; i < BYTES_PER_SCREEN; i++) base[i] = 0;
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
    int byte1;
    int byte2;
    int bit1;
    int bit2;
    int i;
    int j; /* loop vars */
    UINT8 mask;

    if (!clip_region(&row, &col, &length, &width))
        return;


    if (length == 0 || width == 0)
    {
        return; /* if the size happens to be 0, don't make it do anything */
    }

    byte1 = col >> 3;
    byte2 = (col + width - 1) >> 3; /* first/last byte */

    bit1 = col & 7;
    bit2 = (col + width - 1) & 7; /* first/last bit */


    for (i = row; i < row + (int)length; i++) {
        for (j = byte1; j <= byte2; j++) {
            if (byte1 == byte2) {
                mask = (UINT8)((0xFF >> bit1) & (0xFF << (7 - bit2)));
                *(base + i * SCREEN_WIDTH_BYTES + j) &= (UINT8)~mask;
            } else if (j == byte1) {
                mask = (UINT8)(0xFF >> bit1);
                *(base + i * SCREEN_WIDTH_BYTES + j) &= (UINT8)~mask;
            } else if (j == byte2) {
                mask = (UINT8)(0xFF << (7 - bit2));
                *(base + i * SCREEN_WIDTH_BYTES + j) &= (UINT8)~mask;
            } else {
                *(base + i * SCREEN_WIDTH_BYTES + j) = 0;
            }

            /* essentially if it's an edge byte, do NOT wipe the whole thing. */
            /* accomplish this by cutting bits off a UINT8 then doing inverse of that */
        }
    }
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
    int byte1;
    int byte2; /* first/last byte */
    int bit1;
    int bit2; /* first/last bit */
    int j; /* loop vars */
    UINT8 mask;
    UINT16 rows = 1;

    if (!clip_region(&row, &col, &rows, &length))
        return;

    byte1 = col >> 3;
    byte2 = (col + length - 1) >> 3;
    bit1 = col & 7;
    bit2 = (col + length - 1) & 7;

    if (length == 0)
    {
        return; /* if the size happens to be 0, don't make it do anything */
    }

    /* it's basically the same as clear region, except that it will be doing it for one row. */

    for (j = byte1; j <= byte2; j++)
    {
        if (byte1 == byte2)
        {
            mask = (UINT8)((0xFF >> bit1) & (0xFF << (7 - bit2)));
            *(base + row *SCREEN_WIDTH_BYTES + j) |= (UINT8)mask;
        }
        else if (j == byte1)
        {
            mask = (UINT8)(0xFF >> bit1);
            *(base + row * SCREEN_WIDTH_BYTES + j) |= (UINT8)mask;
        }
        else if (j == byte2)
        {
            mask = (UINT8)(0xFF << (7 - bit2));
            *(base + row * SCREEN_WIDTH_BYTES + j) |= (UINT8)mask;
        }
        else
        {
            *(base + row * SCREEN_WIDTH_BYTES + j) = -1; /* -1 is the equivalent of 0xFF for however large the data size is. */
        }

        /* essentially if it's an edge byte, do NOT wipe the whole thing. */
        /* accomplish this by cutting bits off a UINT8 */
    }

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
    int byte1;
    int byte2; /* first/last byte */
    int bit1;
    int bit2; /* first/last bit */
    int j;    /* loop vars */
    UINT8 mask;
    UINT16 rows = 1;

    if (!clip_region(&row, &col, &rows, &length))
        return;

    byte1 = col >> 3;
    byte2 = (col + length - 1) >> 3;
    bit1 = col & 7;
    bit2 = (col + length - 1) & 7;

    if (length == 0)
    {
        return; /* if the size happens to be 0, don't make it do anything */
    }

    /* it's basically the same as clear region, except that it will be doing it for one row. */

    for (j = byte1; j <= byte2; j++)
    {
        if (byte1 == byte2)
        {
            mask = (UINT8)((0xFF >> bit1) & (0xFF << (7 - bit2)));
            *(base + row * SCREEN_WIDTH_BYTES + j) &= ~(UINT8)mask;
        }
        else if (j == byte1)
        {
            mask = (UINT8)(0xFF >> bit1);
            *(base + row * SCREEN_WIDTH_BYTES + j) &= ~(UINT8)mask;
        }
        else if (j == byte2)
        {
            mask = (UINT8)(0xFF << (7 - bit2));
            *(base + row * SCREEN_WIDTH_BYTES + j) &= ~(UINT8)mask;
        }
        else
        {
            *(base + row * SCREEN_WIDTH_BYTES + j) = 0; /* -1 is the equivalent of 0xFF for however large the data size is. */
        }

        /* essentially if it's an edge byte, do NOT wipe the whole thing. */
        /* accomplish this by cutting bits off a UINT8 */
    }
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

    int byte1;
    int byte2;
    int bit1;
    int bit2;
    UINT8 mask;
    int i;
    int j; /* loop vars */

    if (!clip_region(&row, &col, &length, &width))
        return;

    if (length == 0 || width == 0) {
        return; /* if the size happens to be 0, don't make it do anything */
    }

    byte1 = col >> 3;
    byte2 = (col + width - 1) >> 3; /* first/last byte */

    bit1 = col & 7;
    bit2 = (col + width - 1) & 7; /* first/last bit */

    for (i = row; i < row + (int)length; i++)
    {
        for (j = byte1; j <= byte2; j++)
        {
            if (byte1 == byte2)
            {
                mask = (UINT8)((0xFF >> bit1) & (0xFF << (7 - bit2)));
                *(base + i * SCREEN_WIDTH_BYTES + j) |= (UINT8)mask;
            }
            else if (j == byte1)
            {
                mask = (UINT8)(0xFF >> bit1);
                *(base + i * SCREEN_WIDTH_BYTES + j) |= (UINT8)mask;
            }
            else if (j == byte2)
            {
                mask = (UINT8)(0xFF << (7 - bit2));
                *(base + i * SCREEN_WIDTH_BYTES + j) |= (UINT8)mask;
            }
            else
            {
                *(base + i * SCREEN_WIDTH_BYTES + j) = -1;
            }

            /* essentially if it's an edge byte, do NOT wipe the whole thing. */
            /* accomplish this by cutting bits off a UINT8 then doing inverse of that */
        }
    }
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


 OUTPUT: None. Dimensions count pixels; zero sizes and invalid directions do nothing.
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

/*----- Function: plot_16bit_bitmap -----

 PURPOSE: Plots a bitmap to the screen given by the top left pixel of the bitmap and the height of bitmap.

 INPUT: Address(UINT8*): to the start of the screen
        Position(row,col): the coordinates of the top left pixel of the bitmap
        Height: the length (number of rows) of the height in pixels of the bitmap

 OUTPUT: None
*/
void plot_16bit_bitmap(UINT8 *base, int row, int col, const UINT16 *bitmap, UINT16 height)
{
    long i;
    long first;
    long last;
    UINT16 pixels;
    UINT8 part1;
    UINT8 part2;


    if (!clip_bitmap_rows(row, col, 16, height, &first, &last))
        return;

    for (i = first; i < last; i++) {
        pixels = bitmap[(UINT16)i];
        part1 = (UINT8)(pixels >> 8);
        part2 = (UINT8)pixels; /* hopefully truncate the first 8 bits */

        plot_8bit_bitmap(base, (int)((long)row + i), col, &part1, 1);
        plot_8bit_bitmap(base, (int)((long)row + i), col + 8, &part2, 1);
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
    long i;
    long first;
    long last;
    UINT32 pixels;
    UINT16 part1;
    UINT16 part2;

    if (!clip_bitmap_rows(row, col, 32, height, &first, &last))
        return;

    for (i = first; i < last; i++)
    {
        pixels = bitmap[(UINT16)i];
        part1 = (UINT16)(pixels >> 16);
        part2 = (UINT16)pixels; /* hopefully truncate the first 16 bits */

        plot_16bit_bitmap(base, (int)((long)row + i), col, &part1, 1);
        plot_16bit_bitmap(base, (int)((long)row + i), col + 16, &part2, 1);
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

/*----- Function: draw_flashlight -----

 PURPOSE: Covers the entire screen, then erases a small square around the center location, and a triangle.

 INPUT: Address(UINT8*): to the start of the screen
        Position(row,col): the coordinates of the effect center
        Square Size: the size of the square that directly surrounds the player.
        Direction: a direction enum defined within globals.
        Do Triangle: a boolean for whether the triangle will render, or just the square

 OUTPUT: None
*/
void draw_flashlight(UINT8 *base, int row, int col, int square_size,
                     Direction look_dir, bool do_triangle)
{
    int y;
    long left, right, cone_left, cone_right;
    plot_rectangle(base, 0, 0, SCREEN_HEIGHT, SCREEN_WIDTH);
    for (y = 0; y < SCREEN_HEIGHT; y++) {
        square_span(y, row, col, square_size, &left, &right);
        if (left < right) write_span(base, y, left, right, false);
        if (do_triangle) {
            cone_span(y, row, col, look_dir, &cone_left, &cone_right);
            write_span(base, y, cone_left, cone_right, false);
        }
    }
}
