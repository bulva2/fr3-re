/* \fr3\source\ui\ui_scrns\ui_pause.c: the pause menu (UI\PAUSE.UI), over a paused race or replay. Names from FR2 and ours.
   Original range 0x4bc940-0x4bd455. */

#include <debug.h>
#include <screen.h>
#include <ev_push.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_attrs.h>
#include <translat.h>
#include <ui_inter.h>
#include <ui_outpt.h>
#include <ui_init.h>
#include <ui_msgbx.h>
#include <ui_funcs.h>

#define NUM_PAUSE_BUTTONS 7
#define PAUSE_BUTTON_RESUME 1
#define PAUSE_BUTTON_RESTART 2
#define PAUSE_BUTTON_EXIT_REPLAY 3
#define PAUSE_BUTTON_RULES 4
#define PAUSE_BUTTON_OPTIONS 5
#define PAUSE_BUTTON_RETIRE 6

/* the buttons' item numbers */
#define PAUSE_TYPE_RESUME 1
#define PAUSE_TYPE_RESTART 2
#define PAUSE_TYPE_RULES 3
#define PAUSE_TYPE_OPTIONS 4
#define PAUSE_TYPE_EXIT 5

#define DARK_BACKGROUND_BORDER 12.0f

typedef struct
{
	float x;
	float y;
} PAUSE_BUTTON_POSITION;

extern int get_replay_mode(void);
extern int get_replay_state(void);
extern void *get_network_race_session(void);
extern int get_gameflow_gameflow_type(void);
extern int get_gameflow_ford_racing_type(void);
extern int get_gameflow_current_ui_module_type(void);
extern int get_last_ui_module_move_type(void);
extern void ui_player_two_events(void);

void pause_screen_notify_function(UI_OBJECT *obj, int arg);
void pause_button_highlighted_function(UI_OBJECT *obj, int arg);
void pause_select_function(UI_OBJECT *obj, int arg);
void race_exit_confirmation(UI_OBJECT *obj, int arg);
void race_restart_confirmation(UI_OBJECT *obj, int arg);
void pause_background_time_function(UI_OBJECT *obj, int arg);
void pause_icon_shrink_function(UI_OBJECT *obj, int arg);
void pause_icon_grow_function(UI_OBJECT *obj, int arg);
void set_pause_buttons_drawable(void);
void store_pause_button_positions(void);
void set_pause_button_positions(void);
int pause_restart_disabled(void);
void pause_back_function(void);
void set_pause_background_size(void);

wchar_t *pause_button_ids[NUM_PAUSE_BUTTONS] = {L"", L"RESUME", L"RESTART", L"EXITREPLAY", L"RULES", L"OPTIONS", L"RETIRE"};
UI_OBJECT *pause_icon = 0;
UI_OBJECT *pause_buttons_window = 0;
UI_OBJECT *pause_dark_background = 0;
UI_OBJECT *pause_menu_bar = 0;
UI_OBJECT *ui_pause_screen = 0;
PAUSE_BUTTON_POSITION pause_button_position[NUM_PAUSE_BUTTONS];
int pause_current_button;
int pause_player_two_events;
UI_OBJECT *pause_button[NUM_PAUSE_BUTTONS];

// FUNCTION: 0x4bc940
void initialise_ui_pause_screens(void)
{
	int i;

	pause_current_button = 1;
	ui_pause_screen = get_screen_ui_object(L"UI\\PAUSE.UI");
	fn_set_ui_object_notify_on[ui_pause_screen->type](ui_pause_screen, 3);
	fn_set_ui_object_function[ui_pause_screen->type](ui_pause_screen, pause_screen_notify_function);
	pause_menu_bar = get_ui_object(ui_pause_screen, L"MENUBAR");
	pause_dark_background = get_ui_object(ui_pause_screen, L"DARKBKG");
	pause_buttons_window = get_ui_object(ui_pause_screen, L"BUTTONSWINDOW");
	pause_icon = get_ui_object(ui_pause_screen, L"PAUSEICON");
	for (i = 1; i < NUM_PAUSE_BUTTONS; i++)
	{
		pause_button[i] = get_ui_object(ui_pause_screen, pause_button_ids[i]);
		if (pause_button[i])
		{
			switch (i)
			{
				case 0:
					break;
				case PAUSE_BUTTON_RESUME:
					fn_set_ui_object_item_number[pause_button[i]->type](pause_button[i], PAUSE_TYPE_RESUME);
					break;
				case PAUSE_BUTTON_RESTART:
					fn_set_ui_object_item_number[pause_button[i]->type](pause_button[i], PAUSE_TYPE_RESTART);
					break;
				case PAUSE_BUTTON_RULES:
					fn_set_ui_object_item_number[pause_button[i]->type](pause_button[i], PAUSE_TYPE_RULES);
					break;
				case PAUSE_BUTTON_OPTIONS:
					fn_set_ui_object_item_number[pause_button[i]->type](pause_button[i], PAUSE_TYPE_OPTIONS);
					break;
				case PAUSE_BUTTON_EXIT_REPLAY:
				case PAUSE_BUTTON_RETIRE:
					fn_set_ui_object_item_number[pause_button[i]->type](pause_button[i], PAUSE_TYPE_EXIT);
					break;
				default:
#line 159 "\fr3\source\ui\ui_scrns\ui_pause.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("unhandled case in ui_options");
					break;
			}
			fn_set_ui_object_function[pause_button[i]->type](pause_button[i], pause_select_function);
			fn_set_ui_object_highlighted_function[pause_button[i]->type](pause_button[i], pause_button_highlighted_function);
		}
	}
	store_pause_button_positions();
}

