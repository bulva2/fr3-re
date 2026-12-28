/* \modules5\input\pc\event.c: passes the events of the keyboard, mouse and joysticks to the functions set for them: the global ones
   first, then the input capture function, then the control objects'. Header name is ours. */
#ifndef EVENT_H
#define EVENT_H

#include <control.h>

extern void deactivate_global_input_event(int player_index, EVENT_TYPE event_type);
extern void disable_events(void);

#endif
