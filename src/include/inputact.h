/* Setting the functions that input events call, and reading a key directly (event.c, keyboard.c). Header name is ours. */
#ifndef INPUTACT_H
#define INPUTACT_H

#include <control.h>

extern void activate_global_input_event(int player_index, EVENT_TYPE event_type, INPUT_EVENT_FUNCTION function, int custom_data, int pass_on);
extern int is_key_down(int key);

#endif
