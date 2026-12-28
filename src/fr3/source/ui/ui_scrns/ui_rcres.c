/* \fr3\source\ui\ui_scrns\ui_rcres.c: the race results (UI\RCRES.UI): first the mode's icon alone, then the list of results, last the way
   out. File name from its error messages, function names after FR2's file, the rest ours. Original range 0x4bdb90-0x4c0490. */

#include <safestr.h>
#include <debug.h>
#include <rgb.h>
#include <linklist.h>
#include <gametype.h>
#include <db_game.h>
#include <gameflow.h>
#include <as_spch.h>
#include <translat.h>
#include <ui_object.h>
#include <ui_attrs.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_init.h>
#include <ui_funcs.h>

#define RACE_RESULTS_TEXT_LENGTH 32
#define NUM_NETWORK_POSITIONS 6

/* The results of the last race; FR2's names where the use agrees. */
typedef struct
{
	int player_won;
	int race_completed[2];
	int number_required;
	int number_achieved;
	int number_of_players;
	int number_of_gates_hit;
	int number_of_gates_missed;
	int number_of_gates_passed;
	int data_24;
	int positions[2];
	float time_remaining;
	float time_on_the_line;
	int data_38;
	float players_best_lap_time[2];
	int data_44;
	unsigned int winner_player_type;
} RACE_RESULTS;

extern void *get_enter_graphic(void);
extern int get_number_of_standings(void);
extern int get_standing_position(int index);
extern float get_standing_time(int index);
extern wchar_t *get_standing_name(int index);
extern int get_gameflow_ford_racing_type(void);
extern LINKED_LIST_ELEMENT *get_gameflow_current_mode_element(void);								/* selected game type */
extern RACE_RESULTS *get_gameflow_race_results_ptr(void);
extern RGB_COLOUR ui_difficulty_level_colour[];
extern int get_game_skill_level(void);												/* difficulty level */
extern void get_formatted_time_from_float_seconds(float time, wchar_t *buffer);

void race_results_notify_function(UI_OBJECT *obj, int arg);
void race_results_highlighted_function(UI_OBJECT *obj, int arg);
void race_results_select_function(UI_OBJECT *obj, int arg);
void game_mode_race_results(void);
void add_position_string(wchar_t *string, int position);
UI_OBJECT *add_race_results_list_item(wchar_t *text, UI_OBJECT *list);
void start_race_results_intro(void);
void race_results_reef_time_function(UI_OBJECT *obj, int arg);
void race_results_icon_in_time_function(UI_OBJECT *obj, int arg);
void race_results_icon_settle_time_function(UI_OBJECT *obj, int arg);
void show_race_results_list(void);
void start_race_results_outro(void);
void race_results_outro_time_colour_function(UI_OBJECT *obj, int arg);
void race_results_icon_out_time_function(UI_OBJECT *obj, int arg);
void race_results_back_function(void);

UI_OBJECT *race_results_screen = 0;
unsigned int race_results_stage = 0;
UI_OBJECT *race_results_icon_graphic;
UI_OBJECT *race_results_mode_icon_background;
UI_OBJECT *race_results_list_box_1;
UI_OBJECT *race_results_list_box_2;
UI_OBJECT *race_results_reef;
UI_OBJECT *race_results_menu_bar;
UI_OBJECT *race_results_mode_title;
UI_OBJECT *race_results_listbox_background;
UI_OBJECT *race_results_button1;
UI_OBJECT *race_results_flag_graphic;

// FUNCTION: 0x4bdb90
void initialise_ui_race_results_screens(void)
{
	race_results_screen = get_screen_ui_object(L"UI\\RCRES.UI");
	fn_set_ui_object_function[race_results_screen->type](race_results_screen, race_results_notify_function);
	fn_set_ui_object_notify_on[race_results_screen->type](race_results_screen, 3);
	race_results_button1 = get_ui_object(race_results_screen, L"BUTTON1");
	fn_set_ui_object_function[race_results_button1->type](race_results_button1, race_results_select_function);
	fn_set_ui_object_highlighted_function[race_results_button1->type](race_results_button1, race_results_highlighted_function);
	race_results_list_box_1 = get_ui_object(race_results_screen, L"LISTBOX1");
	race_results_list_box_2 = get_ui_object(race_results_screen, L"LISTBOX2");
	race_results_listbox_background = get_ui_object(race_results_screen, L"LISTBOXBKG");
	race_results_reef = get_ui_object(race_results_screen, L"REEF");
	race_results_mode_icon_background = get_ui_object(race_results_screen, L"MODEICONBKG");
	race_results_flag_graphic = get_ui_object(race_results_screen, L"FLAGS");
	race_results_icon_graphic = get_ui_object(race_results_screen, L"MODEICON");
	race_results_mode_title = get_ui_object(race_results_screen, L"MODETITLE");
	race_results_menu_bar = get_ui_object(race_results_screen, L"MENUBAR");
	fn_set_ui_object_list_box_y_space[race_results_list_box_1->type](race_results_list_box_1, 0.0f);
	fn_set_ui_object_list_box_y_space[race_results_list_box_2->type](race_results_list_box_2, 0.0f);
}

