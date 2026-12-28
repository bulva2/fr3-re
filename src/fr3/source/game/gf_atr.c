/* \fr3\source\game\gf_atr.c: attract mode, the demo race that starts when nobody touches the controls in the front end.
   Names are ours, after FR2's gf_atr.c where something similar exists. */

#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <ev_push.h>
#include <game.h>
#include <gameflow.h>
#include <gametype.h>
#include <inputsys.h>
#include <mus.h>
#include <safestr.h>
#include <snd_init.h>
#include <soundtrk.h>
#include <string.h>
#include <ui_inter.h>
#include <ui_msgbx.h>

#define ATTRACT_MODE_TIME 120.0f
#define ATTRACT_MODE_IDLE_TIME 60.0f
#define NUMBER_OF_ATTRACT_MODE_SCRIPTS 7

/* the part of the game's state that the attract race replaces, 0x48 bytes */
typedef struct
{
	int data_00[5];
	int data_14;
	int data_18;
	int data_1c;
	int data_20;
	int data_24;
	int data_28;
	int data_2c[3];
	int data_38;
	int data_3c;
	int data_40;
	int data_44;
} GAME_SETUP;

extern float get_input_system_idle_time(void);
extern void deactivate_global_input_event(int player_index, int event_type);
extern int get_current_driver_profile_index(void);
extern void set_current_driver_profile_index(int index);
extern void unload_frontend_sounds(void);
extern void load_frontend_sounds(void);
extern void notify_gameplay_entity_to_end_race(void);
extern void set_session_directors_tv_mode(ENTITY *session, int a, int b);
extern int get_ui_error_screen_drawable(void);
extern void hide_ui_error_screen(void);
extern void set_texture_graphic_current_usage(int x);
extern void pre_iterate_physics(void);
extern void reset_race_setup(void);
extern void load_race_setup_script(GAME_SETUP *setup, char *script, int x);
extern void set_gameflow_elements_from_race_setup(GAME_SETUP *setup);
extern void reset_gameloop(void);
extern void update_gameflow_current_stage(int stage, int ui_module, int ui_module_move_type);
extern int get_gameflow_race_setup(void);
extern GAME_SETUP *get_gameflow_next_race_setup(void);
extern void reset_gameflow_race_setups(void);
extern void initialise_next_race_setup(void);
extern void initialise_race_components(int x);
extern void deinitialise_race_components(int x);
extern void deinitialise_game_events(void);
extern void set_gameflow_new_render_set_type(int x);
extern void set_gameflow_gameflow_type(int x);
extern void set_gameflow_current_ui_module(int x);

int attract_mode_runs = 0;
char *attract_mode_script_names[NUMBER_OF_ATTRACT_MODE_SCRIPTS + 1] =
{
	"INVALID",
	"AM_1",
	"AM_2",
	"AM_3",
	"AM_4",
	"AM_5",
	"AM_6",
	"AM_7"
};
int attract_saved_gameflow_type = 0;

int attract_mode_return_state;
float attract_mode_time_remaining;
int attract_mode_race_running;
int attract_mode_driver_profile_index;
int attract_mode_script_index;
GAME_SETUP attract_saved_setup;

void start_attract_mode(int race_state);
char *get_next_attract_mode_script(void);
void abort_attract_mode(void);

extern float frame_time;	/* frametime.h: including it moves this file's BSS */

// FUNCTION: 0x499ef0
void initialise_attract_mode(void)
{
	attract_mode_race_running = 0;
	attract_mode_script_index = 0;
	attract_mode_driver_profile_index = -1;
	attract_mode_time_remaining = 0;
	reset_input_system_idle_time();
}

// FUNCTION: 0x499f40
void update_attract_mode(int stage)
{
	if (stage == 0x35 || stage == 0x36 || get_ui_error_screen_drawable() || is_a_popup_active() || stage != 0x3e)
		reset_input_system_idle_time();
	else
	{
		int state = get_gameflow_race_state();

		if (!attract_mode_race_running && state == 4)
		{
			if (get_input_system_idle_time() >= ATTRACT_MODE_IDLE_TIME)
			{
				switch (state)
				{
					case 3:
						attract_mode_return_state = 0x13;
						update_gameflow_current_stage(0x18, 0x13, 2);
						abort_attract_mode();
						return;
					case 4:
						get_gameflow_race_setup();
						reset_race_setup();
						attract_mode_return_state = stage;
						break;
					case 1:
					case 2:
					case 5:
					case 6:
						return;
					default:
#line 258 "\fr3\source\game\gf_atr.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("Demo is timing in for race state %s, which is unhandled", race_state_type_names[state]);
						break;
				}
				attract_mode_driver_profile_index = get_current_driver_profile_index();
				set_current_driver_profile_index(0);
				attract_mode_race_running = 1;
				start_attract_mode(stage);
				pop_to_stop_events();
				activate_attract_mode_exit_event();
				start_ingame_music();
				attract_mode_time_remaining = ATTRACT_MODE_TIME;
			}
		}
		else if (attract_mode_race_running)
		{
			attract_mode_time_remaining -= frame_time;
			attract_mode_time_remaining = attract_mode_time_remaining > 0.0f ? attract_mode_time_remaining : 0.0f;
			if (attract_mode_time_remaining == 0.0f)
			{
				deactivate_global_input_event(0, 1);
				exit_attract_mode(0);
			}
		}
	}
}