// FUNCTION: 0x4bcac0
void pause_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		int module;
		int i;

		set_pause_button_positions();
		module = get_gameflow_current_ui_module_type();
		pause_player_two_events = module != 0x35;
		if (get_gameflow_gameflow_type() == 6)
			pause_current_button = PAUSE_BUTTON_RESUME;
		set_pause_buttons_drawable();
		if (get_last_ui_module_move_type() == 1)
			set_ui_selected_object(pause_button[pause_current_button]);
		else
			set_ui_selected_object(pause_button[PAUSE_BUTTON_RESUME]);
		initialise_overlay_screen(obj, 1, 0);
		fn_set_ui_object_drawable[pause_buttons_window->type](pause_buttons_window, 0);
		set_ui_object_time_function(pause_dark_background, pause_background_time_function);
		reset_time_values(obj);
		set_object_attributes(pause_icon, ui_attr_position_start, 0.417, -0.425, ui_attr_position_end, 0.417, 0.204,
			ui_attr_size_start, 0.166, 0.404, ui_attr_size_end, 0.166, 0.15, ui_attr_time_length, 0.166667,
			ui_attr_time_function, pause_icon_shrink_function, ui_attr_end);
		reset_time_values(pause_icon);
		for (i = 1; i < NUM_PAUSE_BUTTONS; i++)
		{
			if (module != 0x35 && (i == PAUSE_BUTTON_RULES || i == PAUSE_BUTTON_OPTIONS))
			{
				fn_set_ui_object_font_colour[pause_button[i]->type](pause_button[i], ui_disabled_colour.r, ui_disabled_colour.g,
					ui_disabled_colour.b, ui_disabled_colour.a);
				fn_set_ui_object_disabled[pause_button[i]->type](pause_button[i], 1);
			}
			else
			{
				fn_set_ui_object_font_colour[pause_button[i]->type](pause_button[i], ui_grey_button_text_colour.r,
					ui_grey_button_text_colour.g, ui_grey_button_text_colour.b, ui_grey_button_text_colour.a);
				fn_set_ui_object_highlighted_font_colour[pause_button[i]->type](pause_button[i], ui_highlighted_text_colour.r,
					ui_highlighted_text_colour.g, ui_highlighted_text_colour.b, ui_highlighted_text_colour.a);
				fn_set_ui_object_disabled[pause_button[i]->type](pause_button[i], 0);
			}
		}
		if (pause_player_two_events)
			push_events(ui_player_two_events, "PLAYER 2 Pause Events");
		set_back_event_function_ptr(pause_back_function);
		set_pause_background_size();
	}
	else
	{
		if (is_a_popup_active())
			deactivate_a_popup_box();
		set_back_event_function_ptr(0);
	}
}

// FUNCTION: 0x4bcd40
UI_OBJECT *get_ui_pause_screen(void)
{
	return ui_pause_screen;
}

// FUNCTION: 0x4bcd50
void pause_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	int i;

	for (i = 0; i < NUM_PAUSE_BUTTONS; i++)
	{
		if (obj == pause_button[i])
			pause_current_button = i;
	}
	if (arg)
		return;
	fn_set_ui_object_x_start[pause_menu_bar->type](pause_menu_bar, fn_get_ui_object_x_end[pause_menu_bar->type](pause_menu_bar));
	fn_set_ui_object_y_start[pause_menu_bar->type](pause_menu_bar, fn_get_ui_object_y_end[pause_menu_bar->type](pause_menu_bar));
	fn_set_ui_object_x_end[pause_menu_bar->type](pause_menu_bar, fn_get_ui_object_x_end[obj->type](obj));
	fn_set_ui_object_y_end[pause_menu_bar->type](pause_menu_bar, fn_get_ui_object_y_end[obj->type](obj));
	reset_position_time_values(pause_menu_bar);
}

