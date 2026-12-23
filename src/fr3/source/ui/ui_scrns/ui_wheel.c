/* \fr3\source\ui\ui_scrns\ui_wheel.c: the settings of a steering wheel (UI\WHEEL.UI): force feedback, its strength, the dead zone and
   the linearity, as sliders. Names are ours. Original range 0x4c7f50-0x4c9bb3. */

#include <stddef.h>
#include <math.h>
#include <debug.h>
#include <guid.h>
#include <safestr.h>
#include <screen.h>
#include <snd_init.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_outpt.h>
#include <ui_init.h>

#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

#define NUM_WHEEL_BUTTONS 8
#define WHEEL_BUTTON_VIBRATION 1
#define WHEEL_BUTTON_PRESSURE 2
#define WHEEL_BUTTON_FFENABLED 3
#define WHEEL_BUTTON_FFSTRENGTH 4
#define WHEEL_BUTTON_DEADZONE 5
#define WHEEL_BUTTON_LINEARITY 6
#define WHEEL_BUTTON_CALIBRATE 7

#define MAX_LEVEL 10.0f
#define ICON_Y 0.16f

/* The slider of a button; the graphics are objects of the screen. */
typedef struct
{
	int value;									/* 0 to 10 */
	UI_OBJECT *area;
	UI_OBJECT *background;
	UI_OBJECT *button;
	UI_OBJECT *level_background;
	UI_OBJECT *marker;
} WHEEL_SLIDER;

/* Known members only. */
typedef struct
{
	char data_0[0x18];
	int width;
	int height;
} TEXTURE_GRAPHIC;

extern void debug_printf(const char *format, ...);
extern int func_49c9a0(void);
extern int get_driver_profile_pressure_sensitive_button_enabled(int player);							/* the driver profile's settings */
extern int get_driver_profile_controller_type(int player);
extern GUID *get_driver_profile_device_guid(int player);
extern int get_driver_profile_controller_vibration(int player);
extern int get_driver_profile_force_feedback_enabled(int player);
extern float get_driver_profile_force_feedback_strength(int player);
extern float get_driver_profile_joystick_deadzone(int player);
extern float get_driver_profile_joystick_linearity(int player);
extern float get_driver_profile_steering_wheel_deadzone(int player);
extern float get_driver_profile_steering_wheel_linearity(int player);
extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a36b0(UI_OBJECT *screen);
extern void func_4a46e0(UI_OBJECT *obj, float *width, float *height);
extern void *get_force_feedback_by_guid(GUID *guid);

void wheel_screen_notify_function(UI_OBJECT *obj, int arg);
void wheel_button_highlighted_function(UI_OBJECT *obj, int arg);
void update_wheel_screen(void);
void wheel_select_function(UI_OBJECT *obj, int arg);
void save_wheel_settings(UI_OBJECT *obj, int arg);
void wheel_back_function(UI_OBJECT *obj, int arg);
void set_wheel_arrows(int button_id, int immediate);
void set_wheel_menu_bar(void);
void create_wheel_sliders(void);
void create_wheel_slider_background(int i);
void create_wheel_slider_level_background(int i);
void create_wheel_slider_button(int i);
void create_wheel_slider_marker(int i);
void draw_wheel_slider_background(UI_OBJECT *obj, int arg);
void change_wheel_slider(UI_OBJECT *obj, int arg);
int is_wheel_slider_selected(WHEEL_SLIDER *slider);
int is_wheel_slider_button(UI_OBJECT *obj);
void update_wheel_slider(WHEEL_SLIDER *slider, int value);
void update_wheel_slider_colours(void);
void set_wheel_slider_menu_bar(UI_OBJECT *obj, int arg, int immediate);
void set_wheel_slider_menu_bar_position(UI_OBJECT *obj, UI_OBJECT *bar, UI_OBJECT *icons, int immediate);
void set_wheel_slider_icon_positions(UI_OBJECT *obj, UI_OBJECT *bar, UI_OBJECT *icons);
void set_wheel_slider_arrows(UI_OBJECT *icons, int drawable, float x, float y);

wchar_t *wheel_button_ids[NUM_WHEEL_BUTTONS] = {L"Invalid", L"VIBRATION", L"PRESSURE", L"FFENABLED", L"FFSTRENGTH", L"DEADZONE",
	L"LINEARITY", L"CALIBRATE"};
UI_OBJECT *wheel_screen = 0;
int wheel_controller_type = 0;
int wheel_player = 0;
WHEEL_SLIDER wheel_slider[NUM_WHEEL_BUTTONS];
int wheel_button_value[NUM_WHEEL_BUTTONS];
UI_OBJECT *wheel_button[NUM_WHEEL_BUTTONS];
UI_OBJECT *wheel_arrow_right;
WHEEL_SLIDER *current_wheel_slider;
UI_OBJECT *wheel_arrow_left;

// FUNCTION: 0x4c7f50
void initialise_ui_wheel_screens(void)
{
	int i;

	wheel_screen = get_screen_ui_object(L"UI\\WHEEL.UI");
	fn_set_ui_object_notify_on[wheel_screen->type](wheel_screen, 3);
	fn_set_ui_object_function[wheel_screen->type](wheel_screen, wheel_screen_notify_function);
	wheel_arrow_left = get_ui_object(wheel_screen, L"LEFT_ARROW");
	wheel_arrow_right = get_ui_object(wheel_screen, L"RIGHT_ARROW");
	for (i = 1; i < NUM_WHEEL_BUTTONS; i++)
	{
		wheel_button_value[i] = 0;
		wheel_button[i] = get_ui_object(wheel_screen, wheel_button_ids[i]);
		fn_set_ui_object_item_number[wheel_button[i]->type](wheel_button[i], i);
		fn_set_ui_object_function[wheel_button[i]->type](wheel_button[i], wheel_select_function);
		fn_set_ui_object_highlighted_function[wheel_button[i]->type](wheel_button[i], wheel_button_highlighted_function);
	}
	create_wheel_sliders();
}