// FUNCTION: 0x4bdcf0
void race_results_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		DATABASE_GAMEPLAY *gameplay_data;

		char filename[64];
		wchar_t text[RACE_RESULTS_TEXT_LENGTH];
		int mode;
		UI_OBJECT *icon;
		int game_type;
		RACE_RESULTS *results;

		race_results_stage = 0;
		results = get_gameflow_race_results_ptr();
		mode = get_gameflow_gameflow_type();
		icon = get_ui_object(race_results_screen, L"MENUBAR_ICON");
		fn_set_ui_object_texture_graphic[icon->type](icon, get_enter_graphic());
		set_ui_selected_object(race_results_button1);
		initialise_overlay_screen(obj, 1, 0);
		if (race_results_stage == 0)
			start_race_results_intro();
		else
			show_race_results_list();
		ui_object_destroy_list_items(race_results_list_box_1);
		ui_object_destroy_list_items(race_results_list_box_2);
		game_type = get_gameflow_gameplay_type();
		if (mode == 1)
			gameplay_data = get_database_gameplay_data(game_type_names[game_type]);
		else if (mode == 2 && get_gameflow_ford_racing_type() == 2)
			gameplay_data = get_database_gameplay_data(game_type_names[game_type]);
		else
			gameplay_data = (DATABASE_GAMEPLAY *)(get_gameflow_current_mode_element() + 1);
		safe_sprintf(filename, sizeof(filename), "GRAPHICS\\GAME\\COMMON\\MODEICON\\%s.PSD", gameplay_data->icon_filename);
		{
			int graphic_enum = get_texture_graphic_enum_from_filename(filename);

			fn_set_ui_object_texture_graphic_enum[race_results_icon_graphic->type](race_results_icon_graphic, graphic_enum);
		}
		fn_set_ui_object_text_enum[race_results_mode_title->type](race_results_mode_title, gameplay_data->ingame_text);
		switch (mode)
		{
			case 1:
			case 2:
				if (results->race_completed[0])
				{
					if (get_gameflow_ford_racing_type() == 1)
					{
						safe_wcscpy(text, RACE_RESULTS_TEXT_LENGTH, L"");
						add_position_string(text, results->positions[0]);
						fn_set_ui_object_text[race_results_button1->type](race_results_button1, text);
					}
					else if (results->player_won)
						fn_set_ui_object_text[race_results_button1->type](race_results_button1, get_text(0x216));
					else
						fn_set_ui_object_text[race_results_button1->type](race_results_button1, get_text(0x215));
					if ((game_type == GAME_TYPE_ELIMINATION || game_type == GAME_TYPE_DUEL) && !results->player_won)
						play_application_direct_speech(SPEECH_EVENT_TYPE_ELIMINATED_YOU);
					else
						play_application_direct_speech(SPEECH_EVENT_TYPE_END_OF_RACE_FINISH);
				}
				else
					fn_set_ui_object_text[race_results_button1->type](race_results_button1, get_text(0x21a));
				break;
			case 6:
				if (results->player_won)
					fn_set_ui_object_text[race_results_button1->type](race_results_button1, get_text(0x216));
				else
					fn_set_ui_object_text[race_results_button1->type](race_results_button1, get_text(0x215));
				break;
			case 3:
				if (results->race_completed[0] && results->race_completed[1])
				{
					if (results->player_won)
					{
						switch (results->winner_player_type)
						{
							case 0:
								fn_set_ui_object_text[race_results_button1->type](race_results_button1, get_text(0x20c));
								break;
							case 1:
								fn_set_ui_object_text[race_results_button1->type](race_results_button1, get_text(0x20d));
								break;
							default:
#line 357 "\fr3\source\ui\ui_scrns\ui_rcres.c"
								set_error_location(__FILE__, __LINE__, 0);
								error_printf("race_results.winner_player_id system_player_type not found");
						}
					}
					else
						fn_set_ui_object_text[race_results_button1->type](race_results_button1, get_text(0x207));
				}
				else
					fn_set_ui_object_text[race_results_button1->type](race_results_button1, get_text(0x21a));
				break;
		}
		game_mode_race_results();
		reset_time_values(obj);
		set_back_event_function_ptr(race_results_back_function);
	}
	else
	{
		ui_object_destroy_list_items(race_results_list_box_1);
		ui_object_destroy_list_items(race_results_list_box_2);
		set_back_event_function_ptr(0);
	}
}

// FUNCTION: 0x4be080
UI_OBJECT *get_ui_race_results_screen(void)
{
	return race_results_screen;
}

// FUNCTION: 0x4be090
void race_results_highlighted_function(UI_OBJECT *obj, int arg)
{
}

// FUNCTION: 0x4be0a0
void race_results_select_function(UI_OBJECT *obj, int arg)
{
	reset_ui_object(obj);
	switch (race_results_stage)
	{
		int mode;
		int session_type;

		case 0:
			show_race_results_list();
			mode = get_gameflow_gameflow_type();
			session_type = get_gameflow_ford_racing_type();
			if (mode == 6 || mode == 1 || mode == 2)
			{
				if (get_gameflow_race_results_ptr()->player_won)
					play_application_direct_speech(SPEECH_EVENT_TYPE_END_OF_RACE_YOU_WIN);
				else if (session_type != 1)
					play_application_direct_speech(SPEECH_EVENT_TYPE_END_OF_RACE_YOU_LOSE);
			}
			break;
		case 1:
			start_race_results_outro();
			break;
	}
	race_results_stage++;
}

