/* \fr3\source\game\gf_extrn.c: starting, pausing and ending a race, called from outside the game flow.
   Names from FR2's gf_extrn.c where it has the function. */

#include <as_spch.h>
#include <db_game.h>
#include <debug.h>
#include <director.h>
#include <ent_data.h>
#include <entity.h>
#include <ev_push.h>
#include <gameflow.h>
#include <game.h>
#include <gametype.h>
#include <gf_extrn.h>
#include <linklist.h>
#include <snd_init.h>
#include <soundgrp.h>
#include <soundsys.h>
#include <soundtrk.h>
#include <speech.h>
#include <ui_inter.h>
#include <ui_init.h>

#define MAX_DRIVERS_IN_RACE 6
#define END_OF_INTRO_TIME 2.25

#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* the game flow's state, 0xca4 bytes (object 264, not decompiled yet) */
typedef struct
{
	char unknown[0xc10];
	int race_state;
} GAMEFLOW;

/* the race being set up */
typedef struct
{
	char track_name[0x10];
	int laps;
	char unknown_14[0xc];
	int number_of_players;
} RACE_SETUP;

extern GAMEFLOW *gameflow;

extern void create_world_entity(void);
extern void destroy_world_entity(void);
extern void check_no_entities_in_use(void);
extern void create_update_entities(void);
extern void initialise_gameflow(void);
extern void deinitialise_gameflow(void);
extern void initialise_game_data(void);
extern void deinitialise_game_data(void);
extern void deinitialise_race_components(int x);
extern void set_gameflow_new_render_set_type(int x);
extern void set_gameflow_gameflow_type(int x);
extern void reset_gameloop(void);
extern void set_exit_race_outro_event(void);
extern int get_gameflow_number_of_players(void);
extern int get_gameflow_ford_racing_type(void);
extern RACE_SETUP *get_gameflow_next_race_setup(void);
extern LINKED_LIST_ELEMENT *get_gameflow_current_mode_element(void);
extern void set_disable_all_physics_flag(int a);
extern void set_session_directors_tv_mode(ENTITY *session, int a, int b);
extern void start_outro_camera_sequences(ENTITY *session);
extern void release_session_cars_waiting_to_start(void);
extern void set_show_static_wheels_flag(int a);
extern void disable_network_car(ENTITY *car);
extern void enable_network_car(ENTITY *car);
extern void toggle_network_race_paused(void);
extern void set_race_setup_track_name(RACE_SETUP *setup, char *track_name);
extern void set_race_setup_gameplay_type(RACE_SETUP *setup, int game_type);
extern void set_race_setup_number_of_laps(RACE_SETUP *setup, int laps);
extern void add_race_setup_participant(RACE_SETUP *setup, char *car_name, int a, int b, int c);
extern void add_race_setup_opponents(RACE_SETUP *setup, int ai_drivers, int a);
extern void give_cars_to_players(void);
extern int get_replay_state(void);
extern void set_time_acceleration(float time_accel);
extern int pause_music_track(void);
extern int resume_music_track(void);
extern void set_linked_list_system_allowed_to_traverse_flag(int flag);
extern void update_gameflow_current_stage(int stage, int ui_module, int ui_module_move_type);
extern int get_current_driver_profile_index(void);
extern void set_current_driver_profile_index(int index);

void start_race_outro(void);

// FUNCTION: 0x49eda0
void initialise_game_components(void)
{
	create_world_entity();
	create_update_entities();
	initialise_gameflow();
	initialise_game_data();
}

// FUNCTION: 0x49edc0
void deinitialise_game_components(void)
{
	if (gameflow->race_state != 4)
		deinitialise_race_components(0);
	deinitialise_gameflow();
	deinitialise_game_data();
	destroy_world_entity();
	check_no_entities_in_use();
}

// FUNCTION: 0x49ee00
void start_race_intro(void)
{
	ENTITY *session = get_session_entity();

	if (get_gameflow_number_of_players() > 0)
	{
		if (get_replay_state() == 1)
		{
			set_gameflow_race_state(6);
			((SESSION_ENTITY *)session->data)->race_started = 0;
			set_session_directors_tv_mode(session, 1, 0);
			set_active_director(session, 0, 0);
		}
		else
		{
			start_intro_camera_sequences(session);
			set_gameflow_race_state(6);
			((SESSION_ENTITY *)session->data)->race_started = 0;
			play_application_speech_current_gamemode_intro();
		}
		set_disable_all_physics_flag(1);
	}
	else
	{
		set_gameflow_race_state(3);
		set_disable_all_physics_flag(1);
	}
}

// FUNCTION: 0x49eea0
void end_race_intro(void)
{
	ENTITY *session = get_session_entity();

	stop_camera_sequences(session);
	((SESSION_ENTITY *)session->data)->race_timer = 2.25f;
	((SESSION_ENTITY *)session->data)->data_60_1 = 0;
	((SESSION_ENTITY *)session->data)->data_70 = 0;
	if (get_speech_playing())
		stop_speech();
}

