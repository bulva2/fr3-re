/* Object 207: basic objects' sizes, for the normal, highlighted and selected states, in pixels or (virtual) as a part of the parent's size.
   \modules5\ui\ui_obj\basic\ba_size.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <screen.h>
#include <ui_object.h>

// FUNCTION: 0x489020
void set_basic_ui_object_x_size(UI_OBJECT *obj, float x_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->x_size_end = x_size;
	basic->x_size_start = x_size;
	basic->precalc_x_size = x_size;
	basic->highlighted_x_size_end = x_size;
	basic->highlighted_x_size_start = x_size;
	basic->precalc_highlighted_x_size = x_size;
	basic->selected_x_size_end = x_size;
	basic->selected_x_size_start = x_size;
	basic->precalc_selected_x_size = x_size;
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x489060
float raw_get_basic_ui_object_x_size(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float size;

	if (basic->animating_flag[UI_TIME_SIZE])
		size = fn_get_ui_object_size_t_value[obj->type](obj) * (basic->x_size_end - basic->x_size_start) + basic->x_size_start;
	else if (basic->t_value_increment_type[UI_TIME_SIZE] != 1)
		size = basic->x_size_end;
	else
		size = basic->x_size_start;
	if (basic->virtual_coords)
	{
		if (basic->parent)
			size *= get_ui_object_x_size_wrt_state(basic->parent);
		else
			size *= get_screen_width(main_screen);
	}
	return size;
}

// FUNCTION: 0x4890f0
float get_basic_ui_object_x_size(UI_OBJECT *obj)
{
	return obj->data.basic->precalc_x_size;
}

// FUNCTION: 0x489100
void set_basic_ui_object_y_size(UI_OBJECT *obj, float y_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->y_size_end = y_size;
	basic->y_size_start = y_size;
	basic->precalc_y_size = y_size;
	basic->highlighted_y_size_end = y_size;
	basic->highlighted_y_size_start = y_size;
	basic->precalc_highlighted_y_size = y_size;
	basic->selected_y_size_end = y_size;
	basic->selected_y_size_start = y_size;
	basic->precalc_selected_y_size = y_size;
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x489140
float raw_get_basic_ui_object_y_size(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float size;

	if (basic->animating_flag[UI_TIME_SIZE])
		size = fn_get_ui_object_size_t_value[obj->type](obj) * (basic->y_size_end - basic->y_size_start) + basic->y_size_start;
	else if (basic->t_value_increment_type[UI_TIME_SIZE] != 1)
		size = basic->y_size_end;
	else
		size = basic->y_size_start;
	if (basic->virtual_coords)
	{
		if (basic->parent)
			size *= get_ui_object_y_size_wrt_state(basic->parent);
		else
			size *= get_screen_height(main_screen);
	}
	return size;
}

// FUNCTION: 0x4891d0
float get_basic_ui_object_y_size(UI_OBJECT *obj)
{
	return obj->data.basic->precalc_y_size;
}

// FUNCTION: 0x4891e0
void set_basic_ui_object_x_size_end(UI_OBJECT *obj, float x_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->x_size_end = x_size;
	basic->highlighted_x_size_end = x_size;
	basic->selected_x_size_end = x_size;
	fn_set_ui_object_animating_size_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x489220
float get_basic_ui_object_x_size_end(UI_OBJECT *obj)
{
	return obj->data.basic->x_size_end;
}

// FUNCTION: 0x489230
void set_basic_ui_object_y_size_end(UI_OBJECT *obj, float y_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->y_size_end = y_size;
	basic->highlighted_y_size_end = y_size;
	basic->selected_y_size_end = y_size;
	fn_set_ui_object_animating_size_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x489270
float get_basic_ui_object_y_size_end(UI_OBJECT *obj)
{
	return obj->data.basic->y_size_end;
}

// FUNCTION: 0x489280
void set_basic_ui_object_x_size_start(UI_OBJECT *obj, float x_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->x_size_start = x_size;
	basic->precalc_x_size = x_size;
	basic->highlighted_x_size_start = x_size;
	basic->precalc_highlighted_x_size = x_size;
	basic->selected_x_size_start = x_size;
	basic->precalc_selected_x_size = x_size;
	fn_set_ui_object_animating_size_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x4892d0
float get_basic_ui_object_x_size_start(UI_OBJECT *obj)
{
	return obj->data.basic->x_size_start;
}

// FUNCTION: 0x4892e0
void set_basic_ui_object_y_size_start(UI_OBJECT *obj, float y_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->y_size_start = y_size;
	basic->precalc_y_size = y_size;
	basic->highlighted_y_size_start = y_size;
	basic->precalc_highlighted_y_size = y_size;
	basic->selected_y_size_start = y_size;
	basic->precalc_selected_y_size = y_size;
	fn_set_ui_object_animating_size_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x489330
float get_basic_ui_object_y_size_start(UI_OBJECT *obj)
{
	return obj->data.basic->y_size_start;
}

// FUNCTION: 0x489340
void set_basic_ui_object_virtual_x_size(UI_OBJECT *obj, float x_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->x_size_start = x_size;
	basic->x_size_end = x_size;
	basic->highlighted_x_size_start = x_size;
	basic->highlighted_x_size_end = x_size;
	basic->selected_x_size_start = x_size;
	basic->selected_x_size_end = x_size;
	if (basic->parent)
		basic->precalc_x_size = x_size * get_ui_object_x_size_wrt_state(basic->parent);
	else
		basic->precalc_x_size = x_size * get_screen_width(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x4893b0
float get_basic_ui_object_virtual_x_size(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	if (basic->virtual_coords)
		return basic->x_size_start;
	return basic->x_size_start / fn_get_ui_object_x_size[obj->type](obj);
}

// FUNCTION: 0x4893f0
void set_basic_ui_object_virtual_y_size(UI_OBJECT *obj, float y_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->y_size_start = y_size;
	basic->y_size_end = y_size;
	basic->highlighted_y_size_start = y_size;
	basic->highlighted_y_size_end = y_size;
	basic->selected_y_size_start = y_size;
	basic->selected_y_size_end = y_size;
	if (basic->parent)
		basic->precalc_y_size = y_size * get_ui_object_y_size_wrt_state(basic->parent);
	else
		basic->precalc_y_size = y_size * get_screen_height(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x489460
float get_basic_ui_object_virtual_y_size(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	if (basic->virtual_coords)
		return basic->y_size_start;
	return basic->y_size_start / fn_get_ui_object_y_size[obj->type](obj);
}

// FUNCTION: 0x4894a0
void set_basic_ui_object_highlighted_x_size(UI_OBJECT *obj, float x_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->highlighted_x_size_end = x_size;
	basic->highlighted_x_size_start = x_size;
	basic->precalc_highlighted_x_size = x_size;
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x4894c0
float raw_get_basic_ui_object_highlighted_x_size(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float size;

	if (basic->animating_flag[UI_TIME_SIZE])
		size = fn_get_ui_object_size_t_value[obj->type](obj) * (basic->highlighted_x_size_end - basic->highlighted_x_size_start) + basic->highlighted_x_size_start;
	else
		size = basic->highlighted_x_size_end;
	if (basic->virtual_coords)
	{
		if (basic->parent)
			size *= get_ui_object_x_size_wrt_state(basic->parent);
		else
			size *= get_screen_width(main_screen);
	}
	return size;
}

// FUNCTION: 0x489540
float get_basic_ui_object_highlighted_x_size(UI_OBJECT *obj)
{
	return obj->data.basic->precalc_highlighted_x_size;
}

// FUNCTION: 0x489550
void set_basic_ui_object_highlighted_y_size(UI_OBJECT *obj, float y_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->highlighted_y_size_end = y_size;
	basic->highlighted_y_size_start = y_size;
	basic->precalc_highlighted_y_size = y_size;
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x489570
float raw_get_basic_ui_object_highlighted_y_size(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float size;

	if (basic->animating_flag[UI_TIME_SIZE])
		size = fn_get_ui_object_size_t_value[obj->type](obj) * (basic->highlighted_y_size_end - basic->highlighted_y_size_start) + basic->highlighted_y_size_start;
	else
		size = basic->highlighted_y_size_end;
	if (basic->virtual_coords)
	{
		if (basic->parent)
			size *= get_ui_object_y_size_wrt_state(basic->parent);
		else
			size *= get_screen_height(main_screen);
	}
	return size;
}

// FUNCTION: 0x4895f0
float get_basic_ui_object_highlighted_y_size(UI_OBJECT *obj)
{
	return obj->data.basic->precalc_highlighted_y_size;
}

// FUNCTION: 0x489600
void set_basic_ui_object_highlighted_x_size_end(UI_OBJECT *obj, float x_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->highlighted_x_size_end = x_size;
	fn_set_ui_object_animating_size_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x489630
float get_basic_ui_object_highlighted_x_size_end(UI_OBJECT *obj)
{
	return obj->data.basic->highlighted_x_size_end;
}

// FUNCTION: 0x489640
void set_basic_ui_object_highlighted_y_size_end(UI_OBJECT *obj, float y_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->highlighted_y_size_end = y_size;
	fn_set_ui_object_animating_size_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x489670
float get_basic_ui_object_highlighted_y_size_end(UI_OBJECT *obj)
{
	return obj->data.basic->highlighted_y_size_end;
}

// FUNCTION: 0x489680
void set_basic_ui_object_highlighted_x_size_start(UI_OBJECT *obj, float x_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->highlighted_x_size_start = x_size;
	basic->precalc_highlighted_x_size = x_size;
	fn_set_ui_object_animating_size_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x4896c0
float get_basic_ui_object_highlighted_x_size_start(UI_OBJECT *obj)
{
	return obj->data.basic->highlighted_x_size_start;
}

// FUNCTION: 0x4896d0
void set_basic_ui_object_highlighted_y_size_start(UI_OBJECT *obj, float y_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->highlighted_y_size_start = y_size;
	basic->precalc_highlighted_y_size = y_size;
	fn_set_ui_object_animating_size_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x489710
float get_basic_ui_object_highlighted_y_size_start(UI_OBJECT *obj)
{
	return obj->data.basic->highlighted_y_size_start;
}

// FUNCTION: 0x489720
void set_basic_ui_object_virtual_highlighted_x_size(UI_OBJECT *obj, float x_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->highlighted_x_size_start = x_size;
	basic->highlighted_x_size_end = x_size;
	if (basic->parent)
		basic->precalc_highlighted_x_size = x_size * get_ui_object_x_size_wrt_state(basic->parent);
	else
		basic->precalc_highlighted_x_size = x_size * get_screen_width(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x489780
float get_basic_ui_object_virtual_highlighted_x_size(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	if (basic->virtual_coords)
		return basic->highlighted_x_size_start;
	return basic->highlighted_x_size_start / fn_get_ui_object_highlighted_x_size[obj->type](obj);
}

// FUNCTION: 0x4897c0
void set_basic_ui_object_virtual_highlighted_y_size(UI_OBJECT *obj, float y_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->highlighted_y_size_start = y_size;
	basic->highlighted_y_size_end = y_size;
	if (basic->parent)
		basic->precalc_highlighted_y_size = y_size * get_ui_object_y_size_wrt_state(basic->parent);
	else
		basic->precalc_highlighted_y_size = y_size * get_screen_height(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x489820
float get_basic_ui_object_virtual_highlighted_y_size(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	if (basic->virtual_coords)
		return basic->highlighted_y_size_start;
	return basic->highlighted_y_size_start / fn_get_ui_object_highlighted_y_size[obj->type](obj);
}

// FUNCTION: 0x489860
void set_basic_ui_object_selected_x_size(UI_OBJECT *obj, float x_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->selected_x_size_end = x_size;
	basic->selected_x_size_start = x_size;
	basic->precalc_selected_x_size = x_size;
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x489890
float raw_get_basic_ui_object_selected_x_size(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float size;

	if (basic->animating_flag[UI_TIME_SIZE])
		size = fn_get_ui_object_size_t_value[obj->type](obj) * (basic->selected_x_size_end - basic->selected_x_size_start) + basic->selected_x_size_start;
	else
		size = basic->selected_x_size_end;
	if (basic->virtual_coords)
	{
		if (basic->parent)
			size *= get_ui_object_x_size_wrt_state(basic->parent);
		else
			size *= get_screen_width(main_screen);
	}
	return size;
}

// FUNCTION: 0x489920
float get_basic_ui_object_selected_x_size(UI_OBJECT *obj)
{
	return obj->data.basic->precalc_selected_x_size;
}

// FUNCTION: 0x489930
void set_basic_ui_object_selected_y_size(UI_OBJECT *obj, float y_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->selected_y_size_end = y_size;
	basic->selected_y_size_start = y_size;
	basic->precalc_selected_y_size = y_size;
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x489960
float raw_get_basic_ui_object_selected_y_size(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	float size;

	if (basic->animating_flag[UI_TIME_SIZE])
		size = fn_get_ui_object_size_t_value[obj->type](obj) * (basic->selected_y_size_end - basic->selected_y_size_start) + basic->selected_y_size_start;
	else
		size = basic->selected_y_size_end;
	if (basic->virtual_coords)
	{
		if (basic->parent)
			size *= get_ui_object_y_size_wrt_state(basic->parent);
		else
			size *= get_screen_height(main_screen);
	}
	return size;
}

// FUNCTION: 0x4899f0
float get_basic_ui_object_selected_y_size(UI_OBJECT *obj)
{
	return obj->data.basic->precalc_selected_y_size;
}

// FUNCTION: 0x489a00
void set_basic_ui_object_selected_x_size_end(UI_OBJECT *obj, float x_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->selected_x_size_end = x_size;
	fn_set_ui_object_animating_size_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x489a40
float get_basic_ui_object_selected_x_size_end(UI_OBJECT *obj)
{
	return obj->data.basic->selected_x_size_end;
}

// FUNCTION: 0x489a50
void set_basic_ui_object_selected_y_size_end(UI_OBJECT *obj, float y_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->selected_y_size_end = y_size;
	fn_set_ui_object_animating_size_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x489a90
float get_basic_ui_object_selected_y_size_end(UI_OBJECT *obj)
{
	return obj->data.basic->selected_x_size_end;
}

// FUNCTION: 0x489aa0
void set_basic_ui_object_selected_x_size_start(UI_OBJECT *obj, float x_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->selected_x_size_start = x_size;
	basic->precalc_selected_x_size = x_size;
	fn_set_ui_object_animating_size_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x489ae0
float get_basic_ui_object_selected_x_size_start(UI_OBJECT *obj)
{
	return obj->data.basic->selected_x_size_start;
}

// FUNCTION: 0x489af0
void set_basic_ui_object_selected_y_size_start(UI_OBJECT *obj, float y_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->selected_y_size_start = y_size;
	basic->precalc_selected_y_size = y_size;
	fn_set_ui_object_animating_size_flag[obj->type](obj, 1);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x489b30
float get_basic_ui_object_selected_y_size_start(UI_OBJECT *obj)
{
	return obj->data.basic->selected_y_size_start;
}

// FUNCTION: 0x489b40
void set_basic_ui_object_virtual_selected_x_size(UI_OBJECT *obj, float x_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->selected_x_size_start = x_size;
	basic->selected_x_size_end = x_size;
	if (basic->parent)
		basic->precalc_selected_x_size = x_size * get_ui_object_x_size_wrt_state(basic->parent);
	else
		basic->precalc_selected_x_size = x_size * get_screen_width(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x489ba0
float get_basic_ui_object_virtual_selected_x_size(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	if (basic->virtual_coords)
		return basic->selected_x_size_start;
	return basic->selected_x_size_start / fn_get_ui_object_selected_x_size[obj->type](obj);
}

// FUNCTION: 0x489bf0
void set_basic_ui_object_virtual_selected_y_size(UI_OBJECT *obj, float y_size)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->virtual_coords = 1;
	basic->selected_y_size_start = y_size;
	basic->selected_y_size_end = y_size;
	if (basic->parent)
		basic->precalc_selected_y_size = y_size * get_ui_object_y_size_wrt_state(basic->parent);
	else
		basic->precalc_selected_y_size = y_size * get_screen_height(main_screen);
	recursively_update_precalculated_values(obj);
}

// FUNCTION: 0x489c50
float get_basic_ui_object_virtual_selected_y_size(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	if (basic->virtual_coords)
		return basic->selected_y_size_start;
	return basic->selected_y_size_start / fn_get_ui_object_selected_y_size[obj->type](obj);
}

// FUNCTION: 0x489ca0
void overload_basic_ui_object_size_functions(int type)
{
	fn_set_ui_object_x_size[type] = set_basic_ui_object_x_size;
	fn_get_ui_object_x_size[type] = get_basic_ui_object_x_size;
	fn_set_ui_object_y_size[type] = set_basic_ui_object_y_size;
	fn_get_ui_object_y_size[type] = get_basic_ui_object_y_size;
	fn_set_ui_object_x_size_end[type] = set_basic_ui_object_x_size_end;
	fn_get_ui_object_x_size_end[type] = get_basic_ui_object_x_size_end;
	fn_set_ui_object_y_size_end[type] = set_basic_ui_object_y_size_end;
	fn_get_ui_object_y_size_end[type] = get_basic_ui_object_y_size_end;
	fn_set_ui_object_x_size_start[type] = set_basic_ui_object_x_size_start;
	fn_get_ui_object_x_size_start[type] = get_basic_ui_object_x_size_start;
	fn_set_ui_object_y_size_start[type] = set_basic_ui_object_y_size_start;
	fn_get_ui_object_y_size_start[type] = get_basic_ui_object_y_size_start;
	fn_set_ui_object_virtual_x_size[type] = set_basic_ui_object_virtual_x_size;
	fn_get_ui_object_virtual_x_size[type] = get_basic_ui_object_virtual_x_size;
	fn_set_ui_object_virtual_y_size[type] = set_basic_ui_object_virtual_y_size;
	fn_get_ui_object_virtual_y_size[type] = get_basic_ui_object_virtual_y_size;
	fn_set_ui_object_highlighted_x_size[type] = set_basic_ui_object_highlighted_x_size;
	fn_get_ui_object_highlighted_x_size[type] = get_basic_ui_object_highlighted_x_size;
	fn_set_ui_object_highlighted_y_size[type] = set_basic_ui_object_highlighted_y_size;
	fn_get_ui_object_highlighted_y_size[type] = get_basic_ui_object_highlighted_y_size;
	fn_set_ui_object_highlighted_x_size_end[type] = set_basic_ui_object_highlighted_x_size_end;
	fn_get_ui_object_highlighted_x_size_end[type] = get_basic_ui_object_highlighted_x_size_end;
	fn_set_ui_object_highlighted_y_size_end[type] = set_basic_ui_object_highlighted_y_size_end;
	fn_get_ui_object_highlighted_y_size_end[type] = get_basic_ui_object_highlighted_y_size_end;
	fn_set_ui_object_highlighted_x_size_start[type] = set_basic_ui_object_highlighted_x_size_start;
	fn_get_ui_object_highlighted_x_size_start[type] = get_basic_ui_object_highlighted_x_size_start;
	fn_set_ui_object_highlighted_y_size_start[type] = set_basic_ui_object_highlighted_y_size_start;
	fn_get_ui_object_highlighted_y_size_start[type] = get_basic_ui_object_highlighted_y_size_start;
	fn_set_ui_object_virtual_highlighted_x_size[type] = set_basic_ui_object_virtual_highlighted_x_size;
	fn_get_ui_object_virtual_highlighted_x_size[type] = get_basic_ui_object_virtual_highlighted_x_size;
	fn_set_ui_object_virtual_highlighted_y_size[type] = set_basic_ui_object_virtual_highlighted_y_size;
	fn_get_ui_object_virtual_highlighted_y_size[type] = get_basic_ui_object_virtual_highlighted_y_size;
	fn_set_ui_object_selected_x_size[type] = set_basic_ui_object_selected_x_size;
	fn_get_ui_object_selected_x_size[type] = get_basic_ui_object_selected_x_size;
	fn_set_ui_object_selected_y_size[type] = set_basic_ui_object_selected_y_size;
	fn_get_ui_object_selected_y_size[type] = get_basic_ui_object_selected_y_size;
	fn_set_ui_object_selected_x_size_end[type] = set_basic_ui_object_selected_x_size_end;
	fn_get_ui_object_selected_x_size_end[type] = get_basic_ui_object_selected_x_size_end;
	fn_set_ui_object_selected_y_size_end[type] = set_basic_ui_object_selected_y_size_end;
	fn_get_ui_object_selected_y_size_end[type] = get_basic_ui_object_selected_y_size_end;
	fn_set_ui_object_selected_x_size_start[type] = set_basic_ui_object_selected_x_size_start;
	fn_get_ui_object_selected_x_size_start[type] = get_basic_ui_object_selected_x_size_start;
	fn_set_ui_object_selected_y_size_start[type] = set_basic_ui_object_selected_y_size_start;
	fn_get_ui_object_selected_y_size_start[type] = get_basic_ui_object_selected_y_size_start;
	fn_set_ui_object_virtual_selected_x_size[type] = set_basic_ui_object_virtual_selected_x_size;
	fn_get_ui_object_virtual_selected_x_size[type] = get_basic_ui_object_virtual_selected_x_size;
	fn_set_ui_object_virtual_selected_y_size[type] = set_basic_ui_object_virtual_selected_y_size;
	fn_get_ui_object_virtual_selected_y_size[type] = get_basic_ui_object_virtual_selected_y_size;
}

// FUNCTION: 0x489f00
float get_ui_object_x_size_wrt_state(UI_OBJECT *obj)
{
	float x_size;

	switch (fn_get_ui_object_state[obj->type](obj))
	{
		case UI_OBJECT_STATE_ON:
			x_size = fn_get_ui_object_selected_x_size[obj->type](obj);
			break;
		case UI_OBJECT_STATE_HIGHLIGHTED:
			x_size = fn_get_ui_object_highlighted_x_size[obj->type](obj);
			break;
		case UI_OBJECT_STATE_OFF:
		case UI_OBJECT_STATE_UNKNOWN:
		case UI_OBJECT_STATE_INVALID:
		default:
			if (fn_get_ui_object_highlighted[obj->type](obj))
				x_size = fn_get_ui_object_highlighted_x_size[obj->type](obj);
			else
				x_size = fn_get_ui_object_x_size[obj->type](obj);
			break;
	}

	return x_size;
}

// FUNCTION: 0x489f80
float get_ui_object_y_size_wrt_state(UI_OBJECT *obj)
{
	float y_size;

	switch (fn_get_ui_object_state[obj->type](obj))
	{
		case UI_OBJECT_STATE_ON:
			y_size = fn_get_ui_object_selected_y_size[obj->type](obj);
			break;
		case UI_OBJECT_STATE_HIGHLIGHTED:
			y_size = fn_get_ui_object_highlighted_y_size[obj->type](obj);
			break;
		case UI_OBJECT_STATE_OFF:
		case UI_OBJECT_STATE_UNKNOWN:
		case UI_OBJECT_STATE_INVALID:
		default:
			if (fn_get_ui_object_highlighted[obj->type](obj))
				y_size = fn_get_ui_object_highlighted_y_size[obj->type](obj);
			else
				y_size = fn_get_ui_object_y_size[obj->type](obj);
			break;
	}

	return y_size;
}