// FUNCTION: 0x4c8040
void wheel_screen_notify_function(UI_OBJECT *obj, int arg)
{
	int i;
	UI_OBJECT *value;

	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		current_wheel_slider = 0;
		wheel_player = func_49c9a0();
		wheel_controller_type = get_driver_profile_controller_type(wheel_player);
		for (i = 1; i < NUM_WHEEL_BUTTONS; i++)
		{
			switch (i)
			{
				case WHEEL_BUTTON_VIBRATION:
					wheel_button_value[i] = get_driver_profile_controller_vibration(wheel_player);
					break;
				case WHEEL_BUTTON_PRESSURE:
					wheel_button_value[i] = get_driver_profile_pressure_sensitive_button_enabled(wheel_player);
					break;
				case WHEEL_BUTTON_FFENABLED:
					wheel_button_value[i] = get_driver_profile_force_feedback_enabled(wheel_player);
					break;
				case WHEEL_BUTTON_FFSTRENGTH:
					wheel_button_value[i] = (int)floor(get_driver_profile_force_feedback_strength(wheel_player) * 10.0f + 0.5f);
					break;
				case WHEEL_BUTTON_DEADZONE:
					switch (wheel_controller_type)
					{
						case 2:
						default:
							wheel_button_value[i] = (int)floor(get_driver_profile_joystick_deadzone(wheel_player) * 10.0f + 0.5f);
							break;
						case 3:
							wheel_button_value[i] = (int)floor(get_driver_profile_steering_wheel_deadzone(wheel_player) * 10.0f + 0.5f);
							break;
					}
					break;
				case WHEEL_BUTTON_LINEARITY:
					switch (wheel_controller_type)
					{
						case 2:
						default:
							wheel_button_value[i] = (int)floor(get_driver_profile_joystick_linearity(wheel_player) * 10.0f + 0.5f);
							break;
						case 3:
							wheel_button_value[i] = (int)floor(get_driver_profile_steering_wheel_linearity(wheel_player) * 10.0f + 0.5f);
							break;
					}
					break;
				case WHEEL_BUTTON_CALIBRATE:
					wheel_button_value[i] = 0;
					break;
				default:
#line 363 "\fr3\source\ui\ui_scrns\ui_wheel.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("unhandled button index for initialising variables");
					break;
			}
		}
		for (i = 1; i < NUM_WHEEL_BUTTONS; i++)
		{
			if (i == WHEEL_BUTTON_VIBRATION || i == WHEEL_BUTTON_PRESSURE)
				fn_set_ui_object_drawable[wheel_button[i]->type](wheel_button[i], 0);
			else
			{
				if (wheel_slider[i].area)
					fn_set_ui_object_drawable[wheel_slider[i].area->type](wheel_slider[i].area, 1);
				fn_set_ui_object_drawable[wheel_button[i]->type](wheel_button[i], 1);
			}
			if (is_wheel_slider_button(wheel_button[i]) == 1)
				update_wheel_slider(&wheel_slider[i], wheel_button_value[i]);
		}
		set_ui_selected_object(wheel_button[WHEEL_BUTTON_FFENABLED]);
		if (get_force_feedback_by_guid(get_driver_profile_device_guid(wheel_player)))
		{
			value = get_ui_object(wheel_screen, L"FFENABLED_VALUE");
			wheel_button_value[WHEEL_BUTTON_FFENABLED] = 0;
			fn_set_ui_object_disabled[wheel_button[WHEEL_BUTTON_FFENABLED]->type](wheel_button[WHEEL_BUTTON_FFENABLED], 0);
			fn_set_ui_object_font_colour[wheel_button[WHEEL_BUTTON_FFENABLED]->type](wheel_button[WHEEL_BUTTON_FFENABLED],
				ui_text_colour.r, ui_text_colour.g, ui_text_colour.b, ui_text_colour.a);
			fn_set_ui_object_font_colour[value->type](value, ui_text_colour.r, ui_text_colour.g, ui_text_colour.b, ui_text_colour.a);
		}
		else
		{
			value = get_ui_object(wheel_screen, L"FFENABLED_VALUE");
			wheel_button_value[WHEEL_BUTTON_FFENABLED] = 0;
			fn_set_ui_object_disabled[wheel_button[WHEEL_BUTTON_FFENABLED]->type](wheel_button[WHEEL_BUTTON_FFENABLED], 1);
			fn_set_ui_object_font_colour[wheel_button[WHEEL_BUTTON_FFENABLED]->type](wheel_button[WHEEL_BUTTON_FFENABLED],
				ui_disabled_colour.r, ui_disabled_colour.g, ui_disabled_colour.b, ui_disabled_colour.a);
			fn_set_ui_object_font_colour[value->type](value, ui_disabled_colour.r, ui_disabled_colour.g, ui_disabled_colour.b,
				ui_disabled_colour.a);
			if (get_ui_selected_object() == wheel_button[WHEEL_BUTTON_FFENABLED] ||
				get_ui_selected_object() == wheel_button[WHEEL_BUTTON_FFSTRENGTH])
				set_ui_selected_object(wheel_button[WHEEL_BUTTON_DEADZONE]);
		}
		func_4a2980(obj, 0x1b4, 1, 1);
		update_wheel_screen();
		set_wheel_slider_menu_bar(get_ui_selected_object(), 0, 1);
		update_wheel_slider_colours();
		if (is_wheel_slider_button(get_ui_selected_object()) == 1)
		{
			change_wheel_slider(get_ui_selected_object(), arg);
			set_wheel_slider_menu_bar(get_ui_selected_object(), arg, 1);
		}
		else
			current_wheel_slider = 0;
		update_wheel_screen();
		set_back_event_function_ptr(wheel_back_function);
	}
	else
		set_back_event_function_ptr(0);
}