// FUNCTION: 0x4be120
void update_race_results_standings(void)
{
	RACE_RESULTS *results;
	wchar_t text[RACE_RESULTS_TEXT_LENGTH];
	int number_of_standings;
	int position;

	if (!fn_get_ui_object_drawable[race_results_screen->type](race_results_screen))
		return;
	ui_object_destroy_list_items(race_results_list_box_1);
	ui_object_destroy_list_items(race_results_list_box_2);
	results = get_gameflow_race_results_ptr();
	if (results->player_won)
		fn_set_ui_object_text[race_results_button1->type](race_results_button1, get_text(0x216));
	else
		fn_set_ui_object_text[race_results_button1->type](race_results_button1, get_text(0x215));
	number_of_standings = get_number_of_standings();
	for (position = 1; position <= NUM_NETWORK_POSITIONS; position++)
	{
		int i;

		for (i = 0; i < number_of_standings; i++)
		{
			if (position == get_standing_position(i))
			{
				if (results->player_won)
					fn_set_ui_object_text[race_results_button1->type](race_results_button1, get_text(0x216));
				else
					fn_set_ui_object_text[race_results_button1->type](race_results_button1, get_text(0x215));
				if (get_standing_time(i) != 0.0f)
					safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%d ", position);
				else
					safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"- ");
				add_race_results_list_item(text, race_results_list_box_1);
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s", get_standing_name(i));
				add_race_results_list_item(text, race_results_list_box_2);
				break;
			}
		}
	}
}

