#include "common.h"
#include "../render/raster.h"
#include <linea.h>
#include <osbind.h>

static const UINT8 bitmap8[8] = {
    0x81,
    0x42,
    0x24,
    0x18,
    0xFF,
    0,
    0xA5,
    0x5A
};

static const UINT16 bitmap16[8] = {
    0x8001,
    0x4002,
    0x2400,
    0x0018,
    0xFFFF,
    0,
    0xA55A,
    0x5AA5
};

static const UINT32 bitmap32[8] = {
    0x80000001,
    0x40000002,
    0x00240000,
    0x18,
    0xFFFFFFFF,
    0,
    0xA55AC33C,
    0x5AA53CC3
};

/* Data: 640x400 screen; corners, off-screen/zero lengths, eight line endpoints above. */
static void test_lines(UINT8 *base)
{
    int direction;
    const int endpoints[8][2] = {
        {90, 460},
        {60, 380},
        {60, 260},
        {90, 180},
        {300, 180},
        {330, 260},
        {330, 380},
        {300, 460}
    };

    plot_pixel(base, 0, 0); /* Data: row=0, col=0. */
    plot_pixel(base, 0, 639); /* Data: row=0, col=639. */
    plot_pixel(base, 399, 0); /* Data: row=399, col=0. */
    plot_pixel(base, 399, 639); /* Data: row=399, col=639. */
    plot_pixel(base, -1, 20); /* Data: row=-1, col=20. */
    plot_pixel(base, 400, 20); /* Data: row=400, col=20. */
    plot_horizontal_line(base, 80, -20, 80); /* Data: row=80, col=-20, length=80. */
    plot_horizontal_line(base, 100, 620, 80); /* Data: row=100, col=620, length=80. */
    plot_horizontal_line(base, 120, 80, 0); /* Data: row=120, col=80, length=0. */
    plot_vertical_line(base, -20, 80, 80); /* Data: row=-20, col=80, length=80. */
    plot_vertical_line(base, 380, 560, 80); /* Data: row=380, col=560, length=80. */
    plot_vertical_line(base, 100, 90, 0); /* Data: row=100, col=90, length=0. */
    for (direction = 0; direction < 8; direction++)
    {
        /* Data: (row,col) (200,320) -> (endpoints[direction][0],endpoints[direction][1]). */
        plot_line(base, 200, 320, endpoints[direction][0], endpoints[direction][1]);
    }
    plot_line(base, 90, 90, 90, 90); /* Data: (row,col) (90,90) -> (90,90). */
    plot_line(base, 350, 540, 350, 440); /* Data: (row,col) (350,540) -> (350,440). */
    plot_line(base, 350, 540, 260, 540); /* Data: (row,col) (350,540) -> (260,540). */
    plot_line(base, -30, -30, 420, 420); /* Data: (row,col) (-30,-30) -> (420,420). */
}

/* Data: Filled/cleared rectangles and squares; zero sizes and off-screen regions. */
static void test_shapes(UINT8 *base)
{
    plot_rectangle(base, 90, 60, 100, 220); /* Data: row=90, col=60, height=100, width=220. */
    clear_region(base, 100, 70, 80, 200); /* Data: row=100, col=70, height=80, width=200. */
    plot_square(base, 90, 370, 100); /* Data: row=90, col=370, side=100. */
    clear_region(base, 100, 380, 80, 80); /* Data: row=100, col=380, height=80, width=80. */
    plot_rectangle(base, 240, 70, 40, 300); /* Data: row=240, col=70, height=40, width=300. */
    clear_horizontal_line(base, 260, 70, 300); /* Data: row=260, col=70, length=300. */
    clear_region(base, 240, 200, 40, 1); /* Data: row=240, col=200, height=40, width=1. */
    plot_rectangle(base, -10, -10, 30, 30); /* Data: row=-10, col=-10, height=30, width=30. */
    plot_square(base, 380, 620, 50); /* Data: row=380, col=620, side=50. */
    plot_rectangle(base, 300, 300, 0, 40); /* Data: row=300, col=300, height=0, width=40. */
    plot_square(base, 300, 300, 0); /* Data: row=300, col=300, side=0. */
    clear_region(base, 400, 0, 20, 20); /* Data: row=400, col=0, height=20, width=20. */
}

