/* Object 212: drawing a graphic: its texture (stretched, or at its size with offsets and flips) or its background.
   \modules5\ui\ui_obj\graphic\gr_draw.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <math.h>
#include <ui_object.h>
#include <ui_sys.h>

// FUNCTION: 0x48aa60
void draw_graphic_ui_object(UI_OBJECT *obj)
{
	float y_size;
	float clip_x1;
	float clip_y1;
	float x2;
	void *text_graphic;
	float x_size;
	GRAPHIC_UI_OBJECT *graphic;
	float temp_y1;
	RGB_COLOUR colour;
	float old_viewport_x1 = ui_viewport.x1;
	float y2;
	float temp_y2;
	int width;
	float x1;
	float y1;
	int height;
	float clip_y2;
	float x_offset;
	float old_viewport_y1 = ui_viewport.y1;
	float temp_x2;
	float old_viewport_x2 = ui_viewport.x2;
	float clip_x2;
	int redraw_flag;
	float old_viewport_y2 = ui_viewport.y2;
	int old_state;
	float y_offset;
	float temp_x1;

	graphic = obj->data.graphic;
	redraw_flag = 0;
	get_ui_object_position_and_size(obj, &x1, &y1, &x_size, &y_size);
	x1 = floor(x1);
	y1 = floor(y1);
	x2 = (float)floor(x_size) + x1;
	y2 = (float)floor(y_size) + y1;
	ui_get_clip_area(&clip_x1, &clip_y1, &clip_x2, &clip_y2);
	set_ui_viewport(clip_x1, clip_y1, clip_x2, clip_y2);
	switch (fn_get_ui_object_graphic_type[obj->type](obj))
	{
		case 1:
			if (fn_get_ui_object_state[obj->type](obj) == 1 && fn_get_ui_object_selected_texture_graphic[obj->type](obj))
				text_graphic = fn_get_ui_object_selected_texture_graphic[obj->type](obj);
			else if (fn_get_ui_object_highlighted[obj->type](obj) && fn_get_ui_object_highlighted_texture_graphic[obj->type](obj))
				text_graphic = fn_get_ui_object_highlighted_texture_graphic[obj->type](obj);
			else
				text_graphic = fn_get_ui_object_texture_graphic[obj->type](obj);
			if (!text_graphic)
				text_graphic = get_texture_graphic_from_enum(obj);
			if (text_graphic && is_texture_graphic_currently_loaded(text_graphic))
			{
				colour = fn_get_ui_object_colour[obj->type](obj);
				get_texture_graphic_source_dimensions(text_graphic, &width, &height);
				temp_x1 = x1;
				temp_x2 = x2;
				temp_y1 = y1;
				temp_y2 = y2;
				if (!graphic->stretch_graphic)
				{
					x_offset = fn_get_ui_object_x_graphic_offset[obj->type](obj);
					y_offset = fn_get_ui_object_y_graphic_offset[obj->type](obj);
					if (graphic->x_flip_graphic)
					{
						temp_x1 = x2;
						x_offset *= -1.0;
						temp_x2 = x2 - width;
					}
					else
					{
						temp_x1 = x1;
						temp_x2 = width + x1;
					}
					if (graphic->y_flip_graphic)
					{
						temp_y1 = y2;
						y_offset *= -1.0;
						temp_y2 = y2 - height;
					}
					else
					{
						temp_y1 = y1;
						temp_y2 = height + y1;
					}
					get_ui_object_position_and_size(obj, &x1, &y1, &x_size, &y_size);
					temp_x1 += x_offset * x_size;
					temp_y1 += y_offset * y_size;
					temp_x2 += x_offset * x_size;
					temp_y2 += y_offset * y_size;
				}
				else
				{
					if (graphic->y_flip_graphic)
					{
						temp_y1 = y2;
						temp_y2 = y1;
					}
					if (graphic->x_flip_graphic)
					{
						temp_x1 = x2;
						temp_x2 = x1;
					}
				}
				ui_draw_texture_graphic(temp_x1, temp_y1, temp_x2, temp_y2, text_graphic, colour);
			}
			break;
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
	set_ui_viewport(old_viewport_x1, old_viewport_y1, old_viewport_x2, old_viewport_y2);
	update_ui_object_sound_effect(obj, 4);
}

// FUNCTION: 0x48ae60
void overload_graphic_ui_object_draw_functions(int type)
{
	fn_draw_ui_object[type] = draw_graphic_ui_object;
}
