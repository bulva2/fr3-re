/* \fr3\source\ui\ui_sbar.c: the bar that marks the selected item in the menus. File name from its error messages, the function
   names are ours. Original range 0x4a7280-0x4a7771. */

#include <debug.h>
#include <ui_object.h>
#include <ui_sys.h>

#define BAR_PULSE_TIME 0.266667f

enum SELECT_BAR_POSITIONS
{
	SELECT_BAR_POSITION_INVALID,
	SELECT_BAR_POSITION_LEFT,
	SELECT_BAR_POSITION_RIGHT,
	SELECT_BAR_POSITION_BOTTOM
};

extern void *get_enter_graphic(void);
extern void func_4a3480(UI_OBJECT *obj, UI_OBJECT *parent);
extern void func_4a3b90(UI_OBJECT *obj, int arg);

UI_OBJECT *select_bar_2;

// FUNCTION: 0x4a7280
void initialise_select_bar(void)
{
	UI_OBJECT *bar = get_ui_object(get_common_ui_object(), L"SELECT_BAR");
	UI_OBJECT *pulse;
	UI_OBJECT *icon;
	void *graphic;

	fn_set_ui_object_notify_on[bar->type](bar, 1);
	pulse = get_ui_object(bar, L"BAR_PULSE");
	fn_set_ui_object_colour_t_value_increment_type[pulse->type](pulse, 2);
	fn_set_ui_object_colour_time_length[pulse->type](pulse, BAR_PULSE_TIME);
	fn_set_ui_object_time_colour_function[pulse->type](pulse, func_4a3b90);
	icon = get_ui_object(bar, L"SELECT_ICON");
	graphic = get_enter_graphic();
	fn_set_ui_object_texture_graphic[icon->type](icon, graphic);
}

// FUNCTION: 0x4a7310
void initialise_select_bar_2(void)
{
	UI_OBJECT *icon;
	void *graphic;

	select_bar_2 = get_ui_object(get_common_ui_object(), L"SELECT_BAR_2");
	icon = get_ui_object(select_bar_2, L"BAR_ICON");
	graphic = get_enter_graphic();
	fn_set_ui_object_texture_graphic[icon->type](icon, graphic);
}

// FUNCTION: 0x4a7350
void initialise_select_bar_2_pulse(void)
{
	UI_OBJECT *pulse = get_ui_object(select_bar_2, L"BAR_PULSE");

	fn_set_ui_object_colour_t_value_increment_type[pulse->type](pulse, 2);
	fn_set_ui_object_colour_time_length[pulse->type](pulse, BAR_PULSE_TIME);
	fn_set_ui_object_time_colour_function[pulse->type](pulse, func_4a3b90);
}

