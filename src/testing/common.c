#include "common.h"
#include <stdio.h>
#include <osbind.h>

void begin_test_section(const char *title)
{
    Cconws("\033E");
    printf("%s\n\n", title);
}

void show_number(const char *description, long expected, long actual)
{
    printf("%s\n", description);
    printf("  Expected: %ld    Actual: %ld\n", expected, actual);
}

int pause_tests(void)
{
    long key;

    key = Crawcin();
    return (int)(key & 0xFF);
}

UINT32 get_test_ticks(void)
{
    long previous;
    UINT32 ticks;

    previous = Super(0);
    ticks = *(volatile UINT32 *)0x462;
    Super(previous);
    return ticks;
}

void wait_test_ticks(UINT32 duration)
{
    UINT32 started;

    started = get_test_ticks();
    while (get_test_ticks() - started < duration)
    {
        /* The normal TOS VBL continues to run. */
    }
}

/*----- Function: set_keysound -----
 PURPOSE: Enable or disable the TOS keyboard click while preserving the other
          console settings.
 INPUT: enabled(bool): true to enable the keyboard click, or false to disable
        it.
 OUTPUT: bool: The previous keyboard click setting, with true meaning enabled.
 ASSUMPTIONS: Call from user mode so supervisor access can be entered and
              restored safely.
*/
bool set_keysound(bool enabled)
{
    volatile UINT8 *conterm;
    long previous;
    bool was_enabled;
    conterm = (volatile UINT8 *)0x484;
    previous = Super(0);
    was_enabled = (*conterm & 1) != 0;
    if (enabled)
        *conterm |= 1;
    else
        *conterm &= 0xFE;
    Super(previous);
    return was_enabled;
}
