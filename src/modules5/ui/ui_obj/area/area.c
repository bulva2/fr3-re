/* Object 189: areas' shared helpers: bounded time values, resetting time values, autosizing, copying.
   \modules5\ui\ui_obj\area\area.c: file name from Total Immersion Racing; names are FR2's, except the blur ones,
   internal_reset_time_values and the recursively_reset_ ones (ours). */

#include <string.h>
#include <ui_object.h>

extern int main_screen;
extern int get_screen_width(int screen);
extern int get_screen_height(int screen);
extern int func_4235d0(void *graphic);
extern void func_423470(void *graphic, int *width, int *height);
extern void *func_47d750(UI_OBJECT *obj);
extern float func_489060(UI_OBJECT *obj);
extern float func_489140(UI_OBJECT *obj);

void autosize_object(UI_OBJECT *obj);
void internal_reset_blur_time_values(UI_OBJECT *obj);
void reset_blur_time_values(UI_OBJECT *obj);
void recursively_reset_blur_time_values(UI_OBJECT *obj);
void internal_reset_colour_time_values(UI_OBJECT *obj);
void reset_colour_time_values(UI_OBJECT *obj);
void recursively_reset_colour_time_values(UI_OBJECT *obj);
void internal_reset_position_time_values(UI_OBJECT *obj);
void reset_position_time_values(UI_OBJECT *obj);
void recursively_reset_position_time_values(UI_OBJECT *obj);
void internal_reset_size_time_values(UI_OBJECT *obj);
void reset_size_time_values(UI_OBJECT *obj);
void recursively_reset_size_time_values(UI_OBJECT *obj);

// FUNCTION: 0x482350
float get_ui_object_bounded_blur_t_value(UI_OBJECT *obj)
{
	float t;
	float time_length;
	float start_time;

	time_length = fn_get_ui_object_blur_time_length[obj->type](obj);
	if (time_length > 0.0f)
	{
		start_time = fn_get_ui_object_blur_start_time[obj->type](obj);
		t = (start_time - fn_get_ui_object_blur_offset_time[obj->type](obj)) / time_length;
		t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
	}
	else
		t = 0.0f;
	return t;
}

// FUNCTION: 0x482400
float get_ui_object_bounded_colour_t_value(UI_OBJECT *obj)
{
	float t;
	float time_length;
	float start_time;

	time_length = fn_get_ui_object_colour_time_length[obj->type](obj);
	if (time_length > 0.0f)
	{
		start_time = fn_get_ui_object_colour_start_time[obj->type](obj);
		t = (start_time - fn_get_ui_object_colour_offset_time[obj->type](obj)) / time_length;
		t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
	}
	else
		t = 0.0f;
	return t;
}

// FUNCTION: 0x4824b0
float get_ui_object_bounded_position_t_value(UI_OBJECT *obj)
{
	float t;
	float time_length;
	float start_time;

	time_length = fn_get_ui_object_position_time_length[obj->type](obj);
	if (time_length > 0.0f)
	{
		start_time = fn_get_ui_object_position_start_time[obj->type](obj);
		t = (start_time - fn_get_ui_object_position_offset_time[obj->type](obj)) / time_length;
		t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
	}
	else
		t = 0.0f;
	return t;
}

// FUNCTION: 0x482560
float get_ui_object_bounded_size_t_value(UI_OBJECT *obj)
{
	float t;
	float start_time;
	float time_length;

	time_length = fn_get_ui_object_size_time_length[obj->type](obj);
	if (time_length > 0.0f)
	{
		start_time = fn_get_ui_object_size_start_time[obj->type](obj);
		t = (start_time - fn_get_ui_object_size_offset_time[obj->type](obj)) / time_length;
		t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
	}
	else
		t = 0.0f;
	return t;
}

// FUNCTION: 0x482610
void internal_reset_time_values(UI_OBJECT *obj)
{
	internal_reset_blur_time_values(obj);
	internal_reset_colour_time_values(obj);
	internal_reset_position_time_values(obj);
	internal_reset_size_time_values(obj);
}

// FUNCTION: 0x482630
void reset_time_values(UI_OBJECT *obj)
{
	reset_blur_time_values(obj);
	reset_colour_time_values(obj);
	reset_position_time_values(obj);
	reset_size_time_values(obj);
}

