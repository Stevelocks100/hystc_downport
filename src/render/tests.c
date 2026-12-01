#include "raster.h"
#include <string.h>

#include <linea.h>
#include <osbind.h>

static UINT8 saved_screen[BYTES_PER_SCREEN];

#define PAGE_COUNT 13
static const char *titles[PAGE_COUNT] = {
    "PIXELS AND STRAIGHT LINES", "RECTANGLES SQUARES AND CLEARING",
    "LINES IN EVERY DIRECTION", "FOUR TRIANGLE ORIENTATIONS",
    "BITMAPS AT ALL EIGHT BIT OFFSETS", "SCREEN EDGE CLIPPING",
    "TOS FONT AND EXTENDED CHARACTERS", "FLASHLIGHT NORTH",
    "FLASHLIGHT EAST", "FLASHLIGHT SOUTH", "FLASHLIGHT WEST",
    "FLASHLIGHT SQUARE WITHOUT CONE", "FLASHLIGHT AT SCREEN EDGE"
};
static const UINT8 image8[8] = {0x81,0x42,0x24,0x18,0xFF,0,0xA5,0x5A};
static const UINT16 image16[8] = {0x8001,0x4002,0x2400,0x0018,0xFFFF,0,0xA55A,0x5AA5};
static const UINT32 image32[8] = {
    0x80000001UL,0x40000002UL,0x00240000UL,0x00000018UL,
    0xFFFFFFFFUL,0,0xA55AC33CUL,0x5AA53CC3UL
};

/*----- Function: test_pixels_and_spans -----
 PURPOSE: Display isolated pixels, exact screen corners and clipped spans.
 INPUT: Framebuffer base pointer.
 OUTPUT: Static test page; corner pixels must stay on their own rows.
*/
static void test_pixels_and_spans(UINT8 *base)
{
    int i;
    plot_pixel(base,0,0);
    plot_pixel(base,0,639);
    plot_pixel(base,399,0);
    plot_pixel(base,399,639);
    for (i = 0; i < 16; i++) plot_pixel(base,70+i,90+i);
    plot_horizontal_line(base,120,30,180);
    plot_horizontal_line(base,150,-40,240);
    plot_horizontal_line(base,180,580,120);
    plot_vertical_line(base,70,280,200);
    plot_vertical_line(base,-20,320,140);
    plot_vertical_line(base,320,360,120);
    plot_horizontal_line(base,199,0,640);
    clear_horizontal_line(base,199,7,13);
}

/*----- Function: test_regions -----
 PURPOSE: Display filled and erased areas, preserving neighbouring pixels.
 INPUT: Framebuffer base pointer.
 OUTPUT: Filled rectangles containing white holes and clipped corner shapes.
*/
static void test_regions(UINT8 *base)
{
    plot_rectangle(base,70,45,100,200);
    clear_region(base,80,58,37,67);
    clear_horizontal_line(base,135,50,180);
    plot_square(base,80,340,100);
    clear_region(base,90,350,80,80);
    plot_rectangle(base,220,80,40,280);
    clear_region(base,230,93,20,254);
    plot_square(base,340,600,80);
    clear_region(base,350,610,30,20);
    plot_rectangle(base,-20,-20,35,35);
}

/*----- Function: test_general_lines -----
 PURPOSE: Show eight slopes, reversed endpoints and clipped diagonal lines.
 INPUT: Framebuffer base pointer.
 OUTPUT: Complete spokes, including their outer endpoints.
*/
static void test_general_lines(UINT8 *base)
{
    static const int ends[8][2] = {
        {100,460},{60,380},{60,260},{100,180},
        {300,180},{340,260},{340,380},{300,460}
    };
    int i;
    for (i = 0; i < 8; i++) {
        if (i & 1) plot_line(base,ends[i][0],ends[i][1],200,320);
        else plot_line(base,200,320,ends[i][0],ends[i][1]);
    }
    plot_line(base,80,80,80,80);
    plot_line(base,340,580,340,500);
    plot_line(base,340,580,260,580);
    plot_line(base,-50,-50,450,450);
    plot_line(base,450,190,-50,690);
}

/*----- Function: test_triangle_shapes -----
 PURPOSE: Display the four documented right-angle corner positions.
 INPUT: Framebuffer and font pointers.
 OUTPUT: Top corners have their wide edge at the top; bottom corners below.
*/
static void test_triangle_shapes(UINT8 *base, const UINT8 *font)
{
    plot_string(base,font,60,100,"0 TOP LEFT");
    plot_triangle(base,90,100,100,80,0);
    plot_string(base,font,60,380,"1 TOP RIGHT");
    plot_triangle(base,90,480,100,80,1);
    plot_string(base,font,200,100,"2 BOTTOM LEFT");
    plot_triangle(base,310,100,100,80,2);
    plot_string(base,font,200,380,"3 BOTTOM RIGHT");
    plot_triangle(base,310,480,100,80,3);
    plot_triangle(base,350,80,80,1,0);
    plot_triangle(base,320,240,1,40,0);
}