// FUNCTION: 0x4c84b0
UI_OBJECT *get_ui_wheel_screen(void)
{
	return wheel_screen;
}

// FUNCTION: 0x4c84f0
void wheel_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	int button_id = fn_get_ui_object_item_number[obj->type](obj);
	int *direction = (int *)arg;			/* 2 left, 3 right */
	float level;
	float level2;
	float limited;
	float limited2;
	float value2;

	update_wheel_slider_colours();
	if (direction)
	{
		if (*direction == 3)
		{
			switch (button_id)
			{
				case WHEEL_BUTTON_VIBRATION:
				case WHEEL_BUTTON_PRESSURE:
				case WHEEL_BUTTON_FFENABLED:
					wheel_button_value[button_id]++;
					if (wheel_button_value[button_id] > 1)
						wheel_button_value[button_id] = 0;
					play_application_2d_sound_effect(8);
					break;
				case WHEEL_BUTTON_FFSTRENGTH:
				case WHEEL_BUTTON_DEADZONE:
				case WHEEL_BUTTON_LINEARITY:
					if ((float)wheel_button_value[button_id] < MAX_LEVEL)
						play_application_2d_sound_effect(8);
					wheel_button_value[button_id]++;
					if (wheel_button_value[button_id] < 0)
						level = 0;
					else
					{
						if (wheel_button_value[button_id] > MAX_LEVEL)
							limited = MAX_LEVEL;
						else
							limited = wheel_button_value[button_id];
						level = limited;
					}
					wheel_button_value[button_id] = (int)level;
					break;
				case WHEEL_BUTTON_CALIBRATE:
					break;
				default:
#line 646 "\fr3\source\ui\ui_scrns\ui_wheel.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("unknown button type %d", button_id);
					break;
			}
		}
		else if (*direction == 2)
		{
			switch (button_id)
			{
				case WHEEL_BUTTON_VIBRATION:
				case WHEEL_BUTTON_PRESSURE:
				case WHEEL_BUTTON_FFENABLED:
					wheel_button_value[button_id]--;
					if (wheel_button_value[button_id] < 0)
						wheel_button_value[button_id] = 1;
					play_application_2d_sound_effect(8);
					break;
				case WHEEL_BUTTON_FFSTRENGTH:
				case WHEEL_BUTTON_DEADZONE:
				case WHEEL_BUTTON_LINEARITY:
					if (wheel_button_value[button_id] > 0)
						play_application_2d_sound_effect(8);
					wheel_button_value[button_id]--;
					if (wheel_button_value[button_id] < 0)
						level2 = 0;
					else
					{
						value2 = wheel_button_value[button_id];
						if (value2 > MAX_LEVEL)
							limited2 = MAX_LEVEL;
						else
							limited2 = value2;
						level2 = limited2;
					}
					wheel_button_value[button_id] = (int)level2;
					break;
				case WHEEL_BUTTON_CALIBRATE:
					break;
				default:
#line 702 "\fr3\source\ui\ui_scrns\ui_wheel.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("unknown button type %d", button_id);
					break;
			}
		}
	}
	if (is_wheel_slider_button(obj) == 1)
	{
		change_wheel_slider(obj, arg);
		set_wheel_slider_menu_bar(obj, arg, 0);
	}
	else
		current_wheel_slider = 0;
	update_wheel_screen();
}

