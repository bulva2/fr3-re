/* \fr3\source\ui\ui_scrns\ui_ctrls.c: the controls screen (UI\CTRLS.UI): input device, control type, and the ways to the button
   mapping and the settings. Names are FR2's where it has them; its static names carry a ctrls_ prefix here (match.py keys names
   across files). */

#include <string.h>
#include <guid.h>
#include <debug.h>
#include <safestr.h>
#include <wstring.h>
#include <fontsys.h>
#include <snd_init.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <translat.h>
#include <ui_inter.h>
#include <ui_scrns.h>
#include <ui_init.h>
#include <ui_msgbx.h>

#define NUM_BUTTONS 5
#define BUTTON_DEVICE 1
#define BUTTON_CONTROLLER_TYPE 2
#define BUTTON_MAPPING 3
#define BUTTON_CONTROLLER_SETTINGS 4

#define NUM_CONTROLLER_TYPES 4
#define CONTROLLER_TYPE_KEYBOARD 1
#define CONTROLLER_TYPE_JOYPAD 2
#define CONTROLLER_TYPE_WHEEL 3

#define NO_JOYSTICK -1
#define MAX_DEVICE_NAME_WIDTH 490
#define WINDOW_Y 0.052079f									/* of the control window; the keyboard has no control type to show */
#define WINDOW_Y_KEYBOARD -0.002f
#define MENU_BAR_X_OFFSET -0.9375f							/* from the right edge of the value */
#define ARROW_X_OFFSET -0.01094f
#define ARROW_Y_OFFSET 0.00833f

extern int get_joystick_list_count(void);
extern GUID *get_joystick_list_guid(int index);
extern char *get_joystick_list_name(int index);
extern int find_joystick_in_list(GUID *guid);
extern int get_device_type(const GUID *guid);
extern int func_49c9a0(void);								/* the player whose options these are */
extern int get_driver_profile_pressure_sensitive_button_enabled(int player);							/* the driver profile's settings */
extern int get_driver_profile_controller_type(int player);
extern GUID *get_driver_profile_device_guid(int player);
extern int get_driver_profile_controller_vibration(int player);
extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a2cc0(UI_OBJECT *screen, int a, int b);
extern void func_4a2fd0(UI_OBJECT *value, UI_OBJECT *button);
extern void func_4a36b0(UI_OBJECT *screen);
extern void func_4a3da0(UI_OBJECT *screen, UI_OBJECT *obj, int a, int b, int c);
extern void func_4a46e0(UI_OBJECT *obj, float *width, float *height);

void ctrls_screen_notify_function(UI_OBJECT *obj, int arg);
void ctrls_button_highlighted_function(UI_OBJECT *obj, int arg);
void ctrls_screen_update(void);
void ctrls_select_function(UI_OBJECT *obj, int arg);
void ctrls_save_data_and_exit(UI_OBJECT *obj, int arg);
void ctrls_back_function(UI_OBJECT *obj, int arg);
void ctrls_update_menu_bar(UI_OBJECT *obj, int set_start, int arg);
int ctrls_check_joystick_in_use(void);

wchar_t *ctrls_button_ids[NUM_BUTTONS] = {L"Invalid", L"DEVICE", L"CONTROLTYPE", L"MAPPING", L"SETTINGS"};
int ctrls_controller_type = 0;
int ctrls_joystick = NO_JOYSTICK;
int ctrls_pressure = 1;
int ctrls_vibration = 0;
UI_OBJECT *ctrls_left_arrow = 0;
UI_OBJECT *ctrls_right_arrow = 0;
UI_OBJECT *ctrls_last_highlighted = 0;
UI_OBJECT *ctrls_screen = 0;
UI_OBJECT *ctrls_vibration_button = 0;
int ctrls_current_button = 0;
UI_OBJECT *ctrls_button_value[NUM_BUTTONS];
UI_OBJECT *ctrls_button[NUM_BUTTONS];