// FUNCTION: 0x49eee0
void start_race_outro(void)
{
	update_gameflow_current_stage(0x10, eUI_MODULE_INVALID, 2);
	set_gameflow_race_state(1);
	set_volume_balancing_mode(3);
	start_frontend_music();
}

// FUNCTION: 0x49ef10
void end_race_outro_and_events(void)
{
	pop_events(set_exit_race_outro_event);
}

// FUNCTION: 0x49ef20
void exit_race_outro_callback(EVENT *ev)
{
	end_race_outro_and_events();
}

// FUNCTION: 0x49ef30
void gameflow_pause_race_with_ev(EVENT *ev)
{
	int player_index = ev->player_index;

	if (get_gameflow_gameflow_type() == 6)
		gameflow_pause_network_race(1);
	else
		gameflow_pause_race(player_index);
}

// FUNCTION: 0x49ef60
void gameflow_pause_race(int player_index)
{
	ENTITY *session = get_session_entity();
	int paused = ((SESSION_ENTITY *)session->data)->ingame_paused_flag;
	int loop;
	int number_of_players;

	if (paused)
		return;
	set_time_acceleration(0.0f);
	set_gameflow_new_render_set_type(2);
	if (player_index == 0)
		update_gameflow_current_stage(0x18, UI_MODULE_PAUSE_OPTIONS_PLAYER_1, 2);
	else if (player_index == 1)
		update_gameflow_current_stage(0x18, UI_MODULE_PAUSE_OPTIONS_PLAYER_2, 2);
	else
	{
#line 267 "\fr3\source\game\gf_extrn.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("unhandled player index for pause_race %d", player_index);
	}
	set_show_static_wheels_flag(1);
	pause_music_track();
	pause_all_sound_groups();
	update_sound_system();
	set_linked_list_system_allowed_to_traverse_flag(1);
	number_of_players = get_gameflow_number_of_players();
	for (loop = 0; loop < number_of_players; loop++)
		set_controller_vibration(loop, 0);
	((SESSION_ENTITY *)session->data)->ingame_paused_flag = 1;
}

// FUNCTION: 0x49f030
void gameflow_unpause_race_for_exit(void)
{
	ENTITY *session = get_session_entity();
	int paused = ((SESSION_ENTITY *)session->data)->ingame_paused_flag;
	int loop;
	int number_of_players;

	if (!paused)
		return;
	if (get_gameflow_gameflow_type() == 6)
		gameflow_unpause_network_race();
	else
		gameflow_unpause_local_race();
	number_of_players = get_gameflow_number_of_players();
	for (loop = 0; loop < number_of_players; loop++)
		set_controller_vibration(loop, 1);
}

// FUNCTION: 0x49f080
void gameflow_unpause_race(void)
{
	ENTITY *session = get_session_entity();
	int paused = ((SESSION_ENTITY *)session->data)->ingame_paused_flag;

	if (!paused)
		return;
	if (get_gameflow_gameflow_type() == 6)
		gameflow_unpause_network_race();
	else
		gameflow_unpause_local_race();
}

// FUNCTION: 0x49f0b0
void gameflow_unpause_local_race(void)
{
	ENTITY *session = get_session_entity();

	((SESSION_ENTITY *)session->data)->ingame_paused_flag = 0;
	set_gameflow_new_render_set_type(6);
	set_time_acceleration(1.0f);
	update_gameflow_current_stage(0xf, eUI_MODULE_INVALID, 2);
	set_show_static_wheels_flag(0);
	set_linked_list_system_allowed_to_traverse_flag(0);
	resume_music_track();
	resume_all_sound_groups();
}

// FUNCTION: 0x49f110
void gameflow_restart_race(void)
{
	if (get_gameflow_gameflow_type() == 2 && get_gameflow_ford_racing_type() == 3)
		get_gameflow_gameplay_type();
	pop_to_stop_events();
	update_gameflow_current_stage(0x14, eUI_MODULE_INVALID, 2);
}

// FUNCTION: 0x49f150
void gameflow_end_race(void)
{
	ENTITY *session = get_session_entity();
	ENTITY *director;
	int player_index;

	if (get_gameflow_race_state() == 6)
	{
		if (((SESSION_ENTITY *)session->data)->race_timer >= END_OF_INTRO_TIME)
			end_race_intro();
		release_session_cars_waiting_to_start();
	}
	if (get_attract_mode_running())
	{
		exit_attract_mode(NULL);
		return;
	}
	director = fn_get_entity_first_child[session->type][LIST_TYPE_DIRECTOR](session, LIST_TYPE_DIRECTOR);
	player_index = ((DIRECTOR_ENTITY *)director->data)->player_index;
	start_outro_camera_sequences(session);
	set_active_director(session, player_index, 0);
	set_session_directors_tv_mode(session, 1, 0);
	give_cars_to_players();
	start_race_outro();
}