// FUNCTION: 0x4be2e0
void game_mode_race_results(void)
{
	wchar_t text[64];
	int mode = get_gameflow_gameflow_type();
	int game_type = get_gameflow_gameplay_type();
	int session_type = get_gameflow_ford_racing_type();
	RACE_RESULTS *results = get_gameflow_race_results_ptr();
	int i;
	float best_lap_time;
	float position;
	int text_enum;

	if (mode == 2 && session_type == 2)
	{
		safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x1fe));
		add_race_results_list_item(text, race_results_list_box_1);
		if (results->player_won)
			add_race_results_list_item(get_text(0x20a), race_results_list_box_2);
		else
			add_race_results_list_item(get_text(0x200), race_results_list_box_2);
	}
	else if (mode == 6)
		update_race_results_standings();
	else if (mode != 3 && session_type != 1)
	{
		safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x212));
		add_race_results_list_item(text, race_results_list_box_1);
		if (results->player_won)
			add_race_results_list_item(get_text(0x216), race_results_list_box_2);
		else
			add_race_results_list_item(get_text(0x215), race_results_list_box_2);
	}
	if (mode != 3 && mode != 6)
	{
		int difficulty_level = get_game_skill_level();
		RGB_COLOUR colour = ui_difficulty_level_colour[difficulty_level];
		UI_OBJECT *item;

		if (mode == 2 && session_type == 2)
			text_enum = 0x1d8;
		else
			text_enum = 0x194;
		safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(text_enum));
		add_race_results_list_item(text, race_results_list_box_1);
		switch (difficulty_level)
		{
			case 1:
				text_enum = 0x10d;
				break;
			case 2:
				text_enum = 0x10f;
				break;
			case 3:
				text_enum = 0x10e;
				break;
			default:
#line 730 "\fr3\source\ui\ui_scrns\ui_rcres.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Invalid skill level to get text for %d", difficulty_level);
		}
		item = add_race_results_list_item(get_text(text_enum), race_results_list_box_2);
		fn_set_ui_object_font_colour_start[item->type](item, colour.r, colour.g, colour.b, 0);
		fn_set_ui_object_font_colour_end[item->type](item, colour.r, colour.g, colour.b, colour.a);
	}
	for (i = 0; i < results->number_of_players; i++)
	{
		if (mode == 3)
		{
			if (i == 0)
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s", get_text(0x2bc));
			else if (i == 1)
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s", get_text(0x2bd));
			else
			{
#line 764 "\fr3\source\ui\ui_scrns\ui_rcres.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("unhandled player type to get text enum for %d", i);
			}
			add_race_results_list_item(text, race_results_list_box_1);
			add_race_results_list_item(L"", race_results_list_box_2);
		}
		switch (game_type)
		{
			case GAME_TYPE_DRAFTING:
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x21e));
				add_race_results_list_item(text, race_results_list_box_1);
				get_formatted_time_from_float_seconds(results->time_remaining, text);
				add_race_results_list_item(text, race_results_list_box_2);
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x209));
				add_race_results_list_item(text, race_results_list_box_1);
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%d / %d", results->number_achieved, results->number_required);
				add_race_results_list_item(text, race_results_list_box_2);
				break;
			case GAME_TYPE_DRIVING_SKILLS:
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x21e));
				add_race_results_list_item(text, race_results_list_box_1);
				get_formatted_time_from_float_seconds(results->time_remaining, text);
				add_race_results_list_item(text, race_results_list_box_2);
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x206));
				add_race_results_list_item(text, race_results_list_box_1);
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%d", results->number_of_gates_passed);
				add_race_results_list_item(text, race_results_list_box_2);
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x204));
				add_race_results_list_item(text, race_results_list_box_1);
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%d", results->number_of_gates_hit);
				add_race_results_list_item(text, race_results_list_box_2);
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x205));
				add_race_results_list_item(text, race_results_list_box_1);
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%d", results->number_of_gates_missed);
				add_race_results_list_item(text, race_results_list_box_2);
				safe_swprintf(text, 64, get_text(0x562));
				add_race_results_list_item(text, race_results_list_box_1);
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%d", results->data_24);
				add_race_results_list_item(text, race_results_list_box_2);
				break;
			case GAME_TYPE_DUEL:
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x1ff));
				add_race_results_list_item(text, race_results_list_box_1);
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%d / %d", results->number_of_gates_passed, 6);
				add_race_results_list_item(text, race_results_list_box_2);
				best_lap_time = results->players_best_lap_time[i];
				if (best_lap_time > 0.0f)
				{
					safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x1fc));
					add_race_results_list_item(text, race_results_list_box_1);
					get_formatted_time_from_float_seconds(best_lap_time, text);
					add_race_results_list_item(text, race_results_list_box_2);
				}
				break;
			case GAME_TYPE_ELIMINATION:
				if (session_type != 1)
				{
					if (mode != 3)
					{
						safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x217));
						add_race_results_list_item(text, race_results_list_box_1);
						add_race_results_list_item(get_text(0x218), race_results_list_box_2);
					}
					safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x203));
					add_race_results_list_item(text, race_results_list_box_1);
					if (results->race_completed[i])
					{
						safe_wcscpy(text, RACE_RESULTS_TEXT_LENGTH, L"");
						add_position_string(text, results->positions[i]);
						if (results->positions[i] > 1)
						{
							safe_wcscat(text, RACE_RESULTS_TEXT_LENGTH, L" - ");
							safe_wcscat(text, RACE_RESULTS_TEXT_LENGTH, get_text(0x20e));
						}
					}
					else
						safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s", get_text(0x21a));
					add_race_results_list_item(text, race_results_list_box_2);
				}
				best_lap_time = results->players_best_lap_time[i];
				if (best_lap_time > 0.0f)
				{
					safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x1fc));
					add_race_results_list_item(text, race_results_list_box_1);
					get_formatted_time_from_float_seconds(best_lap_time, text);
					add_race_results_list_item(text, race_results_list_box_2);
				}
				break;
			case GAME_TYPE_OVERTAKE:
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"REQUIRED NUMBER OF OVERTAKES:");
				add_race_results_list_item(text, race_results_list_box_1);
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%d", results->number_required);
				add_race_results_list_item(text, race_results_list_box_2);
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"NUMBER OF OVERTAKES:");
				add_race_results_list_item(text, race_results_list_box_1);
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%d", results->number_achieved);
				add_race_results_list_item(text, race_results_list_box_2);
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x202));
				add_race_results_list_item(text, race_results_list_box_1);
				get_formatted_time_from_float_seconds(results->time_remaining, text);
				add_race_results_list_item(text, race_results_list_box_2);
				break;
			case GAME_TYPE_RACELINE:
				if (session_type != 1)
				{
					safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x217));
					add_race_results_list_item(text, race_results_list_box_1);
					add_race_results_list_item(get_text(0x218), race_results_list_box_2);
					safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x203));
					add_race_results_list_item(text, race_results_list_box_1);
					if (results->race_completed[i])
					{
						safe_wcscpy(text, RACE_RESULTS_TEXT_LENGTH, L"");
						add_position_string(text, results->positions[i]);
					}
					else
						safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s", get_text(0x21a));
					add_race_results_list_item(text, race_results_list_box_2);
				}
				best_lap_time = results->players_best_lap_time[i];
				if (best_lap_time > 0.0f)
				{
					safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x1fc));
					add_race_results_list_item(text, race_results_list_box_1);
					get_formatted_time_from_float_seconds(best_lap_time, text);
					add_race_results_list_item(text, race_results_list_box_2);
				}
				break;
			case GAME_TYPE_RACING:
			case GAME_TYPE_RACING_BOOST:
				if (session_type != 1)
				{
					if (mode != 3)
					{
						safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x217));
						add_race_results_list_item(text, race_results_list_box_1);
						add_race_results_list_item(get_text(0x218), race_results_list_box_2);
					}
					safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x203));
					add_race_results_list_item(text, race_results_list_box_1);
					if (results->race_completed[i])
					{
						safe_wcscpy(text, RACE_RESULTS_TEXT_LENGTH, L"");
						add_position_string(text, results->positions[i]);
					}
					else
						safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s", get_text(0x21a));
					add_race_results_list_item(text, race_results_list_box_2);
				}
				best_lap_time = results->players_best_lap_time[i];
				if (best_lap_time > 0.0f)
				{
					safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x1fc));
					add_race_results_list_item(text, race_results_list_box_1);
					get_formatted_time_from_float_seconds(best_lap_time, text);
					add_race_results_list_item(text, race_results_list_box_2);
				}
				break;
			case GAME_TYPE_RELAY:
				if (mode != 3)
				{
					safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x217));
					add_race_results_list_item(text, race_results_list_box_1);
					add_race_results_list_item(get_text(0x218), race_results_list_box_2);
				}
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x203));
				add_race_results_list_item(text, race_results_list_box_1);
				if (results->race_completed[i])
				{
					safe_wcscpy(text, RACE_RESULTS_TEXT_LENGTH, L"");
					add_position_string(text, results->positions[i]);
				}
				else
					safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s", get_text(0x21a));
				add_race_results_list_item(text, race_results_list_box_2);
				best_lap_time = results->players_best_lap_time[i];
				if (best_lap_time > 0.0f)
				{
					safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x1fc));
					add_race_results_list_item(text, race_results_list_box_1);
					get_formatted_time_from_float_seconds(results->players_best_lap_time[i], text);
					add_race_results_list_item(text, race_results_list_box_2);
				}
				break;
			case GAME_TYPE_SECONDS_OUT:
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x21e));
				add_race_results_list_item(text, race_results_list_box_1);
				get_formatted_time_from_float_seconds(results->time_remaining, text);
				add_race_results_list_item(text, race_results_list_box_2);
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x565));
				add_race_results_list_item(text, race_results_list_box_1);
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%d", results->number_of_gates_passed);
				add_race_results_list_item(text, race_results_list_box_2);
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x485));
				add_race_results_list_item(text, race_results_list_box_1);
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%d", results->number_of_gates_missed);
				add_race_results_list_item(text, race_results_list_box_2);
				break;
			case GAME_TYPE_TIMEATTACK:
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x219));
				add_race_results_list_item(text, race_results_list_box_1);
				get_formatted_time_from_float_seconds(results->time_on_the_line, text);
				add_race_results_list_item(text, race_results_list_box_2);
				safe_swprintf(text, RACE_RESULTS_TEXT_LENGTH, L"%s:", get_text(0x1fc));
				add_race_results_list_item(text, race_results_list_box_1);
				get_formatted_time_from_float_seconds(results->players_best_lap_time[i], text);
				add_race_results_list_item(text, race_results_list_box_2);
				break;
			default:
