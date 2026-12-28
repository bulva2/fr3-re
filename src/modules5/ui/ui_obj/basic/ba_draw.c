/* Object 200: drawing a basic object: its background.
   \modules5\ui\ui_obj\basic\ba_draw.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <math.h>
#include <ui_object.h>
#include <ui_sys.h>

// FUNCTION: 0x485fc0
void draw_basic_ui_object(UI_OBJECT *obj)
{
	float x1;
	float y1;
	float x2;
	float y2;
	float x_size;
	float y_size;
	int redraw_flag;
	int old_state;

	redraw_flag = 0;
	get_ui_object_position_and_size(obj, &x1, &y1, &x_size, &y_size);
	x1 = floor(x1);
	y1 = floor(y1);
	x2 = (float)floor(x_size) + x1;
	y2 = (float)floor(y_size) + y1;
	switch (fn_get_ui_object_graphic_type[obj->type](obj))
	{
		case 0:
		default:
			if (!fn_get_ui_object_clear[obj->type](obj))
			{
				old_state = fn_get_ui_object_state[obj->type](obj);
				if (!old_state && fn_get_ui_object_highlighted[obj->type](obj))
					fn_set_ui_object_state[obj->type](obj, 2);
				ui_draw_area(x1, y1, x2, y2, obj);
				fn_set_ui_object_state[obj->type](obj, old_state);
				redraw_flag = 1;
			}
			break;
	}

	if (redraw_flag)
		set_ui_repaint_area((int)x1, (int)y1, (int)(x2 + 1.0f), (int)(y2 + 1.0f));
	fn_call_ui_object_draw_function[obj->type](obj, 0);
	update_ui_object_sound_effect(obj, 4);
}

// FUNCTION: 0x486120
void overload_basic_ui_object_draw_functions(int type)
{
	fn_draw_ui_object[type] = draw_basic_ui_object;
}