// FUNCTION: 0x482650
void reset_blur_time_values(UI_OBJECT *obj)
{
	UI_OBJECT *child;

	internal_reset_blur_time_values(obj);
	child = fn_get_ui_object_child[obj->type](obj);
	if (child)
		recursively_reset_blur_time_values(child);
}

// FUNCTION: 0x482680
void reset_colour_time_values(UI_OBJECT *obj)
{
	UI_OBJECT *child;

	internal_reset_colour_time_values(obj);
	child = fn_get_ui_object_child[obj->type](obj);
	if (child)
		recursively_reset_colour_time_values(child);
}

// FUNCTION: 0x4826b0
void reset_position_time_values(UI_OBJECT *obj)
{
	UI_OBJECT *child;

	internal_reset_position_time_values(obj);
	child = fn_get_ui_object_child[obj->type](obj);
	if (child)
		recursively_reset_position_time_values(child);
}

// FUNCTION: 0x4826e0
void reset_size_time_values(UI_OBJECT *obj)
{
	UI_OBJECT *child;

	internal_reset_size_time_values(obj);
	child = fn_get_ui_object_child[obj->type](obj);
	if (child)
		recursively_reset_size_time_values(child);
}

// FUNCTION: 0x482710
void recursively_reset_blur_time_values(UI_OBJECT *obj)
{
	UI_OBJECT *child;

	internal_reset_blur_time_values(obj);
	child = fn_get_ui_object_child[obj->type](obj);
	if (child)
		recursively_reset_blur_time_values(child);
	obj = fn_get_ui_object_next[obj->type](obj);
	if (obj)
		recursively_reset_blur_time_values(obj);
}

// FUNCTION: 0x482750
void recursively_reset_colour_time_values(UI_OBJECT *obj)
{
	UI_OBJECT *child;

	internal_reset_colour_time_values(obj);
	child = fn_get_ui_object_child[obj->type](obj);
	if (child)
		recursively_reset_colour_time_values(child);
	obj = fn_get_ui_object_next[obj->type](obj);
	if (obj)
		recursively_reset_colour_time_values(obj);
}

// FUNCTION: 0x482790
void recursively_reset_position_time_values(UI_OBJECT *obj)
{
	UI_OBJECT *child;

	internal_reset_position_time_values(obj);
	child = fn_get_ui_object_child[obj->type](obj);
	if (child)
		recursively_reset_position_time_values(child);
	obj = fn_get_ui_object_next[obj->type](obj);
	if (obj)
		recursively_reset_position_time_values(obj);
}

// FUNCTION: 0x4827d0
void recursively_reset_size_time_values(UI_OBJECT *obj)
{
	UI_OBJECT *child;

	internal_reset_size_time_values(obj);
	child = fn_get_ui_object_child[obj->type](obj);
	if (child)
		recursively_reset_size_time_values(child);
	obj = fn_get_ui_object_next[obj->type](obj);
	if (obj)
		recursively_reset_size_time_values(obj);
}

// FUNCTION: 0x482810
void internal_reset_blur_time_values(UI_OBJECT *obj)
{
	float start_time;

	if (fn_get_ui_object_blur_t_value_increment_type[obj->type](obj) == 1)
	{
		start_time = fn_get_ui_object_blur_offset_time[obj->type](obj) + fn_get_ui_object_blur_time_length[obj->type](obj);
		fn_set_ui_object_blur_start_time[obj->type](obj, start_time);
	}
	else
		fn_set_ui_object_blur_start_time[obj->type](obj, 0.0f);
	fn_set_ui_object_animating_blur_flag[obj->type](obj, 1);
}

// FUNCTION: 0x482880
void internal_reset_colour_time_values(UI_OBJECT *obj)
{
	float start_time;

	if (fn_get_ui_object_colour_t_value_increment_type[obj->type](obj) == 1)
	{
		start_time = fn_get_ui_object_colour_offset_time[obj->type](obj) + fn_get_ui_object_colour_time_length[obj->type](obj);
		fn_set_ui_object_colour_start_time[obj->type](obj, start_time);
	}
	else
		fn_set_ui_object_colour_start_time[obj->type](obj, 0.0f);
	fn_set_ui_object_animating_colour_flag[obj->type](obj, 1);
}

