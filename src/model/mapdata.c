/* Just figured it would be easier to map characters to rooms as opposed to an excessively agonizing amount of ENUMS */
#include "map.h"
#include "../include/types.h"
#include "../include/globals.h"

static const char room_tiles[ROOM_COUNT][ROOM_HEIGHT][ROOM_WIDTH + 1] = {
    {
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWW.........WWWSSS......WWWWWW",
        "WWWWWWWWWWWWW.........WWWSSS......WWWWWW",
        "WWW..........N........WWWWWWWW....WWWWWW",
        "WWW.WWWWWWWWWW........WWWWWWWW....WWWWWW",
        "WWW.WWWWWWWWWW........WWWWWW......WWWWWW",
        "WWW.WWWWWWWWWW........................WW",
        "WWW.WWWWWWWWWW..N.....................WW",
        "WWW.WWWWWWWWWW...............WW.......WW",
        "WWW.WWWWWWWWWW..............WWWW......WW",
        "WWW.WWWWWWWWWT........N....WWWWWW.....WW",
        "WWW.WWWWWWW...............WWWWWWWW....WW",
        "WWW.WWWWWWW..............WWWWWWWWWWN..WW",
        "WWW.WWWWWWWLRWWWWWWWWW...WWWWWWWWWW...WW",
        "WWW.....B....WWWWWWWWW....WWWWWWWW....WW",
        "WWW..........WWWWWWWWW.....WWWWWW.....WW",
        "WWW........N.WWWWWWWWW......WWWW......WW",
        "WWW..WWWWW...WWWWWWWWW.......WW.......WW",
        "WWW..WWWWW...WWWWWWWWWW...N...........WW",
        "WWW..WWWWW...WWWWWWWWWW............WWWWW",
        "WWW..WWWWW...WWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWW..WWWWW...WWWWWWWWWWWWWWWWWWWWWWWWWWW",
    },
    {
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWW...SSSWNSSSW.SSSW.SSSWWWWWWWWW",
        "WWWWWWWWWW...SSSW.SSSW.SSSW.NSSWWWWWWWWW",
        "WWWWWWWWWW...SSSW.SSSW.SSSW.SSSWWWWWWWWW",
        "WWWWWWWWWW..WWWWW.WWWW.WWWW.WWWWWWWWWWWW",
        "WWWWWWWWWW..............................",
        "WWWWWWWWWW.N............................",
        "WWWWWWWWWW..............................",
        "WWWWWWWWWW..WWWW.WWWW.WWWW.WWWW..WWWWWWW",
        "WWWWWWWWWW..WSSS.WSSN.WSSS.WSSS..WWWWWWW",
        "WWWWWWWWWW..WSSS.WSSSSWSSS.WSSS..WWWWWWW",
        "WWWWWWWWWW..WSSSSWSSSSWSSS.WSSN..WWWWWWW",
        "WWWWWWWWWW..WWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWW..WWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWN.WWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWW..WWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWW..WWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWW..WWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWW..WWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWW..WWWWWWWWWWWWWWWWWWWWWWWWWWWW",
    },
    {
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WW....................................WW",
        "WW.....WW..........WW..........WW.....WW",
        "WW....WWWW........WWW....N....WWWW....WW",
        "WW...WWWWWW......WWWW........WWWWWW...WW",
        "....WWWWWWWW....WWWWWWWW....WWWWWWWW..WW",
        "...WWWWWWWWWWN.WWWWWWWWWW..WWWWWWWWWWNWW",
        "...WWWWWWWWWW..WWWWWWWWWW..WWWWWWWWWW.WW",
        "WW..WWWWWWW.....WWWWWWWW.........WWW..WW",
        "WW...WWWW........WWWWWW..........WW...WW",
        "WW....WWW.........WWWW.........WWW....WW",
        "WW.....WW..........WW..........WW.....WW",
        "WW..N.................................WW",
        "WW....................................WW",
        "WW....................................WW",
        "WW..................N.................WW",
        "WWWWWWWWWWWWWWWWWWW..WWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWW..WWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWW..WWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWW..WWWWWWWWWWWWWWWWWWW",
    },
    {
        "WWW..WWWWW...WWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWW..WWWWW...WWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWW..WWWWW...WWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWW..WWWWW...WWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWW..WWWWW...WWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWW..WWWWWN..WWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWW..WWWWW...WWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWW..WWWWW...WWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWW..WWWWW...WWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWW..WWWWW...WWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWW..WWWWW...WWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWW..WWWWW.N..................WWWWWWWWWW",
        "WWW..WWWWW...........N........WWWWWWWWWW",
        "WWW..WWWWW...WWWWWWW..........WWWWWWWWWW",
        "WWW..WWWWW...WWWWWWWWWWWW.....WWWWWWWWWW",
        "WWW..WWWWW...WWWWWWWWWWWW.....WWWWWWWWWW",
        "WWW..WWWWW...WSSSSSSSWWWW.....WWWWWWWWWW",
        "WWW..WWWWW...WSSSSSSSWWWW.....WWWWWWWWWW",
        "WWW..WWWWW.......SSSSWWWW...........N...",
        "WWW..WWWWW.......SSSSWWWW........N......",
        "WWW..WWWWW...W...SSSSWWWW...WWWWWWWWWWWW",
        "WWW..........WSSSSSSSWWWW...WWWWWWWWWWWW",
        "WWW..........WSSSSSSSWWWW...WWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWW...WWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWW...WWWWWWWWWWWW",
    },
    {
        "WWWWWWWWWW..WWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWW..........WWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWW..........WWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWW.........WWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWW........WWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWW.......WWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWW......WWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWW..........B...........WWWWWWWWWW",
        "WWWWWWW.......................WWWWWWWWWW",
        "WWWWWW........................WWWWWWWWWW",
        "WWWWW...................................",
        "WWWWW...................................",
        "WWWWW...................................",
        "WWWWW...............................N...",
        "WWWWWWW..WWWWWWWWWWWWWWWWWWWWWLRWWWW..WW",
        "WWWWWWW..WWWWWWWWWWWWWWWWWWWWW..WTWW..WW",
        "WWWWWWW..WWWWWWWWWWWWWWWWWW........W..WW",
        "W........WWWWWWWWWWWWWWWWWW........W..WW",
        ".................N......N..........W..WW",
        ".........WW..WWWWWWWWWWWWWW........W..WW",
        "W........WS..SWWWWWWWWWWWWW........W..WW",
        "W.WWW....WS..SWWWWWWWWWWWWW........W..WW",
        "WSWWW....WSSSSWWWWWWWWWWWWW........W..WW",
        "WSWWW....WSSSSWWWWWWWWWWWWW........W..WW",
        "WWWWW..WWWWWWWWWWWWWWWWWWWWWWWWWWWWW..WW",
    },
    {
        "WWWWWWWWWWWWWWWWWWW..WWWWWWWWWWWWWWWWWWW",
        "W.................................WWWWWW",
        "W..................N..............WWWWWW",
        "W.................................WWWWWW",
        "W.................................WWWWWW",
        "W.........WWWWWWWWW...............WWWWWW",
        "W.........WWWWWWWWWWWWWWWW........WWWWWW",
        "W.........WWWWWWWWWWWWWWWW.....N..WWWWWW",
        "W..N......WWWWWWWWWWWWWWWW.............W",
        "W.........WWWWWWWWWWWWWWWW.............W",
        ".....WWWWWWWWWWWWWWWWWWWWW.............W",
        ".....WWWWWWWWWWWWWWWWWWWWW.............W",
        ".....WWWWWWWWWWWWWWWWWWWWW.............W",
        ".....WWWWWWWWWWWWWWWWWWWWW.............W",
        "W....WWWWWWWWWWWWWW.................WWWW",
        "W...........WWWWWWW..........N......WWWW",
        "W...................................WWWW",
        "W...................................WWWW",
        "W...N.............N.................WWWW",
        "W...................................WWWW",
        "W...................................WWWW",
        "W........................WWWWWWWWWWWWWWW",
        "W........N...............WWWWWWWWWWWWWWW",
        "W........................WWWWWWWWWWWWWWW",
        "WWWWWWWWWW..WWWWWWWWWWWWWWWWWWWWWWWWWWWW",
    },
    {
        "WWWWWWWWWWWWWWWWWWWWWWWWW...WWWWWWWWWWWW",
        "WWWWWWWWWWW.........................WWWW",
        "WWWWWWWWWWW.........................WWWW",
        "WWWWWWWWWWW............N............B..W",
        "WWWWWWWWWW.............................W",
        "WWWWWW....N............................W",
        "WWWWWW...WWWWWWWWWWWW.WWWWWWWWWW.N.....W",
        "WWWWWW...WWWWWWWWWWWW.W.....SSSW.......W",
        "WWWWWW...WWWWWWWWWWWW.W.....SSSW.......W",
        "W........WWWWWWWWWWWWNW.....WWWW........",
        "W........WWWWWWWWWWWW.W..N..WWWW....N...",
        "W........WWWWWWWWWWWW.......WWWW........",
        "W...N....WWWWWWWWWWWW.W.....WWWW........",
        "W........WWWWWWWWWWWW.W.....WWWW.......W",
        "W........WWWWWWWWWWWW.W.....WWWW..N....W",
        "W........WWWWWWWWWWWW.WWWWWWWWWW.......W",
        "W......N.WWWWWWWWWWWW.WWWWWWWWWW.......W",
        "W......................................W",
        "W..........................N...........W",
        "WW...WWWWWWWWWWSWWWWWWWWWWWW.WWWWWWWWWWW",
        "WWWSSWWWWWWWWWWSS............WWWWWWWWWWW",
        "WWWWSWWWWWWWWWWWW............WWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWW............WWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
    },
    {
        "WWWWW..WWWWWWWWWWWWWWWWWWWWWWWWWWWWW..WW",
        "W.......SSSSW.............WWWWWWWWWW..WW",
        "W.......SSSSW.............WWWWWWWWWW..WW",
        "W.......SSSSW.............WWWWWWWWWW..WW",
        "W......WWWWWW.............WWWWWWWWWW..WW",
        "W.N..N......W.............WWWWWWWWWW..WW",
        "W...........W.............WWWWWWWWWW..WW",
        "W........N..W...N.........WWWWWWWWWW..WW",
        "W...........W........N....WWWWWWWWWW..WW",
        "............W.............WWWWWWWWWW..WW",
        "......N.....W.............WWWWTWWWWWN.WW",
        "......................................WW",
        "......................................WW",
        "WWWWWWWWWWWWW........N..WWWWWWW..WWWWWWW",
        "WWWWWWWWWWWWW...........WWWWWWW..WWWWWWW",
        "WWWWWWWWWWWWW...........WWWWWWW..WWWWWWW",
        "WWWWWWWWWWWWW...........WWWWWWWLRWWWWWWW",
        "WWWWWWWWWWWWW...........WWWWWWW..WWWWWWW",
        "WWWWWWWWWWWWW...........WWWWWWW..WWWWWWW",
        "WWWWWWWWWWWWW....N......WWWWWWW..WWWWWWW",
        "WWWWWWWWWWWWW...........................",
        "WWWWWWWWWWWWW..............N............",
        "WWWWWWWWWWWWW...........WWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWW...........WWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWW..WWWWWWWWWWWWWWWWWWWWWW",
    },
    {
        "WWWWWWWWWW..WWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "W......................................W",
        "W......................N...............W",
        "W......................................W",
        "W......................................W",
        "W...............................N......W",
        "W......WWWWWWWWWWWWWWWWWWWWWWWWW...N...W",
        "W...N..WWWWWWWWWWWWWWWWWWWWWWWWW.......W",
        "W......WWWWWWWWWWWWWWWWWWWWWWWWW.......W",
        "WWWLRWWWWWWWWWWWWWWWWWWWWWWWWWWW.......W",
        "W......WWWWWWWWWWWWWWWWWWWWWWWWW.......W",
        "W......WWWWWWWSSSSSS....WWWWWWWW.......W",
        "WN.....WWWWWWWSSSSSS....WWWWWWWW....N..W",
        "W......WWWWWWWWWWWWW....WWWWWWWW.......W",
        "W....N.WWWWWWWWWWWWW....WWWWWWWW.......W",
        "W......WWWWWWWWWWWWW....WWWWWWWW.......W",
        "W......WWTBWWWWWWWWW....WWWWWWWW.......W",
        "W..............................N.......W",
        "W............N.........................W",
        "W......................................W",
        "...N.....................N.............W",
        ".........N......................N......W",
        "W......................................W",
        "W......................................W",
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
    },
    {
        "WWWWWWWWWWWWWWWW..WWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWW..WWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWW....WWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWW....WWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWW...BWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWW....WWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWW....WWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWW..WWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWLRWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWW........T.......WWWWWWWWWWWW",
        "WWWWWWWWWWWW................WWWWWWWWWWWW",
        "WWWWWWWWWWWW................WWWWWWWWWWWW",
        "WWWWWWWWWWWW................WWWWWWWWWWWW",
        "WWWWWWWWWWWW................WWWWWWWWWWWW",
        "WWWWWWWWWWWW................WWWWWWWWWWWW",
        "WWWWWWWWWWWW........EEEEEEEEWWWWWWWWWWWW",
        "WWWWWWWWWWWW.....123EEEEEEEEWWWWWWWWWWWW",
        "WWWWWWWWWWWW.....456EEEEEEEEWWWWWWWWWWWW",
        "WWWWWWWWWWWW.....789EEEEEEEEWWWWWWWWWWWW",
        "WWWWWWWWWWWW........EEEEEEEEWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
    },
};