// FUNCTION: 0x4b0940
void initialise_ui_controls_screens(void)
{
	int i;
	wchar_t buffer[32];
	UI_OBJECT *menu_bar;
	UI_OBJECT *vibration_value;

	ctrls_screen = get_screen_ui_object(L"UI\\CTRLS.UI");
	fn_set_ui_object_notify_on[ctrls_screen->type](ctrls_screen, 3);
	fn_set_ui_object_function[ctrls_screen->type](ctrls_screen, ctrls_screen_notify_function);
	menu_bar = get_ui_object(ctrls_screen, L"MENUBAR");
	ctrls_left_arrow = get_ui_object(menu_bar, L"DEVICE_HIGHLIGHT_LEFT_ARROW");
	fn_set_ui_object_drawable[ctrls_left_arrow->type](ctrls_left_arrow, 0);
	ctrls_right_arrow = get_ui_object(menu_bar, L"DEVICE_HIGHLIGHT_RIGHT_ARROW");
	fn_set_ui_object_drawable[ctrls_right_arrow->type](ctrls_right_arrow, 0);
	ctrls_vibration_button = get_ui_object(ctrls_screen, L"VIBRATION");
	vibration_value = get_ui_object(ctrls_screen, L"VIBRATION_VALUE");
	fn_set_ui_object_disabled[ctrls_vibration_button->type](ctrls_vibration_button, 1);
	fn_set_ui_object_drawable[ctrls_vibration_button->type](ctrls_vibration_button, 0);
	fn_set_ui_object_disabled[vibration_value->type](vibration_value, 1);
	fn_set_ui_object_drawable[vibration_value->type](vibration_value, 0);
	fn_set_ui_object_function[ctrls_vibration_button->type](ctrls_vibration_button, ctrls_select_function);
	fn_set_ui_object_highlighted_function[ctrls_vibration_button->type](ctrls_vibration_button,
		ctrls_button_highlighted_function);
	for (i = 1; i < NUM_BUTTONS; i++)
	{
		ctrls_button[i] = get_ui_object(ctrls_screen, ctrls_button_ids[i]);
		if (i != BUTTON_MAPPING && i != BUTTON_CONTROLLER_SETTINGS)
		{
			safe_swprintf(buffer, 32, L"%s%s", ctrls_button_ids[i], L"NUMBER");
			ctrls_button_value[i] = get_ui_object(ctrls_screen, buffer);
		}
		else
			ctrls_button_value[i] = 0;
		if (ctrls_button[i])
		{
			fn_set_ui_object_item_number[ctrls_button[i]->type](ctrls_button[i], i);
			fn_set_ui_object_function[ctrls_button[i]->type](ctrls_button[i], ctrls_select_function);
			fn_set_ui_object_highlighted_function[ctrls_button[i]->type](ctrls_button[i], ctrls_button_highlighted_function);
		}
	}
}

