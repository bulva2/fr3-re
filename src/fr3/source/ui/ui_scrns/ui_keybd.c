/* \fr3\source\ui\ui_scrns\ui_keybd.c (file name ours): the initials screen (UI\KEYBD.UI). Three letters changed with up and
   down or typed in, for a new driver profile's name or a high score. Names are FR2's where it has them. */

#include <string.h>
#include <windows.h>
#include <safestr.h>
#include <screen.h>
#include <snd_init.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_outpt.h>
#include <wstring.h>
#include <ui_init.h>

#define NUMBER_OF_LETTERS 3

extern void *get_enter_graphic(void);
extern int get_current_driver_profile_index(void);
extern void set_driver_profile_to_default_values(int index);
extern void initialise_screen(UI_OBJECT *obj, int text, int a, int b);
extern void set_ui_object_in_sync_with_button(UI_OBJECT *obj, UI_OBJECT *parent);
extern void position_ui_object_centred_on_another_ui_object(UI_OBJECT *obj, UI_OBJECT *parent);
extern void menubar_pulse_function(UI_OBJECT *obj, int arg);

void keyboard_screen_notify_function(UI_OBJECT *obj, int arg);
void keyboard_button_highlighted_function(UI_OBJECT *obj, int arg);
void keyboard_select_function(UI_OBJECT *obj, int arg);
LRESULT keyboard_character_handler(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
void keyboard_back_function(void);
void keyboard_blank_function(void);
void position_keyboard_arrows(void);
void set_keyboard_arrow_graphics(void);

UI_OBJECT *ok_button = 0;
UI_OBJECT *keyboard_screen = 0;
UI_OBJECT *ok_select_bar = 0;
static UI_OBJECT *ui_up_arrow[NUMBER_OF_LETTERS];
static UI_OBJECT *ui_down_arrow[NUMBER_OF_LETTERS];
static UI_OBJECT *ui_keyboard_button[NUMBER_OF_LETTERS];
static wchar_t letters[NUMBER_OF_LETTERS][2];

// FUNCTION: 0x4b6880
void initialise_ui_keyboard_screens(void)
{
	int i;
	wchar_t id[32];

	keyboard_screen = get_screen_ui_object(L"UI\\KEYBD.UI");
	fn_set_ui_object_function[keyboard_screen->type](keyboard_screen, keyboard_screen_notify_function);
	fn_set_ui_object_notify_on[keyboard_screen->type](keyboard_screen, 3);
	for (i = 0; i < NUMBER_OF_LETTERS; i++)
	{
		safe_wcscpy(letters[i], 2, L"A");
		safe_swprintf(id, 32, L"BUTTON%d", i + 1);
		ui_keyboard_button[i] = get_ui_object(keyboard_screen, id);
		safe_swprintf(id, 32, L"UPARROW%d", i + 1);
		ui_up_arrow[i] = get_ui_object(keyboard_screen, id);
		safe_swprintf(id, 32, L"DOWNARROW%d", i + 1);
		ui_down_arrow[i] = get_ui_object(keyboard_screen, id);
		fn_set_ui_object_item_number[ui_keyboard_button[i]->type](ui_keyboard_button[i], i);
		fn_set_ui_object_function[ui_keyboard_button[i]->type](ui_keyboard_button[i], keyboard_select_function);
		fn_set_ui_object_highlighted_function[ui_keyboard_button[i]->type](ui_keyboard_button[i], keyboard_button_highlighted_function);
	}
	ok_button = get_ui_object(keyboard_screen, L"OK");
	fn_set_ui_object_item_number[ok_button->type](ok_button, 3);
	fn_set_ui_object_function[ok_button->type](ok_button, keyboard_select_function);
	fn_set_ui_object_highlighted_function[ok_button->type](ok_button, keyboard_button_highlighted_function);
	position_keyboard_arrows();
	set_keyboard_arrow_graphics();
	{
		float x_size;
		UI_OBJECT *pulse;
		UI_OBJECT *icon;
		void *graphic;

		ok_select_bar = get_ui_object(keyboard_screen, L"OK_SELECT_BAR");
		icon = get_ui_object(ok_select_bar, L"BAR_ICON");
		graphic = get_enter_graphic();
		fn_set_ui_object_texture_graphic[icon->type](icon, graphic);
		pulse = get_ui_object(ok_select_bar, L"BAR_PULSE");
		x_size = 27.0f / fn_get_ui_object_x_size[ok_select_bar->type](ok_select_bar);
		fn_set_ui_object_virtual_x_size[pulse->type](pulse, x_size);
		set_ui_object_t_value_increment_type(pulse, 2);
		fn_set_ui_object_virtual_x[pulse->type](pulse, 1.0f - fn_get_ui_object_virtual_x_size[pulse->type](pulse));
	}
}

// FUNCTION: 0x4b6aa0
void keyboard_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		UI_OBJECT *pulse = get_ui_object(ok_select_bar, L"BAR_PULSE");
		int i;

		fn_set_ui_object_colour_t_value_increment_type[pulse->type](pulse, 2);
		fn_set_ui_object_colour_time_length[pulse->type](pulse, 0.266667f);
		fn_set_ui_object_time_colour_function[pulse->type](pulse, menubar_pulse_function);
		for (i = 0; i < NUMBER_OF_LETTERS; i++)
			safe_wcscpy(letters[i], 2, L"A");
		set_ui_selected_object(ok_button);
		initialise_screen(obj, 0x1a7, 1, 0);
		fn_set_ui_object_font_type[ok_button->type](ok_button, 2);
		fn_set_ui_object_highlighted_font_type[ok_button->type](ok_button, 2);
		if (get_gameflow_current_ui_module_type() == UI_MODULE_DRIVER_NAME_ENTRY)
			set_back_event_function_ptr(keyboard_back_function);
		add_character_handler(keyboard_character_handler);
		set_back_event_function_ptr(keyboard_blank_function);
	}
	else
	{
		remove_character_handler();
		set_back_event_function_ptr(0);
	}
}

