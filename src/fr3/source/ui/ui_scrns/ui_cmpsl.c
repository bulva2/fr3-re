/* \fr3\source\ui\ui_scrns\ui_cmpsl.c: choosing a competition (UI\CMPSL.UI): fourteen icons joined by lines, with a halo round the
   chosen one and its state below. File name from its error messages; names are ours. Original range 0x4aefe0-0x4afcbd. */

#include <safestr.h>
#include <debug.h>
#include <rgb.h>
#include <screen.h>
#include <linklist.h>
#include <db_comp.h>
#include <as_spch.h>
#include <snd_init.h>
#include <translat.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_outpt.h>
#include <ui_init.h>
#include <ui_msgbx.h>

#define NUM_COMPETITIONS 14
#define REWARD_TYPE_COMPETITION 3
#define UI_DATA_COMPETITION 7
#define POPUP_BOX_YES 0x64
#define POPUP_BOX_NO 0x65
#define HALO_BORDER 2.0f
#define LINE_THICKNESS 0.004882f

extern LINKED_LIST_ELEMENT *get_linked_list_element_from_data(LINKED_LIST *linked_list, void *data_ptr);
extern LINKED_LIST_ELEMENT *get_linked_list_last_element(LINKED_LIST *linked_list);
extern void func_419590(float x1, float y1, float x2, float y2, RGB_COLOUR colour, float thickness);
extern int get_reward_unlocked(int type, int index);
extern int func_49c6a0(void);
extern int func_49c7b0(void);
extern int get_driver_profile_item_used_before(int type);
extern int get_competition_result(int id);
extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a36b0(UI_OBJECT *screen);
extern void func_4a3da0(UI_OBJECT *screen, UI_OBJECT *obj, int a, int b, int c);
extern int func_4a4780(int difficulty_level);
extern DATABASE_COMPETITION *get_current_competition(void);
extern int get_competition_setup_valid(void);
extern int get_competition_current_stage(void);
extern int get_competition_current_comp_id(void);
extern int competition_has_more_stages(void);

void competition_select_notify_function(UI_OBJECT *obj, int arg);
void competition_select_highlighted_function(UI_OBJECT *obj, int arg);
void competition_select_function(UI_OBJECT *obj, int arg);
void initialise_competition_select_colours(void);
void set_competition_select_icons(void);
void set_competition_select_halo(void);
void set_competition_select_text(void);
void competition_select_draw_function(UI_OBJECT *obj, int arg);
void competition_select_popup_function(UI_OBJECT *obj, int arg);

UI_OBJECT *competition_select_screen = 0;
int current_competition = 0;
int last_competition = -1;
UI_OBJECT *competition_select_icon[NUM_COMPETITIONS];
RGB_COLOUR competition_icon_silver_bronze_colour;
RGB_COLOUR competition_icon_gold_colour;
RGB_COLOUR competition_icon_available_colour;
RGB_COLOUR competition_icon_locked_colour;

// FUNCTION: 0x4af070
void initialise_ui_competition_select_screens(void)
{
	UI_OBJECT *obj;

	competition_select_screen = get_screen_ui_object(L"UI\\CMPSL.UI");
	fn_set_ui_object_function[competition_select_screen->type](competition_select_screen, competition_select_notify_function);
	initialise_competition_select_colours();
	obj = get_ui_object(competition_select_screen, L"MAIN_COM_BUTTON");
	fn_set_ui_object_highlighted_function[obj->type](obj, competition_select_highlighted_function);
	fn_set_ui_object_function[obj->type](obj, competition_select_function);
	obj = get_ui_object(competition_select_screen, L"LINE_PLOTER");
	fn_set_ui_object_draw_function[obj->type](obj, competition_select_draw_function);
}

// FUNCTION: 0x4af0f0
UI_OBJECT *get_ui_competition_select_screen(void)
{
	return competition_select_screen;
}