/*----- Function: test_bitmap_shapes -----
 PURPOSE: Exercise 8/16/32-bit sources at every destination bit alignment.
 INPUT: Framebuffer and font pointers.
 OUTPUT: Identical source patterns shifted zero to seven pixels in each column.
*/
static void test_bitmap_shapes(UINT8 *base, const UINT8 *font)
{
    int i, row;
    char label[] = "SHIFT 0";
    plot_string(base,font,50,160,"8 BIT");
    plot_string(base,font,50,300,"16 BIT");
    plot_string(base,font,50,460,"32 BIT");
    for (i = 0; i < 8; i++) {
        row = 80+i*32;
        label[6] = (char)('0'+i);
        plot_string(base,font,row,30,label);
        plot_rectangle(base,row-1,158,10,50);
        plot_rectangle(base,row-1,298,10,50);
        plot_rectangle(base,row-1,458,10,50);
        plot_8bit_bitmap(base,row,160+i,image8,8);
        plot_16bit_bitmap(base,row,304+i,image16,8);
        plot_32bit_bitmap(base,row,464+i,image32,8);
    }
}

/*----- Function: test_edge_clipping -----
 PURPOSE: Exercise bitmap, shape and text clipping across all screen edges.
 INPUT: Framebuffer and font pointers.
 OUTPUT: Only the on-screen portions appear, without wrapping into other rows.
*/
static void test_edge_clipping(UINT8 *base, const UINT8 *font)
{
    plot_rectangle(base,-10,80,30,70);
    clear_region(base,-4,85,12,40);
    plot_square(base,390,80,30);
    plot_horizontal_line(base,100,-10,50);
    plot_vertical_line(base,390,620,50);
    plot_triangle(base,-5,260,90,70,0);
    plot_triangle(base,420,639,100,70,3);
    plot_8bit_bitmap(base,-3,-3,image8,8);
    plot_16bit_bitmap(base,-3,633,image16,8);
    plot_32bit_bitmap(base,397,-15,image32,8);
    plot_32bit_bitmap(base,397,625,image32,8);
    plot_string(base,font,170,-16,"CLIPPED LEFT");
    plot_string(base,font,200,600,"CLIPPED RIGHT");
    plot_string(base,font,390,260,"CLIPPED BOTTOM");
    plot_character(base,font,-8,350,'A');
    plot_line(base,200,-40,260,680);
}

/*----- Function: test_font_shapes -----
 PURPOSE: Display all 256 TOS glyphs, including signed-char values above 127.
 INPUT: Framebuffer and TOS-layout font pointers.
 OUTPUT: Sixteen rows of sixteen glyphs, plus a string of normal text.
*/
static void test_font_shapes(UINT8 *base, const UINT8 *font)
{
    int i;
    for (i = 0; i < 256; i++)
        plot_character(base,font,60+(i/16)*18,180+(i%16)*16,(char)i);
    plot_string(base,font,355,80,"The quick brown fox 0123456789");
}

/*----- Function: render_test_page -----
 PURPOSE: Clear between showcase pages and draw one labelled page.
 INPUT: Framebuffer, font and page index in [0,PAGE_COUNT).
 OUTPUT: Static showcase image drawn with raster routines.
*/
static void render_test_page(UINT8 *base, const UINT8 *font, int page)
{
    clear_screen(base);
    switch (page) {
        case 0: test_pixels_and_spans(base); break;
        case 1: test_regions(base); break;
        case 2: test_general_lines(base); break;
        case 3: test_triangle_shapes(base,font); break;
        case 4: test_bitmap_shapes(base,font); break;
        case 5: test_edge_clipping(base,font); break;
        case 6: test_font_shapes(base,font); break;
        case 11: draw_flashlight(base,200,320,35,NORTH,false); break;
        case 12: draw_flashlight(base,-8,639,34,SOUTH,true); break;
        default: draw_flashlight(base,200,320,34,(Direction)(page-7),true); break;
    }
    plot_string(base,font,24,24,titles[page]);
    plot_string(base,font,370,24,"ANY KEY NEXT   ESC EXIT");
}

/*----- Function: main -----
 PURPOSE: Display the visual raster showcase.
 INPUT: Keyboard: any key advances to the next page; Escape exits.
 OUTPUT: Restore the original screen contents when the showcase ends.
*/
int main(void)
{
    UINT8 *base;
    UINT8 *font;
    int page;
    long key;

    base = (UINT8 *)Physbase();
    memcpy(saved_screen,base,BYTES_PER_SCREEN);
    linea0();
    font = (UINT8 *)V_FNT_AD;
    Cconws("\033f");
    for (page = 0; page < PAGE_COUNT; page++) {
        render_test_page(base,font,page);
        key = Crawcin();
        clear_screen(base);
        if ((key & 0xFFL) == 27) break;
    }
    memcpy(base,saved_screen,BYTES_PER_SCREEN);
    Cconws("\033e");
    return 0;
}