// FUNCTION: 0x4c8730
void update_wheel_screen(void)
{
	UI_OBJECT *ffenabled;
	UI_OBJECT *vibration;
	int i;
	UI_OBJECT *pressure;

	ffenabled = get_ui_object(wheel_screen, L"FFENABLED_VALUE");
	vibration = get_ui_object(wheel_screen, L"VIBRATION_VALUE");
	pressure = get_ui_object(wheel_screen, L"PRESSURE_VALUE");
	if (get_ui_selected_object() == wheel_button[WHEEL_BUTTON_VIBRATION] ||
		get_ui_selected_object() == wheel_button[WHEEL_BUTTON_PRESSURE])
	{
		fn_set_ui_object_drawable[wheel_button[WHEEL_BUTTON_VIBRATION]->type](wheel_button[WHEEL_BUTTON_VIBRATION], 1);
		fn_set_ui_object_drawable[wheel_button[WHEEL_BUTTON_PRESSURE]->type](wheel_button[WHEEL_BUTTON_PRESSURE], 1);
		fn_set_ui_object_drawable[vibration->type](vibration, 1);
		fn_set_ui_object_drawable[pressure->type](pressure, 1);
		fn_set_ui_object_drawable[ffenabled->type](ffenabled, 0);
	}
	else
	{
		fn_set_ui_object_drawable[ffenabled->type](ffenabled, 1);
		fn_set_ui_object_drawable[wheel_button[WHEEL_BUTTON_VIBRATION]->type](wheel_button[WHEEL_BUTTON_VIBRATION], 0);
		fn_set_ui_object_drawable[wheel_button[WHEEL_BUTTON_PRESSURE]->type](wheel_button[WHEEL_BUTTON_PRESSURE], 0);
		fn_set_ui_object_drawable[vibration->type](vibration, 0);
		fn_set_ui_object_drawable[pressure->type](pressure, 0);
	}
	for (i = 1; i < NUM_WHEEL_BUTTONS; i++)
	{
		get_ui_selected_object();
		if (i == WHEEL_BUTTON_VIBRATION)
		{
			UI_OBJECT *value = get_ui_object(wheel_screen, L"VIBRATION_VALUE");

			if (wheel_button_value[i] == 0)
				fn_set_ui_object_text_enum[value->type](value, 0x2b8);
			else
				fn_set_ui_object_text_enum[value->type](value, 0x2ba);
		}
		if (i == WHEEL_BUTTON_PRESSURE)
		{
			UI_OBJECT *value = get_ui_object(wheel_screen, L"PRESSURE_VALUE");

			if (wheel_button_value[i] == 0)
				fn_set_ui_object_text_enum[value->type](value, 0x2b8);
			else
				fn_set_ui_object_text_enum[value->type](value, 0x2ba);
		}
		if (i == WHEEL_BUTTON_FFENABLED)
		{
			if (wheel_button_value[i] == 0)
			{
				fn_set_ui_object_text_enum[get_ui_object(wheel_screen, L"FFENABLED_VALUE")->type](
					get_ui_object(wheel_screen, L"FFENABLED_VALUE"), 0x2b8);
				fn_set_ui_object_drawable[wheel_slider[WHEEL_BUTTON_FFSTRENGTH].level_background->type](
					wheel_slider[WHEEL_BUTTON_FFSTRENGTH].level_background, 0);
				fn_set_ui_object_drawable[wheel_slider[WHEEL_BUTTON_FFSTRENGTH].marker->type](
					wheel_slider[WHEEL_BUTTON_FFSTRENGTH].marker, 0);
				fn_set_ui_object_disabled[wheel_button[WHEEL_BUTTON_FFSTRENGTH]->type](wheel_button[WHEEL_BUTTON_FFSTRENGTH], 1);
				fn_set_ui_object_font_colour[wheel_button[WHEEL_BUTTON_FFSTRENGTH]->type](wheel_button[WHEEL_BUTTON_FFSTRENGTH],
					ui_disabled_colour.r, ui_disabled_colour.g, ui_disabled_colour.b, ui_disabled_colour.a);
			}
			else
			{
				fn_set_ui_object_text_enum[get_ui_object(wheel_screen, L"FFENABLED_VALUE")->type](
					get_ui_object(wheel_screen, L"FFENABLED_VALUE"), 0x2ba);
				fn_set_ui_object_drawable[wheel_slider[WHEEL_BUTTON_FFSTRENGTH].level_background->type](
					wheel_slider[WHEEL_BUTTON_FFSTRENGTH].level_background, 1);
				fn_set_ui_object_drawable[wheel_slider[WHEEL_BUTTON_FFSTRENGTH].marker->type](
					wheel_slider[WHEEL_BUTTON_FFSTRENGTH].marker, 1);
				fn_set_ui_object_disabled[wheel_button[WHEEL_BUTTON_FFSTRENGTH]->type](wheel_button[WHEEL_BUTTON_FFSTRENGTH], 0);
				fn_set_ui_object_font_colour[wheel_button[WHEEL_BUTTON_FFSTRENGTH]->type](wheel_button[WHEEL_BUTTON_FFSTRENGTH],
					ui_text_colour.r, ui_text_colour.g, ui_text_colour.b, ui_text_colour.a);
				fn_set_ui_object_highlighted_font_colour[wheel_button[WHEEL_BUTTON_FFSTRENGTH]->type](
					wheel_button[WHEEL_BUTTON_FFSTRENGTH], ui_text_colour.r, ui_text_colour.g, ui_text_colour.b, ui_text_colour.a);
			}
		}
	}
	if (!is_wheel_slider_button(get_ui_selected_object()))
	{
		set_wheel_arrows(fn_get_ui_object_item_number[get_ui_selected_object()->type](get_ui_selected_object()), 0);
		set_wheel_menu_bar();
	}
}

// FUNCTION: 0x4c8a90
void wheel_select_function(UI_OBJECT *obj, int arg)
{
	int button_id = fn_get_ui_object_item_number[obj->type](obj);

	reset_ui_object(obj);
	if (button_id != WHEEL_BUTTON_CALIBRATE)
		ui_select_sound_effect = 9;
	else
	{
		add_ui_data_item_int(get_ui_data_output_ptr(), 8, 1);
#line 887 "\fr3\source\ui\ui_scrns\ui_wheel.c"
		set_error_location(__FILE__, __LINE__, 0);
		debug_printf("CONTROLLER CALIBRATE");
		save_wheel_settings(obj, arg);
		func_4a36b0(wheel_screen);
	}
}

// FUNCTION: 0x4c8b10
void save_wheel_settings(UI_OBJECT *obj, int arg)
{
	add_ui_data_item_int(get_ui_data_output_ptr(), 0x14, wheel_button_value[WHEEL_BUTTON_VIBRATION]);
	add_ui_data_item_int(get_ui_data_output_ptr(), 0x10, wheel_button_value[WHEEL_BUTTON_PRESSURE]);
	add_ui_data_item_int(get_ui_data_output_ptr(), 0xc, wheel_button_value[WHEEL_BUTTON_FFENABLED]);
	add_ui_data_item_float(get_ui_data_output_ptr(), 0xd, wheel_button_value[WHEEL_BUTTON_FFSTRENGTH] * 0.1f);
	add_ui_data_item_float(get_ui_data_output_ptr(), 0xe, wheel_button_value[WHEEL_BUTTON_LINEARITY] * 0.1f);
	add_ui_data_item_float(get_ui_data_output_ptr(), 0xa, wheel_button_value[WHEEL_BUTTON_DEADZONE] * 0.1f);
#line 913 "\fr3\source\ui\ui_scrns\ui_wheel.c"
	set_error_location(__FILE__, __LINE__, 0);
	debug_printf("VIBRATION / PRESSURE / FORCE FEEDBACK / FORCE FEEDBACK STRENGTH");
}