// FUNCTION: 0x4af100
void competition_select_notify_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT *button;

	if (!fn_get_ui_object_drawable[obj->type](obj))
		return;
	func_4a2980(obj, 0x1be, 1, 1);
	set_competition_select_icons();
	button = get_ui_object(competition_select_screen, L"MAIN_COM_BUTTON");
	set_ui_selected_object(button);
	if (!get_reward_unlocked(REWARD_TYPE_COMPETITION, current_competition + 1))
	{
		LINKED_LIST_ELEMENT *element = get_linked_list_last_element(get_competition_database());

		while (element)
		{
			int id = element->element_id;

			if (get_reward_unlocked(REWARD_TYPE_COMPETITION, id))
			{
				current_competition = id - 1;
				break;
			}
			element = element->prev;
		}
	}
	func_4a3da0(competition_select_screen, button, 0, 0, 0);
	if (last_competition == -1)
		last_competition = 0;
	current_competition = last_competition;
	set_competition_select_halo();
	set_competition_select_text();
	if (func_49c6a0() == 1)
		return;
	if (get_driver_profile_item_used_before(3))
		return;
	a_message_box_with_function(get_text(0x1c5), (UI_OBJECT_NOTIFY_FUNCTION)stop_application_speech);
	play_application_direct_speech(0xb1);
}

// FUNCTION: 0x4af2f0
void competition_select_highlighted_function(UI_OBJECT *obj, int arg)
{
	if (arg)
	{
		int direction = *(int *)arg;			/* 1 down, 2 left, 3 right, 4 up */
		int valid = 1;

		if (direction == 3)
		{
			switch (current_competition)
			{
				case 0:
					current_competition = 1;
					break;
				case 1:
				case 2:
					current_competition = 4;
					break;
				case 3:
				case 4:
					current_competition = 6;
					break;
				case 5:
					current_competition = 7;
					break;
				case 6:
				case 7:
					current_competition = 9;
					break;
				case 8:
				case 9:
					current_competition = 11;
					break;
				case 10:
					current_competition = 12;
					break;
				case 11:
				case 12:
					current_competition = 13;
					break;
				case 13:
				default:
					valid = 0;
			}
		}
		else if (direction == 4)
		{
			switch (current_competition)
			{
				case 2:
					current_competition = 1;
					break;
				case 4:
					current_competition = 3;
					break;
				case 5:
					current_competition = 4;
					break;
				case 7:
					current_competition = 6;
					break;
				case 9:
					current_competition = 8;
					break;
				case 10:
					current_competition = 9;
					break;
				case 12:
					current_competition = 11;
					break;
				case 0:
				case 1:
				case 3:
				case 6:
				case 8:
				case 11:
				case 13:
				default:
					valid = 0;
			}
		}
		else if (direction == 2)
		{
			switch (current_competition)
			{
				case 1:
				case 2:
					current_competition = 0;
					break;
				case 3:
					current_competition = 1;
					break;
				case 4:
					current_competition = 1;
					break;
				case 5:
					current_competition = 2;
					break;
				case 6:
				case 7:
					current_competition = 4;
					break;
				case 8:
				case 9:
					current_competition = 6;
					break;
				case 10:
					current_competition = 7;
					break;
				case 11:
				case 12:
					current_competition = 9;
					break;
				case 13:
					current_competition = 11;
					break;
				case 0:
				default:
					valid = 0;
			}
		}
		else if (direction == 1)
		{
			switch (current_competition)
			{
				case 1:
					current_competition = 2;
					break;
				case 3:
					current_competition = 4;
					break;
				case 4:
					current_competition = 5;
					break;
				case 6:
					current_competition = 7;
					break;
				case 8:
					current_competition = 9;
					break;
				case 9:
					current_competition = 10;
					break;
				case 11:
					current_competition = 12;
					break;
				case 0:
				case 2:
				case 5:
				case 7:
				case 10:
				case 12:
				case 13:
				default:
					valid = 0;
			}
		}
		last_competition = current_competition;
		if (valid)
			play_application_2d_sound_effect(8);
		set_competition_select_halo();
		set_competition_select_text();
	}
}

