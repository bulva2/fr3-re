/* \fr3\source\ui\ui_scrns\ui_calib.c: the joystick calibration screen (UI\CALIB.UI): the smallest and the largest value of each
   axis and a slider with its position. Names are FR2's where it has them (its static functions carry a calibration_ prefix here,
   match.py keys names across files); FR3's sliders have our names. */

#include <math.h>
#include <safestr.h>
#include <translat.h>
#include <screen.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_init.h>
#include <ui_msgbx.h>
#include <ui_funcs.h>

#define NUMBER_OF_AXES 6

/* The slider of an axis; the graphics are objects of the screen. */
typedef struct
{
	int value;									/* 0 to 10 */
	UI_OBJECT *background;
	UI_OBJECT *axis;
	UI_OBJECT *level_background;
	UI_OBJECT *highlight;
	UI_OBJECT *marker;
} CALIBRATION_SLIDER;

/* Known members only. */
typedef struct
{
	char data_0[0x18];
	int width;
	int height;
} TEXTURE_GRAPHIC;

extern void start_joystick_calibration(int i);
extern void stop_joystick_calibration(int i);
extern float calibrate_joystick_axis(int i, int axis, int *minimum, int *maximum, int *position);
extern void set_joystick_calibration(int i, int axis, int minimum, int maximum, int centre);
extern int get_gameflow_controller_options_player_index(void);

void calibration_screen_notify_function(UI_OBJECT *obj, int arg);
void calibration_select_function(UI_OBJECT *obj, int arg);
void calibration_draw_function(UI_OBJECT *obj, int arg);
void calibration_back_function(UI_OBJECT *obj, int arg);
void calibration_accept_function(UI_OBJECT *obj, int arg);
void create_calibration_sliders(void);
void create_calibration_slider_background(int i);
void create_calibration_slider_level_background(int i);
void create_calibration_slider_axis(int i);
void create_calibration_slider_marker(int i);
void create_calibration_slider_highlight(int i);
void draw_calibration_slider_background(UI_OBJECT *obj, int arg);
void update_calibration_slider(CALIBRATION_SLIDER *slider);
void update_calibration_text_colours(void);

/* Element 0 of all these is unused. */
wchar_t *axis_names[NUMBER_OF_AXES + 1] =
{
	L"Invalid",
	L"AXIS1",
	L"AXIS2",
	L"AXIS3",
	L"AXIS4",
	L"AXIS5",
	L"AXIS6",
};
UI_OBJECT *ui_calibration_screen = 0;
int calibrating_joystick = 0;
CALIBRATION_SLIDER sliders[NUMBER_OF_AXES + 1];
UI_OBJECT *max_val[NUMBER_OF_AXES + 1];
int axis_values_centre[NUMBER_OF_AXES + 1];
UI_OBJECT *min_val[NUMBER_OF_AXES + 1];
int axis_values_min[NUMBER_OF_AXES + 1];
UI_OBJECT *axis_button[NUMBER_OF_AXES + 1];
float axis_values[NUMBER_OF_AXES + 1];
int axis_values_max[NUMBER_OF_AXES + 1];

// FUNCTION: 0x4a8c30
void initialise_ui_calibration_screens(void)
{
	int i;
	wchar_t buffer[32];

	ui_calibration_screen = get_screen_ui_object(L"UI\\CALIB.UI");
	fn_set_ui_object_function[ui_calibration_screen->type](ui_calibration_screen, calibration_screen_notify_function);
	fn_set_ui_object_notify_on[ui_calibration_screen->type](ui_calibration_screen, 3);
	fn_set_ui_object_draw_function[ui_calibration_screen->type](ui_calibration_screen, calibration_draw_function);
	for (i = 1; i < NUMBER_OF_AXES + 1; i++)
	{
		axis_values[i] = 0.5f;
		axis_values_min[i] = 99999;
		axis_values_max[i] = -99999;
		axis_values_centre[i] = 99999;
		axis_button[i] = get_ui_object(ui_calibration_screen, axis_names[i]);
		safe_swprintf(buffer, 32, L"%s%s", axis_names[i], L"MINVAL");
		min_val[i] = get_ui_object(ui_calibration_screen, buffer);
		fn_set_ui_object_font_colour[min_val[i]->type](min_val[i], ui_text_colour.r, ui_text_colour.g, ui_text_colour.b, ui_text_colour.a);
		safe_swprintf(buffer, 32, L"%s%s", axis_names[i], L"MAXVAL");
		max_val[i] = get_ui_object(ui_calibration_screen, buffer);
		fn_set_ui_object_font_colour[max_val[i]->type](max_val[i], ui_text_colour.r, ui_text_colour.g, ui_text_colour.b, ui_text_colour.a);
		fn_set_ui_object_item_number[axis_button[i]->type](axis_button[i], i);
		fn_set_ui_object_function[axis_button[i]->type](axis_button[i], calibration_select_function);
	}
	create_calibration_sliders();
}

