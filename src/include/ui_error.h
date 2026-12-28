/* \fr3\source\ui\ui_scrns\ui_error.c: the error box, a dark full-screen graphic with a text object on it, shown over whatever module is
   up ("ui_error events"); RETURN closes it again. Header name is ours. */
#ifndef UI_ERROR_H
#define UI_ERROR_H

#include <ui_object.h>

extern void hide_ui_error_screen(void);
extern void error_screen_events(void);
extern int get_ui_error_screen_drawable(void);
extern void add_error_screen_to_current_module(UI_OBJECT *parent);

#endif