/*----- Function: init_tile -----
 PURPOSE: Decode one stored map character into a tile type and door-half value.
 INPUT: tile(Tile*): Address of the tile to initialize.
        code(char): Character from the stored map layout that identifies the
        tile type and door half.
 OUTPUT: Nothing.
*/
static void init_tile(Tile *tile, char code)
{
    tile->doorHalf = code == 'R' ? DOOR_RIGHT : DOOR_LEFT;
    if (code >= '1' && code <= '9')
    {
        tile->type = (TileType)(ELEVATOR_SIDE_TOP_LEFT + code - '1');
        return;
    }
    switch (code)
    {
    case 'W':
        tile->type = WALL;
        break;
    case 'N':
        tile->type = NOISETRAP;
        break;
    case 'L':
    case 'R':
        tile->type = CLOSEDDOOR;
        break;
    case 'T':
    case 'U':
        tile->type = TERMINAL;
        break;
    case 'B':
        tile->type = DISPOSALBIN;
        break;
    case 'S':
        tile->type = SAFE;
        break;
    case 'E':
        tile->type = ELEVATOR;
        break;
    default:
        tile->type = NORMAL;
        break;
    }
}

/*----- Function: elevator_edge -----
 PURPOSE: Check whether a starting-room tile belongs to the elevator's visible
          wall outline rather than its blank solid interior.
 INPUT: room(int): Room-array index from 0 through 9.
        row(int): Room-local tile row.
        col(int): Room-local tile column.
 OUTPUT: bool: true if the coordinates identify an elevator outline tile,
         otherwise false.
*/
static bool elevator_edge(int room, int row, int col)
{
    return row == 0 || row == ROOM_HEIGHT - 1 ||
           col == 0 || col == ROOM_WIDTH - 1 ||
           room_tiles[room][row - 1][col] != 'E' ||
           room_tiles[room][row + 1][col] != 'E' ||
           room_tiles[room][row][col - 1] != 'E' ||
           room_tiles[room][row][col + 1] != 'E';
}