// FUNCTION: 0x4b0b20
void ctrls_screen_notify_function(UI_OBJECT *obj, int arg)
{
	ctrls_last_highlighted = 0;
	if (!fn_get_ui_object_drawable[obj->type](obj))
		set_back_event_function_ptr(0);
	else
	{
		int player = func_49c9a0();
		UI_OBJECT *moving_window = get_ui_object(obj, L"MOVINGWINDOW");
		UI_OBJECT *control_window;

		ctrls_controller_type = get_driver_profile_controller_type(player);
		ctrls_vibration = get_driver_profile_controller_vibration(player);
		ctrls_pressure = get_driver_profile_pressure_sensitive_button_enabled(player);
		if (ctrls_controller_type == CONTROLLER_TYPE_KEYBOARD)
			ctrls_joystick = NO_JOYSTICK;
		else
			ctrls_joystick = find_joystick_in_list(get_driver_profile_device_guid(player));
		fn_set_ui_object_virtual_y[moving_window->type](moving_window, 0.065f);
		control_window = get_ui_object(obj, L"CONTROL_WINDOW");
		fn_set_ui_object_virtual_y[control_window->type](control_window, WINDOW_Y);
		if (ctrls_current_button > 0 && ctrls_current_button < NUM_BUTTONS)
			set_ui_selected_object(ctrls_button[ctrls_current_button]);
		else
		{
			set_ui_selected_object(ctrls_button[BUTTON_DEVICE]);
			ctrls_current_button = BUTTON_DEVICE;
		}
		if (fn_get_ui_object_disabled[ctrls_button[ctrls_current_button]->type](ctrls_button[ctrls_current_button]) ||
			!fn_get_ui_object_drawable[ctrls_button[ctrls_current_button]->type](ctrls_button[ctrls_current_button]))
			set_ui_selected_object(ctrls_button[BUTTON_DEVICE]);
		if (ctrls_controller_type == CONTROLLER_TYPE_KEYBOARD)
		{
			fn_set_ui_object_virtual_y_start[control_window->type](control_window, WINDOW_Y_KEYBOARD);
			fn_set_ui_object_virtual_y_end[control_window->type](control_window, WINDOW_Y_KEYBOARD);
			fn_set_ui_object_drawable[ctrls_button[BUTTON_CONTROLLER_TYPE]->type](ctrls_button[BUTTON_CONTROLLER_TYPE], 0);
		}
		else
		{
			fn_set_ui_object_virtual_y_start[control_window->type](control_window, WINDOW_Y);
			fn_set_ui_object_virtual_y_end[control_window->type](control_window, WINDOW_Y);
			fn_set_ui_object_drawable[ctrls_button[BUTTON_CONTROLLER_TYPE]->type](ctrls_button[BUTTON_CONTROLLER_TYPE], 1);
		}
		fn_set_ui_object_virtual_y[moving_window->type](moving_window, -0.01f);
		func_4a2980(obj, 0x1b0, 1, 1);
		set_back_event_function_ptr(ctrls_back_function);
		fn_set_ui_object_virtual_x_start[ctrls_left_arrow->type](ctrls_left_arrow,
			fn_get_ui_object_virtual_x_end[ctrls_left_arrow->type](ctrls_left_arrow));
		fn_set_ui_object_virtual_y_start[ctrls_left_arrow->type](ctrls_left_arrow,
			fn_get_ui_object_virtual_y_end[ctrls_left_arrow->type](ctrls_left_arrow));
		fn_set_ui_object_virtual_x_end[ctrls_right_arrow->type](ctrls_right_arrow,
			fn_get_ui_object_virtual_x_end[ctrls_right_arrow->type](ctrls_right_arrow));
		fn_set_ui_object_virtual_y_end[ctrls_right_arrow->type](ctrls_right_arrow,
			fn_get_ui_object_virtual_y_end[ctrls_right_arrow->type](ctrls_right_arrow));
		ctrls_screen_update();
		ctrls_update_menu_bar(get_ui_selected_object(), 1, arg);
	}
}

// FUNCTION: 0x4b0db0
UI_OBJECT *get_ui_controls_screen(void)
{
	return ctrls_screen;
}