// FUNCTION: 0x4828f0
void internal_reset_position_time_values(UI_OBJECT *obj)
{
	float start_time;

	if (fn_get_ui_object_position_t_value_increment_type[obj->type](obj) == 1)
	{
		start_time = fn_get_ui_object_position_offset_time[obj->type](obj) + fn_get_ui_object_position_time_length[obj->type](obj);
		fn_set_ui_object_position_start_time[obj->type](obj, start_time);
	}
	else
		fn_set_ui_object_position_start_time[obj->type](obj, 0.0f);
	fn_set_ui_object_animating_position_flag[obj->type](obj, 1);
}

// FUNCTION: 0x482960
void internal_reset_size_time_values(UI_OBJECT *obj)
{
	float start_time;

	if (fn_get_ui_object_size_t_value_increment_type[obj->type](obj) == 1)
	{
		start_time = fn_get_ui_object_size_offset_time[obj->type](obj) + fn_get_ui_object_size_time_length[obj->type](obj);
		fn_set_ui_object_size_start_time[obj->type](obj, start_time);
	}
	else
		fn_set_ui_object_size_start_time[obj->type](obj, 0.0f);
	fn_set_ui_object_animating_size_flag[obj->type](obj, 1);
}

// FUNCTION: 0x4829d0
UI_OBJECT *search_ui_object_for_last_child(UI_OBJECT *obj)
{
	UI_OBJECT *child = fn_get_ui_object_child[obj->type](obj);

	if (child)
		while (fn_get_ui_object_next[child->type](child))
			child = fn_get_ui_object_next[child->type](child);
	return child;
}

// FUNCTION: 0x482a10
UI_OBJECT *get_nth_child_from_parent(UI_OBJECT *parent, int n)
{
	UI_OBJECT *child = fn_get_ui_object_child[parent->type](parent);

	while (child && n)
	{
		n--;
		child = fn_get_ui_object_next[child->type](child);
	}
	return child;
}

// FUNCTION: 0x482a40
void recursively_autosize_object(UI_OBJECT *obj)
{
	UI_OBJECT *child;

	if (fn_get_ui_object_autosize[obj->type](obj))
		autosize_object(obj);
	child = fn_get_ui_object_child[obj->type](obj);
	if (child)
		recursively_autosize_object(child);
	obj = fn_get_ui_object_next[obj->type](obj);
	if (obj)
		recursively_autosize_object(obj);
}

// FUNCTION: 0x482a90
void autosize_object(UI_OBJECT *obj)
{
	UI_OBJECT *parent;
	void *graphic;
	int width;
	int height;

	parent = fn_get_ui_object_parent[obj->type](obj);
	if (!parent)
		return;
	graphic = fn_get_ui_object_texture_graphic[obj->type](obj);
	if (!graphic)
		graphic = func_47d750(obj);
	if (!graphic || !func_4235d0(graphic))
		return;
	func_423470(graphic, &width, &height);
	if (fn_get_ui_object_x_size[parent->type](parent))
	{
		if (fn_get_ui_object_virtual_coords[obj->type](obj))
			fn_set_ui_object_x_size[obj->type](obj, width / func_489060(parent));
		else
			fn_set_ui_object_x_size[obj->type](obj, width / func_489060(parent) * get_screen_width(main_screen));
	}
	if (fn_get_ui_object_y_size[parent->type](parent))
	{
		if (fn_get_ui_object_virtual_coords[obj->type](obj))
			fn_set_ui_object_y_size[obj->type](obj, height / func_489140(parent));
		else
			fn_set_ui_object_y_size[obj->type](obj, height / func_489140(parent) * get_screen_height(main_screen));
	}
}

// FUNCTION: 0x482c00
void copy_area_ui_object(UI_OBJECT *obj, AREA_UI_OBJECT *new_area, int unused, AREA_UI_OBJECT *area)
{
	void *dst;
	void *src;

	copy_basic_ui_object(obj, &new_area->basic, unused, &area->basic);
	dst = &new_area->blur_end;
	src = &area->blur_end;
	memcpy(dst, src, sizeof(AREA_UI_OBJECT) - sizeof(BASIC_UI_OBJECT));
	new_area->text = 0;
	if (area->text)
		fn_set_ui_object_text[obj->type](obj, area->text);
}
