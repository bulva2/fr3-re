/* \modules5\input\pc\ctrl_db.c: tying an action of the game to a control of a joystick. The rest is in ctrl_db.h. Header name is ours. */
#ifndef CTRL_ACT_H
#define CTRL_ACT_H

#include <control.h>
#include <windows.h>

extern int set_controller_action_event(GUID *guid, const char *name, INPUT_EVENT_FUNCTION function, EVENT_TYPE event_type, int player);

#endif