// FUNCTION: 0x4b0dd0
void ctrls_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	int button_id = fn_get_ui_object_item_number[obj->type](obj);

	ctrls_current_button = button_id;
	func_49c9a0();
	if (button_id == BUTTON_CONTROLLER_SETTINGS || button_id == BUTTON_MAPPING)
		func_4a2cc0(ctrls_screen, 1, 1);
	else
		func_4a2cc0(ctrls_screen, 0, 1);
	if (arg)
	{
		int *direction = (int *)arg;

		if (obj == ctrls_vibration_button)
		{
			UI_OBJECT *value = get_ui_object(ctrls_screen, L"VIBRATION_VALUE");

			ctrls_vibration = ctrls_vibration == 0;
			if (ctrls_vibration == 1)
				fn_set_ui_object_text_enum[value->type](value, 0x2ba);
			else
				fn_set_ui_object_text_enum[value->type](value, 0x2b8);
		}
		switch (button_id)
		{
			case 0:
				break;
			case BUTTON_DEVICE:
			{
				UI_OBJECT *control_window;
				float y;

				if (*direction == 3)
				{
					ctrls_joystick++;
					if (get_joystick_list_count() <= ctrls_joystick)
						ctrls_joystick = NO_JOYSTICK;
					play_application_2d_sound_effect(8);
				}
				else if (*direction == 2)
				{
					ctrls_joystick--;
					if (ctrls_joystick < NO_JOYSTICK)
						ctrls_joystick = get_joystick_list_count() - 1;
					play_application_2d_sound_effect(8);
				}
				if (ctrls_joystick >= 0 && get_joystick_list_count() > ctrls_joystick)
				{
					switch (get_device_type(get_joystick_list_guid(ctrls_joystick)))
					{
						case 0:
							ctrls_controller_type = CONTROLLER_TYPE_KEYBOARD;
							break;
						case 2:
							ctrls_controller_type = CONTROLLER_TYPE_JOYPAD;
							break;
						case 3:
							ctrls_controller_type = CONTROLLER_TYPE_WHEEL;
							break;
						default:
#line 512 "\fr3\source\ui\ui_scrns\ui_ctrls.c"
							set_error_location(__FILE__, __LINE__, 0);
							error_printf("Invalid device type");
							break;
					}
				}
				else
					ctrls_controller_type = CONTROLLER_TYPE_KEYBOARD;
				control_window = get_ui_object(obj, L"CONTROL_WINDOW");
				y = fn_get_ui_object_virtual_y[control_window->type](control_window);
				if (ctrls_controller_type == CONTROLLER_TYPE_KEYBOARD)
				{
					fn_set_ui_object_virtual_y_start[control_window->type](control_window, WINDOW_Y_KEYBOARD);
					fn_set_ui_object_virtual_y_end[control_window->type](control_window, WINDOW_Y_KEYBOARD);
					fn_set_ui_object_drawable[ctrls_button[BUTTON_CONTROLLER_TYPE]->type](
						ctrls_button[BUTTON_CONTROLLER_TYPE], 0);
				}
				else
				{
					fn_set_ui_object_virtual_y_start[control_window->type](control_window, WINDOW_Y);
					fn_set_ui_object_virtual_y_end[control_window->type](control_window, WINDOW_Y);
					fn_set_ui_object_drawable[ctrls_button[BUTTON_CONTROLLER_TYPE]->type](
						ctrls_button[BUTTON_CONTROLLER_TYPE], 1);
				}
				break;
			}
			case BUTTON_CONTROLLER_TYPE:
				if (*direction == 3)
				{
					ctrls_controller_type++;
					if (ctrls_controller_type >= NUM_CONTROLLER_TYPES)
						ctrls_controller_type = CONTROLLER_TYPE_KEYBOARD;
					play_application_2d_sound_effect(8);
				}
				else if (*direction == 2)
				{
					ctrls_controller_type--;
					if (ctrls_controller_type <= 0)
						ctrls_controller_type = CONTROLLER_TYPE_WHEEL;
					play_application_2d_sound_effect(8);
				}
				if (ctrls_controller_type < CONTROLLER_TYPE_KEYBOARD)
					ctrls_controller_type = CONTROLLER_TYPE_KEYBOARD;
				else if (ctrls_controller_type > CONTROLLER_TYPE_WHEEL)
					ctrls_controller_type = CONTROLLER_TYPE_WHEEL;
				if (ctrls_joystick >= 0 && get_joystick_list_count() > ctrls_joystick)
				{
					while (ctrls_controller_type == CONTROLLER_TYPE_KEYBOARD)
					{
						if (*direction == 3)
						{
							ctrls_controller_type++;
							if (ctrls_controller_type >= NUM_CONTROLLER_TYPES)
								ctrls_controller_type = CONTROLLER_TYPE_KEYBOARD;
						}
						else if (*direction == 2)
						{
							ctrls_controller_type--;
							if (ctrls_controller_type <= 0)
								ctrls_controller_type = CONTROLLER_TYPE_WHEEL;
						}
					}
				}
				else
					ctrls_controller_type = CONTROLLER_TYPE_KEYBOARD;
				break;
			case BUTTON_MAPPING:
			case BUTTON_CONTROLLER_SETTINGS:
				break;
		}
	}
	ctrls_screen_update();
	ctrls_update_menu_bar(obj, 0, arg);
	ctrls_last_highlighted = obj;
}

