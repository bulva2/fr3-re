/* Object 236: updating and drawing a list and its items, clipped to the list's parent.
   \modules5\ui\ui_obj\list\li_updt.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>
#include <ui_sys.h>

// FUNCTION: 0x48db70
void update_list_ui_object(UI_OBJECT *obj)
{
	float x1;
	float y1;
	float x2;
	float y2;
	float x_size;
	float y_size;
	UI_OBJECT *parent;
	AREA_UI_OBJECT *area;
	float old_viewport_x1 = ui_viewport.x1;
	float old_viewport_y1 = ui_viewport.y1;
	float old_viewport_x2 = ui_viewport.x2;
	float old_viewport_y2 = ui_viewport.y2;

	area = obj->data.area;
	update_basic_colour_time_value(obj);
	update_basic_position_time_value(obj);
	update_basic_size_time_value(obj);
	update_ui_object_sound_effect(obj, 6);
	update_precalculated_values(obj);
	parent = fn_get_ui_object_parent[obj->type](obj);
	if (parent)
	{
		get_ui_object_position_and_size(parent, &x1, &y1, &x_size, &y_size);
		x2 = x1 + x_size;
		y2 = y1 + y_size;
		ui_clip_area(&x1, &y1, &x2, &y2);
		ui_set_viewport(x1, y1, x2, y2);
	}
	if (area->basic.drawable)
	{
		fn_draw_ui_object[obj->type](obj);
		if (area->basic.child)
			fn_update_ui_object[area->basic.child->type](area->basic.child);
	}
	ui_set_viewport(old_viewport_x1, old_viewport_y1, old_viewport_x2, old_viewport_y2);
	if (area->basic.next)
	{
		parent = fn_get_ui_object_parent[obj->type](obj);
		if (parent)
		{
			get_ui_object_position_and_size(parent, &x1, &y1, &x_size, &y_size);
			x2 = x1 + x_size;
			y2 = y1 + y_size;
			ui_set_viewport(x1, y1, x2, y2);
		}
		fn_update_ui_object[area->basic.next->type](area->basic.next);
	}
}

// FUNCTION: 0x48dce0
void overload_list_ui_object_update_functions(int type)
{
	fn_update_ui_object[type] = update_list_ui_object;
}
