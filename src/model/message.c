#include "message.h"

static char message_text[SYSTEM_MESSAGE_LENGTH + 1];
static UINT32 message_revision;
static volatile UINT32 message_ticks;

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
void show_system_message(const char *text, UINT32 duration)
{
    int index = 0;
    message_ticks = 0;
    if (text != 0 && duration != 0)
    {
        while (index < SYSTEM_MESSAGE_LENGTH && text[index] != '\0')
        {
            message_text[index] = text[index];
            index++;
        }
    }
    message_text[index] = '\0';
    message_revision++;
    if (index != 0)
        message_ticks = duration;
}

/*----- Function: clear_system_message -----
 PURPOSE: Hide the current gameplay message and stop its display timer.
 INPUT: Nothing.
 OUTPUT: Nothing.
*/
void clear_system_message(void)
{
    message_ticks = 0;
}

/*----- Function: tick_system_message -----
 PURPOSE: Reduce the gameplay message timer by one tick and hide the message
          when the timer reaches zero.
 INPUT: Nothing.
 OUTPUT: Nothing.
 ASSUMPTIONS: Called once per 1/70-second game tick.
*/
void tick_system_message(void)
{
    if (message_ticks != 0)
        message_ticks--;
}

/*----- Function: capture_system_message -----
 PURPOSE: Copy the current gameplay message text, revision and visibility into
          a rendering snapshot.
 INPUT: message(SystemMessage*): Address of the snapshot to populate.
 OUTPUT: Nothing.
 ASSUMPTIONS: The destination is valid. The caller retries the capture if a
              game tick changes the message while it is being copied.
*/
void capture_system_message(SystemMessage *message)
{
    int index;
    message->visible = message_ticks != 0;
    message->revision = message_revision;
    for (index = 0; index <= SYSTEM_MESSAGE_LENGTH; index++)
        message->text[index] = message_text[index];
}