// FUNCTION: 0x4b1140
void ctrls_screen_update(void)
{
	int button_index;
	wchar_t buffer[128];

	for (button_index = 1; button_index < NUM_BUTTONS; button_index++)
	{
		switch (button_index)
		{
			case 0:
				break;
			case BUTTON_DEVICE:
				if (ctrls_joystick >= 0 && get_joystick_list_count() > ctrls_joystick)
				{
					wchar_t name[128];
					wchar_t text[128];
					int length;
					int width;
					int i;

					char_to_wchar(name, (unsigned char *)get_joystick_list_name(ctrls_joystick));
					safe_swprintf(text, 128, L"%d: %s", ctrls_joystick + 1, name);
					length = wcslen(text);
					set_font_type(fn_get_ui_object_font_type[ctrls_button_value[button_index]->type](
						ctrls_button_value[button_index]));
					i = 0;
					do
					{
						i++;
						wcsncpy(buffer, text, i);
						buffer[i] = 0;
						width = (int)get_font_string_length(buffer);
						if (i >= length)
							break;
					}
					while (width < MAX_DEVICE_NAME_WIDTH);
					if (i < length)
						safe_wcscat(buffer, 64, L"...");
				}
				else
					safe_swprintf(buffer, 128, L"%s", get_text(0xf2));
				fn_set_ui_object_text[ctrls_button_value[button_index]->type](ctrls_button_value[button_index], buffer);
				break;
			case BUTTON_CONTROLLER_TYPE:
			{
				int drawable = 0;
				int text_enum = 0;

				switch (ctrls_controller_type)
				{
					case CONTROLLER_TYPE_KEYBOARD:
						text_enum = 0xf2;
						break;
					case CONTROLLER_TYPE_JOYPAD:
						text_enum = 0xf1;
						drawable = 1;
						break;
					case CONTROLLER_TYPE_WHEEL:
						text_enum = 0xf3;
						drawable = 1;
						break;
					default:
#line 854 "\fr3\source\ui\ui_scrns\ui_ctrls.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("Invalid controller type to get text for %d", ctrls_controller_type);
						break;
				}
				safe_swprintf(buffer, 128, L"%s", get_text(text_enum));
				fn_set_ui_object_text[ctrls_button_value[button_index]->type](ctrls_button_value[button_index], buffer);
				fn_set_ui_object_drawable[ctrls_button[BUTTON_CONTROLLER_SETTINGS]->type](
					ctrls_button[BUTTON_CONTROLLER_SETTINGS], drawable);
				break;
			}
			case BUTTON_MAPPING:
			case BUTTON_CONTROLLER_SETTINGS:
			default:
				break;
		}
		if (ctrls_button_value[button_index])
			func_4a2fd0(ctrls_button_value[button_index], ctrls_button[button_index]);
	}
}

// FUNCTION: 0x4b1380
void ctrls_select_function(UI_OBJECT *obj, int arg)
{
	if (ctrls_check_joystick_in_use())
		a_message_box(get_text(0x476));
	else
	{
		int button_id = fn_get_ui_object_item_number[obj->type](obj);

		reset_ui_object(obj);
		if (button_id == BUTTON_MAPPING)
		{
			add_ui_data_item_int(get_ui_data_output_ptr(), 0xb, ctrls_joystick);
			add_ui_data_item_int(get_ui_data_output_ptr(), 0x13, ctrls_controller_type);
			add_ui_data_item_int(get_ui_data_output_ptr(), 0xf, 0);
			ctrls_save_data_and_exit(obj, arg);
		}
		else if (button_id == BUTTON_CONTROLLER_SETTINGS)
		{
			add_ui_data_item_int(get_ui_data_output_ptr(), 0x12, 1);
			ctrls_save_data_and_exit(obj, arg);
		}
		else
			ui_select_sound_effect = 9;
	}
}

// FUNCTION: 0x4b1440
void ctrls_save_data_and_exit(UI_OBJECT *obj, int arg)
{
	if (ctrls_check_joystick_in_use())
	{
		a_message_box(get_text(0x476));
		return;
	}
	add_ui_data_item_int(get_ui_data_output_ptr(), 0xb, ctrls_joystick);
	add_ui_data_item_int(get_ui_data_output_ptr(), 0x13, ctrls_controller_type);
	func_4a36b0(ctrls_screen);
}