// FUNCTION: 0x4c8be0
void wheel_back_function(UI_OBJECT *obj, int arg)
{
	add_ui_data_item_int(get_ui_data_output_ptr(), 0x14, wheel_button_value[WHEEL_BUTTON_VIBRATION]);
	add_ui_data_item_int(get_ui_data_output_ptr(), 0x10, wheel_button_value[WHEEL_BUTTON_PRESSURE]);
	add_ui_data_item_int(get_ui_data_output_ptr(), 0xc, wheel_button_value[WHEEL_BUTTON_FFENABLED]);
	add_ui_data_item_float(get_ui_data_output_ptr(), 0xd, wheel_button_value[WHEEL_BUTTON_FFSTRENGTH] * 0.1f);
	add_ui_data_item_float(get_ui_data_output_ptr(), 0xe, wheel_button_value[WHEEL_BUTTON_LINEARITY] * 0.1f);
	add_ui_data_item_float(get_ui_data_output_ptr(), 0xa, wheel_button_value[WHEEL_BUTTON_DEADZONE] * 0.1f);
	set_game_flow_ui_module_state(2);
#line 932 "\fr3\source\ui\ui_scrns\ui_wheel.c"
	set_error_location(__FILE__, __LINE__, 0);
	debug_printf("BACK - VIBRATION / PRESSURE / FORCE FEEDBACK / FORCE FEEDBACK STRENGTH");
}

// FUNCTION: 0x4c8cb0
void set_wheel_arrows(int button_id, int immediate)
{
	UI_OBJECT *pulse;
	UI_OBJECT *icon;
	UI_OBJECT *bar;
	UI_OBJECT *icon2;
	UI_OBJECT *pulse2;

	bar = get_ui_object(wheel_screen, L"MENUBAR");
	icon = get_ui_object(bar, L"MENUBAR_ICON");
	icon2 = get_ui_object(bar, L"MENUBAR_ICON2");
	pulse = get_ui_object(bar, L"MENUBAR_PULSE");
	pulse2 = get_ui_object(bar, L"MENUBAR_PULSE2");
	if (button_id != WHEEL_BUTTON_CALIBRATE)
	{
		wchar_t name[32];
		float y;
		float x;
		UI_OBJECT *value;
		float arrow_width;
		float height;
		float width;

		fn_set_ui_object_drawable[icon->type](icon, 0);
		fn_set_ui_object_drawable[icon2->type](icon2, 0);
		fn_set_ui_object_drawable[pulse->type](pulse, 0);
		fn_set_ui_object_drawable[pulse2->type](pulse2, 0);
		fn_set_ui_object_drawable[wheel_arrow_left->type](wheel_arrow_left, 1);
		fn_set_ui_object_drawable[wheel_arrow_right->type](wheel_arrow_right, 1);
		safe_swprintf(name, 32, L"%s_VALUE", wheel_button_ids[button_id]);
		value = get_ui_object(wheel_screen, name);
		if (value)
		{
			fn_set_ui_object_drawable[wheel_arrow_left->type](wheel_arrow_left, 1);
			fn_set_ui_object_drawable[wheel_arrow_right->type](wheel_arrow_right, 1);
			width = 0.0f;
			height = 0.0f;
			func_4a46e0(value, &width, &height);
			x = fn_get_ui_object_virtual_x_end[value->type](value);
			arrow_width = fn_get_ui_object_virtual_x_size[wheel_arrow_right->type](wheel_arrow_right);
			x = width + 0.0125f + x;
			y = fn_get_ui_object_virtual_y_end[wheel_button[button_id]->type](wheel_button[button_id]) +
				fn_get_ui_object_virtual_y_size[bar->type](bar) * 0.148148f;
			fn_set_ui_object_virtual_x_start[wheel_arrow_right->type](wheel_arrow_right,
				fn_get_ui_object_virtual_x_end[wheel_arrow_right->type](wheel_arrow_right));
			fn_set_ui_object_virtual_x_end[wheel_arrow_right->type](wheel_arrow_right, x);
			if (immediate == 1)
			{
				fn_set_ui_object_virtual_y_start[wheel_arrow_right->type](wheel_arrow_right, y);
				fn_set_ui_object_virtual_y_start[wheel_arrow_left->type](wheel_arrow_left, y);
			}
			else
			{
				fn_set_ui_object_virtual_y_start[wheel_arrow_right->type](wheel_arrow_right,
					fn_get_ui_object_virtual_y_end[wheel_arrow_right->type](wheel_arrow_right));
				fn_set_ui_object_virtual_y_start[wheel_arrow_left->type](wheel_arrow_left,
					fn_get_ui_object_virtual_y_end[wheel_arrow_left->type](wheel_arrow_left));
			}
			fn_set_ui_object_virtual_y_end[wheel_arrow_right->type](wheel_arrow_right, y);
			fn_set_ui_object_virtual_y_end[wheel_arrow_left->type](wheel_arrow_left, y);
			reset_position_time_values(wheel_arrow_right);
			reset_position_time_values(wheel_arrow_left);
		}
	}
	else
	{
		fn_set_ui_object_drawable[wheel_arrow_left->type](wheel_arrow_left, 0);
		fn_set_ui_object_drawable[wheel_arrow_right->type](wheel_arrow_right, 0);
		fn_set_ui_object_virtual_x[icon2->type](icon2, fn_get_ui_object_virtual_x[pulse2->type](pulse2));
		fn_set_ui_object_virtual_y[icon2->type](icon2, fn_get_ui_object_virtual_y[pulse2->type](pulse2));
		fn_set_ui_object_drawable[icon->type](icon, 0);
		fn_set_ui_object_drawable[icon2->type](icon2, 1);
		fn_set_ui_object_drawable[pulse->type](pulse, 0);
		fn_set_ui_object_drawable[pulse2->type](pulse2, 1);
	}
}

