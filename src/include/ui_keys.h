/* ui_init.c: moving through the menus with the keys, and the events of the second player. Header name is ours. */
#ifndef UI_KEYS_H
#define UI_KEYS_H

#include <control.h>

extern void ui_player_two_events(void);
extern void ui_up(EVENT *ev);
extern void ui_down(EVENT *ev);
extern void ui_left(EVENT *ev);
extern void ui_right(EVENT *ev);

#endif
