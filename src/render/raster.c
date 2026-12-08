#include "raster.h"

typedef struct {
    long top, bottom, left, right;
} Bounds;

/*----- Function: clip_region -----
 PURPOSE: Intersect a rectangular pixel region with the screen and store the
          visible position and dimensions through the supplied pointers.
 INPUT: row(int*): Address of the top screen row in pixels. Receives the
        clipped top row on success.
        col(int*): Address of the left screen column in pixels. Receives the
        clipped left column on success.
        length(UINT16*): Address of the height in pixel rows. Receives the
        clipped height on success.
        width(UINT16*): Address of the width in pixel columns. Receives the
        clipped width on success.
 OUTPUT: bool: true if a nonempty visible rectangle was stored, otherwise false
         with the supplied values unchanged.
 ASSUMPTIONS: All pointers address valid writable values.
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
 PURPOSE: Calculate the visible source-row range of a bitmap without moving its
          original destination position.
 INPUT: row(int): Screen row of the bitmap's top-left pixel.
        col(int): Screen column of the bitmap's top-left pixel.
        width(int): Width of the source bitmap in pixel columns.
        height(UINT16): Height of the bitmap in pixel rows.
        first(long*): Address receiving the first visible source-row index,
        included in the range.
        last(long*): Address receiving the source-row index just after the
        visible range.
 OUTPUT: bool: true if at least one source row can be drawn on screen,
         otherwise false.
 ASSUMPTIONS: first and last address writable longs. The returned indices
              describe a usable range only when the return value is true.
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
 PURPOSE: Intersect half-open drawing bounds with the screen bounds in place.
 INPUT: b(Bounds*): Address of pixel bounds to clip in place. Top and left are
        included, while bottom and right are excluded.
 OUTPUT: bool: true if the clipped bounds contain a nonempty area, otherwise
         false.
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
 PURPOSE: Calculate the screen byte containing an already validated pixel
          position.
 INPUT: row(int): Screen row of the drawing position in pixels, measured
        downward from the top edge.
        col(int): Screen column of the drawing position in pixels, measured
        rightward from the left edge.
 OUTPUT: int: Byte offset from the screen base, from 0 through 31999.
 ASSUMPTIONS: The row is from 0 through 399 and the column is from 0 through
              639.
*/
static int byte_offset(int row, int col)
{
    return (row << 6) + (row << 4) + (col >> 3);
}

/*----- Function: fill_bytes -----
 PURPOSE: Fill a consecutive byte range with black or white pixels, using
          aligned longword writes where possible.
 INPUT: base(UINT8*): Address of the first writable destination byte in the
        range.
        count(UINT16): Number of consecutive bytes to fill.
        set(bool): true to set selected pixels to black, or false to clear them
        to white.
 OUTPUT: Nothing.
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
 PURPOSE: Fill a clipped rectangular group of screen bytes while preserving
          unselected pixels in the first and last bytes of each row.
 INPUT: base(UINT8*): Address of the first affected byte in the first screen
        row.
        rows(UINT16): Positive number of screen rows to fill.
        bytes(UINT16): Number of consecutive destination bytes affected in each
        screen row.
        first(UINT8): Bit mask selecting affected pixels in the first byte of
        each row.
        last(UINT8): Bit mask selecting affected pixels in the last byte of
        each row.
        set(bool): true to set selected pixels to black, or false to clear them
        to white.
 OUTPUT: Nothing.
 ASSUMPTIONS: The byte range is already clipped to the screen. rows and bytes
              are positive.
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
 PURPOSE: Fill a rectangular pixel region in black or white after clipping it
          to the screen.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        row(int): Screen row of the region's top-left pixel.
        col(int): Screen column of the region's top-left pixel.
        length(UINT16): Height of the rectangular region in pixel rows.
        width(UINT16): Width of the rectangular region in pixel columns.
        set(bool): true to set selected pixels to black, or false to clear them
        to white.
 OUTPUT: Nothing.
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
    mask1 = (UINT8)(0xFF >> (col & 7));
    mask2 = (UINT8)(0xFF << (7-((col+width-1) & 7)));
    fill_rows(base,length,(UINT16)(last-first+1),mask1,mask2,set);
}

/*----- Function: write_span -----
 PURPOSE: Set a horizontal pixel span to black or white after clipping its row
          and column bounds to the screen.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
        row(long): Screen row of the span in pixels.
        left(long): First pixel column of the span, included in the range.
        right(long): Pixel column just after the end of the span, excluded from
        the range.
        set(bool): true to set selected pixels to black, or false to clear them
        to white.
 OUTPUT: Nothing.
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
 PURPOSE: Calculate the nonnegative magnitude of a signed long value.
 INPUT: value(long): Signed difference whose magnitude fits in a long. Current
        callers pass values from -65535 through 65535.
 OUTPUT: long: Nonnegative magnitude of value.
*/
static long magnitude(long value)
{
    return value < 0 ? -value : value;
}

