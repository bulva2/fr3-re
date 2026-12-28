/* textbox.c: a text box the player types into, with a blinking cursor. Header name is ours. */
#ifndef TEXTBOX_H
#define TEXTBOX_H

#include <stddef.h>
#include <ui_object.h>

extern void initialise_text_box(UI_OBJECT *obj);
extern void add_text_to_text_box(UI_OBJECT *obj, wchar_t *text);
extern void delete_text_box_character(UI_OBJECT *obj);
extern void get_text_box_text(UI_OBJECT *obj, char *text);

#endif
