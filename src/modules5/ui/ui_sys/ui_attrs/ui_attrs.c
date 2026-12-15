/* Object 176, last of three files: sets a UI object's attributes from a list of ui_attr_* values.
   \modules5\ui\ui_sys\ui_attrs\ui_attrs.c: file name from the binary; names are FR2's. */

#include <stdarg.h>
#include <debug.h>
#include <fontsys.h>
#include <ui_attrs.h>
#include <ui_object.h>
#include <ui_sys.h>

// FUNCTION: 0x47ec70
void set_ui_object_attributes(UI_OBJECT *obj, void *pargs)
{
	va_list *args = pargs;
	int attr;

	while (1)
	{
		attr = va_arg(*args, int);
		switch (attr)
		{
			case ui_attr_additive_graphic:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_additive_graphic[obj->type](obj, value);
				break;
			}
			case ui_attr_add_text:
			{
				wchar_t *value;

				value = va_arg(*args, wchar_t *);
				fn_set_ui_object_add_text[obj->type](obj, value);
				break;
			}
			case ui_attr_add_list_item:
			{
				int notify;
				float x_size;
				float y_size;
				float new_position;
				int type;
				wchar_t *text;

				type = va_arg(*args, int);
				text = va_arg(*args, wchar_t *);
				x_size = fn_get_ui_object_x_size[obj->type](obj);
				y_size = get_font_height() + 4.0f;
				new_position = get_next_list_position(obj);
				notify = type == UI_TYPE_TEXT ? NOTIFY_TYPE_BUTTON_EITHER : NOTIFY_TYPE_BUTTON_UP;
				create_ui_object(type,
					ui_attr_parent, obj,
					ui_attr_size, x_size, y_size,
					ui_attr_text, text,
					ui_attr_list_item,
					ui_attr_notify_on, notify,
					ui_attr_position, 12.0, new_position,
					ui_attr_function, ui_object_list_item_function,
					ui_attr_end);
				break;
			}
			case ui_attr_animating_blur_flag:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_animating_blur_flag[obj->type](obj, value);
				break;
			}
			case ui_attr_animating_colour_flag:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_animating_colour_flag[obj->type](obj, value);
				break;
			}
			case ui_attr_animating_position_flag:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_animating_position_flag[obj->type](obj, value);
				break;
			}
			case ui_attr_animating_size_flag:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_animating_size_flag[obj->type](obj, value);
				break;
			}
			case ui_attr_association:
			{
				UI_OBJECT *value;

				value = va_arg(*args, UI_OBJECT *);
				fn_set_ui_object_association[obj->type](obj, value);
				break;
			}
			case ui_attr_autosize:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_autosize[obj->type](obj, value);
				break;
			}
			case ui_attr_blur_end:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_blur_end[obj->type](obj, value);
				break;
			}
			case ui_attr_blur_start:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_blur_start[obj->type](obj, value);
				break;
			}
			case ui_attr_blur_offset_time:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_blur_offset_time[obj->type](obj, value);
				break;
			}
			case ui_attr_blur_start_time:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_blur_start_time[obj->type](obj, value);
				break;
			}
			case ui_attr_blur_time_length:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_blur_time_length[obj->type](obj, value);
				break;
			}
			case ui_attr_blur_t_value:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_blur_t_value[obj->type](obj, value);
				break;
			}
			case ui_attr_blur_t_value_increment_type:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_blur_t_value_increment_type[obj->type](obj, value);
				break;
			}
			case ui_attr_child:
			{
				UI_OBJECT *value;

				value = va_arg(*args, UI_OBJECT *);
				fn_set_ui_object_child[obj->type](obj, value);
				break;
			}
			case ui_attr_clear:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_clear[obj->type](obj, value);
				break;
			}
			case ui_attr_colour:
			{
				unsigned char red;
				unsigned char green;
				unsigned char blue;
				unsigned char alpha;

				red = va_arg(*args, unsigned char);
				green = va_arg(*args, unsigned char);
				blue = va_arg(*args, unsigned char);
				alpha = va_arg(*args, unsigned char);
				fn_set_ui_object_colour_end[obj->type](obj, red, green, blue, alpha);
				fn_set_ui_object_colour_start[obj->type](obj, red, green, blue, alpha);
				break;
			}
			case ui_attr_colour_end:
			{
				unsigned char red;
				unsigned char green;
				unsigned char blue;
				unsigned char alpha;

				red = va_arg(*args, unsigned char);
				green = va_arg(*args, unsigned char);
				blue = va_arg(*args, unsigned char);
				alpha = va_arg(*args, unsigned char);
				fn_set_ui_object_colour_end[obj->type](obj, red, green, blue, alpha);
				break;
			}
			case ui_attr_colour_start:
			{
				unsigned char red;
				unsigned char green;
				unsigned char blue;
				unsigned char alpha;

				red = va_arg(*args, unsigned char);
				green = va_arg(*args, unsigned char);
				blue = va_arg(*args, unsigned char);
				alpha = va_arg(*args, unsigned char);
				fn_set_ui_object_colour_start[obj->type](obj, red, green, blue, alpha);
				break;
			}
			case ui_attr_colour_gradient:
			{
				unsigned char red;
				unsigned char green;
				unsigned char blue;
				unsigned char alpha;

				red = va_arg(*args, unsigned char);
				green = va_arg(*args, unsigned char);
				blue = va_arg(*args, unsigned char);
				alpha = va_arg(*args, unsigned char);
				fn_set_ui_object_colour_gradient_end[obj->type](obj, red, green, blue, alpha);
				fn_set_ui_object_colour_gradient_start[obj->type](obj, red, green, blue, alpha);
#line 401 "\modules5\ui\ui_sys\ui_attrs\ui_attrs.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("I thought this wasnt being used!");
				break;
			}
			case ui_attr_colour_gradient_end:
			{
				unsigned char red;
				unsigned char green;
				unsigned char blue;
				unsigned char alpha;

				red = va_arg(*args, unsigned char);
				green = va_arg(*args, unsigned char);
				blue = va_arg(*args, unsigned char);
				alpha = va_arg(*args, unsigned char);
				fn_set_ui_object_colour_gradient_end[obj->type](obj, red, green, blue, alpha);
				break;
			}
			case ui_attr_colour_gradient_start:
			{
				unsigned char red;
				unsigned char green;
				unsigned char blue;
				unsigned char alpha;

				red = va_arg(*args, unsigned char);
				green = va_arg(*args, unsigned char);
				blue = va_arg(*args, unsigned char);
				alpha = va_arg(*args, unsigned char);
				fn_set_ui_object_colour_gradient_start[obj->type](obj, red, green, blue, alpha);
				break;
			}
			case ui_attr_colour_offset_time:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_colour_offset_time[obj->type](obj, value);
				break;
			}
			case ui_attr_colour_start_time:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_colour_start_time[obj->type](obj, value);
				break;
			}
			case ui_attr_colour_time_length:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_colour_time_length[obj->type](obj, value);
				break;
			}
			case ui_attr_colour_t_value:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_colour_t_value[obj->type](obj, value);
				break;
			}
			case ui_attr_colour_t_value_increment_type:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_colour_t_value_increment_type[obj->type](obj, value);
				break;
			}
			case ui_attr_disabled:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_disabled[obj->type](obj, value);
				break;
			}
			case ui_attr_down_connection:
			{
				UI_OBJECT *value;

				value = va_arg(*args, UI_OBJECT *);
				fn_set_ui_object_down_connection[obj->type](obj, value);
				break;
			}
			case ui_attr_draw_function:
			{
				UI_OBJECT_NOTIFY_FUNCTION value;

				value = va_arg(*args, UI_OBJECT_NOTIFY_FUNCTION);
				fn_set_ui_object_draw_function[obj->type](obj, value);
				break;
			}
			case ui_attr_drawable:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_drawable[obj->type](obj, value);
				break;
			}
			case ui_attr_end:
				return;
			case ui_attr_flip_graphic:
			{
				int x_flip;
				int y_flip;

				x_flip = va_arg(*args, int);
				y_flip = va_arg(*args, int);
				fn_set_ui_object_x_flip_graphic[obj->type](obj, x_flip);
				fn_set_ui_object_y_flip_graphic[obj->type](obj, y_flip);
				break;
			}
			case ui_attr_font_size:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_font_size_end[obj->type](obj, value);
				fn_set_ui_object_font_size_start[obj->type](obj, value);
				break;
			}
			case ui_attr_font_size_end:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_font_size_end[obj->type](obj, value);
				break;
			}
			case ui_attr_font_size_start:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_font_size_start[obj->type](obj, value);
				break;
			}
			case ui_attr_font_type:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_font_type[obj->type](obj, value);
				break;
			}
			case ui_attr_font_colour:
			{
				unsigned char red;
				unsigned char green;
				unsigned char blue;
				unsigned char alpha;

				red = va_arg(*args, unsigned char);
				green = va_arg(*args, unsigned char);
				blue = va_arg(*args, unsigned char);
				alpha = va_arg(*args, unsigned char);
				fn_set_ui_object_font_colour_end[obj->type](obj, red, green, blue, alpha);
				fn_set_ui_object_font_colour_start[obj->type](obj, red, green, blue, alpha);
				break;
			}
			case ui_attr_font_colour_end:
			{
				unsigned char red;
				unsigned char green;
				unsigned char blue;
				unsigned char alpha;

				red = va_arg(*args, unsigned char);
				green = va_arg(*args, unsigned char);
				blue = va_arg(*args, unsigned char);
				alpha = va_arg(*args, unsigned char);
				fn_set_ui_object_font_colour_end[obj->type](obj, red, green, blue, alpha);
				break;
			}
			case ui_attr_font_colour_start:
			{
				unsigned char red;
				unsigned char green;
				unsigned char blue;
				unsigned char alpha;

				red = va_arg(*args, unsigned char);
				green = va_arg(*args, unsigned char);
				blue = va_arg(*args, unsigned char);
				alpha = va_arg(*args, unsigned char);
				fn_set_ui_object_font_colour_start[obj->type](obj, red, green, blue, alpha);
				break;
			}
			case ui_attr_function:
			{
				UI_OBJECT_NOTIFY_FUNCTION value;

				value = va_arg(*args, UI_OBJECT_NOTIFY_FUNCTION);
				fn_set_ui_object_function[obj->type](obj, value);
				break;
			}
			case ui_attr_graphic_offset:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_x_graphic_offset[obj->type](obj, x);
				fn_set_ui_object_y_graphic_offset[obj->type](obj, y);
				break;
			}
			case ui_attr_graphic_type:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_graphic_type[obj->type](obj, value);
				break;
			}
			case ui_attr_highlighted:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_highlighted[obj->type](obj, value);
				break;
			}
			case ui_attr_highlighted_colour:
			{
				unsigned char red;
				unsigned char green;
				unsigned char blue;
				unsigned char alpha;

				red = va_arg(*args, unsigned char);
				green = va_arg(*args, unsigned char);
				blue = va_arg(*args, unsigned char);
				alpha = va_arg(*args, unsigned char);
				fn_set_ui_object_highlighted_colour_end[obj->type](obj, red, green, blue, alpha);
				fn_set_ui_object_highlighted_colour_start[obj->type](obj, red, green, blue, alpha);
				break;
			}
			case ui_attr_highlighted_colour_end:
			{
				unsigned char red;
				unsigned char green;
				unsigned char blue;
				unsigned char alpha;

				red = va_arg(*args, unsigned char);
				green = va_arg(*args, unsigned char);
				blue = va_arg(*args, unsigned char);
				alpha = va_arg(*args, unsigned char);
				fn_set_ui_object_highlighted_font_colour_end[obj->type](obj, red, green, blue, alpha);
				break;
			}
			case ui_attr_highlighted_colour_start:
			{
				unsigned char red;
				unsigned char green;
				unsigned char blue;
				unsigned char alpha;

				red = va_arg(*args, unsigned char);
				green = va_arg(*args, unsigned char);
				blue = va_arg(*args, unsigned char);
				alpha = va_arg(*args, unsigned char);
				fn_set_ui_object_highlighted_font_colour_start[obj->type](obj, red, green, blue, alpha);
				break;
			}
			case ui_attr_highlighted_font_size:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_highlighted_font_size_start[obj->type](obj, value);
				fn_set_ui_object_highlighted_font_size_end[obj->type](obj, value);
				break;
			}
			case ui_attr_highlighted_font_size_end:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_highlighted_font_size_end[obj->type](obj, value);
				break;
			}
			case ui_attr_highlighted_font_size_start:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_highlighted_font_size_start[obj->type](obj, value);
				break;
			}
			case ui_attr_highlighted_font_type:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_highlighted_font_type[obj->type](obj, value);
				break;
			}
			case ui_attr_highlighted_font_colour:
			{
				unsigned char red;
				unsigned char green;
				unsigned char blue;
				unsigned char alpha;

				red = va_arg(*args, unsigned char);
				green = va_arg(*args, unsigned char);
				blue = va_arg(*args, unsigned char);
				alpha = va_arg(*args, unsigned char);
				fn_set_ui_object_highlighted_font_colour_end[obj->type](obj, red, green, blue, alpha);
				fn_set_ui_object_highlighted_font_colour_start[obj->type](obj, red, green, blue, alpha);
				break;
			}
			case ui_attr_highlighted_font_colour_end:
			{
				unsigned char red;
				unsigned char green;
				unsigned char blue;
				unsigned char alpha;

				red = va_arg(*args, unsigned char);
				green = va_arg(*args, unsigned char);
				blue = va_arg(*args, unsigned char);
				alpha = va_arg(*args, unsigned char);
				fn_set_ui_object_highlighted_font_colour_end[obj->type](obj, red, green, blue, alpha);
				break;
			}
			case ui_attr_highlighted_font_colour_start:
			{
				unsigned char red;
				unsigned char green;
				unsigned char blue;
				unsigned char alpha;

				red = va_arg(*args, unsigned char);
				green = va_arg(*args, unsigned char);
				blue = va_arg(*args, unsigned char);
				alpha = va_arg(*args, unsigned char);
				fn_set_ui_object_highlighted_font_colour_start[obj->type](obj, red, green, blue, alpha);
				break;
			}
			case ui_attr_highlighted_function:
			{
				UI_OBJECT_NOTIFY_FUNCTION value;

				value = va_arg(*args, UI_OBJECT_NOTIFY_FUNCTION);
				fn_set_ui_object_highlighted_function[obj->type](obj, value);
				break;
			}
			case ui_attr_highlighted_notify_on:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_highlighted_notify_on[obj->type](obj, value);
				break;
			}
			case ui_attr_highlighted_texture_graphic:
			{
				void *value;

				value = va_arg(*args, void *);
				fn_set_ui_object_highlighted_texture_graphic[obj->type](obj, value);
				break;
			}
			case ui_attr_justify_offset:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_x_justify_offset[obj->type](obj, x);
				fn_set_ui_object_y_justify_offset[obj->type](obj, y);
				break;
			}
			case ui_attr_item_number:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_item_number[obj->type](obj, value);
				break;
			}
			case ui_attr_item_number2:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_item_number2[obj->type](obj, value);
				break;
			}
			case ui_attr_left_connection:
			{
				UI_OBJECT *value;

				value = va_arg(*args, UI_OBJECT *);
				fn_set_ui_object_left_connection[obj->type](obj, value);
				break;
			}
			case ui_attr_list_box_y_space:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_list_box_y_space[obj->type](obj, value);
				break;
			}
			case ui_attr_list_item:
				fn_set_ui_object_list_item[obj->type](obj, 1);
				break;
			case ui_attr_next:
			{
				UI_OBJECT *value;

				value = va_arg(*args, UI_OBJECT *);
				fn_set_ui_object_next[obj->type](obj, value);
				break;
			}
			case ui_attr_notify_on:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_notify_on[obj->type](obj, value);
				break;
			}
			case ui_attr_object_id:
			{
				wchar_t *value;

				value = va_arg(*args, wchar_t *);
				fn_set_ui_object_id[obj->type](obj, value);
				break;
			}
			case ui_attr_parent:
			{
				UI_OBJECT *value;

				value = va_arg(*args, UI_OBJECT *);
				fn_set_ui_object_parent[obj->type](obj, value);
				break;
			}
			case ui_attr_prev:
			{
				UI_OBJECT *value;

				value = va_arg(*args, UI_OBJECT *);
				fn_set_ui_object_prev[obj->type](obj, value);
				break;
			}
			case ui_attr_highlighted_position:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_highlighted_x_end[obj->type](obj, x);
				fn_set_ui_object_highlighted_y_end[obj->type](obj, y);
				fn_set_ui_object_highlighted_x_start[obj->type](obj, x);
				fn_set_ui_object_highlighted_y_start[obj->type](obj, y);
				break;
			}
			case ui_attr_highlighted_position_end:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_highlighted_x_end[obj->type](obj, x);
				fn_set_ui_object_highlighted_y_end[obj->type](obj, y);
				break;
			}
			case ui_attr_highlighted_position_start:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_highlighted_x_start[obj->type](obj, x);
				fn_set_ui_object_highlighted_y_start[obj->type](obj, y);
				break;
			}
			case ui_attr_selected_position:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_selected_x_end[obj->type](obj, x);
				fn_set_ui_object_selected_y_end[obj->type](obj, y);
				fn_set_ui_object_selected_x_start[obj->type](obj, x);
				fn_set_ui_object_selected_y_start[obj->type](obj, y);
				break;
			}
			case ui_attr_selected_position_end:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_selected_x_end[obj->type](obj, x);
				fn_set_ui_object_selected_y_end[obj->type](obj, y);
				break;
			}
			case ui_attr_selected_position_start:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_selected_x_start[obj->type](obj, x);
				fn_set_ui_object_selected_y_start[obj->type](obj, y);
				break;
			}
			case ui_attr_position:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_x_end[obj->type](obj, x);
				fn_set_ui_object_y_end[obj->type](obj, y);
				fn_set_ui_object_x_start[obj->type](obj, x);
				fn_set_ui_object_y_start[obj->type](obj, y);
				break;
			}
			case ui_attr_position_end:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_x_end[obj->type](obj, x);
				fn_set_ui_object_y_end[obj->type](obj, y);
				break;
			}
			case ui_attr_position_start:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_x_start[obj->type](obj, x);
				fn_set_ui_object_y_start[obj->type](obj, y);
				break;
			}
			case ui_attr_position_offset_time:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_position_offset_time[obj->type](obj, value);
				break;
			}
			case ui_attr_position_start_time:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_position_start_time[obj->type](obj, value);
				break;
			}
			case ui_attr_position_time_length:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_position_time_length[obj->type](obj, value);
				break;
			}
			case ui_attr_position_t_value:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_position_t_value[obj->type](obj, value);
				break;
			}
			case ui_attr_position_t_value_increment_type:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_position_t_value_increment_type[obj->type](obj, value);
				break;
			}
			case ui_attr_right_connection:
			{
				UI_OBJECT *value;

				value = va_arg(*args, UI_OBJECT *);
				fn_set_ui_object_right_connection[obj->type](obj, value);
				break;
			}
			case ui_attr_link_1b4:
			{
				UI_OBJECT *value;

				value = va_arg(*args, UI_OBJECT *);
				fn_set_ui_object_link_1b4[obj->type](obj, value);
				break;
			}
			case ui_attr_selected_colour:
			{
				unsigned char red;
				unsigned char green;
				unsigned char blue;
				unsigned char alpha;

				red = va_arg(*args, unsigned char);
				green = va_arg(*args, unsigned char);
				blue = va_arg(*args, unsigned char);
				alpha = va_arg(*args, unsigned char);
				fn_set_ui_object_selected_font_colour_end[obj->type](obj, red, green, blue, alpha);
				fn_set_ui_object_selected_font_colour_start[obj->type](obj, red, green, blue, alpha);
				break;
			}
			case ui_attr_selected_colour_end:
			{
				unsigned char red;
				unsigned char green;
				unsigned char blue;
				unsigned char alpha;

				red = va_arg(*args, unsigned char);
				green = va_arg(*args, unsigned char);
				blue = va_arg(*args, unsigned char);
				alpha = va_arg(*args, unsigned char);
				fn_set_ui_object_selected_font_colour_end[obj->type](obj, red, green, blue, alpha);
				break;
			}
			case ui_attr_selected_colour_start:
			{
				unsigned char red;
				unsigned char green;
				unsigned char blue;
				unsigned char alpha;

				red = va_arg(*args, unsigned char);
				green = va_arg(*args, unsigned char);
				blue = va_arg(*args, unsigned char);
				alpha = va_arg(*args, unsigned char);
				fn_set_ui_object_selected_font_colour_start[obj->type](obj, red, green, blue, alpha);
				break;
			}
			case ui_attr_selected_font_colour:
			{
				unsigned char red;
				unsigned char green;
				unsigned char blue;
				unsigned char alpha;

				red = va_arg(*args, unsigned char);
				green = va_arg(*args, unsigned char);
				blue = va_arg(*args, unsigned char);
				alpha = va_arg(*args, unsigned char);
				fn_set_ui_object_selected_font_colour_end[obj->type](obj, red, green, blue, alpha);
				fn_set_ui_object_selected_font_colour_start[obj->type](obj, red, green, blue, alpha);
				break;
			}
			case ui_attr_selected_font_colour_end:
			{
				unsigned char red;
				unsigned char green;
				unsigned char blue;
				unsigned char alpha;

				red = va_arg(*args, unsigned char);
				green = va_arg(*args, unsigned char);
				blue = va_arg(*args, unsigned char);
				alpha = va_arg(*args, unsigned char);
				fn_set_ui_object_selected_font_colour_end[obj->type](obj, red, green, blue, alpha);
				break;
			}
			case ui_attr_selected_font_colour_start:
			{
				unsigned char red;
				unsigned char green;
				unsigned char blue;
				unsigned char alpha;

				red = va_arg(*args, unsigned char);
				green = va_arg(*args, unsigned char);
				blue = va_arg(*args, unsigned char);
				alpha = va_arg(*args, unsigned char);
				fn_set_ui_object_selected_font_colour_start[obj->type](obj, red, green, blue, alpha);
				break;
			}
			case ui_attr_selected_font_size:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_selected_font_size_end[obj->type](obj, value);
				fn_set_ui_object_selected_font_size_start[obj->type](obj, value);
				break;
			}
			case ui_attr_selected_font_size_end:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_selected_font_size_end[obj->type](obj, value);
				break;
			}
			case ui_attr_selected_font_size_start:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_selected_font_size_start[obj->type](obj, value);
				break;
			}
			case ui_attr_selected_font_type:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_selected_font_type[obj->type](obj, value);
				break;
			}
			case ui_attr_selected_texture_graphic:
			{
				void *value;

				value = va_arg(*args, void *);
				fn_set_ui_object_selected_texture_graphic[obj->type](obj, value);
				break;
			}
			case ui_attr_highlighted_size:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_highlighted_x_size_end[obj->type](obj, x);
				fn_set_ui_object_highlighted_y_size_end[obj->type](obj, y);
				fn_set_ui_object_highlighted_x_size_start[obj->type](obj, x);
				fn_set_ui_object_highlighted_y_size_start[obj->type](obj, y);
				break;
			}
			case ui_attr_highlighted_size_end:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_highlighted_x_size_end[obj->type](obj, x);
				fn_set_ui_object_highlighted_y_size_end[obj->type](obj, y);
				break;
			}
			case ui_attr_highlighted_size_start:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_highlighted_x_size_start[obj->type](obj, x);
				fn_set_ui_object_highlighted_y_size_start[obj->type](obj, y);
				break;
			}
			case ui_attr_selected_size:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_selected_x_size_end[obj->type](obj, x);
				fn_set_ui_object_selected_y_size_end[obj->type](obj, y);
				fn_set_ui_object_selected_x_size_start[obj->type](obj, x);
				fn_set_ui_object_selected_y_size_start[obj->type](obj, y);
				break;
			}
			case ui_attr_selected_size_end:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_selected_x_size_end[obj->type](obj, x);
				fn_set_ui_object_selected_y_size_end[obj->type](obj, y);
				break;
			}
			case ui_attr_selected_size_start:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_selected_x_size_start[obj->type](obj, x);
				fn_set_ui_object_selected_y_size_start[obj->type](obj, y);
				break;
			}
			case ui_attr_size:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_x_size_end[obj->type](obj, x);
				fn_set_ui_object_y_size_end[obj->type](obj, y);
				fn_set_ui_object_x_size_start[obj->type](obj, x);
				fn_set_ui_object_y_size_start[obj->type](obj, y);
				break;
			}
			case ui_attr_size_end:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_x_size_end[obj->type](obj, x);
				fn_set_ui_object_y_size_end[obj->type](obj, y);
				break;
			}
			case ui_attr_size_start:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_x_size_start[obj->type](obj, x);
				fn_set_ui_object_y_size_start[obj->type](obj, y);
				break;
			}
			case ui_attr_size_offset_time:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_size_offset_time[obj->type](obj, value);
				break;
			}
			case ui_attr_size_start_time:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_size_start_time[obj->type](obj, value);
				break;
			}
			case ui_attr_size_time_length:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_size_time_length[obj->type](obj, value);
				break;
			}
			case ui_attr_size_t_value:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_size_t_value[obj->type](obj, value);
				break;
			}
			case ui_attr_size_t_value_increment_type:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_size_t_value_increment_type[obj->type](obj, value);
				break;
			}
			case ui_attr_sound_effect:
			{
				void *value;

				value = va_arg(*args, void *);
				fn_set_ui_object_sound_effect[obj->type](obj, value);
				break;
			}
			case ui_attr_sound_notify_on:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_sound_notify_on[obj->type](obj, value);
				break;
			}
			case ui_attr_state:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_state[obj->type](obj, value);
				break;
			}
			case ui_attr_stretch_graphic:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_stretch_graphic[obj->type](obj, value);
				break;
			}
			case ui_attr_tab_width:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_tab_width[obj->type](obj, value);
				break;
			}
			case ui_attr_text:
			{
				wchar_t *value;

				value = va_arg(*args, wchar_t *);
				fn_set_ui_object_text[obj->type](obj, value);
				break;
			}
			case ui_attr_text_enum:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_text_enum[obj->type](obj, value);
				break;
			}
			case ui_attr_text_render_mode:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_text_render_mode[obj->type](obj, value);
				break;
			}
			case ui_attr_text_justify:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_text_justify[obj->type](obj, value);
				break;
			}
			case ui_attr_text_rotation:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_text_rotation[obj->type](obj, value);
				break;
			}
			case ui_attr_text_word_wrap:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_text_word_wrap[obj->type](obj, value);
				break;
			}
			case ui_attr_texture_graphic:
			{
				void *value;

				value = va_arg(*args, void *);
				fn_set_ui_object_texture_graphic[obj->type](obj, value);
				break;
			}
			case ui_attr_texture_graphic_enum:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_texture_graphic_enum[obj->type](obj, value);
				break;
			}
			case ui_attr_time_colour_function:
			{
				UI_OBJECT_NOTIFY_FUNCTION value;

				value = va_arg(*args, UI_OBJECT_NOTIFY_FUNCTION);
				fn_set_ui_object_time_colour_function[obj->type](obj, value);
				break;
			}
			case ui_attr_time_position_function:
			{
				UI_OBJECT_NOTIFY_FUNCTION value;

				value = va_arg(*args, UI_OBJECT_NOTIFY_FUNCTION);
				fn_set_ui_object_time_position_function[obj->type](obj, value);
				break;
			}
			case ui_attr_time_size_function:
			{
				UI_OBJECT_NOTIFY_FUNCTION value;

				value = va_arg(*args, UI_OBJECT_NOTIFY_FUNCTION);
				fn_set_ui_object_time_size_function[obj->type](obj, value);
				break;
			}
			case ui_attr_up_connection:
			{
				UI_OBJECT *value;

				value = va_arg(*args, UI_OBJECT *);
				fn_set_ui_object_up_connection[obj->type](obj, value);
				break;
			}
			case ui_attr_virtual_coords:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_virtual_coords[obj->type](obj, value);
				break;
			}
			case ui_attr_virtual_position:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_virtual_x[obj->type](obj, x);
				fn_set_ui_object_virtual_y[obj->type](obj, y);
				break;
			}
			case ui_attr_virtual_size:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_virtual_x_size[obj->type](obj, x);
				fn_set_ui_object_virtual_y_size[obj->type](obj, y);
				break;
			}
			case ui_attr_virtual_position_end:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_virtual_x_end[obj->type](obj, x);
				fn_set_ui_object_virtual_y_end[obj->type](obj, y);
				break;
			}
			case ui_attr_virtual_position_start:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_virtual_x_start[obj->type](obj, x);
				fn_set_ui_object_virtual_y_start[obj->type](obj, y);
				break;
			}
			case ui_attr_virtual_size_end:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_virtual_end_x_size[obj->type](obj, x);
				fn_set_ui_object_virtual_end_y_size[obj->type](obj, y);
				break;
			}
			case ui_attr_virtual_size_start:
			{
				float x;
				float y;

				x = va_arg(*args, double);
				y = va_arg(*args, double);
				fn_set_ui_object_virtual_start_x_size[obj->type](obj, x);
				fn_set_ui_object_virtual_start_y_size[obj->type](obj, y);
				break;
			}
			case ui_attr_offset_time:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_colour_offset_time[obj->type](obj, value);
				fn_set_ui_object_position_offset_time[obj->type](obj, value);
				fn_set_ui_object_size_offset_time[obj->type](obj, value);
				break;
			}
			case ui_attr_start_time:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_colour_start_time[obj->type](obj, value);
				fn_set_ui_object_position_start_time[obj->type](obj, value);
				fn_set_ui_object_size_start_time[obj->type](obj, value);
				break;
			}
			case ui_attr_time_length:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_colour_time_length[obj->type](obj, value);
				fn_set_ui_object_position_time_length[obj->type](obj, value);
				fn_set_ui_object_size_time_length[obj->type](obj, value);
				break;
			}
			case ui_attr_t_value:
			{
				float value;

				value = va_arg(*args, double);
				fn_set_ui_object_colour_t_value[obj->type](obj, value);
				fn_set_ui_object_position_t_value[obj->type](obj, value);
				fn_set_ui_object_size_t_value[obj->type](obj, value);
				break;
			}
			case ui_attr_t_value_increment_type:
			{
				int value;

				value = va_arg(*args, int);
				fn_set_ui_object_colour_t_value_increment_type[obj->type](obj, value);
				fn_set_ui_object_position_t_value_increment_type[obj->type](obj, value);
				fn_set_ui_object_size_t_value_increment_type[obj->type](obj, value);
				break;
			}
			case ui_attr_time_function:
			{
				UI_OBJECT_NOTIFY_FUNCTION function;

				function = va_arg(*args, UI_OBJECT_NOTIFY_FUNCTION);
				fn_set_ui_object_time_colour_function[obj->type](obj, function);
				fn_set_ui_object_time_position_function[obj->type](obj, function);
				fn_set_ui_object_time_size_function[obj->type](obj, function);
				break;
			}
			default:
#line 2389 "\modules5\ui\ui_sys\ui_attrs\ui_attrs.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Invalid ui_object attribute = %d", attr);
				break;
		}
	}
}

// FUNCTION: 0x480e40
void set_object_attributes(UI_OBJECT *obj, ...)
{
	va_list args;

	if (obj)
	{
		va_start(args, obj);
		set_ui_object_attributes(obj, &args);
		va_end(args);
	}
}
