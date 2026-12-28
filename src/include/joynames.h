/* joynames.c: the joysticks that were connected when the game started: their identifiers and names. Header name is ours. */
#ifndef JOYNAMES_H
#define JOYNAMES_H

#include <guid.h>

extern void initialise_joystick_list(void);
extern void deinitialise_joystick_list(void);
extern int get_joystick_list_count(void);
extern GUID *get_joystick_list_guid(int index);
extern char *get_joystick_list_name(int index);
extern int find_joystick_in_list(GUID *guid);

#endif