// FUNCTION: 0x4bce30
void pause_select_function(UI_OBJECT *obj, int arg)
{
	int type = fn_get_ui_object_item_number[obj->type](obj);

	if (type == PAUSE_TYPE_EXIT && get_replay_mode() != 3)
	{
		reset_ui_object(ui_pause_screen);
		activate_a_popup_box(get_text(0x2a2), 1, race_exit_confirmation, 1);
		set_a_popup_box_button_text(get_text(0x2cf), get_text(0x2b6));
	}
	else if (type == PAUSE_TYPE_RESTART && get_replay_mode() != 3)
	{
		reset_ui_object(ui_pause_screen);
		activate_a_popup_box(get_text(0x2a3), 1, race_restart_confirmation, 1);
		set_a_popup_box_button_text(get_text(0x2cf), get_text(0x2b6));
	}
	else
	{
		add_ui_data_item_int(get_ui_data_output_ptr(), 0x31, type);
		set_game_flow_ui_module_state(2);
	}
}

// FUNCTION: 0x4bcee0
void race_exit_confirmation(UI_OBJECT *obj, int arg)
{
	int item_number = fn_get_ui_object_item_number[obj->type](obj);
	int type;

	deactivate_a_popup_box();
	switch (item_number)
	{
		case 0x64:
		default:
			type = fn_get_ui_object_item_number[pause_button[PAUSE_BUTTON_RETIRE]->type](pause_button[PAUSE_BUTTON_RETIRE]);
			add_ui_data_item_int(get_ui_data_output_ptr(), 0x31, type);
			set_game_flow_ui_module_state(2);
			break;
		case 0x65:
			break;
	}
}

// FUNCTION: 0x4bcf30
void race_restart_confirmation(UI_OBJECT *obj, int arg)
{
	int item_number = fn_get_ui_object_item_number[obj->type](obj);
	int type;

	deactivate_a_popup_box();
	switch (item_number)
	{
		case 0x64:
		default:
			type = fn_get_ui_object_item_number[pause_button[PAUSE_BUTTON_RESTART]->type](pause_button[PAUSE_BUTTON_RESTART]);
			add_ui_data_item_int(get_ui_data_output_ptr(), 0x31, type);
			set_game_flow_ui_module_state(2);
			break;
		case 0x65:
			break;
	}
}

// FUNCTION: 0x4bcf80
void pause_background_time_function(UI_OBJECT *obj, int arg)
{
	set_ui_object_time_function(obj, 0);
	fn_set_ui_object_drawable[pause_buttons_window->type](pause_buttons_window, 1);
}

// FUNCTION: 0x4bcfa0
void pause_icon_shrink_function(UI_OBJECT *obj, int arg)
{
	set_object_attributes(obj, ui_attr_position_start, 0.417, 0.204, ui_attr_position_end, 0.417, 0.031,
		ui_attr_size_start, 0.166, 0.15, ui_attr_size_end, 0.166, 0.256, ui_attr_time_length, 0.066667,
		ui_attr_time_function, pause_icon_grow_function, ui_attr_end);
	reset_time_values(obj);
}

// FUNCTION: 0x4bd030
void pause_icon_grow_function(UI_OBJECT *obj, int arg)
{
	set_object_attributes(obj, ui_attr_position_start, 0.417, 0.031, ui_attr_position_end, 0.417, 0.121,
		ui_attr_size_start, 0.166, 0.256, ui_attr_size_end, 0.166, 0.219, ui_attr_time_length, 0.066667,
		ui_attr_time_function, 0, ui_attr_end);
	reset_time_values(obj);
}

// FUNCTION: 0x4bd0c0
void set_pause_buttons_drawable(void)
{
	if (get_replay_mode() == 3 || get_replay_state() == 1)
	{
		fn_set_ui_object_drawable[pause_button[PAUSE_BUTTON_EXIT_REPLAY]->type](pause_button[PAUSE_BUTTON_EXIT_REPLAY], 1);
		fn_set_ui_object_drawable[pause_button[PAUSE_BUTTON_RESTART]->type](pause_button[PAUSE_BUTTON_RESTART], 0);
		fn_set_ui_object_drawable[pause_button[PAUSE_BUTTON_OPTIONS]->type](pause_button[PAUSE_BUTTON_OPTIONS], 0);
		fn_set_ui_object_drawable[pause_button[PAUSE_BUTTON_RULES]->type](pause_button[PAUSE_BUTTON_RULES], 0);
		fn_set_ui_object_drawable[pause_button[PAUSE_BUTTON_RETIRE]->type](pause_button[PAUSE_BUTTON_RETIRE], 0);
	}
	else
	{
		fn_set_ui_object_drawable[pause_button[PAUSE_BUTTON_EXIT_REPLAY]->type](pause_button[PAUSE_BUTTON_EXIT_REPLAY], 0);
		fn_set_ui_object_drawable[pause_button[PAUSE_BUTTON_OPTIONS]->type](pause_button[PAUSE_BUTTON_OPTIONS], 1);
		if (get_gameflow_gameflow_type() == 6)
			fn_set_ui_object_drawable[pause_button[PAUSE_BUTTON_RULES]->type](pause_button[PAUSE_BUTTON_RULES], 0);
		else
			fn_set_ui_object_drawable[pause_button[PAUSE_BUTTON_RULES]->type](pause_button[PAUSE_BUTTON_RULES], 1);
		fn_set_ui_object_drawable[pause_button[PAUSE_BUTTON_RETIRE]->type](pause_button[PAUSE_BUTTON_RETIRE], 1);
		fn_set_ui_object_drawable[pause_button[PAUSE_BUTTON_RESTART]->type](pause_button[PAUSE_BUTTON_RESTART], 1);
		if (pause_restart_disabled())
			fn_set_ui_object_drawable[pause_button[PAUSE_BUTTON_RESTART]->type](pause_button[PAUSE_BUTTON_RESTART], 0);
	}
}