// FUNCTION: 0x49f1f0
void gameflow_pause_network_race(int local)
{
	ENTITY *session = get_session_entity();
	ENTITY *car;

	for (car = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR);
		car; car = fn_get_entity_child_succ[car->type][LIST_TYPE_SESSION_CAR](car, LIST_TYPE_SESSION_CAR))
	{
		ENTITY *driver = fn_get_entity_parent[car->type][LIST_TYPE_CAR](car, LIST_TYPE_CAR);
		int player_index = ((DRIVER_ENTITY *)driver->data)->player_index;

		if (player_index == 0)
			break;
	}
	if (car)
	{
		int paused = ((SESSION_ENTITY *)session->data)->ingame_paused_flag;

		if (!paused)
		{
			disable_network_car(car);
			toggle_network_race_paused();
			update_gameflow_current_stage(0x18, UI_MODULE_PAUSE_OPTIONS_PLAYER_1, 2);
			if (local)
				set_gameflow_new_render_set_type(3);
			else
				set_gameflow_new_render_set_type(2);
			pause_music_track();
			pause_all_sound_groups();
			update_sound_system();
			set_linked_list_system_allowed_to_traverse_flag(1);
			set_controller_vibration(0, 0);
			((SESSION_ENTITY *)session->data)->ingame_paused_flag = 1;
		}
	}
}

// FUNCTION: 0x49f2e0
void gameflow_unpause_network_race(void)
{
	ENTITY *session = get_session_entity();
	ENTITY *car;

	for (car = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR);
		car; car = fn_get_entity_child_succ[car->type][LIST_TYPE_SESSION_CAR](car, LIST_TYPE_SESSION_CAR))
	{
		ENTITY *driver = fn_get_entity_parent[car->type][LIST_TYPE_CAR](car, LIST_TYPE_CAR);
		int player_index = ((DRIVER_ENTITY *)driver->data)->player_index;

		if (player_index == 0)
			break;
	}
	if (!car)
		return;
	((SESSION_ENTITY *)session->data)->ingame_paused_flag = 0;
	set_controller_vibration(0, 1);
	set_linked_list_system_allowed_to_traverse_flag(0);
	resume_music_track();
	resume_all_sound_groups();
	set_gameflow_new_render_set_type(6);
	update_gameflow_current_stage(0xf, eUI_MODULE_INVALID, 2);
	enable_network_car(car);
	toggle_network_race_paused();
}

// FUNCTION: 0x49f3b0
int get_max_ai_drivers_for_race(void)
{
	return MAX_DRIVERS_IN_RACE - get_gameflow_next_race_setup()->number_of_players;
}

// FUNCTION: 0x49f3d0
void get_min_max_ai_drivers_for_race(int *minimum, int *maximum)
{
	int max_ai_drivers = get_max_ai_drivers_for_race();
	int max_cars;
	int min_cars;
	DATABASE_GAMEPLAY *gameplay = (DATABASE_GAMEPLAY *)(get_gameflow_current_mode_element() + 1);
	int number_of_players;

	min_cars = gameplay->min_cars;
	max_cars = gameplay->max_cars;
	number_of_players = get_gameflow_gameflow_type() == 3 ? 2 : 1;
	*minimum = min_cars - number_of_players;
	*maximum = MIN(max_ai_drivers, max_cars - number_of_players);
}

// FUNCTION: 0x49f420
void clamp_race_options(int *ai_drivers, int *laps, int game_type)
{
	int maximum;
	int max_cars;
	int minimum;
	int min_cars;
	int max_ai_drivers;
	DATABASE_GAMEPLAY *gameplay = get_database_gameplay_data(game_type_names[game_type]);
	int number_of_players;

	max_ai_drivers = get_max_ai_drivers_for_race();
	min_cars = gameplay->min_cars;
	max_cars = gameplay->max_cars;
	number_of_players = get_gameflow_gameflow_type() == 3 ? 2 : 1;
	minimum = min_cars - number_of_players;
	maximum = max_cars - number_of_players;
	maximum = MIN(max_ai_drivers, maximum);
	*ai_drivers = CLAMP(*ai_drivers, minimum, maximum);
	*laps = CLAMP(*laps, 1, gameplay->max_laps);
}

// FUNCTION: 0x49f4c0
void start_quick_race(char *track_name, char *car_name, int game_type)
{
	RACE_SETUP *setup = get_gameflow_next_race_setup();
	int laps = 3;
	int ai_drivers = 5;

	clamp_race_options(&ai_drivers, &laps, game_type);
	set_race_setup_track_name(setup, track_name);
	set_race_setup_gameplay_type(setup, game_type);
	set_race_setup_number_of_laps(setup, laps);
	add_race_setup_participant(setup, car_name, 5, 0, 0);
	add_race_setup_opponents(setup, ai_drivers, 1);
	if (get_current_driver_profile_index() == -1)
		set_current_driver_profile_index(0);
	update_gameflow_current_stage(0xd, eUI_MODULE_INVALID, 2);
	pop_events(ui_events);
	set_gameflow_gameflow_type(1);
	reset_gameloop();
}

// FUNCTION: 0x49f580
void gameflow_start_network_race(void)
{
	update_gameflow_current_stage(0xd, eUI_MODULE_INVALID, 2);
	reset_gameloop();
}

// FUNCTION: 0x49f5a0
void gameflow_abort_network_race(void)
{
	update_gameflow_current_stage(7, eUI_MODULE_INVALID, 2);
}
