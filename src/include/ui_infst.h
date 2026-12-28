/* \fr3\source\ui\ui_scrns\ui_infst.c: the info strip, a title and a line of text shown over the current screen. Header name is ours. */
#ifndef UI_INFST_H
#define UI_INFST_H

#include <stddef.h>

extern void show_info_strip(wchar_t *title, wchar_t *message, int reset);
extern void hide_info_strip(void);
extern void set_info_strip_position(float y);
extern int get_info_strip_shown(void);

#endif