// FUNCTION: 0x4c8fd0
void set_wheel_menu_bar(void)
{
	UI_OBJECT *selected = get_ui_selected_object();
	UI_OBJECT *bar = get_ui_object(wheel_screen, L"MENUBAR");
	float y = fn_get_ui_object_virtual_y[selected->type](selected);
	float width;
	float x;

	fn_set_ui_object_virtual_x_start[bar->type](bar, fn_get_ui_object_virtual_x_end[bar->type](bar));
	if (selected == wheel_button[WHEEL_BUTTON_CALIBRATE])
	{
		x = fn_get_ui_object_virtual_x_end[wheel_button[WHEEL_BUTTON_CALIBRATE]->type](wheel_button[WHEEL_BUTTON_CALIBRATE]);
		x += fn_get_ui_object_virtual_x_size[wheel_button[WHEEL_BUTTON_CALIBRATE]->type](wheel_button[WHEEL_BUTTON_CALIBRATE]);
		fn_set_ui_object_virtual_x_start[wheel_arrow_right->type](wheel_arrow_right, x);
		fn_set_ui_object_virtual_y_start[wheel_arrow_right->type](wheel_arrow_right, y);
		fn_set_ui_object_virtual_x_end[wheel_arrow_right->type](wheel_arrow_right, x);
		fn_set_ui_object_virtual_y_end[wheel_arrow_right->type](wheel_arrow_right, y);
		fn_set_ui_object_virtual_y_start[wheel_arrow_left->type](wheel_arrow_left, y);
		fn_set_ui_object_virtual_y_end[wheel_arrow_left->type](wheel_arrow_left, y);
		x -= 0.95;
		fn_set_ui_object_virtual_x_end[bar->type](bar, x);
	}
	else
	{
		width = fn_get_ui_object_virtual_x_end[wheel_arrow_right->type](wheel_arrow_right);
		width = fn_get_ui_object_virtual_x_size[wheel_arrow_right->type](wheel_arrow_right) + width + 0.00625f - 1.0f;
		fn_set_ui_object_virtual_x_end[bar->type](bar, width);
	}
	fn_set_ui_object_virtual_y_start[bar->type](bar, fn_get_ui_object_virtual_y_end[bar->type](bar));
	fn_set_ui_object_virtual_y_end[bar->type](bar, y);
	reset_position_time_values(bar);
}

// FUNCTION: 0x4c9150
void create_wheel_sliders(void)
{
	int i;

	current_wheel_slider = 0;
	for (i = 1; i < NUM_WHEEL_BUTTONS; i++)
	{
		if (i == WHEEL_BUTTON_FFENABLED || i == WHEEL_BUTTON_CALIBRATE || i == WHEEL_BUTTON_PRESSURE || i == WHEEL_BUTTON_VIBRATION)
			continue;
		create_wheel_slider_button(i);
		create_wheel_slider_background(i);
		create_wheel_slider_level_background(i);
		create_wheel_slider_marker(i);
		update_wheel_slider(&wheel_slider[i], wheel_button_value[i]);
	}
	current_wheel_slider = 0;
}

// FUNCTION: 0x4c91d0
void create_wheel_slider_background(int i)
{
	UI_OBJECT *obj;
	wchar_t buffer[64];

	safe_swprintf(buffer, 64, L"SLIDER_BACKGROUND_%s", wheel_button_ids[i]);
	obj = get_ui_object(wheel_screen, buffer);
	if (obj)
		fn_set_ui_object_draw_function[obj->type](obj, draw_wheel_slider_background);
	wheel_slider[i].background = obj;
}

// FUNCTION: 0x4c9240
void create_wheel_slider_level_background(int i)
{
	UI_OBJECT *obj;
	wchar_t buffer[64];

	safe_swprintf(buffer, 64, L"SLIDER_LEVEL_BACKGROUND_%s", wheel_button_ids[i]);
	obj = get_ui_object(wheel_screen, buffer);
	if (obj)
		fn_set_ui_object_draw_function[obj->type](obj, draw_wheel_slider_background);
	wheel_slider[i].level_background = obj;
}

// FUNCTION: 0x4c92b0
void create_wheel_slider_button(int i)
{
	UI_OBJECT *obj;
	wchar_t buffer[64];

	safe_swprintf(buffer, 64, L"%s", wheel_button_ids[i]);
	obj = get_ui_object(wheel_screen, buffer);
	if (obj)
		fn_set_ui_object_highlighted_function[obj->type](obj, wheel_button_highlighted_function);
	wheel_slider[i].button = obj;
	safe_swprintf(buffer, 64, L"%sAREA", wheel_button_ids[i]);
	wheel_slider[i].area = get_ui_object(wheel_screen, buffer);
}

// FUNCTION: 0x4c9360
void create_wheel_slider_marker(int i)
{
	wchar_t buffer[64];

	safe_swprintf(buffer, 64, L"SLIDER_MARKER_%s", wheel_button_ids[i]);
	wheel_slider[i].marker = get_ui_object(wheel_screen, buffer);
}

