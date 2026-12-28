/* Object 233: lists: where the next item goes, adding and removing items, fitting the list to its items.
   \modules5\ui\ui_obj\list\list.c: file name from Total Immersion Racing; names are FR2's, except fit_list_to_items,
   copy_list_ui_object and get_list_item (FR3 only, ours). */

#include <float.h>
#include <fontsys.h>
#include <ui_attrs.h>
#include <ui_object.h>
#include <ui_sys.h>

/* Calls the list's function with the number of the item, from 1. */
// FUNCTION: 0x48d0e0
void ui_object_list_item_function(UI_OBJECT *obj, int arg)
{
	int list_position = 0;
	UI_OBJECT *parent = fn_get_ui_object_parent[obj->type](obj);
	UI_OBJECT *current_list_item = fn_get_ui_object_child[parent->type](parent);
	UI_OBJECT_NOTIFY_FUNCTION pfunction;

	while (current_list_item)
	{
		list_position++;
		if (obj == current_list_item)
			break;
		current_list_item = fn_get_ui_object_next[current_list_item->type](current_list_item);
	}

	pfunction = fn_get_ui_object_function[parent->type](parent);
	if (pfunction)
		pfunction(obj, list_position);
}

/* The y below the lowest item, from the top of the list, in pixels. */
// FUNCTION: 0x48d130
float get_next_list_position(UI_OBJECT *list_object)
{
	LIST_UI_OBJECT *list = list_object->data.list;
	UI_OBJECT *current_list_item = fn_get_ui_object_child[list_object->type](list_object);
	float y_max = -FLT_MAX;
	UI_OBJECT *y_max_object = current_list_item;
	float y = 0.0f;

	if (current_list_item)
	{
		while (current_list_item)
		{
			float object_y = fn_get_ui_object_y[current_list_item->type](current_list_item);

			if (object_y > y_max)
			{
				y_max = object_y;
				y_max_object = current_list_item;
			}
			current_list_item = fn_get_ui_object_next[current_list_item->type](current_list_item);
		}

		y = y_max + fn_get_ui_object_y_size[y_max_object->type](y_max_object) + list->y_space;
		y -= fn_get_ui_object_y[list_object->type](list_object);
	}
	return y;
}

/* The same as a part of the list's height. */
// FUNCTION: 0x48d1d0
float get_next_list_virtual_position(UI_OBJECT *list_object)
{
	LIST_UI_OBJECT *list = list_object->data.list;
	UI_OBJECT *current_list_item = fn_get_ui_object_child[list_object->type](list_object);
	UI_OBJECT *y_max_object = current_list_item;
	float y_max = 0.0f;

	if (current_list_item)
	{
		float y;

		while (current_list_item)
		{
			if (fn_get_ui_object_y[current_list_item->type](current_list_item) > y_max)
			{
				y_max_object = current_list_item;
				y_max = fn_get_ui_object_y[current_list_item->type](current_list_item);
			}
			current_list_item = fn_get_ui_object_next[current_list_item->type](current_list_item);
		}

		y = fn_get_ui_object_y[y_max_object->type](y_max_object);
		y += fn_get_ui_object_y_size[y_max_object->type](y_max_object);
		y -= fn_get_ui_object_y[list_object->type](list_object);
		y = list->y_space + y;
		y /= fn_get_ui_object_y_size[list_object->type](list_object);
		return y;
	}
	return 0;
}

// FUNCTION: 0x48d2a0
void ui_object_destroy_list_items(UI_OBJECT *list)
{
	UI_OBJECT *current_list_item;

	if (!list)
		return;
	current_list_item = fn_get_ui_object_child[list->type](list);

	while (current_list_item)
	{
		UI_OBJECT *destroy_item = current_list_item;

		current_list_item = fn_get_ui_object_next[current_list_item->type](current_list_item);
		destroy_ui_object(destroy_item);
	}

	fn_set_ui_object_child[list->type](list, 0);
}

// FUNCTION: 0x48d2f0
void simple_add_to_pop_up_list(wchar_t *text, UI_OBJECT *obj)
{
	int font_type = fn_get_ui_object_font_type[obj->type](obj);
	RGB_COLOUR font_colour = fn_get_ui_object_font_colour[obj->type](obj);

	add_to_pop_up_list(text, obj, 0, 0, font_type, font_colour);
}