// FUNCTION: 0x4b6ba0
UI_OBJECT *get_ui_keyboard_screen(void)
{
	return keyboard_screen;
}

// FUNCTION: 0x4b6bb0
void keyboard_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	int *event = (int *)arg;
	int button_index = fn_get_ui_object_item_number[obj->type](obj);
	int i;
	UI_OBJECT *highlight = get_ui_object(keyboard_screen, L"LETER_HIGHLIGHT");

	if (event && obj != ok_button)
	{
		if (*event == 1)
		{
			if (letters[button_index][0] == ' ')
				letters[button_index][0] = 'A';
			else if (letters[button_index][0] == '.')
				letters[button_index][0] = ' ';
			else
			{
				letters[button_index][0]++;
				if (letters[button_index][0] > 'Z')
					letters[button_index][0] = '.';
			}
			play_application_2d_sound_effect(0x10);
		}
		else if (*event == 4)
		{
			if (letters[button_index][0] == ' ')
				letters[button_index][0] = '.';
			else if (letters[button_index][0] == '.')
				letters[button_index][0] = 'Z';
			else
			{
				letters[button_index][0]--;
				if (letters[button_index][0] < 'A')
					letters[button_index][0] = ' ';
			}
			play_application_2d_sound_effect(0x10);
		}
	}
	for (i = 0; i < NUMBER_OF_LETTERS; i++)
		fn_set_ui_object_text[ui_keyboard_button[i]->type](ui_keyboard_button[i], letters[i]);
	set_keyboard_arrow_graphics();
	if (obj != ok_button)
	{
		float x;
		float highlight_x;
		float up_y;
		float down_y;
		float down_height;
		float y_size;
		float border;

		fn_set_ui_object_drawable[highlight->type](highlight, 1);
		fn_set_ui_object_drawable[ok_select_bar->type](ok_select_bar, 0);
		x = fn_get_ui_object_virtual_x[obj->type](obj);
		highlight_x = x + (fn_get_ui_object_virtual_x_size[obj->type](obj) - fn_get_ui_object_virtual_x_size[highlight->type](highlight)) * 0.5f;
		fn_set_ui_object_virtual_x[highlight->type](highlight, highlight_x);
		up_y = fn_get_ui_object_virtual_y[ui_up_arrow[0]->type](ui_up_arrow[0]);
		down_y = fn_get_ui_object_virtual_y[ui_down_arrow[0]->type](ui_down_arrow[0]);
		down_height = fn_get_ui_object_virtual_y_size[ui_down_arrow[0]->type](ui_down_arrow[0]);
		border = 2.0f / get_screen_height(main_screen);
		fn_set_ui_object_virtual_y[highlight->type](highlight, up_y - border);
		y_size = down_y + down_height - up_y + border;
		fn_set_ui_object_virtual_y_size[highlight->type](highlight, y_size);
	}
	else
	{
		fn_set_ui_object_drawable[highlight->type](highlight, 0);
		fn_set_ui_object_drawable[ok_select_bar->type](ok_select_bar, 1);
	}
}