#line 1205 "\fr3\source\ui\ui_scrns\ui_rcres.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unknown gameplay type");
		}
		if (mode == 3)
		{
			add_race_results_list_item(L"", race_results_list_box_1);
			add_race_results_list_item(L"", race_results_list_box_2);
		}
	}
	position = get_next_list_position(race_results_list_box_1);
	position /= fn_get_ui_object_y_size[race_results_list_box_1->type](race_results_list_box_1);
	if (position < 1.0f)
	{
		position = 1.0f - position;
		fn_set_ui_object_y[race_results_list_box_1->type](race_results_list_box_1, position * 0.5f);
		fn_set_ui_object_y[race_results_list_box_2->type](race_results_list_box_2, position * 0.5f);
	}
	else
	{
		fn_set_ui_object_y[race_results_list_box_1->type](race_results_list_box_1, 0.0f);
		fn_set_ui_object_y[race_results_list_box_2->type](race_results_list_box_2, 0.0f);
	}
}

// FUNCTION: 0x4bf180
void add_position_string(wchar_t *string, int position)
{
	wchar_t buffer[32];

	safe_swprintf(buffer, 32, L"%d", position);
	safe_wcscat(string, 32, buffer);
	if (position == 1)
		safe_wcscat(string, 32, get_text(0x2cd));
	else if (position == 2)
		safe_wcscat(string, 32, get_text(0x2cb));
	else if (position == 3)
		safe_wcscat(string, 32, get_text(0x2cc));
	else
		safe_wcscat(string, 32, get_text(0x2ce));
}

// FUNCTION: 0x4bf200
UI_OBJECT *add_race_results_list_item(wchar_t *text, UI_OBJECT *list)
{
	RGB_COLOUR colour = ui_highlighted_text_colour;
	UI_OBJECT *item = add_to_pop_up_list(text, list, 0, 0, 2, colour);

	fn_set_ui_object_font_colour_start[item->type](item, colour.r, colour.g, colour.b, 0);
	return item;
}