// FUNCTION: 0x4af400
void competition_select_function(UI_OBJECT *obj, int arg)
{
	DATABASE_COMPETITION *competition;
	int id;

	competition = (DATABASE_COMPETITION *)fn_get_ui_object_item_number[competition_select_icon[current_competition]->type](
		competition_select_icon[current_competition]);
	id = get_linked_list_element_from_data(get_competition_database(), competition)->element_id;
	if (get_reward_unlocked(REWARD_TYPE_COMPETITION, id))
	{
		if (get_competition_setup_valid())
		{
			int current_id = get_competition_current_comp_id();

			if (competition_has_more_stages() && current_id != id && get_competition_current_stage())
			{
				activate_a_popup_box(get_text_with_name(0x512, get_text(get_current_competition()->text)), 1,
					competition_select_popup_function, 1);
				set_a_popup_box_button_text(get_text(0x2b9), get_text(0x2aa));
				return;
			}
		}
		add_ui_data_item_int(get_ui_data_output_ptr(), UI_DATA_COMPETITION, id);
		func_4a36b0(competition_select_screen);
		play_application_direct_speech(competition->speech_type);
	}
	else
	{
		reset_ui_object(obj);
		ui_select_sound_effect = 9;
	}
}

// FUNCTION: 0x4af4f0
void initialise_competition_select_colours(void)
{
	competition_icon_available_colour.r = 0x7e;
	competition_icon_available_colour.g = 0x9f;
	competition_icon_available_colour.b = 0xab;
	competition_icon_available_colour.a = 0xff;
	competition_icon_silver_bronze_colour.r = 0xa5;
	competition_icon_silver_bronze_colour.g = 0xe9;
	competition_icon_silver_bronze_colour.b = 0xef;
	competition_icon_silver_bronze_colour.a = 0xff;
	competition_icon_gold_colour.r = 0xff;
	competition_icon_gold_colour.g = 0xf9;
	competition_icon_gold_colour.b = 0x87;
	competition_icon_gold_colour.a = 0xff;
	competition_icon_locked_colour.r = 0x66;
	competition_icon_locked_colour.g = 0x66;
	competition_icon_locked_colour.b = 0x66;
	competition_icon_locked_colour.a = 0xff;
}

// FUNCTION: 0x4af580
void set_competition_select_icons(void)
{
	wchar_t name[32];
	LINKED_LIST_ELEMENT *element;
	int current = func_49c7b0();

	current_competition = !current ? 0 : current - 1;
	for (element = get_competition_database()->first_element; element; element = element->next)
	{
		DATABASE_COMPETITION *competition = (DATABASE_COMPETITION *)(element + 1);
		int id = element->element_id;
		int i = id - 1;
		int unlocked;
		char filename[64];

		safe_swprintf(name, 32, L"COMP_ICON_%d", id);
		competition_select_icon[i] = get_ui_object(competition_select_screen, name);
		safe_sprintf(filename, 64, "GRAPHICS\\GAME\\CMPICON\\%s.PSD", competition->icon_filename);
		fn_set_ui_object_texture_graphic[competition_select_icon[i]->type](competition_select_icon[i],
			get_texture_graphic_from_filename(filename));
		fn_set_ui_object_item_number[competition_select_icon[i]->type](competition_select_icon[i], (int)competition);
		unlocked = get_reward_unlocked(REWARD_TYPE_COMPETITION, id);
		fn_set_ui_object_item_number2[competition_select_icon[i]->type](competition_select_icon[i], unlocked);
		if (i < NUM_COMPETITIONS)
		{
			if (unlocked)
			{
				switch (get_competition_result(id))
				{
					case 0:
						fn_set_ui_object_colour[competition_select_icon[i]->type](competition_select_icon[i],
							competition_icon_available_colour.r, competition_icon_available_colour.g, competition_icon_available_colour.b,
							competition_icon_available_colour.a);
						break;
					case 1:
						fn_set_ui_object_colour[competition_select_icon[i]->type](competition_select_icon[i],
							competition_icon_gold_colour.r, competition_icon_gold_colour.g, competition_icon_gold_colour.b,
							competition_icon_gold_colour.a);
						break;
					case 2:
					case 3:
						fn_set_ui_object_colour[competition_select_icon[i]->type](competition_select_icon[i],
							competition_icon_silver_bronze_colour.r, competition_icon_silver_bronze_colour.g, competition_icon_silver_bronze_colour.b,
							competition_icon_silver_bronze_colour.a);
						break;
					default:
						fn_set_ui_object_colour[competition_select_icon[i]->type](competition_select_icon[i],
							competition_icon_available_colour.r, competition_icon_available_colour.g, competition_icon_available_colour.b,
							competition_icon_available_colour.a);
				}
			}
			else
				fn_set_ui_object_colour[competition_select_icon[i]->type](competition_select_icon[i],
					competition_icon_locked_colour.r, competition_icon_locked_colour.g, competition_icon_locked_colour.b,
					competition_icon_locked_colour.a);
		}
	}
}