// FUNCTION: 0x4c93c0
void draw_wheel_slider_background(UI_OBJECT *obj, int arg)
{
	TEXTURE_GRAPHIC *graphic = get_texture_graphic_from_filename("GRAPHICS\\GAME\\OPTIONS\\VOLBAR.PSD");
	float x = fn_get_ui_object_x[obj->type](obj);
	float y = fn_get_ui_object_y[obj->type](obj);
	float height;
	float width = get_screen_width(main_screen) * (1.0f / 640.0f) * graphic->width;

	height = get_screen_height(main_screen) * (1.0f / 480.0f) * graphic->height;
	func_421370(x, y, x + width, y + height, graphic, fn_get_ui_object_colour[obj->type](obj));
}

// FUNCTION: 0x4c9470
void change_wheel_slider(UI_OBJECT *obj, int arg)
{
	if (arg)
	{
		int *direction = (int *)arg;			/* 2 left, 3 right */

		if (*direction == 3)
		{
			current_wheel_slider->value++;
			current_wheel_slider->value = CLAMP(current_wheel_slider->value, 0, 10);
		}
		if (*direction == 2)
		{
			current_wheel_slider->value--;
			current_wheel_slider->value = CLAMP(current_wheel_slider->value, 0, 10);
		}
		update_wheel_slider(current_wheel_slider, current_wheel_slider->value);
	}
}

// FUNCTION: 0x4c94f0
float get_wheel_slider_bar_width(WHEEL_SLIDER *slider)
{
	float width;
	float screen_width = get_screen_width(main_screen);
	TEXTURE_GRAPHIC *graphic = get_texture_graphic_from_filename("GRAPHICS\\GAME\\OPTIONS\\VOLBAR.PSD");

	width = graphic->width;
	width /= screen_width;
	return width * (screen_width / 640.0f);
}

// FUNCTION: 0x4c9530
float get_wheel_slider_marker_width(WHEEL_SLIDER *slider)
{
	float width;
	float screen_width = get_screen_width(main_screen);
	TEXTURE_GRAPHIC *graphic = get_texture_graphic_from_filename("GRAPHICS\\GAME\\OPTIONS\\VOLSLIDE.PSD");

	width = graphic->width;
	width /= screen_width;
	return width * (screen_width / 640.0f);
}

// FUNCTION: 0x4c9570
int is_wheel_slider_selected(WHEEL_SLIDER *slider)
{
	UI_OBJECT *selected = get_ui_selected_object();
	int result = 0;

	if (slider->button == selected)
		result = 1;
	else if (slider->background == selected)
		result = 1;
	else if (slider->marker == selected)
		result = 1;
	return result;
}

// FUNCTION: 0x4c95a0
int is_wheel_slider_button(UI_OBJECT *obj)
{
	int result = 0;
	int i;

	for (i = 1; i < NUM_WHEEL_BUTTONS; i++)
	{
		if (obj == wheel_slider[i].button)
		{
			result = 1;
			break;
		}
	}
	return result;
}

// FUNCTION: 0x4c95e0
void set_wheel_slider_level(WHEEL_SLIDER *slider, float x)
{
	if (slider->level_background)
	{
		float level_x = fn_get_ui_object_virtual_x[slider->level_background->type](slider->level_background);

		fn_set_ui_object_virtual_x_size[slider->level_background->type](slider->level_background, x - level_x);
	}
}

// FUNCTION: 0x4c9630
void update_wheel_slider(WHEEL_SLIDER *slider, int value)
{
	float bar_width;
	float steps;
	float step;
	float marker_width;
	float x;

	slider->value = value;
	x = fn_get_ui_object_virtual_x[slider->background->type](slider->background);
	bar_width = get_wheel_slider_bar_width(slider);
	marker_width = get_wheel_slider_marker_width(slider);
	steps = 10.0f;
	step = bar_width / steps;
	x += slider->value * step;
	x -= marker_width * 0.5f;
	fn_set_ui_object_virtual_x[slider->marker->type](slider->marker, x);
	set_wheel_slider_level(slider, x);
}

// FUNCTION: 0x4c96a0
void update_wheel_slider_colours(void)
{
	int i;

	for (i = 0; i < NUM_WHEEL_BUTTONS; i++)
	{
		if (is_wheel_slider_selected(&wheel_slider[i]) == 1)
		{
			current_wheel_slider = &wheel_slider[i];
			if (wheel_slider[i].marker)
				fn_set_ui_object_colour[wheel_slider[i].marker->type](wheel_slider[i].marker, 0xff, 0xff, 0x7c, 0xff);
		}
		else
		{
			if (wheel_slider[i].marker)
				fn_set_ui_object_colour[wheel_slider[i].marker->type](wheel_slider[i].marker, 0xcc, 0xcc, 0xcc, 0xff);
		}
	}
}

// FUNCTION: 0x4c9730
void set_wheel_slider_menu_bar(UI_OBJECT *obj, int arg, int immediate)
{
	UI_OBJECT *bar = get_ui_object(wheel_screen, L"MENUBAR");
	float x = fn_get_ui_object_virtual_x[bar->type](bar);
	float y = fn_get_ui_object_virtual_y[bar->type](bar);
	UI_OBJECT *icons = get_ui_object(wheel_screen, L"MENUBAR_ICONS");

	if (is_wheel_slider_button(obj) == 1)
	{
		set_wheel_slider_menu_bar_position(obj, bar, icons, immediate);
		set_wheel_slider_icon_positions(obj, bar, icons);
		set_wheel_slider_arrows(icons, 1, x, y);
	}
}

