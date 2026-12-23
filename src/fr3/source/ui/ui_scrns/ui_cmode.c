/* \fr3\source\ui\ui_scrns\ui_cmode.c: the game mode screen (UI\CMODE.UI): one button per game type of the gameplay database,
   with its icon, name and description. Names are ours, after FR2's screen files. */

#include <safestr.h>
#include <rgb.h>
#include <linklist.h>
#include <db_game.h>
#include <as_spch.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <translat.h>
#include <ui_inter.h>
#include <ui_outpt.h>
#include <ui_init.h>

extern LINKED_LIST *get_gameplay_database(void);
extern int get_reward_unlocked(int type, int index);
extern int func_49c610(void);
extern int func_49c6a0(void);
extern int get_driver_profile_item_used_before(int type);
extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a36a0(UI_OBJECT *obj, int text);
extern void func_4a36b0(UI_OBJECT *screen);
extern void a_message_box_with_function(wchar_t *text, void (*function)(void));

#define NUM_CMODE_BUTTONS 12
#define REWARD_TYPE_GAME_MODE 5

void cmode_screen_notify_function(UI_OBJECT *obj, int arg);
void cmode_button_highlighted_function(UI_OBJECT *obj, int arg);
void cmode_select_function(UI_OBJECT *obj, int arg);
void cmode_set_button_positions(void);

UI_OBJECT *cmode_screen = 0;
LINKED_LIST_ELEMENT *cmode_selected_mode = 0;
UI_OBJECT *cmode_mode_name;
UI_OBJECT *cmode_mode_description;

// FUNCTION: 0x4ad8f0
void initialise_ui_cmode_screens(void)
{
	UI_OBJECT *menu_bar;

	cmode_screen = get_screen_ui_object(L"UI\\CMODE.UI");
	fn_set_ui_object_notify_on[cmode_screen->type](cmode_screen, 3);
	fn_set_ui_object_function[cmode_screen->type](cmode_screen, cmode_screen_notify_function);
	cmode_mode_name = get_ui_object(cmode_screen, L"MODENAME");
	cmode_mode_description = get_ui_object(cmode_screen, L"MODEDESC");
	menu_bar = get_ui_object(cmode_screen, L"MENUBAR");
	fn_set_ui_object_virtual_x[menu_bar->type](menu_bar, fn_get_ui_object_x_end[cmode_mode_name->type](cmode_mode_name));
	fn_set_ui_object_virtual_y[menu_bar->type](menu_bar, fn_get_ui_object_y_end[cmode_mode_name->type](cmode_mode_name));
	cmode_set_button_positions();
}

// FUNCTION: 0x4ad9b0
void cmode_screen_notify_function(UI_OBJECT *obj, int arg)
{
	LINKED_LIST *database;
	LINKED_LIST_ELEMENT *list_element;
	int loop;
	int i;
	int mode;
	char highlighted;
	wchar_t name[32];
	char filename[64];

	if (!fn_get_ui_object_drawable[obj->type](obj))
		return;
	mode = func_49c610();
	cmode_set_button_positions();
	i = 0;
	database = get_gameplay_database();
	highlighted = 0;
	list_element = database->first_element;
	while (list_element)
	{
		DATABASE_GAMEPLAY *data = (DATABASE_GAMEPLAY *)(list_element + 1);
		int id = list_element->element_id;

		if (data->multiplayer >= (mode == 3))
		{
			UI_OBJECT *button;
			int graphic;
			int unlocked;

			i++;
			safe_swprintf(name, 32, L"BUTTON%d", i);
			button = get_ui_object(cmode_screen, name);
			fn_set_ui_object_drawable[button->type](button, 1);
			fn_set_ui_object_item_number[button->type](button, (int)list_element);
			fn_set_ui_object_function[button->type](button, cmode_select_function);
			fn_set_ui_object_highlighted_function[button->type](button, cmode_button_highlighted_function);
			safe_sprintf(filename, 64, "GRAPHICS\\GAME\\COMMON\\MODEICON\\%s.PSD", data->icon_filename);
			graphic = get_texture_graphic_enum_from_filename(filename);
			fn_set_ui_object_texture_graphic_enum[button->type](button, graphic);
			unlocked = get_reward_unlocked(REWARD_TYPE_GAME_MODE, id);
			if (list_element == cmode_selected_mode || (!cmode_selected_mode && unlocked))
			{
				set_ui_selected_object(button);
				highlighted = 1;
				cmode_selected_mode = list_element;
			}
			if (unlocked)
			{
				fn_set_ui_object_colour[button->type](button, 0xc7, 0xff, 0xff, 0xff);
				fn_set_ui_object_highlighted_colour[button->type](button, 0xff, 0xff, 0x7c, 0xff);
			}
			else
			{
				fn_set_ui_object_colour[button->type](button, ui_disabled_colour.r, ui_disabled_colour.g, ui_disabled_colour.b, ui_disabled_colour.a);
				fn_set_ui_object_highlighted_colour[button->type](button, 0x80, 0x80, 0x40, 0xff);
			}
		}
		list_element = list_element->next;
	}
	if (!highlighted)
		set_ui_selected_object(get_ui_object(cmode_screen, L"BUTTON1"));
	for (loop = i + 1; loop < NUM_CMODE_BUTTONS; loop++)
	{
		UI_OBJECT *button;

		safe_swprintf(name, 32, L"BUTTON%d", loop);
		button = get_ui_object(cmode_screen, name);
		fn_set_ui_object_drawable[button->type](button, 0);
	}
	func_4a2980(obj, 0x1b9, 1, 1);
	if (func_49c6a0() == 1)
		return;
	if (mode == 3)
	{
		if (!get_driver_profile_item_used_before(4))
		{
			a_message_box_with_function(get_text(0x1c4), stop_application_speech);
			play_application_direct_speech(0xbb);
		}
	}
	else if (!get_driver_profile_item_used_before(2))
	{
		a_message_box_with_function(get_text(0x1c3), stop_application_speech);
		play_application_direct_speech(0xb0);
	}
}