// FUNCTION: 0x4b6e20
void keyboard_select_function(UI_OBJECT *obj, int arg)
{
	int button_id = fn_get_ui_object_item_number[obj->type](obj);

	if (obj == ok_button)
	{
		int i;
		wchar_t name_string[64];
		char name[64];

		safe_wcscpy(name_string, 64, L"");
		for (i = 0; i < NUMBER_OF_LETTERS; i++)
			safe_wcscat(name_string, 64, letters[i]);
		wchar_to_char(name, name_string);
		add_ui_data_item_string(get_ui_data_output_ptr(), 0x17, name);
		set_game_flow_ui_module_state(2);
	}
	else
	{
		reset_ui_object(obj);
		ui_select_sound_effect = 8;
		if (button_id == 2)
			set_ui_selected_object(ok_button);
		else
			set_ui_selected_object(ui_keyboard_button[button_id + 1]);
	}
}

// FUNCTION: 0x4b6ef0
LRESULT keyboard_character_handler(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	unsigned char character[2];
	int i;
	UI_OBJECT *obj = get_ui_selected_object();
	int button_index = fn_get_ui_object_item_number[obj->type](obj);

	if (button_index < 0 || button_index >= NUMBER_OF_LETTERS)
		return 0;
	character[0] = wparam;
	character[1] = wparam; /* the original's: the string isn't terminated */
	strupr((char *)character);
	if (character[0] < 'A' || character[0] > 'Z')
		return 0;
	letters[button_index][0] = character[0];
	for (i = 0; i < NUMBER_OF_LETTERS; i++)
	{
		fn_set_ui_object_text[ui_keyboard_button[i]->type](ui_keyboard_button[i], letters[i]);
		set_ui_object_in_sync_with_button(ui_up_arrow[i], ui_keyboard_button[i]);
		set_ui_object_in_sync_with_button(ui_down_arrow[i], ui_keyboard_button[i]);
	}
	if (button_index == 2)
		set_ui_selected_object(ok_button);
	else
		set_ui_selected_object(ui_keyboard_button[button_index + 1]);
	return 0;
}

// FUNCTION: 0x4b6fc0
void keyboard_back_function(void)
{
	set_driver_profile_to_default_values(get_current_driver_profile_index());
	set_game_flow_ui_module_state(1);
}

// FUNCTION: 0x4b6fe0
void keyboard_blank_function(void)
{
}

// FUNCTION: 0x4b6ff0
void position_keyboard_arrows(void)
{
	int i;
	wchar_t id[64];

	for (i = 0; i < NUMBER_OF_LETTERS; i++)
	{
		UI_OBJECT *up_arrow;
		UI_OBJECT *down_arrow;
		UI_OBJECT *button;
		float height;
		float up_height;
		float y;

		safe_swprintf(id, 64, L"UPARROW%d", i + 1);
		up_arrow = get_ui_object(keyboard_screen, id);
		safe_swprintf(id, 64, L"DOWNARROW%d", i + 1);
		down_arrow = get_ui_object(keyboard_screen, id);
		safe_swprintf(id, 64, L"BUTTON%d", i + 1);
		button = get_ui_object(keyboard_screen, id);
		position_ui_object_centred_on_another_ui_object(up_arrow, button);
		position_ui_object_centred_on_another_ui_object(down_arrow, button);
		height = fn_get_ui_object_virtual_y_size[button->type](button);
		y = fn_get_ui_object_virtual_y[button->type](button);
		up_height = fn_get_ui_object_virtual_y_size[up_arrow->type](up_arrow);
		fn_set_ui_object_virtual_y[up_arrow->type](up_arrow, y - up_height);
		fn_set_ui_object_virtual_y[down_arrow->type](down_arrow, y + height);
	}
}

// FUNCTION: 0x4b7100
void set_keyboard_arrow_graphics(void)
{
	int i;

	for (i = 0; i < NUMBER_OF_LETTERS; i++)
	{
		int graphic;

		if (get_ui_selected_object() == ui_keyboard_button[i])
			graphic = get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\COMMON\\SMARRUP.PSD");
		else
			graphic = get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\COMMON\\SMARRUP2.PSD");
		fn_set_ui_object_texture_graphic_enum[ui_up_arrow[i]->type](ui_up_arrow[i], graphic);
		fn_set_ui_object_texture_graphic_enum[ui_down_arrow[i]->type](ui_down_arrow[i], graphic);
	}
}
