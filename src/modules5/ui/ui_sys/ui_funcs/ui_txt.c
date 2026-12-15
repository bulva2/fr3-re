/* Object 184: the default functions for texts and fonts (the same object as ui_fns.c).
   \modules5\ui\ui_sys\ui_funcs\ui_txt.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>
#include <uicolour.h>

SET_UI_OBJECT_TEXT_FUNCTION fn_set_ui_object_text[NUM_UI_TYPES];
GET_UI_OBJECT_TEXT_FUNCTION fn_get_ui_object_text[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_text_enum[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_text_enum[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_text_render_mode[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_text_render_mode[NUM_UI_TYPES];
SET_UI_OBJECT_TEXT_FUNCTION fn_set_ui_object_add_text[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_text_justify[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_text_justify[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_text_rotation[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_text_rotation[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_text_word_wrap[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_text_word_wrap[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_tab_width[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_tab_width[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_font_type[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_font_type[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_font_size[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_font_size[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_font_size_end[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_font_size_end[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_font_size_start[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_font_size_start[NUM_UI_TYPES];
SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_font_colour[NUM_UI_TYPES];
SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_font_colour_end[NUM_UI_TYPES];
SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_font_colour_start[NUM_UI_TYPES];
GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_font_colour[NUM_UI_TYPES];
GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_font_colour_end[NUM_UI_TYPES];
GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_font_colour_start[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_highlighted_font_type[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_highlighted_font_type[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_font_size[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_font_size[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_font_size_end[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_font_size_end[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_font_size_start[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_font_size_start[NUM_UI_TYPES];
SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_highlighted_font_colour[NUM_UI_TYPES];
SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_highlighted_font_colour_end[NUM_UI_TYPES];
SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_highlighted_font_colour_start[NUM_UI_TYPES];
GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_highlighted_font_colour[NUM_UI_TYPES];
GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_highlighted_font_colour_end[NUM_UI_TYPES];
GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_highlighted_font_colour_start[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_selected_font_type[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_selected_font_type[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_font_size[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_font_size[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_font_size_end[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_font_size_end[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_font_size_start[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_font_size_start[NUM_UI_TYPES];
SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_selected_font_colour[NUM_UI_TYPES];
SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_selected_font_colour_end[NUM_UI_TYPES];
SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_selected_font_colour_start[NUM_UI_TYPES];
GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_selected_font_colour[NUM_UI_TYPES];
GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_selected_font_colour_end[NUM_UI_TYPES];
GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_selected_font_colour_start[NUM_UI_TYPES];

// FUNCTION: 0x481c80
void default_set_ui_object_text(UI_OBJECT *obj, wchar_t *text)
{
}

// FUNCTION: 0x481c90
wchar_t *default_get_ui_object_text(UI_OBJECT *obj)
{
	return 0;
}

// FUNCTION: 0x481ca0
void default_set_ui_object_add_text(UI_OBJECT *obj, wchar_t *text)
{
}

// FUNCTION: 0x481cb0
void default_set_ui_object_text_justify(UI_OBJECT *obj, int justify)
{
}

// FUNCTION: 0x481cc0
void default_set_ui_object_tab_width(UI_OBJECT *obj, float tab_width)
{
}

// FUNCTION: 0x481cd0
float default_get_ui_object_tab_width(UI_OBJECT *obj)
{
	return 0.0f;
}

// FUNCTION: 0x481ce0
void default_set_ui_object_font_size(UI_OBJECT *obj, float font_size)
{
}

// FUNCTION: 0x481cf0
float default_get_ui_object_font_size(UI_OBJECT *obj)
{
	return 0.0f;
}

// FUNCTION: 0x481d00
int default_get_ui_object_text_justify(UI_OBJECT *obj)
{
	return 0;
}

// FUNCTION: 0x481d10
void default_set_ui_object_font_type(UI_OBJECT *obj, int font)
{
}

// FUNCTION: 0x481d20
int default_get_ui_object_font_type(UI_OBJECT *obj)
{
	return 0;
}

// FUNCTION: 0x481d30
void default_set_ui_object_font_colour(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
}

// FUNCTION: 0x481d40
RGB_COLOUR default_get_ui_object_font_colour(UI_OBJECT *obj)
{
	return ui_colour_white;
}

// FUNCTION: 0x481d50
void set_ui_object_text_default_functions(void)
{
	int i;

	for (i = 0; i < NUM_UI_TYPES; i++)
	{
		fn_set_ui_object_text[i] = default_set_ui_object_text;
		fn_get_ui_object_text[i] = default_get_ui_object_text;
		fn_set_ui_object_text_enum[i] = default_set_ui_object_font_type;
		fn_get_ui_object_text_enum[i] = default_get_ui_object_font_type;
		fn_set_ui_object_text_render_mode[i] = default_set_ui_object_font_type;
		fn_get_ui_object_text_render_mode[i] = default_get_ui_object_font_type;
		fn_set_ui_object_add_text[i] = default_set_ui_object_add_text;
		fn_set_ui_object_text_justify[i] = default_set_ui_object_text_justify;
		fn_get_ui_object_text_justify[i] = default_get_ui_object_text_justify;
		fn_set_ui_object_text_rotation[i] = default_set_ui_object_tab_width;
		fn_get_ui_object_text_rotation[i] = default_get_ui_object_tab_width;
		fn_set_ui_object_text_word_wrap[i] = default_set_ui_object_font_type;
		fn_get_ui_object_text_word_wrap[i] = default_get_ui_object_font_type;
		fn_set_ui_object_tab_width[i] = default_set_ui_object_tab_width;
		fn_get_ui_object_tab_width[i] = default_get_ui_object_tab_width;
		fn_set_ui_object_font_type[i] = default_set_ui_object_font_type;
		fn_get_ui_object_font_type[i] = default_get_ui_object_font_type;
		fn_set_ui_object_font_size[i] = default_set_ui_object_font_size;
		fn_get_ui_object_font_size[i] = default_get_ui_object_font_size;
		fn_set_ui_object_font_size_end[i] = default_set_ui_object_font_size;
		fn_get_ui_object_font_size_end[i] = default_get_ui_object_font_size;
		fn_set_ui_object_font_size_start[i] = default_set_ui_object_font_size;
		fn_get_ui_object_font_size_start[i] = default_get_ui_object_font_size;
		fn_set_ui_object_font_colour[i] = default_set_ui_object_font_colour;
		fn_set_ui_object_font_colour_end[i] = default_set_ui_object_font_colour;
		fn_set_ui_object_font_colour_start[i] = default_set_ui_object_font_colour;
		fn_get_ui_object_font_colour[i] = default_get_ui_object_font_colour;
		fn_get_ui_object_font_colour_end[i] = default_get_ui_object_font_colour;
		fn_get_ui_object_font_colour_start[i] = default_get_ui_object_font_colour;
		fn_set_ui_object_highlighted_font_type[i] = default_set_ui_object_font_type;
		fn_get_ui_object_highlighted_font_type[i] = default_get_ui_object_font_type;
		fn_set_ui_object_highlighted_font_size[i] = default_set_ui_object_font_size;
		fn_get_ui_object_highlighted_font_size[i] = default_get_ui_object_font_size;
		fn_set_ui_object_highlighted_font_size_end[i] = default_set_ui_object_font_size;
		fn_get_ui_object_highlighted_font_size_end[i] = default_get_ui_object_font_size;
		fn_set_ui_object_highlighted_font_size_start[i] = default_set_ui_object_font_size;
		fn_get_ui_object_highlighted_font_size_start[i] = default_get_ui_object_font_size;
		fn_set_ui_object_highlighted_font_colour[i] = default_set_ui_object_font_colour;
		fn_set_ui_object_highlighted_font_colour_end[i] = default_set_ui_object_font_colour;
		fn_set_ui_object_highlighted_font_colour_start[i] = default_set_ui_object_font_colour;
		fn_get_ui_object_highlighted_font_colour[i] = default_get_ui_object_font_colour;
		fn_get_ui_object_highlighted_font_colour_end[i] = default_get_ui_object_font_colour;
		fn_get_ui_object_highlighted_font_colour_start[i] = default_get_ui_object_font_colour;
		fn_set_ui_object_selected_font_type[i] = default_set_ui_object_font_type;
		fn_get_ui_object_selected_font_type[i] = default_get_ui_object_font_type;
		fn_set_ui_object_selected_font_size[i] = default_set_ui_object_font_size;
		fn_get_ui_object_selected_font_size[i] = default_get_ui_object_font_size;
		fn_set_ui_object_selected_font_size_end[i] = default_set_ui_object_font_size;
		fn_get_ui_object_selected_font_size_end[i] = default_get_ui_object_font_size;
		fn_set_ui_object_selected_font_size_start[i] = default_set_ui_object_font_size;
		fn_get_ui_object_selected_font_size_start[i] = default_get_ui_object_font_size;
		fn_set_ui_object_selected_font_colour[i] = default_set_ui_object_font_colour;
		fn_set_ui_object_selected_font_colour_end[i] = default_set_ui_object_font_colour;
		fn_set_ui_object_selected_font_colour_start[i] = default_set_ui_object_font_colour;
		fn_get_ui_object_selected_font_colour[i] = default_get_ui_object_font_colour;
		fn_get_ui_object_selected_font_colour_end[i] = default_get_ui_object_font_colour;
		fn_get_ui_object_selected_font_colour_start[i] = default_get_ui_object_font_colour;
	}
}