// FUNCTION: 0x4b14a0
void ctrls_back_function(UI_OBJECT *obj, int arg)
{
	if (ctrls_check_joystick_in_use())
	{
		a_message_box(get_text(0x476));
		return;
	}
	add_ui_data_item_int(get_ui_data_output_ptr(), 0xb, ctrls_joystick);
	add_ui_data_item_int(get_ui_data_output_ptr(), 0x13, ctrls_controller_type);
	set_game_flow_ui_module_state(2);
}

/* Moves the menu bar to the highlighted object; the device and control type values get arrows at both sides instead of its
   icons. The order of the locals decides their stack slots. */
// FUNCTION: 0x4b1500
void ctrls_update_menu_bar(UI_OBJECT *obj, int set_start, int arg)
{
	float window_y;
	UI_OBJECT *icon;
	UI_OBJECT *menu_bar = get_ui_object(ctrls_screen, L"MENUBAR");
	UI_OBJECT *control_window;
	UI_OBJECT *pulse;
	UI_OBJECT *icon2;
	float height;
	float x;
	UI_OBJECT *pulse2;
	float x_end;
	float arrow_width;

	icon = get_ui_object(menu_bar, L"MENUBAR_ICON");
	icon2 = get_ui_object(menu_bar, L"MENUBAR_ICON2");
	pulse = get_ui_object(menu_bar, L"MENUBAR_PULSE");
	pulse2 = get_ui_object(menu_bar, L"MENUBAR_PULSE2");
	window_y = 0.0f;
	control_window = get_ui_object(ctrls_screen, L"CONTROL_WINDOW");
	if (obj != ctrls_button[BUTTON_DEVICE])
		window_y = fn_get_ui_object_virtual_y[control_window->type](control_window);
	if (obj == ctrls_button[BUTTON_DEVICE] || obj == ctrls_button[BUTTON_CONTROLLER_TYPE] || obj == ctrls_vibration_button)
	{
		float width;
		UI_OBJECT *value = 0;

		if (obj == ctrls_button[BUTTON_DEVICE] && !fn_get_ui_object_disabled[obj->type](obj))
			value = get_ui_object(ctrls_screen, L"DEVICENUMBER");
		if (obj == ctrls_button[BUTTON_CONTROLLER_TYPE] && !fn_get_ui_object_disabled[obj->type](obj))
			value = get_ui_object(ctrls_screen, L"CONTROLTYPENUMBER");
		if (value)
		{
			float y = fn_get_ui_object_virtual_y[obj->type](obj) + window_y;

			x = fn_get_ui_object_virtual_x[value->type](value);
			func_4a46e0(value, &width, &height);
			x_end = x + width + MENU_BAR_X_OFFSET;
			fn_set_ui_object_virtual_x_start[menu_bar->type](menu_bar,
				fn_get_ui_object_virtual_x_end[menu_bar->type](menu_bar));
			fn_set_ui_object_virtual_y_start[menu_bar->type](menu_bar,
				fn_get_ui_object_virtual_y_end[menu_bar->type](menu_bar));
			fn_set_ui_object_virtual_x_end[menu_bar->type](menu_bar, x_end);
			fn_set_ui_object_virtual_y_end[menu_bar->type](menu_bar, y);
			reset_position_time_values(menu_bar);
			arrow_width = fn_get_ui_object_virtual_x_size[ctrls_left_arrow->type](ctrls_left_arrow);
			if (ctrls_last_highlighted && ctrls_last_highlighted == ctrls_button[BUTTON_MAPPING])
				set_start = 1;
			if (set_start == 1)
			{
				fn_set_ui_object_virtual_x_start[ctrls_left_arrow->type](ctrls_left_arrow, x + ARROW_X_OFFSET - arrow_width);
				fn_set_ui_object_virtual_y_start[ctrls_left_arrow->type](ctrls_left_arrow, y + ARROW_Y_OFFSET);
			}
			else
			{
				fn_set_ui_object_virtual_x_start[ctrls_left_arrow->type](ctrls_left_arrow,
					fn_get_ui_object_virtual_x_end[ctrls_left_arrow->type](ctrls_left_arrow));
				fn_set_ui_object_virtual_y_start[ctrls_left_arrow->type](ctrls_left_arrow,
					fn_get_ui_object_virtual_y_end[ctrls_left_arrow->type](ctrls_left_arrow));
				reset_position_time_values(ctrls_left_arrow);
			}
			fn_set_ui_object_virtual_x_end[ctrls_left_arrow->type](ctrls_left_arrow, x + ARROW_X_OFFSET - arrow_width);
			fn_set_ui_object_virtual_y_end[ctrls_left_arrow->type](ctrls_left_arrow, y + ARROW_Y_OFFSET);
			if (set_start == 1)
			{
				fn_set_ui_object_virtual_x_start[ctrls_right_arrow->type](ctrls_right_arrow,
					x_end + 1.0f + ARROW_X_OFFSET - arrow_width);
				fn_set_ui_object_virtual_y_start[ctrls_right_arrow->type](ctrls_right_arrow, y + ARROW_Y_OFFSET);
			}
			else
			{
				fn_set_ui_object_virtual_x_start[ctrls_right_arrow->type](ctrls_right_arrow,
					fn_get_ui_object_virtual_x_end[ctrls_right_arrow->type](ctrls_right_arrow));
				fn_set_ui_object_virtual_y_start[ctrls_right_arrow->type](ctrls_right_arrow,
					fn_get_ui_object_virtual_y_end[ctrls_right_arrow->type](ctrls_right_arrow));
				reset_position_time_values(ctrls_right_arrow);
			}
			fn_set_ui_object_virtual_x_end[ctrls_right_arrow->type](ctrls_right_arrow,
				x_end + 1.0f + ARROW_X_OFFSET - arrow_width);
			fn_set_ui_object_virtual_y_end[ctrls_right_arrow->type](ctrls_right_arrow, y + ARROW_Y_OFFSET);
			fn_set_ui_object_drawable[ctrls_right_arrow->type](ctrls_right_arrow, 1);
			fn_set_ui_object_drawable[ctrls_left_arrow->type](ctrls_left_arrow, 1);
			fn_set_ui_object_drawable[icon->type](icon, 0);
			fn_set_ui_object_drawable[icon2->type](icon2, 0);
			fn_set_ui_object_drawable[pulse->type](pulse, 0);
			fn_set_ui_object_drawable[pulse2->type](pulse2, 0);
		}
	}
	else
	{
		fn_set_ui_object_drawable[ctrls_right_arrow->type](ctrls_right_arrow, 0);
		fn_set_ui_object_drawable[ctrls_left_arrow->type](ctrls_left_arrow, 0);
		fn_set_ui_object_drawable[icon->type](icon, 1);
		fn_set_ui_object_drawable[icon2->type](icon2, 1);
		fn_set_ui_object_drawable[pulse->type](pulse, 1);
		fn_set_ui_object_drawable[pulse2->type](pulse2, 1);
		func_4a3da0(ctrls_screen, obj, 0, 0, 0);
		if (set_start == 1)
			fn_set_ui_object_virtual_y_start[menu_bar->type](menu_bar,
				fn_get_ui_object_virtual_y[obj->type](obj) + window_y);
		fn_set_ui_object_virtual_y_end[menu_bar->type](menu_bar, fn_get_ui_object_virtual_y[obj->type](obj) + window_y);
	}
}

/* Is the chosen joystick the other player's? */
// FUNCTION: 0x4b19d0
int ctrls_check_joystick_in_use(void)
{
	if (ctrls_joystick >= 0 && get_joystick_list_count() > ctrls_joystick)
	{
		int player = func_49c9a0();
		int other_player = 0;

		if (player == 0)
			other_player = 1;
		if (find_joystick_in_list(get_driver_profile_device_guid(other_player)) == ctrls_joystick)
			return 1;
	}
	return 0;
}