// FUNCTION: 0x4a8dd0
void calibration_screen_notify_function(UI_OBJECT *obj, int arg)
{
	calibrating_joystick = 1;
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		int joystick = get_gameflow_controller_options_player_index();
		int i;

		for (i = 1; i < NUMBER_OF_AXES + 1; i++)
		{
			axis_values[i] = 0.5f;
			axis_values_min[i] = 99999;
			axis_values_max[i] = -99999;
			axis_values_centre[i] = 99999;
		}
		start_joystick_calibration(joystick);
		initialise_screen(obj, 0x1b3, 0, 1);
		set_back_event_function_ptr(calibration_back_function);
	}
	else
	{
		set_back_event_function_ptr(0);
		stop_joystick_calibration(get_gameflow_controller_options_player_index());
	}
}

// FUNCTION: 0x4a8e70
UI_OBJECT *get_ui_calibration_screen(void)
{
	return ui_calibration_screen;
}

// FUNCTION: 0x4a8e80
void update_calibration_texts(void)
{
	int i;
	wchar_t buffer[32];

	for (i = 1; i < NUMBER_OF_AXES + 1; i++)
	{
		safe_swprintf(buffer, 32, L"%d", axis_values_min[i]);
		fn_set_ui_object_text[min_val[i]->type](min_val[i], buffer);
		safe_swprintf(buffer, 32, L"%d", axis_values_max[i]);
		fn_set_ui_object_text[max_val[i]->type](max_val[i], buffer);
	}
}

// FUNCTION: 0x4a8f00
void calibration_select_function(UI_OBJECT *obj, int arg)
{
	ui_select_sound_effect = 9;
}

// FUNCTION: 0x4a8f10
void calibration_draw_function(UI_OBJECT *obj, int arg)
{
	int i;
	int joystick = get_gameflow_controller_options_player_index();

	axis_values[1] = calibrate_joystick_axis(joystick, 0, &axis_values_min[1], &axis_values_max[1], &axis_values_centre[1]);
	axis_values[2] = calibrate_joystick_axis(joystick, 1, &axis_values_min[2], &axis_values_max[2], &axis_values_centre[2]);
	axis_values[3] = calibrate_joystick_axis(joystick, 2, &axis_values_min[3], &axis_values_max[3], &axis_values_centre[3]);
	axis_values[4] = calibrate_joystick_axis(joystick, 3, &axis_values_min[4], &axis_values_max[4], &axis_values_centre[4]);
	axis_values[5] = calibrate_joystick_axis(joystick, 4, &axis_values_min[5], &axis_values_max[5], &axis_values_centre[5]);
	axis_values[6] = calibrate_joystick_axis(joystick, 5, &axis_values_min[6], &axis_values_max[6], &axis_values_centre[6]);
	update_calibration_texts();
	update_calibration_text_colours();
	for (i = 1; i < NUMBER_OF_AXES + 1; i++)
	{
		sliders[i].value = (int)floor(axis_values[i] * 10.0f + 0.5f);
		update_calibration_slider(&sliders[i]);
	}
}

// FUNCTION: 0x4a9050
int is_axis_calibrated(int joystick, int axis)
{
	int result = 1;

	if (axis_values_min[axis + 1] >= axis_values_max[axis + 1])
		result = 0;
	return result;
}

// FUNCTION: 0x4a9070
int get_calibrating_joystick(void)
{
	return calibrating_joystick;
}

// FUNCTION: 0x4a9080
void calibration_back_function(UI_OBJECT *obj, int arg)
{
	activate_a_popup_box(get_text(0x475), 1, calibration_accept_function, 1);
}

// FUNCTION: 0x4a90a0
void calibration_accept_function(UI_OBJECT *obj, int arg)
{
	int joystick = get_gameflow_controller_options_player_index();
	unsigned int item = fn_get_ui_object_item_number[obj->type](obj);

	deactivate_a_popup_box();
	switch (item)
	{
		case 101:
			return;
		case 100:
		default:
			break;
	}
	set_joystick_calibration(joystick, 0, axis_values_min[1], axis_values_max[1], axis_values_centre[1]);
	set_joystick_calibration(joystick, 1, axis_values_min[2], axis_values_max[2], axis_values_centre[2]);
	set_joystick_calibration(joystick, 2, axis_values_min[3], axis_values_max[3], axis_values_centre[3]);
	set_joystick_calibration(joystick, 3, axis_values_min[4], axis_values_max[4], axis_values_centre[4]);
	set_joystick_calibration(joystick, 4, axis_values_min[5], axis_values_max[5], axis_values_centre[5]);
	set_joystick_calibration(joystick, 5, axis_values_min[6], axis_values_max[6], axis_values_centre[6]);
	set_game_flow_ui_module_state(2);
}

// FUNCTION: 0x4a91a0
void create_calibration_sliders(void)
{
	int i;

	for (i = 1; i < NUMBER_OF_AXES + 1; i++)
	{
		create_calibration_slider_axis(i);
		create_calibration_slider_background(i);
		create_calibration_slider_level_background(i);
		create_calibration_slider_marker(i);
		create_calibration_slider_highlight(i);
		sliders[i].value = (int)floor(axis_values[i] * 10.0f + 0.5f);
		update_calibration_slider(&sliders[i]);
	}
}