// FUNCTION: 0x4a73a0
void set_select_bar_position(UI_OBJECT *screen, UI_OBJECT *item, int position, int unused)
{
	float x = 0.0f;
	float y = 0.0f;
	float area_y;
	float area_x = 0.0f;
	float area_x_size;
	float area_y_size;
	UI_OBJECT *pulse;
	float x_size;
	float y_size;
	float half_x_size;
	UI_OBJECT *bar;
	UI_OBJECT *obj;

	area_y = 0.0f;
	area_x_size = 0.0f;
	area_y_size = 0.0f;
	bar = get_ui_object(screen, L"SELECT_BAR");
	pulse = get_ui_object(bar, L"BAR_PULSE");
	x_size = fn_get_ui_object_virtual_x_size[pulse->type](pulse);
	y_size = fn_get_ui_object_virtual_y_size[pulse->type](pulse);
	half_x_size = x_size * 0.5f;

	switch (position)
	{
		case SELECT_BAR_POSITION_LEFT:
			x = fn_get_ui_object_virtual_x[item->type](item) - x_size;
			y = fn_get_ui_object_virtual_y[item->type](item);
			fn_set_ui_object_virtual_x[pulse->type](pulse, x);
			fn_set_ui_object_virtual_y[pulse->type](pulse, y);
			area_x_size = fn_get_ui_object_virtual_x_size[item->type](item) + half_x_size;
			area_y_size = y_size;
			area_x = x + half_x_size;
			area_y = y;
			break;
		case SELECT_BAR_POSITION_RIGHT:
			x = fn_get_ui_object_virtual_x[item->type](item) + fn_get_ui_object_virtual_x_size[item->type](item);
			y = fn_get_ui_object_virtual_y[item->type](item);
			fn_set_ui_object_virtual_x[pulse->type](pulse, x);
			fn_set_ui_object_virtual_y[pulse->type](pulse, y);
			area_x_size = fn_get_ui_object_virtual_x_size[item->type](item) + half_x_size;
			area_y_size = y_size;
			area_x = fn_get_ui_object_virtual_x[item->type](item);
			area_y = y;
			break;
		case SELECT_BAR_POSITION_BOTTOM:
			func_4a3480(pulse, screen);
			fn_set_ui_object_virtual_y[pulse->type](pulse, 0.83f);
			x = fn_get_ui_object_virtual_x[pulse->type](pulse);
			y = fn_get_ui_object_virtual_y[pulse->type](pulse);
			area_x_size = x_size;
			area_y_size = fn_get_ui_object_virtual_y_size[screen->type](screen) - y;
			area_x = x;
			area_y = y_size * 0.5f + y;
			break;
		default:
#line 203 "\fr3\source\ui\ui_sbar.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("ui_sbar.c : Not a valid position");
			break;
	}
	obj = get_ui_object(bar, L"BAR_PULSE_BG");
	fn_set_ui_object_virtual_x[obj->type](obj, x);
	fn_set_ui_object_virtual_y[obj->type](obj, y);
	obj = get_ui_object(bar, L"SELECT_ICON");
	fn_set_ui_object_virtual_x[obj->type](obj, x);
	fn_set_ui_object_virtual_y[obj->type](obj, y);
	obj = get_ui_object(bar, L"HIGHLIGHT_AREA");
	fn_set_ui_object_virtual_x[obj->type](obj, area_x);
	fn_set_ui_object_virtual_y[obj->type](obj, area_y);
	fn_set_ui_object_virtual_x_size[obj->type](obj, area_x_size);
	fn_set_ui_object_virtual_y_size[obj->type](obj, area_y_size);
}

// FUNCTION: 0x4a7620
void set_select_bar_2_position(UI_OBJECT *item, int position, int unused)
{
	UI_OBJECT *parent = fn_get_ui_object_parent[item->type](item);
	float x;
	float y;
	float x_size;
	float y_size;
	UI_OBJECT *pulse;
	float pulse_x_size;

	fn_set_ui_object_parent[select_bar_2->type](select_bar_2, parent);
	func_485ca0(select_bar_2, item);
	x = fn_get_ui_object_virtual_x[item->type](item);
	y = fn_get_ui_object_virtual_y[item->type](item);
	x_size = fn_get_ui_object_virtual_x_size[item->type](item);
	y_size = fn_get_ui_object_virtual_y_size[item->type](item);
	fn_set_ui_object_virtual_x[select_bar_2->type](select_bar_2, x);
	fn_set_ui_object_virtual_y[select_bar_2->type](select_bar_2, y);
	fn_set_ui_object_virtual_x_size[select_bar_2->type](select_bar_2, x_size);
	fn_set_ui_object_virtual_y_size[select_bar_2->type](select_bar_2, y_size);
	pulse = get_ui_object(select_bar_2, L"BAR_PULSE");
	pulse_x_size = 27.0f / fn_get_ui_object_x_size[select_bar_2->type](select_bar_2);
	fn_set_ui_object_virtual_x_size[pulse->type](pulse, pulse_x_size);
	switch (position)
	{
		case SELECT_BAR_POSITION_LEFT:
			fn_set_ui_object_virtual_x[pulse->type](pulse, 0.0f);
			break;
		case SELECT_BAR_POSITION_RIGHT:
			fn_set_ui_object_virtual_x[pulse->type](pulse, 1.0f - fn_get_ui_object_virtual_x_size[pulse->type](pulse));
			break;
		default:
#line 293 "\fr3\source\ui\ui_sbar.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Not a valid position for bar icon");
			break;
	}
}
