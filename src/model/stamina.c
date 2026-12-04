#include "stamina.h"

/* turns out the 8 char limit applies to file names. */
void draw_staminabar(UINT8 *base, StaminaBar stamBar)
{
    plot_rectangle(base, stamBar.position.x, stamBar.position.y, stamBar.staminaTotal + 2, stamBar.height + 2);

    if (stamBar.stamina > 0)
    {
        clear_region(base, stamBar.position.x + 1, stamBar.position.y + 1, stamBar.stamina, stamBar.height);
    }
}

void init_staminabar(StaminaBar *stamBar)
{
    /* to fill the variables */
    stamBar->stamina = 100;
    stamBar->staminaTotal = 100;
    stamBar->position.x = 0;
    stamBar->position.y = 0;
    stamBar->height = 5;
    stamBar->cooldown = 0;
}

void tick_staminabar(StaminaBar stamBar, bool active)
{
    if (active)
    {
        stamBar.cooldown = 70;
        /* assuming it's 70 ticks per second (TPS) */
        if (stamBar.stamina > 0)
            stamBar.stamina--;
    }
    else
    {
        if (stamBar.cooldown > 1)
        {
            stamBar.cooldown--;
            /* don't do anything with stamina. */
        }
        else
        {
            /* regen stamina. */
            if (stamBar.stamina < stamBar.staminaTotal)
                stamBar.stamina++;
        }
    }
}

bool can_run(StaminaBar stamBar) {
    return stamBar.stamina > 0;
}