// FUNCTION: 0x4adc90
UI_OBJECT *get_ui_cmode_screen(void)
{
	return cmode_screen;
}

// FUNCTION: 0x4adca0
void cmode_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	LINKED_LIST_ELEMENT *list_element;
	DATABASE_GAMEPLAY *data;
	int id;

	if (arg)
		return;
	list_element = (LINKED_LIST_ELEMENT *)fn_get_ui_object_item_number[obj->type](obj);
	data = (DATABASE_GAMEPLAY *)(list_element + 1);
	id = list_element->element_id;
	fn_set_ui_object_text_enum[cmode_mode_name->type](cmode_mode_name, data->ingame_text);
	if (get_reward_unlocked(REWARD_TYPE_GAME_MODE, id))
		fn_set_ui_object_text_enum[cmode_mode_description->type](cmode_mode_description, data->description_text);
	else
		fn_set_ui_object_text_enum[cmode_mode_description->type](cmode_mode_description, data->howto_text);
	func_4a36a0(cmode_screen, data->help_text);
	cmode_selected_mode = list_element;
	reset_time_values(cmode_mode_name);
	reset_time_values(cmode_mode_description);
}

// FUNCTION: 0x4add30
void cmode_select_function(UI_OBJECT *obj, int arg)
{
	LINKED_LIST_ELEMENT *list_element;
	DATABASE_GAMEPLAY *data;

	reset_ui_object(obj);
	list_element = (LINKED_LIST_ELEMENT *)fn_get_ui_object_item_number[obj->type](obj);
	data = (DATABASE_GAMEPLAY *)(list_element + 1);
	if (!get_reward_unlocked(REWARD_TYPE_GAME_MODE, list_element->element_id))
	{
		ui_select_sound_effect = 9;
		return;
	}
	add_ui_data_item_int(get_ui_data_output_ptr(), 6, (int)list_element);
	func_4a36b0(cmode_screen);
	play_application_direct_speech(data->speech_type);
}

// FUNCTION: 0x4add90
void cmode_set_button_positions(void)
{
	UI_OBJECT *button;
	float size;
	float gap;
	float x;
	float new_x;
	int i;
	wchar_t name[32];

	button = get_ui_object(cmode_screen, L"BUTTON1");
	size = fn_get_ui_object_virtual_y_size[button->type](button);
	gap = (0.796893f - size * 6.0f) * (1.0f / 6.0f);
	fn_set_ui_object_virtual_x[button->type](button, 0.15166f);
	fn_set_ui_object_virtual_x[button->type](button, 0.152083f);
	x = 0.15166f;
	if (func_49c610() == 3)
	{
		for (i = 2; i < NUM_CMODE_BUTTONS; i++)
		{
			safe_swprintf(name, 32, L"BUTTON%d", i);
			button = get_ui_object(cmode_screen, name);
			new_x = x + size + gap;
			fn_set_ui_object_virtual_x[button->type](button, new_x);
			fn_set_ui_object_virtual_y[button->type](button, 0.152083f);
			x = new_x;
		}
	}
	else
	{
		for (i = 2; i < NUM_CMODE_BUTTONS; i++)
		{
			float next;

			safe_swprintf(name, 32, L"BUTTON%d", i);
			button = get_ui_object(cmode_screen, name);
			next = x + size;
			if (i & 1)
			{
				new_x = next + gap;
				fn_set_ui_object_virtual_x[button->type](button, new_x);
				fn_set_ui_object_virtual_y[button->type](button, 0.152083f);
				x = new_x;
			}
			else
			{
				new_x = next + gap * 0.5f - size * 0.5f;
				fn_set_ui_object_virtual_x[button->type](button, new_x);
				fn_set_ui_object_virtual_y[button->type](button, 0.291667f);
			}
		}
	}
}