// FUNCTION: 0x4bf250
void start_race_results_intro(void)
{
	set_object_attributes(race_results_reef,
		ui_attr_position_start, -0.1, -0.1,
		ui_attr_position_end, 0.337, 0.177,
		ui_attr_size_start, 1.2, 1.2,
		ui_attr_size_end, 0.33, 0.379,
		ui_attr_colour_start, 0xff, 0xf9, 0x87, 0,
		ui_attr_colour_end, 0xff, 0xf9, 0x87, 0xff,
		ui_attr_offset_time, 0.0,
		ui_attr_time_length, 0.2333331,
		ui_attr_time_function, race_results_reef_time_function,
		ui_attr_end);
	reset_time_values(race_results_reef);
	set_object_attributes(race_results_mode_icon_background,
		ui_attr_position_start, 0.423, -0.365,
		ui_attr_position_end, 0.423, 0.0,
		ui_attr_size, 0.156, 0.365,
		ui_attr_colour, 0xff, 0xff, 0xff, 0x66,
		ui_attr_offset_time, 0.0,
		ui_attr_time_length, 0.1666665,
		ui_attr_end);
	reset_time_values(race_results_mode_icon_background);
	set_object_attributes(race_results_icon_graphic,
		ui_attr_position_start, 0.437, -0.4,
		ui_attr_position_end, 0.437, 0.4,
		ui_attr_size, 0.13, 0.092,
		ui_attr_colour, 0xff, 0xf9, 0x87, 0xff,
		ui_attr_offset_time, 0.3999996,
		ui_attr_time_length, 0.1999998,
		ui_attr_time_function, race_results_icon_in_time_function,
		ui_attr_end);
	reset_time_values(race_results_icon_graphic);
	set_object_attributes(race_results_flag_graphic,
		ui_attr_position_start, 0.292, -0.458,
		ui_attr_position_end, 0.292, 0.458,
		ui_attr_size, 0.42, 0.175,
		ui_attr_offset_time, 0.3999996,
		ui_attr_time_length, 0.1999998,
		ui_attr_end);
	reset_time_values(race_results_flag_graphic);
	set_object_attributes(race_results_mode_title,
		ui_attr_position_start, 0.5, 0.6,
		ui_attr_position_end, 0.0, 0.6,
		ui_attr_size_start, 0.0, 0.042,
		ui_attr_size_end, 1.0, 0.042,
		ui_attr_colour_start, 0, 0, 0, 0,
		ui_attr_colour_end, 0, 0, 0, 0x66,
		ui_attr_font_colour_start, 0xce, 0xce, 0xce, 0,
		ui_attr_font_colour_end, 0xce, 0xce, 0xce, 0xff,
		ui_attr_offset_time, 0.3999996,
		ui_attr_time_length, 0.1999998,
		ui_attr_end);
	reset_time_values(race_results_mode_title);
	set_object_attributes(race_results_button1,
		ui_attr_position_start, 0.5, 0.652,
		ui_attr_position_end, 0.0, 0.652,
		ui_attr_size_start, 0.0, 0.042,
		ui_attr_size_end, 1.0, 0.042,
		ui_attr_highlighted_colour_start, 0, 0, 0, 0,
		ui_attr_highlighted_colour_end, 0, 0, 0, 0x66,
		ui_attr_highlighted_font_colour_start, ui_highlighted_text_colour_cycle_to.r,
			ui_highlighted_text_colour_cycle_to.g, ui_highlighted_text_colour_cycle_to.b, 0,
		ui_attr_highlighted_font_colour_end, ui_highlighted_text_colour_cycle_to.r,
			ui_highlighted_text_colour_cycle_to.g, ui_highlighted_text_colour_cycle_to.b, ui_highlighted_text_colour_cycle_to.a,
		ui_attr_offset_time, 0.8333325,
		ui_attr_time_length, 0.1666665,
		ui_attr_end);
	reset_time_values(race_results_button1);
	fn_set_ui_object_drawable[race_results_list_box_1->type](race_results_list_box_1, 0);
	fn_set_ui_object_drawable[race_results_list_box_2->type](race_results_list_box_2, 0);
	fn_set_ui_object_drawable[race_results_listbox_background->type](race_results_listbox_background, 0);
	fn_set_ui_object_drawable[race_results_menu_bar->type](race_results_menu_bar, 0);
}

// FUNCTION: 0x4bf680
void race_results_reef_time_function(UI_OBJECT *obj, int arg)
{
	set_object_attributes(obj,
		ui_attr_position_start, 0.337, 0.177,
		ui_attr_position_end, 0.309, 0.145,
		ui_attr_size_start, 0.33, 0.379,
		ui_attr_size_end, 0.384, 0.438,
		ui_attr_colour_start, 0xff, 0xf9, 0x87, 0xff,
		ui_attr_colour_end, 0xff, 0xf9, 0x87, 0xff,
		ui_attr_offset_time, 0.0,
		ui_attr_time_length, 0.0666666,
		ui_attr_time_function, 0,
		ui_attr_end);
	reset_time_values(obj);
}

// FUNCTION: 0x4bf740
void race_results_icon_in_time_function(UI_OBJECT *obj, int arg)
{
	set_object_attributes(obj,
		ui_attr_position_start, 0.437, 0.4,
		ui_attr_position_end, 0.437, -0.07,
		ui_attr_size_start, 0.13, 0.092,
		ui_attr_size_end, 0.13, 0.23,
		ui_attr_colour, 0xff, 0xf9, 0x87, 0xff,
		ui_attr_offset_time, 0.0,
		ui_attr_time_length, 0.0666666,
		ui_attr_time_function, race_results_icon_settle_time_function,
		ui_attr_end);
	reset_time_values(obj);
	set_object_attributes(race_results_flag_graphic,
		ui_attr_position_start, 0.292, 0.458,
		ui_attr_position_end, 0.292, 0.088,
		ui_attr_size_start, 0.42, 0.175,
		ui_attr_size_end, 0.42, 0.408,
		ui_attr_offset_time, 0.0,
		ui_attr_time_length, 0.0666666,
		ui_attr_end);
	reset_time_values(race_results_flag_graphic);
}

// FUNCTION: 0x4bf880
void race_results_icon_settle_time_function(UI_OBJECT *obj, int arg)
{
	set_object_attributes(obj,
		ui_attr_position_start, 0.437, -0.07,
		ui_attr_position_end, 0.437, 0.168,
		ui_attr_size_start, 0.13, 0.23,
		ui_attr_size_end, 0.13, 0.169,
		ui_attr_colour, 0xff, 0xf9, 0x87, 0xff,
		ui_attr_offset_time, 0.0,
		ui_attr_time_length, 0.0999999,
		ui_attr_time_function, 0,
		ui_attr_end);
	reset_time_values(obj);
	set_object_attributes(race_results_flag_graphic,
		ui_attr_position_start, 0.292, 0.088,
		ui_attr_position_end, 0.292, 0.279,
		ui_attr_size_start, 0.42, 0.408,
		ui_attr_size_end, 0.42, 0.31,
		ui_attr_offset_time, 0.0,
		ui_attr_time_length, 0.0999999,
		ui_attr_end);
	reset_time_values(race_results_flag_graphic);
	fn_set_ui_object_drawable[race_results_menu_bar->type](race_results_menu_bar, 1);
}

