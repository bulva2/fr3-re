/* Object 206: basic objects' positions, for the normal, highlighted and selected states, in pixels or (virtual) as a part of the parent's size.
   \modules5\ui\ui_obj\basic\ba_pos.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <screen.h>
#include <ui_object.h>

// FUNCTION: 0x487330
void set_basic_ui_object_x(UI_OBJECT *obj, float x)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->x_end = x;
	basic->x_start = x;
	basic->precalc_x = x;
	basic->highlighted_x_end = x;
	basic->highlighted_x_start = x;
	basic->precalc_highlighted_x = x;
	basic->selected_x_end = x;
	basic->selected_x_start = x;
	basic->precalc_selected_x = x;
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x487370
float raw_get_basic_ui_object_x(UI_OBJECT *obj)
{
	float x;
	float px = 0.0f;
	BASIC_UI_OBJECT *basic = obj->data.basic;

	if (basic->parent)
		px = get_ui_object_x_wrt_state(basic->parent);
	if (basic->animating_flag[UI_TIME_POSITION])
		x = fn_get_ui_object_position_t_value[obj->type](obj) * (basic->x_end - basic->x_start) + basic->x_start;
	else
		x = basic->x_start;
	if (basic->virtual_coords)
	{
		if (basic->parent)
			x *= get_ui_object_x_size_wrt_state(basic->parent);
		else
			x *= get_screen_width(main_screen);
	}
	return x + px;
}

// FUNCTION: 0x487410
float get_basic_ui_object_x(UI_OBJECT *obj)
{
	return obj->data.basic->precalc_x;
}

// FUNCTION: 0x487420
void set_basic_ui_object_y(UI_OBJECT *obj, float y)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->y_end = y;
	basic->y_start = y;
	basic->precalc_y = y;
	basic->highlighted_y_end = y;
	basic->highlighted_y_start = y;
	basic->precalc_highlighted_y = y;
	basic->selected_y_end = y;
	basic->selected_y_start = y;
	basic->precalc_selected_y = y;
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x487460
float raw_get_basic_ui_object_y(UI_OBJECT *obj)
{
	float y;
	float py = 0.0f;
	BASIC_UI_OBJECT *basic = obj->data.basic;

	if (basic->parent)
		py = get_ui_object_y_wrt_state(basic->parent);
	if (basic->animating_flag[UI_TIME_POSITION])
		y = fn_get_ui_object_position_t_value[obj->type](obj) * (basic->y_end - basic->y_start) + basic->y_start;
	else
		y = basic->y_start;
	if (basic->virtual_coords)
	{
		if (basic->parent)
			y *= get_ui_object_y_size_wrt_state(basic->parent);
		else
			y *= get_screen_height(main_screen);
	}
	return y + py;
}

// FUNCTION: 0x487500
float get_basic_ui_object_y(UI_OBJECT *obj)
{
	return obj->data.basic->precalc_y;
}

// FUNCTION: 0x487510
void set_basic_ui_object_x_end(UI_OBJECT *obj, float x)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->x_end = x;
	basic->highlighted_x_end = x;
	basic->selected_x_end = x;
	fn_set_ui_object_animating_position_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x487550
float get_basic_ui_object_x_end(UI_OBJECT *obj)
{
	return obj->data.basic->x_end;
}

// FUNCTION: 0x487560
void set_basic_ui_object_y_end(UI_OBJECT *obj, float y)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->y_end = y;
	basic->highlighted_y_end = y;
	basic->selected_y_end = y;
	fn_set_ui_object_animating_position_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x4875a0
float get_basic_ui_object_y_end(UI_OBJECT *obj)
{
	return obj->data.basic->y_end;
}

// FUNCTION: 0x4875b0
void set_basic_ui_object_x_start(UI_OBJECT *obj, float x)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->x_start = x;
	basic->precalc_x = x;
	basic->highlighted_x_start = x;
	basic->precalc_highlighted_x = x;
	basic->selected_x_start = x;
	basic->precalc_selected_x = x;
	fn_set_ui_object_animating_position_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x4875f0
float get_basic_ui_object_x_start(UI_OBJECT *obj)
{
	return obj->data.basic->x_start;
}

// FUNCTION: 0x487600
void set_basic_ui_object_y_start(UI_OBJECT *obj, float y)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->y_start = y;
	basic->precalc_y = y;
	basic->highlighted_y_start = y;
	basic->precalc_highlighted_y = y;
	basic->selected_y_start = y;
	basic->precalc_selected_y = y;
	fn_set_ui_object_animating_position_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x487640
float get_basic_ui_object_y_start(UI_OBJECT *obj)
{
	return obj->data.basic->y_start;
}

// FUNCTION: 0x487650
void set_basic_ui_object_virtual_x(UI_OBJECT *obj, float x)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->x_end = x;
	basic->x_start = x;
	basic->highlighted_x_end = x;
	basic->highlighted_x_start = x;
	basic->selected_x_end = x;
	basic->selected_x_start = x;
	if (basic->parent)
		basic->precalc_x = x * get_ui_object_x_size_wrt_state(basic->parent);
	else
		basic->precalc_x = x * get_screen_width(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x4876c0
float get_basic_ui_object_virtual_x(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float px;
	float x;

	if (basic->virtual_coords)
		return basic->x_start;
	if (basic->parent)
	{
		px = fn_get_ui_object_x[obj->type](obj);
		px -= get_ui_object_x_wrt_state(basic->parent);
		x = px / get_ui_object_x_size_wrt_state(basic->parent);
	}
	else
	{
		px = fn_get_ui_object_x[obj->type](obj);
		x = px / get_screen_width(main_screen);
	}
	return x;
}

// FUNCTION: 0x487740
void set_basic_ui_object_virtual_y(UI_OBJECT *obj, float y)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->y_end = y;
	basic->y_start = y;
	basic->highlighted_y_end = y;
	basic->highlighted_y_start = y;
	basic->selected_y_end = y;
	basic->selected_y_start = y;
	if (basic->parent)
		basic->precalc_y = y * get_ui_object_y_size_wrt_state(basic->parent);
	else
		basic->precalc_y = y * get_screen_height(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x4877b0
float get_basic_ui_object_virtual_y(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float py;
	float y;

	if (basic->virtual_coords)
		return basic->y_start;
	if (basic->parent)
	{
		py = fn_get_ui_object_x[obj->type](obj);
		py -= get_ui_object_y_wrt_state(basic->parent);
		y = py / get_ui_object_y_size_wrt_state(basic->parent);
	}
	else
	{
		py = fn_get_ui_object_y[obj->type](obj);
		y = py / get_screen_height(main_screen);
	}
	return y;
}

// FUNCTION: 0x487830
void set_basic_ui_object_virtual_x_end(UI_OBJECT *obj, float x)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->x_end = x;
	basic->highlighted_x_end = x;
	basic->selected_x_end = x;
	if (basic->parent)
		basic->precalc_x = x * get_ui_object_x_size_wrt_state(basic->parent);
	else
		basic->precalc_x = x * get_screen_width(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x487890
float get_basic_ui_object_virtual_x_end(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float px;
	float x;

	if (basic->virtual_coords)
		return basic->x_end;
	if (basic->parent)
	{
		px = fn_get_ui_object_x_end[obj->type](obj);
		px -= get_ui_object_x_wrt_state(basic->parent);
		x = px / get_ui_object_x_size_wrt_state(basic->parent);
	}
	else
	{
		px = fn_get_ui_object_x_end[obj->type](obj);
		x = px / get_screen_width(main_screen);
	}
	return x;
}

// FUNCTION: 0x487910
void set_basic_ui_object_virtual_y_end(UI_OBJECT *obj, float y)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->y_end = y;
	basic->highlighted_y_end = y;
	basic->selected_y_end = y;
	if (basic->parent)
		basic->precalc_y = y * get_ui_object_y_size_wrt_state(basic->parent);
	else
		basic->precalc_y = y * get_screen_height(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x487970
float get_basic_ui_object_virtual_y_end(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float py;
	float y;

	if (basic->virtual_coords)
		return basic->y_end;
	if (basic->parent)
	{
		py = fn_get_ui_object_y_end[obj->type](obj);
		py -= get_ui_object_y_wrt_state(basic->parent);
		y = py / get_ui_object_y_size_wrt_state(basic->parent);
	}
	else
	{
		py = fn_get_ui_object_y_end[obj->type](obj);
		y = py / get_screen_height(main_screen);
	}
	return y;
}

// FUNCTION: 0x4879f0
void set_basic_ui_object_virtual_x_start(UI_OBJECT *obj, float x)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->x_start = x;
	basic->highlighted_x_start = x;
	basic->selected_x_start = x;
	if (basic->parent)
		basic->precalc_x = x * get_ui_object_x_size_wrt_state(basic->parent);
	else
		basic->precalc_x = x * get_screen_width(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x487a50
float get_basic_ui_object_virtual_x_start(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float px;
	float x;

	if (basic->virtual_coords)
		return basic->x_start;
	if (basic->parent)
	{
		px = fn_get_ui_object_x_end[obj->type](obj);
		px -= get_ui_object_x_wrt_state(basic->parent);
		x = px / get_ui_object_x_size_wrt_state(basic->parent);
	}
	else
	{
		px = fn_get_ui_object_x_start[obj->type](obj);
		x = px / get_screen_width(main_screen);
	}
	return x;
}

// FUNCTION: 0x487ad0
void set_basic_ui_object_virtual_y_start(UI_OBJECT *obj, float y)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->y_start = y;
	basic->highlighted_y_start = y;
	basic->selected_y_start = y;
	if (basic->parent)
		basic->precalc_y = y * get_ui_object_y_size_wrt_state(basic->parent);
	else
		basic->precalc_y = y * get_screen_height(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x487b30
float get_basic_ui_object_virtual_y_start(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float py;
	float y;

	if (basic->virtual_coords)
		return basic->y_start;
	if (basic->parent)
	{
		py = fn_get_ui_object_y_end[obj->type](obj);
		py -= get_ui_object_y_wrt_state(basic->parent);
		y = py / get_ui_object_y_size_wrt_state(basic->parent);
	}
	else
	{
		py = fn_get_ui_object_y_start[obj->type](obj);
		y = py / get_screen_height(main_screen);
	}
	return y;
}

// FUNCTION: 0x487bb0
void set_basic_ui_object_highlighted_x(UI_OBJECT *obj, float x)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->highlighted_x_end = x;
	basic->highlighted_x_start = x;
	basic->precalc_highlighted_x = x;
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x487bd0
float raw_get_basic_ui_object_highlighted_x(UI_OBJECT *obj)
{
	float x;
	float px = 0.0f;
	BASIC_UI_OBJECT *basic = obj->data.basic;

	if (basic->parent)
		px = raw_get_basic_ui_object_highlighted_x(basic->parent);
	if (basic->animating_flag[UI_TIME_POSITION])
		x = fn_get_ui_object_position_t_value[obj->type](obj) * (basic->highlighted_x_end - basic->highlighted_x_start) + basic->highlighted_x_start;
	else
		x = basic->highlighted_x_start;
	if (basic->virtual_coords)
	{
		if (basic->parent)
			x *= get_ui_object_x_size_wrt_state(basic->parent);
		else
			x *= get_screen_width(main_screen);
	}
	return x + px;
}

// FUNCTION: 0x487c70
float get_basic_ui_object_highlighted_x(UI_OBJECT *obj)
{
	return obj->data.basic->precalc_highlighted_x;
}

// FUNCTION: 0x487c80
void set_basic_ui_object_highlighted_y(UI_OBJECT *obj, float y)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->highlighted_y_end = y;
	basic->highlighted_y_start = y;
	basic->precalc_highlighted_y = y;
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x487ca0
float raw_get_basic_ui_object_highlighted_y(UI_OBJECT *obj)
{
	float y;
	float py = 0.0f;
	BASIC_UI_OBJECT *basic = obj->data.basic;

	if (basic->parent)
		py = raw_get_basic_ui_object_highlighted_y(basic->parent);
	if (basic->animating_flag[UI_TIME_POSITION])
		y = fn_get_ui_object_position_t_value[obj->type](obj) * (basic->highlighted_y_end - basic->highlighted_y_start) + basic->highlighted_y_start;
	else
		y = basic->highlighted_y_start;
	if (basic->virtual_coords)
	{
		if (basic->parent)
			y *= get_ui_object_y_size_wrt_state(basic->parent);
		else
			y *= get_screen_height(main_screen);
	}
	return y + py;
}

// FUNCTION: 0x487d40
float get_basic_ui_object_highlighted_y(UI_OBJECT *obj)
{
	return obj->data.basic->precalc_highlighted_y;
}

// FUNCTION: 0x487d50
void set_basic_ui_object_highlighted_x_end(UI_OBJECT *obj, float x)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->highlighted_x_end = x;
	fn_set_ui_object_animating_position_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x487d80
float get_basic_ui_object_highlighted_x_end(UI_OBJECT *obj)
{
	return obj->data.basic->highlighted_x_end;
}

// FUNCTION: 0x487d90
void set_basic_ui_object_highlighted_y_end(UI_OBJECT *obj, float y)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->highlighted_y_end = y;
	fn_set_ui_object_animating_position_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x487dc0
float get_basic_ui_object_highlighted_y_end(UI_OBJECT *obj)
{
	return obj->data.basic->highlighted_y_end;
}

// FUNCTION: 0x487dd0
void set_basic_ui_object_highlighted_x_start(UI_OBJECT *obj, float x)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->highlighted_x_start = x;
	basic->precalc_highlighted_x = x;
	fn_set_ui_object_animating_position_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x487e10
float get_basic_ui_object_highlighted_x_start(UI_OBJECT *obj)
{
	return obj->data.basic->highlighted_x_start;
}

// FUNCTION: 0x487e20
void set_basic_ui_object_highlighted_y_start(UI_OBJECT *obj, float y)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->highlighted_y_start = y;
	basic->precalc_highlighted_y = y;
	fn_set_ui_object_animating_position_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x487e60
float get_basic_ui_object_highlighted_y_start(UI_OBJECT *obj)
{
	return obj->data.basic->highlighted_y_start;
}

// FUNCTION: 0x487e70
void set_basic_ui_object_virtual_highlighted_x(UI_OBJECT *obj, float x)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->highlighted_x_end = x;
	basic->highlighted_x_start = x;
	if (basic->parent)
		basic->precalc_highlighted_x = x * get_ui_object_x_size_wrt_state(basic->parent);
	else
		basic->precalc_highlighted_x = x * get_screen_width(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x487ed0
float get_basic_ui_object_virtual_highlighted_x(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float px;
	float x;

	if (basic->virtual_coords)
		return basic->highlighted_x_start;
	if (basic->parent)
	{
		px = fn_get_ui_object_highlighted_x[obj->type](obj);
		px -= get_ui_object_x_wrt_state(basic->parent);
		x = px / get_ui_object_x_size_wrt_state(basic->parent);
	}
	else
	{
		px = fn_get_ui_object_highlighted_x[obj->type](obj);
		x = px / get_screen_width(main_screen);
	}
	return x;
}

// FUNCTION: 0x487f50
void set_basic_ui_object_virtual_highlighted_y(UI_OBJECT *obj, float y)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->highlighted_y_end = y;
	basic->highlighted_y_start = y;
	if (basic->parent)
		basic->precalc_highlighted_y = y * get_ui_object_y_size_wrt_state(basic->parent);
	else
		basic->precalc_highlighted_y = y * get_screen_height(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x487fb0
float get_basic_ui_object_virtual_highlighted_y(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float py;
	float y;

	if (basic->virtual_coords)
		return basic->y_start;
	if (basic->parent)
	{
		py = fn_get_ui_object_highlighted_y[obj->type](obj);
		py -= get_ui_object_y_wrt_state(basic->parent);
		y = py / get_ui_object_y_size_wrt_state(basic->parent);
	}
	else
	{
		py = fn_get_ui_object_highlighted_y[obj->type](obj);
		y = py / get_screen_height(main_screen);
	}
	return y;
}

// FUNCTION: 0x488030
void set_basic_ui_object_virtual_highlighted_x_end(UI_OBJECT *obj, float x)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->highlighted_x_end = x;
	if (basic->parent)
		basic->precalc_highlighted_x = x * get_ui_object_x_size_wrt_state(basic->parent);
	else
		basic->precalc_highlighted_x = x * get_screen_width(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x488090
float get_basic_ui_object_virtual_highlighted_x_end(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float px;
	float x;

	if (basic->virtual_coords)
		return basic->highlighted_x_end;
	if (basic->parent)
	{
		px = fn_get_ui_object_highlighted_x_end[obj->type](obj);
		px -= get_ui_object_x_wrt_state(basic->parent);
		x = px / get_ui_object_x_size_wrt_state(basic->parent);
	}
	else
	{
		px = fn_get_ui_object_highlighted_x_end[obj->type](obj);
		x = px / get_screen_width(main_screen);
	}
	return x;
}

// FUNCTION: 0x488110
void set_basic_ui_object_virtual_highlighted_y_end(UI_OBJECT *obj, float y)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->highlighted_y_end = y;
	if (basic->parent)
		basic->precalc_highlighted_y = y * get_ui_object_y_size_wrt_state(basic->parent);
	else
		basic->precalc_highlighted_y = y * get_screen_height(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x488170
float get_basic_ui_object_virtual_highlighted_y_end(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float py;
	float y;

	if (basic->virtual_coords)
		return basic->highlighted_y_end;
	if (basic->parent)
	{
		py = fn_get_ui_object_highlighted_y_end[obj->type](obj);
		py -= get_ui_object_y_wrt_state(basic->parent);
		y = py / get_ui_object_y_size_wrt_state(basic->parent);
	}
	else
	{
		py = fn_get_ui_object_highlighted_y_end[obj->type](obj);
		y = py / get_screen_height(main_screen);
	}
	return y;
}

// FUNCTION: 0x4881f0
void set_basic_ui_object_virtual_highlighted_x_start(UI_OBJECT *obj, float x)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->highlighted_x_start = x;
	if (basic->parent)
		basic->precalc_highlighted_x = x * get_ui_object_x_size_wrt_state(basic->parent);
	else
		basic->precalc_highlighted_x = x * get_screen_width(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x488250
float get_basic_ui_object_virtual_highlighted_x_start(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float px;
	float x;

	if (basic->virtual_coords)
		return basic->highlighted_x_start;
	if (basic->parent)
	{
		px = fn_get_ui_object_highlighted_x_start[obj->type](obj);
		px -= get_ui_object_x_wrt_state(basic->parent);
		x = px / get_ui_object_x_size_wrt_state(basic->parent);
	}
	else
	{
		px = fn_get_ui_object_highlighted_x_start[obj->type](obj);
		x = px / get_screen_width(main_screen);
	}
	return x;
}

// FUNCTION: 0x4882d0
void set_basic_ui_object_virtual_highlighted_y_start(UI_OBJECT *obj, float y)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->highlighted_y_start = y;
	if (basic->parent)
		basic->precalc_highlighted_y = y * get_ui_object_y_size_wrt_state(basic->parent);
	else
		basic->precalc_highlighted_y = y * get_screen_height(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x488330
float get_basic_ui_object_virtual_highlighted_y_start(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float py;
	float y;

	if (basic->virtual_coords)
		return basic->highlighted_y_start;
	if (basic->parent)
	{
		py = fn_get_ui_object_highlighted_y_start[obj->type](obj);
		py -= get_ui_object_y_wrt_state(basic->parent);
		y = py / get_ui_object_y_size_wrt_state(basic->parent);
	}
	else
	{
		py = fn_get_ui_object_highlighted_y_start[obj->type](obj);
		y = py / get_screen_height(main_screen);
	}
	return y;
}

// FUNCTION: 0x4883b0
void set_basic_ui_object_selected_x(UI_OBJECT *obj, float x)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->selected_x_end = x;
	basic->selected_x_start = x;
	basic->precalc_selected_x = x;
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x4883d0
float raw_get_basic_ui_object_selected_x(UI_OBJECT *obj)
{
	float x;
	float px = 0.0f;
	BASIC_UI_OBJECT *basic = obj->data.basic;

	if (basic->parent)
		px = get_ui_object_x_wrt_state(basic->parent);
	if (basic->animating_flag[UI_TIME_POSITION])
		x = fn_get_ui_object_position_t_value[obj->type](obj) * (basic->selected_x_end - basic->selected_x_start) + basic->selected_x_start;
	else
		x = basic->selected_x_start;
	if (basic->virtual_coords)
	{
		if (basic->parent)
			x *= get_ui_object_x_size_wrt_state(basic->parent);
		else
			x *= get_screen_width(main_screen);
	}
	return x + px;
}

// FUNCTION: 0x488470
float get_basic_ui_object_selected_x(UI_OBJECT *obj)
{
	return obj->data.basic->precalc_selected_x;
}

// FUNCTION: 0x488480
void set_basic_ui_object_selected_y(UI_OBJECT *obj, float y)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->selected_y_end = y;
	basic->selected_y_start = y;
	basic->precalc_selected_y = y;
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x4884a0
float raw_get_basic_ui_object_selected_y(UI_OBJECT *obj)
{
	float y;
	float py = 0.0f;
	BASIC_UI_OBJECT *basic = obj->data.basic;

	if (basic->parent)
		py = get_ui_object_y_wrt_state(basic->parent);
	if (basic->animating_flag[UI_TIME_POSITION])
		y = fn_get_ui_object_position_t_value[obj->type](obj) * (basic->selected_y_end - basic->selected_y_start) + basic->selected_y_start;
	else
		y = basic->selected_y_start;
	if (basic->virtual_coords)
	{
		if (basic->parent)
			y *= get_ui_object_y_size_wrt_state(basic->parent);
		else
			y *= get_screen_height(main_screen);
	}
	return y + py;
}

// FUNCTION: 0x488540
float get_basic_ui_object_selected_y(UI_OBJECT *obj)
{
	return obj->data.basic->precalc_selected_y;
}

// FUNCTION: 0x488550
void set_basic_ui_object_selected_x_end(UI_OBJECT *obj, float x)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->selected_x_end = x;
	fn_set_ui_object_animating_position_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x488580
float get_basic_ui_object_selected_x_end(UI_OBJECT *obj)
{
	return obj->data.basic->selected_x_end;
}

// FUNCTION: 0x488590
void set_basic_ui_object_selected_y_end(UI_OBJECT *obj, float y)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->selected_y_end = y;
	fn_set_ui_object_animating_position_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x4885c0
float get_basic_ui_object_selected_y_end(UI_OBJECT *obj)
{
	return obj->data.basic->selected_y_end;
}

// FUNCTION: 0x4885d0
void set_basic_ui_object_selected_x_start(UI_OBJECT *obj, float x)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->selected_x_start = x;
	basic->precalc_selected_x = x;
	fn_set_ui_object_animating_position_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x488610
float get_basic_ui_object_selected_x_start(UI_OBJECT *obj)
{
	return obj->data.basic->selected_x_start;
}

// FUNCTION: 0x488620
void set_basic_ui_object_selected_y_start(UI_OBJECT *obj, float y)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->selected_y_start = y;
	basic->precalc_selected_y = y;
	fn_set_ui_object_animating_position_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x488660
float get_basic_ui_object_selected_y_start(UI_OBJECT *obj)
{
	return obj->data.basic->selected_y_start;
}

// FUNCTION: 0x488670
void set_basic_ui_object_virtual_selected_x(UI_OBJECT *obj, float x)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->selected_x_end = x;
	basic->selected_x_start = x;
	if (basic->parent)
		basic->precalc_selected_x = x * get_ui_object_x_size_wrt_state(basic->parent);
	else
		basic->precalc_selected_x = x * get_screen_width(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x4886d0
float get_basic_ui_object_virtual_selected_x(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float px;
	float x;

	if (basic->virtual_coords)
		return basic->selected_x_start;
	if (basic->parent)
	{
		px = fn_get_ui_object_selected_x[obj->type](obj);
		px -= get_ui_object_x_wrt_state(basic->parent);
		x = px / get_ui_object_x_size_wrt_state(basic->parent);
	}
	else
	{
		px = fn_get_ui_object_selected_x[obj->type](obj);
		x = px / get_screen_width(main_screen);
	}
	return x;
}

// FUNCTION: 0x488750
void set_basic_ui_object_virtual_selected_y(UI_OBJECT *obj, float y)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->selected_y_end = y;
	basic->selected_y_start = y;
	if (basic->parent)
		basic->precalc_selected_y = y * get_ui_object_y_size_wrt_state(basic->parent);
	else
		basic->precalc_selected_y = y * get_screen_height(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x4887b0
float get_basic_ui_object_virtual_selected_y(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float py;
	float y;

	if (basic->virtual_coords)
		return basic->selected_y_start;
	if (basic->parent)
	{
		py = fn_get_ui_object_selected_y[obj->type](obj);
		py -= get_ui_object_y_wrt_state(basic->parent);
		y = py / get_ui_object_y_size_wrt_state(basic->parent);
	}
	else
	{
		py = fn_get_ui_object_selected_y[obj->type](obj);
		y = py / get_screen_height(main_screen);
	}
	return y;
}

// FUNCTION: 0x488830
void set_basic_ui_object_virtual_selected_x_end(UI_OBJECT *obj, float x)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->selected_x_end = x;
	if (basic->parent)
		basic->precalc_selected_x = x * get_ui_object_x_size_wrt_state(basic->parent);
	else
		basic->precalc_selected_x = x * get_screen_width(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x488890
float get_basic_ui_object_virtual_selected_x_end(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float px;
	float x;

	if (basic->virtual_coords)
		return basic->selected_x_end;
	if (basic->parent)
	{
		px = fn_get_ui_object_selected_x_end[obj->type](obj);
		px -= get_ui_object_x_wrt_state(basic->parent);
		x = px / get_ui_object_x_size_wrt_state(basic->parent);
	}
	else
	{
		px = fn_get_ui_object_selected_x_end[obj->type](obj);
		x = px / get_screen_width(main_screen);
	}
	return x;
}

// FUNCTION: 0x488910
void set_basic_ui_object_virtual_selected_y_end(UI_OBJECT *obj, float y)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->selected_y_end = y;
	if (basic->parent)
		basic->precalc_selected_y = y * get_ui_object_y_size_wrt_state(basic->parent);
	else
		basic->precalc_selected_y = y * get_screen_height(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x488970
float get_basic_ui_object_virtual_selected_y_end(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float py;
	float y;

	if (basic->virtual_coords)
		return basic->selected_y_end;
	if (basic->parent)
	{
		py = fn_get_ui_object_selected_y_end[obj->type](obj);
		py -= get_ui_object_y_wrt_state(basic->parent);
		y = py / get_ui_object_y_size_wrt_state(basic->parent);
	}
	else
	{
		py = fn_get_ui_object_selected_y_end[obj->type](obj);
		y = py / get_screen_height(main_screen);
	}
	return y;
}

// FUNCTION: 0x4889f0
void set_basic_ui_object_virtual_selected_x_start(UI_OBJECT *obj, float x)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->selected_x_start = x;
	if (basic->parent)
		basic->precalc_selected_x = x * get_ui_object_x_size_wrt_state(basic->parent);
	else
		basic->precalc_selected_x = x * get_screen_width(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x488a50
float get_basic_ui_object_virtual_selected_x_start(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float px;
	float x;

	if (basic->virtual_coords)
		return basic->selected_x_start;
	if (basic->parent)
	{
		px = fn_get_ui_object_selected_x_start[obj->type](obj);
		px -= get_ui_object_x_wrt_state(basic->parent);
		x = px / get_ui_object_x_size_wrt_state(basic->parent);
	}
	else
	{
		px = fn_get_ui_object_selected_x_start[obj->type](obj);
		x = px / get_screen_width(main_screen);
	}
	return x;
}

// FUNCTION: 0x488ad0
void set_basic_ui_object_virtual_selected_y_start(UI_OBJECT *obj, float y)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->selected_y_start = y;
	if (basic->parent)
		basic->precalc_selected_y = y * get_ui_object_y_size_wrt_state(basic->parent);
	else
		basic->precalc_selected_y = y * get_screen_height(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x488b30
float get_basic_ui_object_virtual_selected_y_start(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float py;
	float y;

	if (basic->virtual_coords)
		return basic->selected_y_start;
	if (basic->parent)
	{
		py = fn_get_ui_object_selected_y_start[obj->type](obj);
		py -= get_ui_object_y_wrt_state(basic->parent);
		y = py / get_ui_object_y_size_wrt_state(basic->parent);
	}
	else
	{
		py = fn_get_ui_object_selected_y_start[obj->type](obj);
		y = py / get_screen_height(main_screen);
	}
	return y;
}

// FUNCTION: 0x488bb0
void overload_basic_ui_object_position_functions(int type)
{
	fn_set_ui_object_x[type] = set_basic_ui_object_x;
	fn_get_ui_object_x[type] = get_basic_ui_object_x;
	fn_set_ui_object_y[type] = set_basic_ui_object_y;
	fn_get_ui_object_y[type] = get_basic_ui_object_y;
	fn_set_ui_object_x_end[type] = set_basic_ui_object_x_end;
	fn_get_ui_object_x_end[type] = get_basic_ui_object_x_end;
	fn_set_ui_object_y_end[type] = set_basic_ui_object_y_end;
	fn_get_ui_object_y_end[type] = get_basic_ui_object_y_end;
	fn_set_ui_object_x_start[type] = set_basic_ui_object_x_start;
	fn_get_ui_object_x_start[type] = get_basic_ui_object_x_start;
	fn_set_ui_object_y_start[type] = set_basic_ui_object_y_start;
	fn_get_ui_object_y_start[type] = get_basic_ui_object_y_start;
	fn_set_ui_object_virtual_x[type] = set_basic_ui_object_virtual_x;
	fn_get_ui_object_virtual_x[type] = get_basic_ui_object_virtual_x;
	fn_set_ui_object_virtual_y[type] = set_basic_ui_object_virtual_y;
	fn_get_ui_object_virtual_y[type] = get_basic_ui_object_virtual_y;
	fn_set_ui_object_virtual_x_end[type] = set_basic_ui_object_virtual_x_end;
	fn_get_ui_object_virtual_x_end[type] = get_basic_ui_object_virtual_x_end;
	fn_set_ui_object_virtual_y_end[type] = set_basic_ui_object_virtual_y_end;
	fn_get_ui_object_virtual_y_end[type] = get_basic_ui_object_virtual_y_end;
	fn_set_ui_object_virtual_x_start[type] = set_basic_ui_object_virtual_x_start;
	fn_get_ui_object_virtual_x_start[type] = get_basic_ui_object_virtual_x_start;
	fn_set_ui_object_virtual_y_start[type] = set_basic_ui_object_virtual_y_start;
	fn_get_ui_object_virtual_y_start[type] = get_basic_ui_object_virtual_y_start;
	fn_set_ui_object_highlighted_x[type] = set_basic_ui_object_highlighted_x;
	fn_get_ui_object_highlighted_x[type] = get_basic_ui_object_highlighted_x;
	fn_set_ui_object_highlighted_y[type] = set_basic_ui_object_highlighted_y;
	fn_get_ui_object_highlighted_y[type] = get_basic_ui_object_highlighted_y;
	fn_set_ui_object_highlighted_x_end[type] = set_basic_ui_object_highlighted_x_end;
	fn_get_ui_object_highlighted_x_end[type] = get_basic_ui_object_highlighted_x_end;
	fn_set_ui_object_highlighted_y_end[type] = set_basic_ui_object_highlighted_y_end;
	fn_get_ui_object_highlighted_y_end[type] = get_basic_ui_object_highlighted_y_end;
	fn_set_ui_object_highlighted_x_start[type] = set_basic_ui_object_highlighted_x_start;
	fn_get_ui_object_highlighted_x_start[type] = get_basic_ui_object_highlighted_x_start;
	fn_set_ui_object_highlighted_y_start[type] = set_basic_ui_object_highlighted_y_start;
	fn_get_ui_object_highlighted_y_start[type] = get_basic_ui_object_highlighted_y_start;
	fn_set_ui_object_virtual_highlighted_x[type] = set_basic_ui_object_virtual_highlighted_x;
	fn_get_ui_object_virtual_highlighted_x[type] = get_basic_ui_object_virtual_highlighted_x;
	fn_set_ui_object_virtual_highlighted_y[type] = set_basic_ui_object_virtual_highlighted_y;
	fn_get_ui_object_virtual_highlighted_y[type] = get_basic_ui_object_virtual_highlighted_y;
	fn_set_ui_object_virtual_highlighted_x_end[type] = set_basic_ui_object_virtual_highlighted_x_end;
	fn_get_ui_object_virtual_highlighted_x_end[type] = get_basic_ui_object_virtual_highlighted_x_end;
	fn_set_ui_object_virtual_highlighted_y_end[type] = set_basic_ui_object_virtual_highlighted_y_end;
	fn_get_ui_object_virtual_highlighted_y_end[type] = get_basic_ui_object_virtual_highlighted_y_end;
	fn_set_ui_object_virtual_highlighted_x_start[type] = set_basic_ui_object_virtual_highlighted_x_start;
	fn_get_ui_object_virtual_highlighted_x_start[type] = get_basic_ui_object_virtual_highlighted_x_start;
	fn_set_ui_object_virtual_highlighted_y_start[type] = set_basic_ui_object_virtual_highlighted_y_start;
	fn_get_ui_object_virtual_highlighted_y_start[type] = get_basic_ui_object_virtual_highlighted_y_start;
	fn_set_ui_object_selected_x[type] = set_basic_ui_object_selected_x;
	fn_get_ui_object_selected_x[type] = get_basic_ui_object_selected_x;
	fn_set_ui_object_selected_y[type] = set_basic_ui_object_selected_y;
	fn_get_ui_object_selected_y[type] = get_basic_ui_object_selected_y;
	fn_set_ui_object_selected_x_end[type] = set_basic_ui_object_selected_x_end;
	fn_get_ui_object_selected_x_end[type] = get_basic_ui_object_selected_x_end;
	fn_set_ui_object_selected_y_end[type] = set_basic_ui_object_selected_y_end;
	fn_get_ui_object_selected_y_end[type] = get_basic_ui_object_selected_y_end;
	fn_set_ui_object_selected_x_start[type] = set_basic_ui_object_selected_x_start;
	fn_get_ui_object_selected_x_start[type] = get_basic_ui_object_selected_x_start;
	fn_set_ui_object_selected_y_start[type] = set_basic_ui_object_selected_y_start;
	fn_get_ui_object_selected_y_start[type] = get_basic_ui_object_selected_y_start;
	fn_set_ui_object_virtual_selected_x[type] = set_basic_ui_object_virtual_selected_x;
	fn_get_ui_object_virtual_selected_x[type] = get_basic_ui_object_virtual_selected_x;
	fn_set_ui_object_virtual_selected_y[type] = set_basic_ui_object_virtual_selected_y;
	fn_get_ui_object_virtual_selected_y[type] = get_basic_ui_object_virtual_selected_y;
	fn_set_ui_object_virtual_selected_x_end[type] = set_basic_ui_object_virtual_selected_x_end;
	fn_get_ui_object_virtual_selected_x_end[type] = get_basic_ui_object_virtual_selected_x_end;
	fn_set_ui_object_virtual_selected_y_end[type] = set_basic_ui_object_virtual_selected_y_end;
	fn_get_ui_object_virtual_selected_y_end[type] = get_basic_ui_object_virtual_selected_y_end;
	fn_set_ui_object_virtual_selected_x_start[type] = set_basic_ui_object_virtual_selected_x_start;
	fn_get_ui_object_virtual_selected_x_start[type] = get_basic_ui_object_virtual_selected_x_start;
	fn_set_ui_object_virtual_selected_y_start[type] = set_basic_ui_object_virtual_selected_y_start;
	fn_get_ui_object_virtual_selected_y_start[type] = get_basic_ui_object_virtual_selected_y_start;
}

// FUNCTION: 0x488f30
float get_ui_object_x_wrt_state(UI_OBJECT *obj)
{
	float x;

	switch (fn_get_ui_object_state[obj->type](obj))
	{
		case UI_OBJECT_STATE_ON:
			x = fn_get_ui_object_selected_x[obj->type](obj);
			break;
		case UI_OBJECT_STATE_HIGHLIGHTED:
			x = fn_get_ui_object_highlighted_x[obj->type](obj);
			break;
		case UI_OBJECT_STATE_OFF:
		case UI_OBJECT_STATE_UNKNOWN:
		case UI_OBJECT_STATE_INVALID:
		default:
			if (fn_get_ui_object_highlighted[obj->type](obj))
				x = fn_get_ui_object_highlighted_x[obj->type](obj);
			else
				x = fn_get_ui_object_x[obj->type](obj);
			break;
	}

	return x;
}

// FUNCTION: 0x488fb0
float get_ui_object_y_wrt_state(UI_OBJECT *obj)
{
	float y;

	switch (fn_get_ui_object_state[obj->type](obj))
	{
		case UI_OBJECT_STATE_ON:
			y = fn_get_ui_object_selected_y[obj->type](obj);
			break;
		case UI_OBJECT_STATE_HIGHLIGHTED:
			y = fn_get_ui_object_highlighted_y[obj->type](obj);
			break;
		case UI_OBJECT_STATE_OFF:
		case UI_OBJECT_STATE_UNKNOWN:
		case UI_OBJECT_STATE_INVALID:
		default:
			if (fn_get_ui_object_highlighted[obj->type](obj))
				y = fn_get_ui_object_highlighted_y[obj->type](obj);
			else
				y = fn_get_ui_object_y[obj->type](obj);
			break;
	}

	return y;
}
