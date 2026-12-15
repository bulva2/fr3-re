/* Object 208: updating and drawing a basic object and its children, clipped to its parent.
   \modules5\ui\ui_obj\basic\ba_updt.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>
#include <ui_sys.h>

// FUNCTION: 0x489ff0
void update_basic_ui_object(UI_OBJECT *obj)
{
	float x1;
	float y1;
	float x2;
	float y2;
	float x_size;
	float y_size;
	float parent_x_size;
	float parent_y_size;
	float parent_x1;
	float parent_y1;
	float parent_x2;
	float parent_y2;
	UI_OBJECT *parent;
	BASIC_UI_OBJECT *basic;
	float old_viewport_x1;
	float old_viewport_y1;
	float old_viewport_x2;
	float old_viewport_y2;
	float y;

	basic = obj->data.basic;
	x1 = 0.0f;
	y1 = 0.0f;
	x2 = 0.0f;
	y2 = 0.0f;
	ui_get_clip_area(&old_viewport_x1, &old_viewport_y1, &old_viewport_x2, &old_viewport_y2);
	update_basic_blur_time_value(obj);
	update_basic_colour_time_value(obj);
	update_basic_position_time_value(obj);
	update_basic_size_time_value(obj);
	update_ui_object_sound_effect(obj, 6);
	update_precalculated_values(obj);
	parent = basic->parent;
	if (parent)
	{
		get_ui_object_position_and_size(parent, &parent_x1, &parent_y1, &parent_x_size, &parent_y_size);
		parent_x2 = parent_x1 + parent_x_size;
		parent_y2 = parent_y1 + parent_y_size;
		ui_clip_area(&parent_x1, &parent_y1, &parent_x2, &parent_y2);
		ui_set_viewport(parent_x1, parent_y1, parent_x2, parent_y2);
		get_ui_object_position_and_size(obj, &x1, &y1, &x_size, &y_size);
		x2 = x1 + x_size;
		y2 = y1 + y_size;
		ui_clip_area(&x1, &y1, &x2, &y2);
		ui_set_viewport(x1, y1, x2, y2);
	}
	if (basic->drawable)
	{
		y = fn_get_ui_object_y[obj->type](obj);
		if (fn_get_ui_object_y_size[obj->type](obj) + y >= y1 && y <= y2)
			fn_draw_ui_object[obj->type](obj);
		if (basic->child)
			fn_update_ui_object[basic->child->type](basic->child);
	}
	ui_set_viewport(old_viewport_x1, old_viewport_y1, old_viewport_x2, old_viewport_y2);
	if (basic->next)
		fn_update_ui_object[basic->next->type](basic->next);
}

// FUNCTION: 0x48a1a0
void overload_basic_ui_object_update_functions(int type)
{
	fn_update_ui_object[type] = update_basic_ui_object;
}
