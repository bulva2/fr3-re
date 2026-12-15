/* \modules5\graphics\fontsys.c: the font system. Header name is ours; names are FR2's. */
#ifndef FONTSYS_H
#define FONTSYS_H

#include <stddef.h>

extern void set_font_type(int font);
extern int get_font_type(void);
extern void save_current_font(void);
extern void restore_current_font(void);
extern float get_font_string_length(wchar_t *string);
extern float get_font_height(void);

#endif