// FUNCTION: 0x4a9230
void create_calibration_slider_background(int i)
{
	UI_OBJECT *obj;
	wchar_t buffer[64];

	safe_swprintf(buffer, 64, L"SLIDER_BACKGROUND_%s", axis_names[i]);
	obj = get_ui_object(ui_calibration_screen, buffer);
	if (obj)
		fn_set_ui_object_draw_function[obj->type](obj, draw_calibration_slider_background);
	sliders[i].background = obj;
}

// FUNCTION: 0x4a92a0
void create_calibration_slider_level_background(int i)
{
	UI_OBJECT *obj;
	wchar_t buffer[64];

	safe_swprintf(buffer, 64, L"SLIDER_LEVEL_BACKGROUND_%s", axis_names[i]);
	obj = get_ui_object(ui_calibration_screen, buffer);
	if (obj)
		fn_set_ui_object_draw_function[obj->type](obj, draw_calibration_slider_background);
	sliders[i].level_background = obj;
}

// FUNCTION: 0x4a9310
void create_calibration_slider_axis(int i)
{
	wchar_t buffer[64];

	safe_swprintf(buffer, 64, L"%s", axis_names[i]);
	sliders[i].axis = get_ui_object(ui_calibration_screen, buffer);
}

// FUNCTION: 0x4a9370
void create_calibration_slider_marker(int i)
{
	wchar_t buffer[64];

	safe_swprintf(buffer, 64, L"SLIDER_MARKER_%s", axis_names[i]);
	sliders[i].marker = get_ui_object(ui_calibration_screen, buffer);
}

// FUNCTION: 0x4a93d0
void create_calibration_slider_highlight(int i)
{
	wchar_t buffer[64];

	safe_swprintf(buffer, 64, L"SLIDER_HIGHLIGHT_%s", axis_names[i]);
	sliders[i].highlight = get_ui_object(ui_calibration_screen, buffer);
}

// FUNCTION: 0x4a9430
void draw_calibration_slider_background(UI_OBJECT *obj, int arg)
{
	TEXTURE_GRAPHIC *graphic = get_texture_graphic_from_filename("GRAPHICS\\GAME\\OPTIONS\\VOLBAR.PSD");
	float x = fn_get_ui_object_x[obj->type](obj);
	float y = fn_get_ui_object_y[obj->type](obj);
	float height;
	float width = get_screen_width(main_screen) * (1.0f / 640.0f) * graphic->width;

	height = get_screen_height(main_screen) * (1.0f / 480.0f) * graphic->height;
	draw_texture_graphic(x, y, x + width, y + height, graphic, fn_get_ui_object_colour[obj->type](obj));
}

// FUNCTION: 0x4a94e0
float get_calibration_slider_bar_width(CALIBRATION_SLIDER *slider)
{
	float width;
	float screen_width = get_screen_width(main_screen);
	TEXTURE_GRAPHIC *graphic = get_texture_graphic_from_filename("GRAPHICS\\GAME\\OPTIONS\\VOLBAR.PSD");

	width = graphic->width;
	width /= screen_width;
	return width * (screen_width / 640.0f);
}

// FUNCTION: 0x4a9520
float get_calibration_slider_marker_width(CALIBRATION_SLIDER *slider)
{
	float width;
	float screen_width = get_screen_width(main_screen);
	TEXTURE_GRAPHIC *graphic = get_texture_graphic_from_filename("GRAPHICS\\GAME\\OPTIONS\\VOLSLIDE.PSD");

	width = graphic->width;
	width /= screen_width;
	return width * (screen_width / 640.0f);
}

// FUNCTION: 0x4a9560
void set_calibration_slider_level(CALIBRATION_SLIDER *slider, float x)
{
	float level_x = fn_get_ui_object_virtual_x[slider->level_background->type](slider->level_background);

	fn_set_ui_object_virtual_x_size[slider->level_background->type](slider->level_background, x - level_x);
}

// FUNCTION: 0x4a95a0
void update_calibration_slider(CALIBRATION_SLIDER *slider)
{
	float bar_width;
	float steps;
	float step;
	float marker_width;
	float x = fn_get_ui_object_virtual_x[slider->background->type](slider->background);

	bar_width = get_calibration_slider_bar_width(slider);
	marker_width = get_calibration_slider_marker_width(slider);
	steps = 10.0f;
	step = bar_width / steps;
	x += slider->value * step;
	x -= marker_width * 0.5f;
	fn_set_ui_object_virtual_x[slider->marker->type](slider->marker, x);
	set_calibration_slider_level(slider, x);
}

// FUNCTION: 0x4a9610
void update_calibration_text_colours(void)
{
	int i;

	for (i = 1; i < NUMBER_OF_AXES + 1; i++)
	{
		fn_set_ui_object_font_colour[max_val[i]->type](max_val[i], ui_text_colour.r, ui_text_colour.g, ui_text_colour.b, ui_text_colour.a);
		fn_set_ui_object_font_colour[min_val[i]->type](min_val[i], ui_text_colour.r, ui_text_colour.g, ui_text_colour.b, ui_text_colour.a);
	}
}
