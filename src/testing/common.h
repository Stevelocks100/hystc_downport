#ifndef TESTING_COMMON_H
#define TESTING_COMMON_H

#include "../include/types.h"

void begin_test_section(const char *title);
void show_number(const char *description, long expected, long actual);
int pause_tests(void);
UINT32 get_test_ticks(void);
void wait_test_ticks(UINT32 duration);

/*----- Function: set_keysound -----
 PURPOSE: Enable or disable the TOS keyboard click while preserving the other
          console settings.
 INPUT: enabled(bool): true to enable the keyboard click, or false to disable
        it.
 OUTPUT: bool: The previous keyboard click setting, with true meaning enabled.
 ASSUMPTIONS: Call from user mode so supervisor access can be entered and
              restored safely.
*/
bool set_keysound(bool enabled);

#endif