// FUNCTION: 0x49a0f0
void start_attract_mode(int race_state)
{
	GAME_SETUP *setup;
	char script[64];
	ENTITY *session;
	ENTITY *director;

	attract_mode_runs++;
	stop_ui_module(race_state);
	unload_frontend_sounds();
	start_ui_module(UI_MODULE_LOADING_ATTRACT_MODE, 0);
	if (is_a_popup_active())
		deactivate_a_popup_box();
	setup = get_gameflow_next_race_setup();
	memcpy(&attract_saved_setup, setup, sizeof(GAME_SETUP));
	attract_saved_gameflow_type = get_gameflow_gameflow_type();
	set_gameflow_gameflow_type(1);
	setup->data_14 = 0;
	setup->data_18 = 0;
	setup->data_1c = 0;
	setup->data_24 = 0;
	setup->data_28 = 0;
	setup->data_3c = 0;
	setup->data_38 = 0;
	setup->data_40 = 0;
	setup->data_44 = 0;
	reset_gameflow_race_setups();
	safe_sprintf(script, sizeof(script), "gameplay\\%s", get_next_attract_mode_script());
	load_race_setup_script(setup, script, 0);
	set_texture_graphic_current_usage(0x20);
	set_volume_balancing_mode(1);
	initialise_next_race_setup();
	initialise_race_components(0);
	session = get_session_entity();
	set_session_directors_tv_mode(session, 1, 0);
	director = fn_get_entity_first_child[session->type][LIST_TYPE_DIRECTOR](session, LIST_TYPE_DIRECTOR);
	unlink_entity_children(director, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
	insert_entity_into_parents_child_list(fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR),
		LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT, director, 0);
	((DIRECTOR_ENTITY *)director->data)->tv_choose_subject = 1;
	pre_iterate_physics();
	set_gameflow_new_render_set_type(4);
	stop_ui_module(UI_MODULE_LOADING_ATTRACT_MODE);
	reset_gameloop();
}

// FUNCTION: 0x49a2a0
void exit_attract_mode(EVENT *ev)
{
	GAME_SETUP *setup;

	start_ui_module(UI_MODULE_LOADING_RACE, 0);
	notify_gameplay_entity_to_end_race();
	reset_gameflow_race_setups();
	deinitialise_race_components(0);
	set_texture_graphic_current_usage(1);
	set_gameflow_new_render_set_type(8);
	set_current_driver_profile_index(attract_mode_driver_profile_index);
	stop_music_track();
	reset_input_system_idle_time();
	setup = get_gameflow_next_race_setup();
	memcpy(setup, &attract_saved_setup, sizeof(GAME_SETUP));
	memset(&attract_saved_setup, 0, sizeof(GAME_SETUP));
	set_gameflow_gameflow_type(attract_saved_gameflow_type);
	set_gameflow_elements_from_race_setup(setup);
	if (!attract_mode_return_state)
	{
		set_gameflow_current_ui_module(0x3e);
		attract_mode_return_state = 0x3e;
	}
	if (get_ui_error_screen_drawable())
	{
		reset_gameflow_race_setups();
		set_gameflow_current_ui_module(0x3e);
		attract_mode_return_state = 0x3e;
		hide_ui_error_screen();
	}
	update_gameflow_current_stage(0x18, attract_mode_return_state, 2);
	set_volume_balancing_mode(3);
	load_frontend_sounds();
	attract_mode_race_running = 0;
	stop_ui_module(UI_MODULE_LOADING_RACE);
	start_frontend_music();
}

// FUNCTION: 0x49a3c0
char *get_next_attract_mode_script(void)
{
	char *name;

	attract_mode_script_index++;
	if (attract_mode_script_index >= NUMBER_OF_ATTRACT_MODE_SCRIPTS + 1)
		attract_mode_script_index = 1;
	name = attract_mode_script_names[attract_mode_script_index];
	return name;
}

// FUNCTION: 0x49a3f0
void abort_attract_mode(void)
{
	start_ui_module(UI_MODULE_LOADING_RACE, 0);
	reset_gameflow_race_setups();
	deinitialise_race_components(0);
	deinitialise_game_events();
	set_texture_graphic_current_usage(1);
	stop_ui_module(UI_MODULE_LOADING_RACE);
}

// FUNCTION: 0x49a430
int get_attract_mode_running(void)
{
	return attract_mode_race_running;
}
