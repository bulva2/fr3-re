/* Object 222: drawing a button: its graphic or its background, then its text.
   \modules5\ui\ui_obj\button\bu_draw.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <math.h>
#include <ui_object.h>
#include <ui_sys.h>

// FUNCTION: 0x48b900
void draw_button_ui_object(UI_OBJECT *obj)
{
	float x_size;
	float y_size;
	float y2;
	float x1;
	int w;
	float y1;
	float x2;
	int state;
	BUTTON_UI_OBJECT *button;
	void *graphic;
	RGB_COLOUR colour;
	int h;
	float temp_y2;
	float temp_y1;
	float temp_x2;
	float temp_x1;

	button = obj->data.button;
	state = fn_get_ui_object_state[obj->type](obj);
	if (!state && fn_get_ui_object_highlighted[obj->type](obj))
		state = 2;
	get_ui_object_position_and_size(obj, &x1, &y1, &x_size, &y_size);
	x1 = floor(x1);
	y1 = floor(y1);
	x2 = (float)floor(x_size) + x1;
	y2 = (float)floor(y_size) + y1;
	switch (fn_get_ui_object_graphic_type[obj->type](obj))
	{
		case 1:
			if (fn_get_ui_object_state[obj->type](obj) == 1 && fn_get_ui_object_selected_texture_graphic[obj->type](obj))
				graphic = fn_get_ui_object_selected_texture_graphic[obj->type](obj);
			else if (fn_get_ui_object_highlighted[obj->type](obj) && fn_get_ui_object_highlighted_texture_graphic[obj->type](obj))
				graphic = fn_get_ui_object_highlighted_texture_graphic[obj->type](obj);
			else
				graphic = fn_get_ui_object_texture_graphic[obj->type](obj);
			if (!graphic)
				graphic = get_texture_graphic_from_enum(obj);
			if (graphic && is_texture_graphic_currently_loaded(graphic))
			{
				get_texture_graphic_source_dimensions(graphic, &w, &h);
				if (state == 2)
					colour = fn_get_ui_object_highlighted_colour[obj->type](obj);
				else
					colour = fn_get_ui_object_colour[obj->type](obj);
				temp_x1 = x1;
				temp_x2 = x2;
				temp_y1 = y1;
				temp_y2 = y2;
				if (button->area.x_flip_graphic)
				{
					temp_x1 = x2;
					temp_x2 = x1;
				}
				if (button->area.y_flip_graphic)
				{
					temp_y1 = y2;
					temp_y2 = y1;
				}
				if (!button->area.stretch_graphic)
				{
					if (button->area.x_flip_graphic)
						temp_x1 = temp_x2 + w;
					else
						temp_x2 = temp_x1 + w;
					if (button->area.y_flip_graphic)
						temp_y1 = temp_y2 + h;
					else
						temp_y2 = y1 + h;
				}
				temp_x1 = floor(temp_x1);
				temp_y1 = floor(temp_y1);
				temp_x2 = floor(temp_x2);
				temp_y2 = floor(temp_y2);
				get_ui_object_position_and_size(obj, &x1, &y1, &x_size, &y_size);
				temp_x1 += (float)floor(fn_get_ui_object_x_graphic_offset[obj->type](obj) * x_size);
				temp_y1 += (float)floor(fn_get_ui_object_y_graphic_offset[obj->type](obj) * y_size);
				temp_x2 += (float)floor(fn_get_ui_object_x_graphic_offset[obj->type](obj) * x_size);
				temp_y2 += (float)floor(fn_get_ui_object_y_graphic_offset[obj->type](obj) * y_size);
				ui_draw_texture_graphic(temp_x1, temp_y1, temp_x2, temp_y2, graphic, colour);
			}
			break;
		case 0:
		default:
			if (!fn_get_ui_object_clear[obj->type](obj))
				ui_draw_button(x1, y1, x2, y2, state, obj);
			break;
	}

	if ((fn_get_ui_object_text[obj->type](obj) || fn_get_ui_object_text_enum[obj->type](obj) > 0)
			&& ui_draw_text(obj, x1, y1, x2, y2))
		set_ui_repaint_area((int)(x1 - 1.0f), (int)(y1 - 1.0f), (int)(x2 + 1.0f), (int)(y2 + 1.0f));
	fn_call_ui_object_draw_function[obj->type](obj, 0);
	update_ui_object_sound_effect(obj, 4);
}

// FUNCTION: 0x48bd40
void overload_button_ui_object_draw_functions(int type)
{
	fn_draw_ui_object[type] = draw_button_ui_object;
}
