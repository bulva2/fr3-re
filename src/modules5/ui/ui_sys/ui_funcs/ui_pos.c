/* Object 187: the default functions for positions.
   \modules5\ui\ui_sys\ui_funcs\ui_pos.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_x[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_x[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_y[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_y[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_x_end[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_x_end[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_y_end[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_y_end[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_x_start[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_x_start[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_y_start[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_y_start[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_cx[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_cx[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_cy[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_cy[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_x[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_x[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_y[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_y[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_x_end[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_x_end[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_y_end[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_y_end[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_x_start[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_x_start[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_y_start[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_y_start[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_x[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_x[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_y[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_y[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_x_end[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_x_end[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_y_end[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_y_end[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_x_start[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_x_start[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_y_start[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_y_start[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_cx[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_cx[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_highlighted_cy[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_highlighted_cy[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_highlighted_x[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_highlighted_x[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_highlighted_y[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_highlighted_y[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_highlighted_x_end[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_highlighted_x_end[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_highlighted_y_end[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_highlighted_y_end[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_highlighted_x_start[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_highlighted_x_start[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_highlighted_y_start[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_highlighted_y_start[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_x[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_x[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_y[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_y[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_x_end[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_x_end[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_y_end[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_y_end[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_x_start[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_x_start[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_y_start[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_y_start[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_cx[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_cx[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_selected_cy[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_selected_cy[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_selected_x[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_selected_x[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_selected_y[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_selected_y[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_selected_x_end[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_selected_x_end[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_selected_y_end[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_selected_y_end[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_selected_x_start[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_selected_x_start[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_virtual_selected_y_start[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_virtual_selected_y_start[NUM_UI_TYPES];

// FUNCTION: 0x4820d0
void default_set_ui_object_xy(UI_OBJECT *obj, float x)
{
}

// FUNCTION: 0x4820e0
float default_get_ui_object_xy(UI_OBJECT *obj)
{
	return 0.0f;
}

// FUNCTION: 0x4820f0
void set_ui_object_position_default_functions(void)
{
	int i;

	for (i = 0; i < NUM_UI_TYPES; i++)
	{
		fn_set_ui_object_x[i] = default_set_ui_object_xy;
		fn_get_ui_object_x[i] = default_get_ui_object_xy;
		fn_set_ui_object_y[i] = default_set_ui_object_xy;
		fn_get_ui_object_y[i] = default_get_ui_object_xy;
		fn_set_ui_object_x_end[i] = default_set_ui_object_xy;
		fn_get_ui_object_x_end[i] = default_get_ui_object_xy;
		fn_set_ui_object_y_end[i] = default_set_ui_object_xy;
		fn_get_ui_object_y_end[i] = default_get_ui_object_xy;
		fn_set_ui_object_x_start[i] = default_set_ui_object_xy;
		fn_get_ui_object_x_start[i] = default_get_ui_object_xy;
		fn_set_ui_object_y_start[i] = default_set_ui_object_xy;
		fn_get_ui_object_y_start[i] = default_get_ui_object_xy;
		fn_set_ui_object_cx[i] = default_set_ui_object_xy;
		fn_get_ui_object_cx[i] = default_get_ui_object_xy;
		fn_set_ui_object_cy[i] = default_set_ui_object_xy;
		fn_get_ui_object_cy[i] = default_get_ui_object_xy;
		fn_set_ui_object_virtual_x[i] = default_set_ui_object_xy;
		fn_get_ui_object_virtual_x[i] = default_get_ui_object_xy;
		fn_set_ui_object_virtual_y[i] = default_set_ui_object_xy;
		fn_get_ui_object_virtual_y[i] = default_get_ui_object_xy;
		fn_set_ui_object_virtual_x_end[i] = default_set_ui_object_xy;
		fn_get_ui_object_virtual_x_end[i] = default_get_ui_object_xy;
		fn_set_ui_object_virtual_y_end[i] = default_set_ui_object_xy;
		fn_get_ui_object_virtual_y_end[i] = default_get_ui_object_xy;
		fn_set_ui_object_virtual_x_start[i] = default_set_ui_object_xy;
		fn_get_ui_object_virtual_x_start[i] = default_get_ui_object_xy;
		fn_set_ui_object_virtual_y_start[i] = default_set_ui_object_xy;
		fn_get_ui_object_virtual_y_start[i] = default_get_ui_object_xy;
		fn_set_ui_object_highlighted_x[i] = default_set_ui_object_xy;
		fn_get_ui_object_highlighted_x[i] = default_get_ui_object_xy;
		fn_set_ui_object_highlighted_y[i] = default_set_ui_object_xy;
		fn_get_ui_object_highlighted_y[i] = default_get_ui_object_xy;
		fn_set_ui_object_highlighted_x_end[i] = default_set_ui_object_xy;
		fn_get_ui_object_highlighted_x_end[i] = default_get_ui_object_xy;
		fn_set_ui_object_highlighted_y_end[i] = default_set_ui_object_xy;
		fn_get_ui_object_highlighted_y_end[i] = default_get_ui_object_xy;
		fn_set_ui_object_highlighted_x_start[i] = default_set_ui_object_xy;
		fn_get_ui_object_highlighted_x_start[i] = default_get_ui_object_xy;
		fn_set_ui_object_highlighted_y_start[i] = default_set_ui_object_xy;
		fn_get_ui_object_highlighted_y_start[i] = default_get_ui_object_xy;
		fn_set_ui_object_highlighted_cx[i] = default_set_ui_object_xy;
		fn_get_ui_object_highlighted_cx[i] = default_get_ui_object_xy;
		fn_set_ui_object_highlighted_cy[i] = default_set_ui_object_xy;
		fn_get_ui_object_highlighted_cy[i] = default_get_ui_object_xy;
		fn_set_ui_object_virtual_highlighted_x[i] = default_set_ui_object_xy;
		fn_get_ui_object_virtual_highlighted_x[i] = default_get_ui_object_xy;
		fn_set_ui_object_virtual_highlighted_y[i] = default_set_ui_object_xy;
		fn_get_ui_object_virtual_highlighted_y[i] = default_get_ui_object_xy;
		fn_set_ui_object_virtual_highlighted_x_end[i] = default_set_ui_object_xy;
		fn_get_ui_object_virtual_highlighted_x_end[i] = default_get_ui_object_xy;
		fn_set_ui_object_virtual_highlighted_y_end[i] = default_set_ui_object_xy;
		fn_get_ui_object_virtual_highlighted_y_end[i] = default_get_ui_object_xy;
		fn_set_ui_object_virtual_highlighted_x_start[i] = default_set_ui_object_xy;
		fn_get_ui_object_virtual_highlighted_x_start[i] = default_get_ui_object_xy;
		fn_set_ui_object_virtual_highlighted_y_start[i] = default_set_ui_object_xy;
		fn_get_ui_object_virtual_highlighted_y_start[i] = default_get_ui_object_xy;
		fn_set_ui_object_selected_x[i] = default_set_ui_object_xy;
		fn_get_ui_object_selected_x[i] = default_get_ui_object_xy;
		fn_set_ui_object_selected_y[i] = default_set_ui_object_xy;
		fn_get_ui_object_selected_y[i] = default_get_ui_object_xy;
		fn_set_ui_object_selected_x_end[i] = default_set_ui_object_xy;
		fn_get_ui_object_selected_x_end[i] = default_get_ui_object_xy;
		fn_set_ui_object_selected_y_end[i] = default_set_ui_object_xy;
		fn_get_ui_object_selected_y_end[i] = default_get_ui_object_xy;
		fn_set_ui_object_selected_x_start[i] = default_set_ui_object_xy;
		fn_get_ui_object_selected_x_start[i] = default_get_ui_object_xy;
		fn_set_ui_object_selected_y_start[i] = default_set_ui_object_xy;
		fn_get_ui_object_selected_y_start[i] = default_get_ui_object_xy;
		fn_set_ui_object_selected_cx[i] = default_set_ui_object_xy;
		fn_get_ui_object_selected_cx[i] = default_get_ui_object_xy;
		fn_set_ui_object_selected_cy[i] = default_set_ui_object_xy;
		fn_get_ui_object_selected_cy[i] = default_get_ui_object_xy;
		fn_set_ui_object_virtual_selected_x[i] = default_set_ui_object_xy;
		fn_get_ui_object_virtual_selected_x[i] = default_get_ui_object_xy;
		fn_set_ui_object_virtual_selected_y[i] = default_set_ui_object_xy;
		fn_get_ui_object_virtual_selected_y[i] = default_get_ui_object_xy;
		fn_set_ui_object_virtual_selected_x_end[i] = default_set_ui_object_xy;
		fn_get_ui_object_virtual_selected_x_end[i] = default_get_ui_object_xy;
		fn_set_ui_object_virtual_selected_y_end[i] = default_set_ui_object_xy;
		fn_get_ui_object_virtual_selected_y_end[i] = default_get_ui_object_xy;
		fn_set_ui_object_virtual_selected_x_start[i] = default_set_ui_object_xy;
		fn_get_ui_object_virtual_selected_x_start[i] = default_get_ui_object_xy;
		fn_set_ui_object_virtual_selected_y_start[i] = default_set_ui_object_xy;
		fn_get_ui_object_virtual_selected_y_start[i] = default_get_ui_object_xy;
	}
}
