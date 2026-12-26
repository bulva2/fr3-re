/* Object 235: drawing a list: its graphic or its background; its items are drawn by the list's update.
   \modules5\ui\ui_obj\list\li_draw.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <math.h>
#include <ui_object.h>
#include <ui_sys.h>

// FUNCTION: 0x48d800
void draw_list_ui_object(UI_OBJECT *obj)
{
	int h;
	float y1;
	float x2;
	void *graphic;
	float x_size;
	float y_size;
	LIST_UI_OBJECT *list;
	float x1;
	RGB_COLOUR colour;
	int w;
	float y2;
	float temp_x1;
	float temp_y1;
	float temp_x2;
	float temp_y2;

	list = obj->data.list;
	get_ui_object_position_and_size(obj, &x1, &y1, &x_size, &y_size);
	if (y_size != 0.0f && x_size != 0.0f)
	{
		x1 = floor(x1);
		y1 = floor(y1);
		x2 = (float)floor(x_size) + x1;
		y2 = (float)floor(y_size) + y1;
		if (fn_get_ui_object_state[obj->type](obj) == 1 && fn_get_ui_object_selected_texture_graphic[obj->type](obj))
			graphic = fn_get_ui_object_selected_texture_graphic[obj->type](obj);
		else if (fn_get_ui_object_highlighted[obj->type](obj) && fn_get_ui_object_highlighted_texture_graphic[obj->type](obj))
			graphic = fn_get_ui_object_highlighted_texture_graphic[obj->type](obj);
		else
			graphic = fn_get_ui_object_texture_graphic[obj->type](obj);
		if (!graphic)
			graphic = get_texture_graphic_from_enum(obj);
		if (graphic)
		{
			get_texture_graphic_source_dimensions(graphic, &w, &h);
			colour = fn_get_ui_object_colour[obj->type](obj);
			temp_x1 = x1;
			temp_x2 = x2;
			temp_y1 = y1;
			temp_y2 = y2;
			if (list->area.x_flip_graphic)
			{
				temp_x1 = x2;
				temp_x2 = x1;
			}
			if (list->area.y_flip_graphic)
			{
				temp_y1 = y2;
				temp_y2 = y1;
			}
			if (!list->area.stretch_graphic)
			{
				if (list->area.x_flip_graphic)
					temp_x1 = temp_x2 + w;
				else
					temp_x2 = temp_x1 + w;
				if (list->area.y_flip_graphic)
					temp_y1 = temp_y2 + h;
				else
					temp_y2 = y1 + h;
			}
			get_ui_object_position_and_size(obj, &x1, &y1, &x_size, &y_size);
			temp_x1 += fn_get_ui_object_x_graphic_offset[obj->type](obj) * x_size;
			temp_y1 += fn_get_ui_object_y_graphic_offset[obj->type](obj) * y_size;
			temp_x2 += fn_get_ui_object_x_graphic_offset[obj->type](obj) * x_size;
			temp_y2 += fn_get_ui_object_y_graphic_offset[obj->type](obj) * y_size;
			ui_draw_texture_graphic(temp_x1, temp_y1, temp_x2, temp_y2, graphic, colour);
		}
		else if (!fn_get_ui_object_clear[obj->type](obj))
		{
			if (!fn_get_ui_object_highlighted[obj->type](obj))
				fn_get_ui_object_state[obj->type](obj);
			ui_draw_area(x1, y1, x2, y2, obj);
		}
		set_ui_repaint_area((int)x1, (int)y1, (int)x2, (int)y2);
		get_ui_object_position_and_size(obj, &x1, &y1, &x_size, &y_size);
		x2 = x1 + x_size;
		y2 = y1 + y_size;
		ui_clip_area(&x1, &y1, &x2, &y2);
		ui_set_viewport(x1, y1, x2, y2);
	}
	update_ui_object_sound_effect(obj, 4);
}

// FUNCTION: 0x48db60
void overload_list_ui_object_draw_functions(int type)
{
	fn_draw_ui_object[type] = draw_list_ui_object;
}
