#ifndef MODEL_H
#define MODEL_H
#include "stamina.h"
#include "map.h"
#include "gameover.h"
#include "player.h"
#include "cat.h"
#include "copycat.h"
#include "dispos.h"

#define MESSAGE_UNUSUAL_CATS 1
#define MESSAGE_SAFE_TILES 2
#define MESSAGE_AGGRESSIVE 4

typedef struct Model {
    UINT16 messagesShown; /* One bit for each tutorial already displayed. */
    /* for now there aren't many, but this is in the case additional ones are added. */
    int storedCats; /* Real cats rescued, compared with MAX_CATS. */
    int winState, winTimer;
    volatile bool winScreenShown; /* Set after the win frame reaches the display. */
    Player player;
    Cat cats[CATS];
    CopyCat copycat;
    DisposalBin disposal[DISPOS_NUM];
    Terminal terminals[TERM_NUM];
    GameOver endScr;
    StaminaBar stamBar;
    Map map; /* Renderer selects the room using player.roomCoords */
}Model;

#endif
