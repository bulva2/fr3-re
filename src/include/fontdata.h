/* \modules5\graphics\fontsys.c and pc\texfont.c: setting the font system up, and the fonts' characters. Header name is ours. */
#ifndef FONTDATA_H
#define FONTDATA_H

#include <stddef.h>
#include <texfont.h>

extern void initialise_font_system(int font_count);
extern int get_font_system_initialised(void);
extern FONT_TYPE *get_current_font(void);
extern FONT_TYPE *get_font_header_data(int font);
extern FONT_CHARACTER *get_font_character(int unicode_value);
extern int get_kerning_offset(wchar_t *ptr);
extern float draw_rotated_text(wchar_t *text, float x, float y, int render_mode, float rotation_origin_x, float rotation_origin_y,
	float angle);
extern void initialise_font_system_platform(void);
extern float draw_text_function(wchar_t *text, float x, float y, int render_mode, int rotate_text, float rotation_origin_x,
	float rotation_origin_y, float rotation_angle, int scale_text, float scale_origin_x, float scale_origin_y, float scale_value);

#endif
