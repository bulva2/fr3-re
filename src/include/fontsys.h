/* \modules5\graphics\fontsys.c: the font system. Header name is ours; names are FR2's. */
#ifndef FONTSYS_H
#define FONTSYS_H

#include <stddef.h>
#include <rgb.h>

extern void set_font_type(int font);
extern int get_font_type(void);
extern int get_font_type_loaded(int font);
extern void save_current_font(void);
extern void restore_current_font(void);
extern float get_font_string_length(wchar_t *string);
extern float get_font_string_length_virtual(wchar_t *string);
extern float draw_text(wchar_t *text, float x, float y, int render_mode);
extern float draw_text_virtual(wchar_t *text, float x, float y, int render_mode);
extern float get_font_height(void);
extern void set_font_colour(RGB_COLOUR colour);
extern int get_text_width_limited_sub_string(wchar_t *sub_string, wchar_t *string, float max_width, wchar_t **next_ptr);
extern int get_text_tab_limited_sub_string(wchar_t *sub_string, wchar_t *string, wchar_t **next_ptr);
extern float draw_scaled_text(wchar_t *text, float x, float y, int render_mode, float scale_origin_x, float scale_origin_y, float scale_value);
extern float draw_rotated_scaled_text(wchar_t *text, float x, float y, int render_mode, float rotation_origin_x, float rotation_origin_y, float angle, float scale_origin_x, float scale_origin_y, float scale_value);

#endif