// FUNCTION: 0x4bd1d0
void store_pause_button_positions(void)
{
	int i;

	for (i = 1; i < NUM_PAUSE_BUTTONS; i++)
	{
		pause_button_position[i].x = fn_get_ui_object_virtual_x[pause_button[i]->type](pause_button[i]);
		pause_button_position[i].y = fn_get_ui_object_virtual_y[pause_button[i]->type](pause_button[i]);
	}
}

// FUNCTION: 0x4bd220
void set_pause_button_positions(void)
{
	int i;

	for (i = 1; i < NUM_PAUSE_BUTTONS; i++)
	{
		fn_set_ui_object_virtual_x[pause_button[i]->type](pause_button[i], pause_button_position[i].x);
		fn_set_ui_object_virtual_y[pause_button[i]->type](pause_button[i], pause_button_position[i].y);
	}
	if (pause_restart_disabled())
	{
		float y;

		fn_set_ui_object_drawable[pause_button[PAUSE_BUTTON_RESTART]->type](pause_button[PAUSE_BUTTON_RESTART], 0);
		y = fn_get_ui_object_virtual_y[pause_button[PAUSE_BUTTON_RESTART]->type](pause_button[PAUSE_BUTTON_RESTART]);
		for (i = PAUSE_BUTTON_RESTART + 1; i < NUM_PAUSE_BUTTONS; i++)
		{
			float next_y = fn_get_ui_object_virtual_y[pause_button[i]->type](pause_button[i]);

			fn_set_ui_object_virtual_y[pause_button[i]->type](pause_button[i], y);
			y = next_y;
		}
	}
	if (get_gameflow_gameflow_type() == 6)
	{
		float y = fn_get_ui_object_virtual_y[pause_button[PAUSE_BUTTON_RULES]->type](pause_button[PAUSE_BUTTON_RULES]);

		for (i = PAUSE_BUTTON_RULES + 1; i < NUM_PAUSE_BUTTONS; i++)
		{
			float next_y = fn_get_ui_object_virtual_y[pause_button[i]->type](pause_button[i]);

			fn_set_ui_object_virtual_y[pause_button[i]->type](pause_button[i], y);
			y = next_y;
		}
	}
}

// FUNCTION: 0x4bd330
int pause_restart_disabled(void)
{
	int race_type = get_gameflow_gameflow_type();
	int ford_type = get_gameflow_ford_racing_type();
	int disabled = 0;

	if (race_type == 2 && ford_type == 1)
		disabled = 1;
	if (get_network_race_session())
		disabled = 1;
	return disabled;
}

// FUNCTION: 0x4bd360
void pause_back_function(void)
{
}

// FUNCTION: 0x4bd370
void set_pause_background_size(void)
{
	int first = -1;
	int last = 1;
	float top;
	float height;
	float bottom;
	int i;

	for (i = 1; i < NUM_PAUSE_BUTTONS; i++)
	{
		if (fn_get_ui_object_drawable[pause_button[i]->type](pause_button[i]))
		{
			if (first == -1)
				first = i;
			last = i;
		}
	}
	top = fn_get_ui_object_virtual_y[pause_button[first]->type](pause_button[first]) -
		DARK_BACKGROUND_BORDER / get_screen_height(main_screen);
	bottom = fn_get_ui_object_virtual_y[pause_button[last]->type](pause_button[last]) +
		fn_get_ui_object_virtual_y_size[pause_button[last]->type](pause_button[last]);
	height = bottom - top + DARK_BACKGROUND_BORDER / get_screen_height(main_screen);
	fn_set_ui_object_virtual_y[pause_dark_background->type](pause_dark_background, top);
	fn_set_ui_object_virtual_y_size[pause_dark_background->type](pause_dark_background, height);
}