/*----- Function: clear_screen -----
 PURPOSE: Clear all 32000 bytes of the supplied monochrome screen buffer to
          white.
 INPUT: base(UINT8*): Address of the start of a writable 32000-byte, 640 by 400
        monochrome screen buffer.
 OUTPUT: Nothing.
 ASSUMPTIONS: The buffer contains at least 32000 writable bytes. A set bit
              represents black and a cleared bit represents white.
*/
void clear_screen(UINT8 *base)
{
    fill_bytes(base,BYTES_PER_SCREEN,false);
}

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
void clear_region(UINT8 *base, int row, int col, UINT16 length, UINT16 width)
{
    fill_region(base,row,col,length,width,false);
}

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
void plot_pixel(UINT8 *base, int row, int col)
{
    if (col >= 0 && col < SCREEN_WIDTH && row >= 0 && row < SCREEN_HEIGHT) {
        *(base + row * SCREEN_WIDTH_BYTES + (col >> 3)) |= 1 << (7 - (col & 7));
    /* this code is from an earlier tutorial or lecture */
    }
}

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
void plot_horizontal_line(UINT8 *base, int row, int col, UINT16 length)
{
    fill_region(base,row,col,1,length,true);
}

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
void clear_horizontal_line(UINT8 *base, int row, int col, UINT16 length)
{
    fill_region(base,row,col,1,length,false);
}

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
void plot_rectangle(UINT8 *base, int row, int col, UINT16 length, UINT16 width)
{
    fill_region(base,row,col,length,width,true);
}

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
void plot_square(UINT8 *base, int row, int col, UINT16 side)
{
    plot_rectangle(base, row, col, side, side);
}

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
        numerator = (UINT32)(direction < 2 ? height - 1 - i : i);
        numerator *= (UINT32)(triangle_base - 1);
        width = height == 1 ? triangle_base : 1 + numerator / (height - 1);
        left = (direction & 1) ? (long)col - width + 1 : (long)col;
        write_span(base, y + i, left, left + width, true);
    }
}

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
            mask = (UINT8)(0xFF << -col);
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
 PURPOSE: Copy byte-aligned 16-pixel bitmap rows directly into consecutive
          screen rows.
 INPUT: base(UINT8*): Address of the first destination byte on the first screen
        row.
        bitmap(const UINT16*): Address of the first source row to copy. The
        array contains at least rows elements.
        rows(UINT16): Number of source rows to copy or fill.
 OUTPUT: Nothing.
 ASSUMPTIONS: Both pointers address valid storage for all rows. The destination
              is byte-aligned and the bitmap is fully visible horizontally and
              vertically.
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
 PURPOSE: Copy byte-aligned 32-pixel bitmap rows directly into consecutive
          screen rows.
 INPUT: base(UINT8*): Address of the first destination byte on the first screen
        row.
        bitmap(const UINT32*): Address of the first source row to copy. The
        array contains at least rows elements.
        rows(UINT16): Number of source rows to copy or fill.
 OUTPUT: Nothing.
 ASSUMPTIONS: Both pointers address valid storage for all rows. The destination
              is byte-aligned and the bitmap is fully visible horizontally and
              vertically.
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
