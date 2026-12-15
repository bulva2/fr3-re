/* Object 182: the default functions for colours (the same object as ui_flags.c).
   \modules5\ui\ui_sys\ui_funcs\ui_color.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>
#include <uicolour.h>

SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_colour[NUM_UI_TYPES];
SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_colour_end[NUM_UI_TYPES];
SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_colour_start[NUM_UI_TYPES];
GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_colour[NUM_UI_TYPES];
GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_colour_end[NUM_UI_TYPES];
GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_colour_start[NUM_UI_TYPES];
SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_highlighted_colour[NUM_UI_TYPES];
SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_highlighted_colour_end[NUM_UI_TYPES];
SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_highlighted_colour_start[NUM_UI_TYPES];
GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_highlighted_colour[NUM_UI_TYPES];
GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_highlighted_colour_end[NUM_UI_TYPES];
GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_highlighted_colour_start[NUM_UI_TYPES];
SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_selected_colour[NUM_UI_TYPES];
SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_selected_colour_end[NUM_UI_TYPES];
SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_selected_colour_start[NUM_UI_TYPES];
GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_selected_colour[NUM_UI_TYPES];
GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_selected_colour_end[NUM_UI_TYPES];
GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_selected_colour_start[NUM_UI_TYPES];
SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_colour_gradient[NUM_UI_TYPES];
SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_colour_gradient_end[NUM_UI_TYPES];
SET_UI_OBJECT_COLOUR_FUNCTION fn_set_ui_object_colour_gradient_start[NUM_UI_TYPES];
GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_colour_gradient[NUM_UI_TYPES];
GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_colour_gradient_end[NUM_UI_TYPES];
GET_UI_OBJECT_COLOUR_FUNCTION fn_get_ui_object_colour_gradient_start[NUM_UI_TYPES];

// FUNCTION: 0x4819b0
void default_set_ui_object_colour(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
}

// FUNCTION: 0x4819c0
RGB_COLOUR default_get_ui_object_colour(UI_OBJECT *obj)
{
	return default_selected_text_colour;
}

// FUNCTION: 0x4819d0
void set_ui_object_colour_default_functions(void)
{
	int i;

	for (i = 0; i < NUM_UI_TYPES; i++)
	{
		fn_set_ui_object_colour[i] = default_set_ui_object_colour;
		fn_set_ui_object_colour_end[i] = default_set_ui_object_colour;
		fn_set_ui_object_colour_start[i] = default_set_ui_object_colour;
		fn_get_ui_object_colour[i] = default_get_ui_object_colour;
		fn_get_ui_object_colour_end[i] = default_get_ui_object_colour;
		fn_get_ui_object_colour_start[i] = default_get_ui_object_colour;
		fn_set_ui_object_highlighted_colour[i] = default_set_ui_object_colour;
		fn_set_ui_object_highlighted_colour_end[i] = default_set_ui_object_colour;
		fn_set_ui_object_highlighted_colour_start[i] = default_set_ui_object_colour;
		fn_get_ui_object_highlighted_colour[i] = default_get_ui_object_colour;
		fn_get_ui_object_highlighted_colour_end[i] = default_get_ui_object_colour;
		fn_get_ui_object_highlighted_colour_start[i] = default_get_ui_object_colour;
		fn_set_ui_object_selected_colour[i] = default_set_ui_object_colour;
		fn_set_ui_object_selected_colour_end[i] = default_set_ui_object_colour;
		fn_set_ui_object_selected_colour_start[i] = default_set_ui_object_colour;
		fn_get_ui_object_selected_colour[i] = default_get_ui_object_colour;
		fn_get_ui_object_selected_colour_end[i] = default_get_ui_object_colour;
		fn_get_ui_object_selected_colour_start[i] = default_get_ui_object_colour;
		fn_set_ui_object_colour_gradient[i] = default_set_ui_object_colour;
		fn_set_ui_object_colour_gradient_end[i] = default_set_ui_object_colour;
		fn_set_ui_object_colour_gradient_start[i] = default_set_ui_object_colour;
		fn_get_ui_object_colour_gradient[i] = default_get_ui_object_colour;
		fn_get_ui_object_colour_gradient_end[i] = default_get_ui_object_colour;
		fn_get_ui_object_colour_gradient_start[i] = default_get_ui_object_colour;
	}
}