// FUNCTION: 0x4af790
void set_competition_select_halo(void)
{
	float x;
	UI_OBJECT *halo;
	float y;
	float halo_x;
	float x_size;
	float y_size;
	float halo_y;
	float halo_x_size;
	float halo_y_size;

	x = fn_get_ui_object_virtual_x[competition_select_icon[current_competition]->type](competition_select_icon[current_competition]);
	y = fn_get_ui_object_virtual_y[competition_select_icon[current_competition]->type](competition_select_icon[current_competition]);
	x_size = fn_get_ui_object_virtual_x_size[competition_select_icon[current_competition]->type](competition_select_icon[current_competition]);
	y_size = fn_get_ui_object_virtual_y_size[competition_select_icon[current_competition]->type](competition_select_icon[current_competition]);
	halo_x = x - HALO_BORDER / get_screen_width(main_screen);
	halo_y = y - HALO_BORDER / get_screen_height(main_screen);
	halo_x_size = x_size + 2.0f * HALO_BORDER / get_screen_width(main_screen);
	halo_y_size = y_size + 2.0f * HALO_BORDER / get_screen_height(main_screen);
	halo = get_ui_object(competition_select_screen, L"COMP_HALO");
	fn_set_ui_object_virtual_x[halo->type](halo, halo_x);
	fn_set_ui_object_virtual_y[halo->type](halo, halo_y);
	fn_set_ui_object_virtual_x_size[halo->type](halo, halo_x_size);
	fn_set_ui_object_virtual_y_size[halo->type](halo, halo_y_size);
}

// FUNCTION: 0x4af8c0
void set_competition_select_text(void)
{
	int position_texts[7] = {0x495, 0x48f, 0x490, 0x491, 0x492, 0x493, 0x494};
	UI_OBJECT *obj;
	DATABASE_COMPETITION *competition;
	wchar_t state[128];
	wchar_t text[256];

	obj = get_ui_object(competition_select_screen, L"MAIN_COM_BUTTON");
	competition = (DATABASE_COMPETITION *)fn_get_ui_object_item_number[competition_select_icon[current_competition]->type](
		competition_select_icon[current_competition]);
	fn_set_ui_object_text_enum[obj->type](obj, competition->text);
	obj = get_ui_object(competition_select_screen, L"COMP_DESC_TEXT");
	if (fn_get_ui_object_item_number2[competition_select_icon[current_competition]->type](competition_select_icon[current_competition]))
	{
		if (get_competition_setup_valid())
		{
			int id = get_linked_list_element_from_data(get_competition_database(), competition)->element_id;

			if (get_competition_current_comp_id() == id && competition_has_more_stages() && get_competition_current_stage())
				safe_swprintf(state, 128, L"%s", get_text(0x583));
			else
				safe_swprintf(state, 128, L"%s", get_text(position_texts[get_competition_result(current_competition + 1)]));
		}
		else
			safe_swprintf(state, 128, L"%s", get_text(position_texts[get_competition_result(current_competition + 1)]));
	}
	else
		safe_swprintf(state, 128, L"%s", get_text(0x1d3));
	safe_swprintf(text, 256, L"%s : %s\n%s : %s", get_text(0x2db), state, get_text(0x1d9),
		get_text(func_4a4780(competition->difficulty_level)));
	fn_set_ui_object_text[obj->type](obj, text);
}