// FUNCTION: 0x48d320
UI_OBJECT *add_to_pop_up_list(wchar_t *text, UI_OBJECT *obj, UI_OBJECT *next_item, int list_id, int font_type, RGB_COLOUR font_colour)
{
	float list_y_size;
	float list_x_size = 1.0f;
	float new_position;
	RGB_COLOUR highlighted_font_colour;
	int word_wrap;
	int highlighted_font_type;
	float y_size;
	int notify_on;
	UI_OBJECT *text_obj;
	BASIC_UI_OBJECT *basic;
	int highlighted_notify_on;

	set_font_type(font_type);
	new_position = get_next_list_position(obj);
	new_position /= fn_get_ui_object_y_size[obj->type](obj);
	list_y_size = get_font_height() / raw_get_basic_ui_object_y_size(obj);
	if (font_type < 0)
		font_type = fn_get_ui_object_font_type[obj->type](obj);
	highlighted_font_type = fn_get_ui_object_highlighted_font_type[obj->type](obj);
	notify_on = fn_get_ui_object_notify_on[obj->type](obj);
	highlighted_notify_on = fn_get_ui_object_highlighted_notify_on[obj->type](obj);
	highlighted_font_colour = fn_get_ui_object_highlighted_font_colour[obj->type](obj);
	word_wrap = fn_get_ui_object_text_word_wrap[obj->type](obj);
	text_obj = create_ui_object(UI_TYPE_AREA,
		ui_attr_next, next_item,
		ui_attr_parent, obj,
		ui_attr_list_item,
		ui_attr_virtual_size, list_x_size, list_y_size,
		ui_attr_virtual_position, 0.0, new_position,
		ui_attr_font_type, font_type,
		ui_attr_font_colour, font_colour.r, font_colour.g, font_colour.b, font_colour.a,
		ui_attr_highlighted_font_type, highlighted_font_type,
		ui_attr_highlighted_font_colour, highlighted_font_colour.r, highlighted_font_colour.g, highlighted_font_colour.b, highlighted_font_colour.a,
		ui_attr_text, text,
		ui_attr_text_justify, fn_get_ui_object_text_justify[obj->type](obj),
		ui_attr_justify_offset, fn_get_ui_object_x_justify_offset[obj->type](obj), fn_get_ui_object_y_justify_offset[obj->type](obj),
		ui_attr_item_number, list_id,
		ui_attr_item_number2, -1,
		ui_attr_function, ui_object_list_item_function,
		ui_attr_tab_width, fn_get_ui_object_tab_width[obj->type](obj),
		ui_attr_notify_on, notify_on,
		ui_attr_clear, 1,
		ui_attr_highlighted_notify_on, highlighted_notify_on,
		ui_attr_text_word_wrap, word_wrap,
		ui_attr_end);
	basic = text_obj->data.basic;
	basic->precalc_x = raw_get_basic_ui_object_x(text_obj);
	basic->precalc_y = raw_get_basic_ui_object_y(text_obj);
	basic->precalc_x_size = raw_get_basic_ui_object_x_size(text_obj);
	basic->precalc_y_size = raw_get_basic_ui_object_y_size(text_obj);
	if (word_wrap)
	{
		float object_y_size;
		float x_size = fn_get_ui_object_x_size[obj->type](obj);
		int lines;

		x_size -= fn_get_ui_object_x_justify_offset[obj->type](obj) * x_size * 2.0f;
		lines = get_text_line_count(text, x_size);
		lines = lines > 1 ? lines : 1;
		object_y_size = fn_get_ui_object_y_size[obj->type](obj);
		y_size = get_font_height() * lines / object_y_size;
		fn_set_ui_object_y_size[text_obj->type](text_obj, y_size);
	}
	return text_obj;
}

// FUNCTION: 0x48d580
int count_number_of_list_items(UI_OBJECT *list)
{
	int count = 0;
	UI_OBJECT *child = fn_get_ui_object_child[list->type](list);

	while (child)
	{
		count++;
		child = fn_get_ui_object_next[child->type](child);
	}

	return count;
}

/* Makes the list as high as its items and keeps the items' sizes. */
// FUNCTION: 0x48d5b0
void fit_list_to_items(UI_OBJECT *list)
{
	UI_OBJECT *child;
	float x_size;
	float next_position;
	float y_end;
	float new_list_y_size;
	float virtual_y;
	float list_y_size;
	float new_y_size;
	float new_x_size;
	float virtual_x_size;
	float virtual_y_size;
	UI_OBJECT *parent;
	float y_size;

	count_number_of_list_items(list);
	y_size = fn_get_ui_object_y_size[list->type](list);
	x_size = fn_get_ui_object_x_size[list->type](list);
	next_position = get_next_list_virtual_position(list);
	y_end = fn_get_ui_object_y_end[list->type](list);
	parent = fn_get_ui_object_parent[list->type](list);
	list_y_size = fn_get_ui_object_y_size[list->type](list) * next_position;
	new_list_y_size = list_y_size / fn_get_ui_object_y_size[parent->type](parent);
	fn_set_ui_object_y_size[list->type](list, new_list_y_size);
	update_precalculated_values(list);
	new_y_size = fn_get_ui_object_y_size[list->type](list);
	new_x_size = fn_get_ui_object_x_size[list->type](list);
	child = fn_get_ui_object_child[list->type](list);

	while (child)
	{
		virtual_y = fn_get_ui_object_virtual_y_end[child->type](child) * y_size / new_y_size;
		fn_set_ui_object_virtual_y[child->type](child, virtual_y);
		virtual_x_size = fn_get_ui_object_virtual_x_size[child->type](child) * x_size / new_x_size;
		fn_set_ui_object_virtual_x_size[child->type](child, virtual_x_size);
		virtual_y_size = fn_get_ui_object_virtual_y_size[child->type](child) * y_size / new_y_size;
		fn_set_ui_object_virtual_y_size[child->type](child, virtual_y_size);
		child = fn_get_ui_object_next[child->type](child);
	}
}

// FUNCTION: 0x48d6f0
void copy_list_ui_object(UI_OBJECT *obj, LIST_UI_OBJECT *new_list, UI_OBJECT *source, LIST_UI_OBJECT *list)
{
	copy_area_ui_object(obj, &new_list->area, source, &list->area);
	new_list->y_space = list->y_space;
}

/* The item with the given number, from 0. */
// FUNCTION: 0x48d710
UI_OBJECT *get_list_item(UI_OBJECT *list, int item)
{
	int count = 0;
	UI_OBJECT *child;

	count_number_of_list_items(list);
	child = fn_get_ui_object_child[list->type](list);

	while (child && count != item)
	{
		count++;
		child = fn_get_ui_object_next[child->type](child);
	}

	return child;
}