// FUNCTION: 0x4c97d0
void set_wheel_slider_menu_bar_position(UI_OBJECT *obj, UI_OBJECT *bar, UI_OBJECT *icons, int immediate)
{
	float x = fn_get_ui_object_virtual_x_start[obj->type](obj);
	float y = fn_get_ui_object_virtual_y_start[obj->type](obj);
	float bar_x = fn_get_ui_object_virtual_x[current_wheel_slider->background->type](current_wheel_slider->background);

	bar_x = get_wheel_slider_bar_width(current_wheel_slider) + bar_x - 0.955;
	if (immediate == 1)
	{
		fn_set_ui_object_virtual_x_start[bar->type](bar, bar_x);
		fn_set_ui_object_virtual_x_end[bar->type](bar, bar_x);
	}
	else
	{
		fn_set_ui_object_virtual_x_start[bar->type](bar, fn_get_ui_object_virtual_x_end[bar->type](bar));
		fn_set_ui_object_virtual_y_start[bar->type](bar, fn_get_ui_object_virtual_y_end[bar->type](bar));
		fn_set_ui_object_virtual_x_end[bar->type](bar, bar_x);
		fn_set_ui_object_virtual_y_end[bar->type](bar, y);
		reset_position_time_values(bar);
	}
}

// FUNCTION: 0x4c98b0
void set_wheel_slider_icon_positions(UI_OBJECT *obj, UI_OBJECT *bar, UI_OBJECT *icons)
{
	UI_OBJECT *icon = get_ui_object(icons, L"MENUBAR_ICON");
	UI_OBJECT *icon2 = get_ui_object(icons, L"MENUBAR_ICON2");
	float bar_x = 1.0f - (fn_get_ui_object_virtual_x_start[bar->type](bar) + 1.0f);
	float x = fn_get_ui_object_virtual_x_start[current_wheel_slider->background->type](current_wheel_slider->background);

	x = bar_x - 0.03504f + x;
	fn_set_ui_object_virtual_x_start[icon->type](icon, x);
	fn_set_ui_object_virtual_x_end[icon->type](icon, x);
	fn_set_ui_object_virtual_y_start[icon->type](icon, ICON_Y);
	fn_set_ui_object_virtual_y_end[icon->type](icon, ICON_Y);
	fn_set_ui_object_virtual_x_start[icon2->type](icon2, 0.96496f);
	fn_set_ui_object_virtual_x_end[icon2->type](icon2, 0.96496f);
	fn_set_ui_object_virtual_y_start[icon2->type](icon2, ICON_Y);
	fn_set_ui_object_virtual_y_end[icon2->type](icon2, ICON_Y);
}

// FUNCTION: 0x4c99a0
void set_wheel_slider_arrows(UI_OBJECT *icons, int drawable, float bar_x, float bar_y)
{
	UI_OBJECT *pulse;
	UI_OBJECT *icon;
	float screen_width;
	UI_OBJECT *pulse2;
	float y;
	float screen_height;
	float x;
	UI_OBJECT *icon2;

	screen_width = get_screen_width(main_screen);
	if (!icons)
	{
		/* an error check compiled out; it still splits the code into blocks */
	}
	screen_height = get_screen_height(main_screen);
	icon = get_ui_object(icons, L"MENUBAR_ICON");
	icon2 = get_ui_object(icons, L"MENUBAR_ICON2");
	fn_set_ui_object_drawable[wheel_arrow_left->type](wheel_arrow_left, drawable);
	fn_set_ui_object_drawable[wheel_arrow_right->type](wheel_arrow_right, drawable);
	x = fn_get_ui_object_x[icon->type](icon);
	y = fn_get_ui_object_y[icon->type](icon);
	x *= 1.0f / screen_width;
	y *= 1.0f / screen_height;
	fn_set_ui_object_virtual_y_start[wheel_arrow_left->type](wheel_arrow_left,
		fn_get_ui_object_virtual_y_end[wheel_arrow_left->type](wheel_arrow_left));
	fn_set_ui_object_virtual_y_end[wheel_arrow_left->type](wheel_arrow_left, y);
	reset_position_time_values(wheel_arrow_left);
	x = fn_get_ui_object_x[icon2->type](icon2);
	y = fn_get_ui_object_y[icon2->type](icon2);
	x *= 1.0f / screen_width;
	y *= 1.0f / screen_height;
	fn_set_ui_object_virtual_x_start[wheel_arrow_right->type](wheel_arrow_right,
		fn_get_ui_object_virtual_x_end[wheel_arrow_right->type](wheel_arrow_right));
	fn_set_ui_object_virtual_x_end[wheel_arrow_right->type](wheel_arrow_right, x);
	reset_position_time_values(wheel_arrow_right);
	fn_set_ui_object_virtual_y_start[wheel_arrow_right->type](wheel_arrow_right,
		fn_get_ui_object_virtual_y_end[wheel_arrow_right->type](wheel_arrow_right));
	fn_set_ui_object_virtual_y_end[wheel_arrow_right->type](wheel_arrow_right, y);
	reset_position_time_values(wheel_arrow_right);
	pulse = get_ui_object(icons, L"MENUBAR_PULSE");
	pulse2 = get_ui_object(icons, L"MENUBAR_PULSE2");
	fn_set_ui_object_drawable[icon->type](icon, 0);
	fn_set_ui_object_drawable[icon2->type](icon2, drawable == 0);
	fn_set_ui_object_drawable[pulse->type](pulse, 0);
	fn_set_ui_object_drawable[pulse2->type](pulse2, drawable == 0);
}