// FUNCTION: 0x4afa30
void competition_select_draw_function(UI_OBJECT *obj, int arg)
{
	int links[NUM_COMPETITIONS][2] =
	{
		{1, 2}, {3, 4}, {4, 5}, {6, -1}, {6, 7}, {7, -1}, {8, 9}, {9, 10}, {11, -1}, {11, 12}, {12, -1}, {13, -1}, {13, -1}, {-1, -1}
	};
	RGB_COLOUR open_colour;
	float x2;
	RGB_COLOUR locked_colour;
	int link;
	float thickness;
	int j;
	int i;
	float y2;

	open_colour.r = 0x33;
	open_colour.g = 0x33;
	open_colour.b = 0x33;
	open_colour.a = 0xff;
	locked_colour.r = 0x66;
	locked_colour.g = 0x66;
	locked_colour.b = 0x66;
	locked_colour.a = 0xff;
	thickness = get_screen_height(main_screen) * LINE_THICKNESS;
	for (i = 0; i < NUM_COMPETITIONS; i++)
	{
		for (j = 0; j < 2; j++)
		{
			float x1;
			float y1;

			if (links[i][j] == -1)
				continue;
			x1 = fn_get_ui_object_virtual_x_size[competition_select_icon[i]->type](competition_select_icon[i]) * 0.5f +
				fn_get_ui_object_virtual_x[competition_select_icon[i]->type](competition_select_icon[i]);
			y1 = fn_get_ui_object_virtual_y_size[competition_select_icon[i]->type](competition_select_icon[i]) * 0.5f +
				fn_get_ui_object_virtual_y[competition_select_icon[i]->type](competition_select_icon[i]);
			link = links[i][j];
			x2 = fn_get_ui_object_virtual_x_size[competition_select_icon[link]->type](competition_select_icon[link]) * 0.5f +
				fn_get_ui_object_virtual_x[competition_select_icon[link]->type](competition_select_icon[link]);
			y2 = fn_get_ui_object_virtual_y_size[competition_select_icon[link]->type](competition_select_icon[link]) * 0.5f +
				fn_get_ui_object_virtual_y[competition_select_icon[link]->type](competition_select_icon[link]);
			x1 = get_screen_width(main_screen) * x1;
			y1 = get_screen_height(main_screen) * y1;
			x2 = get_screen_width(main_screen) * x2;
			y2 = get_screen_height(main_screen) * y2;
			{
				RGB_COLOUR *line_colour = fn_get_ui_object_item_number2[competition_select_icon[link]->type](competition_select_icon[link]) ? &open_colour : &locked_colour;

				func_419590(x1, y1, x2, y2, *line_colour, thickness);
			}
		}
	}
}

// FUNCTION: 0x4afc30
void competition_select_popup_function(UI_OBJECT *obj, int arg)
{
	int button = fn_get_ui_object_item_number[obj->type](obj);

	deactivate_a_popup_box();
	if (button == POPUP_BOX_YES)
	{
		DATABASE_COMPETITION *competition;
		int id;

		competition = (DATABASE_COMPETITION *)fn_get_ui_object_item_number[competition_select_icon[current_competition]->type](
			competition_select_icon[current_competition]);
		id = get_linked_list_element_from_data(get_competition_database(), competition)->element_id;
		add_ui_data_item_int(get_ui_data_output_ptr(), UI_DATA_COMPETITION, id);
		func_4a36b0(competition_select_screen);
		play_application_direct_speech(competition->speech_type);
	}
	else if (button != POPUP_BOX_NO)
	{
#line 897 "\fr3\source\ui\ui_scrns\ui_cmpsl.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("ui_cmpsl.c: not a valid return value from the popup box");
	}
}