// FUNCTION: 0x4bf9d0
void show_race_results_list(void)
{
	set_object_attributes(race_results_reef,
		ui_attr_position_start, 0.309, 0.145,
		ui_attr_position_end, 0.367, 0.099,
		ui_attr_size_start, 0.384, 0.438,
		ui_attr_size_end, 0.266, 0.302,
		ui_attr_colour_start, 0xff, 0xf9, 0x87, 0xff,
		ui_attr_colour_end, 0xff, 0xf9, 0x87, 0xff,
		ui_attr_offset_time, 0.0,
		ui_attr_time_length, 0.1999998,
		ui_attr_time_function, 0,
		ui_attr_end);
	reset_time_values(race_results_reef);
	set_object_attributes(race_results_mode_icon_background,
		ui_attr_position_start, 0.423, 0.0,
		ui_attr_position_end, 0.447, 0.0,
		ui_attr_size_start, 0.156, 0.365,
		ui_attr_size_end, 0.108, 0.25,
		ui_attr_colour, 0xff, 0xff, 0xff, 0x66,
		ui_attr_offset_time, 0.0,
		ui_attr_time_length, 0.1999998,
		ui_attr_end);
	reset_time_values(race_results_mode_icon_background);
	set_object_attributes(race_results_icon_graphic,
		ui_attr_position_start, 0.437, 0.168,
		ui_attr_position_end, 0.458, 0.117,
		ui_attr_size_start, 0.13, 0.169,
		ui_attr_size_end, 0.084, 0.115,
		ui_attr_colour, 0xff, 0xf9, 0x87, 0xff,
		ui_attr_offset_time, 0.0,
		ui_attr_time_length, 0.1999998,
		ui_attr_time_function, 0,
		ui_attr_end);
	reset_time_values(race_results_icon_graphic);
	set_object_attributes(race_results_flag_graphic,
		ui_attr_position_start, 0.292, 0.279,
		ui_attr_position_end, 0.358, 0.19,
		ui_attr_size_start, 0.42, 0.31,
		ui_attr_size_end, 0.288, 0.213,
		ui_attr_offset_time, 0.0,
		ui_attr_time_length, 0.1999998,
		ui_attr_end);
	reset_time_values(race_results_flag_graphic);
	set_object_attributes(race_results_mode_title,
		ui_attr_position_start, 0.0, 0.6,
		ui_attr_position_end, 0.0, 0.419,
		ui_attr_size, 1.0, 0.042,
		ui_attr_colour, 0, 0, 0, 0x66,
		ui_attr_font_colour, 0xce, 0xce, 0xce, 0xff,
		ui_attr_offset_time, 0.0,
		ui_attr_time_length, 0.1999998,
		ui_attr_end);
	reset_time_values(race_results_mode_title);
	set_object_attributes(race_results_button1,
		ui_attr_position_start, 0.0, 0.652,
		ui_attr_position_end, 0.0, 0.47,
		ui_attr_size, 1.0, 0.042,
		ui_attr_highlighted_colour, 0, 0, 0, 0x66,
		ui_attr_highlighted_font_colour, ui_highlighted_text_colour_cycle_to.r,
			ui_highlighted_text_colour_cycle_to.g, ui_highlighted_text_colour_cycle_to.b, ui_highlighted_text_colour_cycle_to.a,
		ui_attr_offset_time, 0.0,
		ui_attr_time_length, 0.1999998,
		ui_attr_end);
	reset_time_values(race_results_button1);
	fn_set_ui_object_drawable[race_results_list_box_1->type](race_results_list_box_1, 1);
	fn_set_ui_object_drawable[race_results_list_box_2->type](race_results_list_box_2, 1);
	fn_set_ui_object_drawable[race_results_listbox_background->type](race_results_listbox_background, 1);
	set_object_attributes(race_results_listbox_background,
		ui_attr_position_start, 0.5, 0.516665,
		ui_attr_position_end, 0.0, 0.516665,
		ui_attr_size_start, 0.0, 0.281252,
		ui_attr_size_end, 1.0, 0.281252,
		ui_attr_colour_start, 0, 0, 0, 0,
		ui_attr_colour_end, 0, 0, 0, 0x66,
		ui_attr_offset_time, 0.0,
		ui_attr_time_length, 0.1999998,
		ui_attr_end);
	reset_time_values(race_results_listbox_background);
	fn_set_ui_object_drawable[race_results_menu_bar->type](race_results_menu_bar, 1);
}

