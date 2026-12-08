#ifndef MESSAGE_H
#define MESSAGE_H

#include "../include/types.h"

#define SYSTEM_MESSAGE_COLUMNS 79
#define SYSTEM_MESSAGE_LINES 3
#define SYSTEM_MESSAGE_LENGTH (SYSTEM_MESSAGE_COLUMNS * SYSTEM_MESSAGE_LINES)

typedef struct {
    char text[SYSTEM_MESSAGE_LENGTH + 1];
    UINT32 revision;
    bool visible;
} SystemMessage;

/*----- Function: show_system_message -----
 PURPOSE: Replace the current gameplay message with a copy of the supplied text
          and start its display timer. Empty text or zero duration hides it.
 INPUT: text(const char*): Address of a null-terminated string to copy. At most
        237 characters are retained. NULL also hides the message.
        duration(UINT32): Display duration measured in 1/70-second ticks.
 OUTPUT: Nothing.
 ASSUMPTIONS: Calls do not overlap. The caller may change its string after this
              function returns. Newlines start new display lines.
*/
void show_system_message(const char *text, UINT32 duration);

/*----- Function: clear_system_message -----
 PURPOSE: Hide the current gameplay message and stop its display timer.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void clear_system_message(void);

/*----- Function: tick_system_message -----
 PURPOSE: Reduce the gameplay message timer by one tick and hide the message
          when the timer reaches zero.
 INPUT: Nothing.
 OUTPUT: Nothing.
 ASSUMPTIONS: Called once per 1/70-second game tick.
*/
void tick_system_message(void);

/*----- Function: capture_system_message -----
 PURPOSE: Copy the current gameplay message text, revision and visibility into
          a rendering snapshot.
 INPUT: message(SystemMessage*): Address of the snapshot to populate.
 OUTPUT: Nothing.
 ASSUMPTIONS: The destination is valid. The caller retries the capture if a
              game tick changes the message while it is being copied.
*/
void capture_system_message(SystemMessage *message);

#endif