/*----- Function: init_map -----
 PURPOSE: Populate all ten rooms from the stored map layout, reset terminal
          progress and link terminals to their closed doors.
 INPUT: map(Map*): Address of the map object to populate with all ten rooms and
        linked objects.
 OUTPUT: Nothing.
*/
void init_map(Map *map)
{
    int room, row, col;
    for (room = 0; room < ROOM_COUNT; room++)
    {
        map->rooms[room].pathRevision = 0;
        map->rooms[room].terminal.position.x = -1;
        map->rooms[room].terminal.position.y = -1;
        for (row = 0; row < ROOM_HEIGHT; row++)
        {
            for (col = 0; col < ROOM_WIDTH; col++)
            {
                init_tile(&map->rooms[room].room[row][col], room_tiles[room][row][col]);
                if (map->rooms[room].room[row][col].type == TERMINAL)
                {
                    map->rooms[room].terminal.position.x = col;
                    map->rooms[room].terminal.position.y = row;
                }
                if (map->rooms[room].room[row][col].type == ELEVATOR &&
                    elevator_edge(room, row, col))
                {
                    map->rooms[room].room[row][col].type = ELEVATOR_WALL;
                }
            }
        }
        map->rooms[room].bin.index = 0;
        map->rooms[room].bin.visible = false;
        map->rooms[room].terminal.progress = 0;
        map->rooms[room].terminal.pathRevision = &map->rooms[room].pathRevision;
        map->rooms[room].terminal.doors[0] = 0;
        map->rooms[room].terminal.doors[1] = 0;
    }

    /* just easier to hardcode to link the terminals to specific doors */
    map->rooms[0].terminal.doors[0] = &map->rooms[0].room[16][11];
    map->rooms[0].terminal.doors[1] = &map->rooms[0].room[16][12];
    map->rooms[4].terminal.doors[0] = &map->rooms[4].room[14][30];
    map->rooms[4].terminal.doors[1] = &map->rooms[4].room[14][31];
    map->rooms[7].terminal.doors[0] = &map->rooms[7].room[16][31];
    map->rooms[7].terminal.doors[1] = &map->rooms[7].room[16][32];
    map->rooms[8].terminal.doors[0] = &map->rooms[8].room[9][3];
    map->rooms[8].terminal.doors[1] = &map->rooms[8].room[9][4];
    map->rooms[9].terminal.doors[0] = &map->rooms[9].room[8][16];
    map->rooms[9].terminal.doors[1] = &map->rooms[9].room[8][17];
}