// FUNCTION: 0x4bfe60
void start_race_results_outro(void)
{
	set_object_attributes(race_results_reef,
		ui_attr_position_start, 0.367, 0.099,
		ui_attr_position_end, 0.367, 0.099,
		ui_attr_size_start, 0.266, 0.302,
		ui_attr_size_end, 0.266, 0.302,
		ui_attr_colour_start, 0xff, 0xf9, 0x87, 0xff,
		ui_attr_colour_end, 0xff, 0xf9, 0x87, 0,
		ui_attr_offset_time, 0.1333332,
		ui_attr_time_length, 0.1666665,
		ui_attr_time_colour_function, race_results_outro_time_colour_function,
		ui_attr_end);
	reset_time_values(race_results_reef);
	set_object_attributes(race_results_mode_icon_background,
		ui_attr_position_start, 0.447, 0.0,
		ui_attr_position_end, 0.447, -0.25,
		ui_attr_size, 0.108, 0.25,
		ui_attr_colour, 0xff, 0xff, 0xff, 0x66,
		ui_attr_offset_time, 0.1333332,
		ui_attr_time_length, 0.1666665,
		ui_attr_end);
	reset_time_values(race_results_mode_icon_background);
	set_object_attributes(race_results_icon_graphic,
		ui_attr_position_start, 0.458, 0.117,
		ui_attr_position_end, 0.458, 0.214,
		ui_attr_size_start, 0.084, 0.115,
		ui_attr_size_end, 0.084, 0.083,
		ui_attr_colour, 0xff, 0xf9, 0x87, 0xff,
		ui_attr_offset_time, 0.0,
		ui_attr_time_length, 0.0999999,
		ui_attr_time_function, race_results_icon_out_time_function,
		ui_attr_end);
	reset_time_values(race_results_icon_graphic);
	set_object_attributes(race_results_flag_graphic,
		ui_attr_position_start, 0.358, 0.19,
		ui_attr_position_end, 0.358, 0.27,
		ui_attr_size_start, 0.288, 0.213,
		ui_attr_size_end, 0.288, 0.154,
		ui_attr_offset_time, 0.0,
		ui_attr_time_length, 0.0999999,
		ui_attr_end);
	reset_time_values(race_results_flag_graphic);
	set_object_attributes(race_results_mode_title,
		ui_attr_position_start, 0.0, 0.419,
		ui_attr_position_end, 0.5, 0.419,
		ui_attr_size_start, 1.0, 0.042,
		ui_attr_size_end, 0.0, 0.042,
		ui_attr_colour_start, 0, 0, 0, 0x66,
		ui_attr_colour_end, 0, 0, 0, 0,
		ui_attr_font_colour_start, 0xce, 0xce, 0xce, 0xff,
		ui_attr_font_colour_end, 0xce, 0xce, 0xce, 0,
		ui_attr_offset_time, 0.1333332,
		ui_attr_time_length, 0.1666665,
		ui_attr_end);
	reset_time_values(race_results_mode_title);
	set_object_attributes(race_results_button1,
		ui_attr_position_start, 0.0, 0.47,
		ui_attr_position_end, 0.5, 0.47,
		ui_attr_size_end, 0.0, 0.042,
		ui_attr_size_start, 1.0, 0.042,
		ui_attr_highlighted_colour_start, 0, 0, 0, 0x66,
		ui_attr_highlighted_colour_end, 0, 0, 0, 0,
		ui_attr_highlighted_font_colour_start, ui_highlighted_text_colour_cycle_to.r,
			ui_highlighted_text_colour_cycle_to.g, ui_highlighted_text_colour_cycle_to.b, ui_highlighted_text_colour_cycle_to.a,
		ui_attr_highlighted_font_colour_end, ui_highlighted_text_colour_cycle_to.r,
			ui_highlighted_text_colour_cycle_to.g, ui_highlighted_text_colour_cycle_to.b, 0,
		ui_attr_offset_time, 0.1333332,
		ui_attr_time_length, 0.1666665,
		ui_attr_end);
	reset_time_values(race_results_button1);
	fn_set_ui_object_drawable[race_results_list_box_1->type](race_results_list_box_1, 0);
	fn_set_ui_object_drawable[race_results_list_box_2->type](race_results_list_box_2, 0);
	set_object_attributes(race_results_listbox_background,
		ui_attr_position_start, 0.0, 0.516665,
		ui_attr_position_end, 0.5, 0.516665,
		ui_attr_size_start, 1.0, 0.281252,
		ui_attr_size_end, 1.0, 0.281252,
		ui_attr_colour_start, 0, 0, 0, 0x66,
		ui_attr_colour_end, 0, 0, 0, 0,
		ui_attr_offset_time, 0.1333332,
		ui_attr_time_length, 0.1666665,
		ui_attr_end);
	reset_time_values(race_results_listbox_background);
}

// FUNCTION: 0x4c0330
void race_results_outro_time_colour_function(UI_OBJECT *obj, int arg)
{
	fn_set_ui_object_time_colour_function[obj->type](obj, 0);
	set_game_flow_ui_module_state(2);
}

// FUNCTION: 0x4c0350
void race_results_icon_out_time_function(UI_OBJECT *obj, int arg)
{
	set_object_attributes(race_results_icon_graphic,
		ui_attr_position_start, 0.458, 0.214,
		ui_attr_position_end, 0.458, -0.214,
		ui_attr_size_start, 0.084, 0.083,
		ui_attr_size_end, 0.084, 0.108,
		ui_attr_colour, 0xff, 0xf9, 0x87, 0xff,
		ui_attr_offset_time, 0.0,
		ui_attr_time_length, 0.1666665,
		ui_attr_time_function, 0,
		ui_attr_end);
	reset_time_values(race_results_icon_graphic);
	set_object_attributes(race_results_flag_graphic,
		ui_attr_position_start, 0.358, 0.27,
		ui_attr_position_end, 0.358, -0.27,
		ui_attr_size_start, 0.288, 0.154,
		ui_attr_size_end, 0.288, 0.213,
		ui_attr_offset_time, 0.0,
		ui_attr_time_length, 0.1666665,
		ui_attr_end);
	reset_time_values(race_results_flag_graphic);
}

// FUNCTION: 0x4c0490
void race_results_back_function(void)
{
}
