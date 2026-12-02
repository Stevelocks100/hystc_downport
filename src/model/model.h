#ifndef MODEL_H
#define MODEL_H
#include "stamina.h"
#include "map.h"
#include "gameover.h"
#include "player.h"
#include "cat.h"
#include "copycat.h"
#include "dispos.h"

typedef struct {
    Player player;
    Cat cats[CATS];
    CopyCat copycat;
    DisposalBin disposal;
    Terminal terminals[5];
    GameOver endScr;
    StaminaBar stamBar;
    Map map; /* Renderer selects the room using player.roomCoords */
}Model;

#endif
