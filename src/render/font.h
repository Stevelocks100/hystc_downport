#ifndef FONT_H
#define FONT_H

#include "../include/types.h"

extern const UINT8 font[];     /* 8x8 system font */

#define FONT_HEIGHT 8
#define CHAR_BEL    7
#define CHAR_TAB    9
#define CHAR_LF    10
#define CHAR_VT    11
#define CHAR_FF    12
#define CHAR_CR    13
#define CHAR_DEL  127

#define IS_PRINTABLE(i) ((i) >= ' ' && (i) <= '~')
#define GLYPH_START(i) (font + (((i) - ' ') << 3))

/*----- Function: get_game_font -----
 PURPOSE: Prepare an 8 by 16 rendering table from the supplied 8 by 8 font,
          repeating each source row twice without changing the original data.
 INPUT: Nothing.
 OUTPUT: const UINT8*: Address of the persistent 4096-byte rendering table.
 ASSUMPTIONS: Call from the main program before menu or gameplay rendering.
*/
const UINT8 *get_game_font(void);

#endif