/* Data: Directions 0..3, narrow/zero dimensions, clipped vertices and invalid direction 4. */
static void test_triangles(UINT8 *base)
{
    plot_triangle(base, 90, 90, 80, 100, 0); /* Data: row=90, col=90, base=80, height=100, direction=0. */
    plot_triangle(base, 90, 530, 80, 100, 1); /* Data: row=90, col=530, base=80, height=100, direction=1. */
    plot_triangle(base, 300, 90, 80, 100, 2); /* Data: row=300, col=90, base=80, height=100, direction=2. */
    plot_triangle(base, 300, 530, 80, 100, 3); /* Data: row=300, col=530, base=80, height=100, direction=3. */
    plot_triangle(base, 320, 240, 1, 40, 0); /* Data: row=320, col=240, base=1, height=40, direction=0. */
    plot_triangle(base, 320, 300, 40, 1, 0); /* Data: row=320, col=300, base=40, height=1, direction=0. */
    plot_triangle(base, -10, 270, 80, 70, 0); /* Data: row=-10, col=270, base=80, height=70, direction=0. */
    plot_triangle(base, 410, 639, 70, 60, 3); /* Data: row=410, col=639, base=70, height=60, direction=3. */
    plot_triangle(base, 300, 400, 0, 40, 0); /* Data: row=300, col=400, base=0, height=40, direction=0. */
    plot_triangle(base, 300, 400, 40, 40, 4); /* Data: row=300, col=400, base=40, height=40, direction=4. */
}

/* Data: bitmap8/16/32 arrays, height 8; bit offsets 0..7 and clipped edge positions. */
static void test_bitmaps(UINT8 *base)
{
    int offset;
    int row;

    for (offset = 0; offset < 8; offset++)
    {
        row = 80 + offset * 30;
        plot_8bit_bitmap(base, row, 120 + offset, bitmap8, 8); /* Data: bitmap8; height=8; row=row, col=120 + offset. */
        /* Data: bitmap16; height=8; row=row, col=280 + offset. */
        plot_16bit_bitmap(base, row, 280 + offset, bitmap16, 8);
        /* Data: bitmap32; height=8; row=row, col=440 + offset. */
        plot_32bit_bitmap(base, row, 440 + offset, bitmap32, 8);
    }
    plot_8bit_bitmap(base, -3, -3, bitmap8, 8); /* Data: bitmap8; height=8; row=-3, col=-3. */
    plot_16bit_bitmap(base, -3, 633, bitmap16, 8); /* Data: bitmap16; height=8; row=-3, col=633. */
    plot_32bit_bitmap(base, 397, -15, bitmap32, 8); /* Data: bitmap32; height=8; row=397, col=-15. */
    plot_32bit_bitmap(base, 397, 625, bitmap32, 8); /* Data: bitmap32; height=8; row=397, col=625. */
    plot_32bit_bitmap(base, 100, 640, bitmap32, 8); /* Data: bitmap32; height=8; row=100, col=640. */
    plot_16bit_bitmap(base, 100, 200, bitmap16, 0); /* Data: bitmap16; height=0; row=100, col=200. */
}

/* Data: Font characters 0..255, clipped strings, top-clipped A and an empty string. */
static void test_text(UINT8 *base, const UINT8 *font)
{
    int character;

    for (character = 0; character < 256; character++)
    {
        /* Data: Font glyph (char)character; row=65 + (character / 16) * 18, col=180 + (character % 16) * 16. */
        plot_character(base, font, 65 + (character / 16) * 18,
                       180 + (character % 16) * 16, (char)character);
    }
    plot_string(base, font, 150, -16, "CLIPPED LEFT"); /* Data: Text "CLIPPED LEFT"; row=150, col=-16. */
    plot_string(base, font, 200, 600, "CLIPPED RIGHT"); /* Data: Text "CLIPPED RIGHT"; row=200, col=600. */
    plot_string(base, font, 390, 250, "CLIPPED BOTTOM"); /* Data: Text "CLIPPED BOTTOM"; row=390, col=250. */
    plot_character(base, font, -8, 350, 'A'); /* Data: Font glyph 'A'; row=-8, col=350. */
    plot_string(base, font, 100, 100, ""); /* Data: Text ""; row=100, col=100. */
}

int main(void)
{
    UINT8 *base;
    const UINT8 *font;
    int page;
    const char *titles[5] = {
        "Lines and corners (R01)",
        "Fills/white holes (R02)",
        "Triangle orientations (R03)",
        "Bitmap alignment (R04)",
        "Font atlas and clipping (R05)"
    };

    base = (UINT8 *)Physbase();
    linea0();
    font = (const UINT8 *)V_FNT_AD;
    Cconws("\033f");
    for (page = 0; page < 5; page++)
    {
        clear_screen(base);
        switch (page)
        {
        case 0:
            test_lines(base);
            break;
        case 1:
            test_shapes(base);
            break;
        case 2:
            test_triangles(base);
            break;
        case 3:
            test_bitmaps(base);
            break;
        case 4:
            test_text(base, font);
            break;
        }
        plot_string(base, font, 24, 24, titles[page]);
        plot_string(base, font, 370, 24, "Any key -> Next, ESC -> Exit");
        if (pause_tests() == 27)
        {
            break;
        }
    }
    clear_screen(base);
    Cconws("\033e");
    return 0;
}
