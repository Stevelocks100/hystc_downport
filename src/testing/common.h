#ifndef TESTING_COMMON_H
#define TESTING_COMMON_H

#include "../include/types.h"

void begin_test_section(const char *title);
void show_number(const char *description, long expected, long actual);
int pause_tests(void);
UINT32 get_test_ticks(void);
void wait_test_ticks(UINT32 duration);

#endif
