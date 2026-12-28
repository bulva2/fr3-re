/* \fr3\source\game\gf_main.c: setting up and clearing away a race, the game flow's state and its setters.
   File and function names from FR2's gf_main.c (the exe has no string with this file's name). */

#include <string.h>

#include <backrend.h>
#include <entity.h>
#include <ev_push.h>
#include <ev_stack.h>
#include <efftex.h>
#include <game.h>
#include <gameflow.h>
#include <gamepool.h>
#include <gametype.h>
#include <safemem.h>
#include <safestr.h>
#include <sndbank.h>
#include <soundeff.h>
#include <tracklin.h>

#define MAX_PREVIOUS_UI_MODULES 20
#define SESSION_CLEAR_SIZE 0x4c

#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

/* what a participant drives; the known members */
typedef struct
{
	char unknown_0[0x5c];
	char name[0x20];
} CAR_BODY;

typedef struct
{
	char unknown_0[0x154];
	int car_group;
	char unknown_158[0x3c];
	CAR_BODY *body;
} PARTICIPANT_CAR;

typedef struct RACE_PARTICIPANT_STRUCT
{
	char unknown_0[0x64];
	PARTICIPANT_CAR *car;
	struct RACE_PARTICIPANT_STRUCT *next;
} RACE_PARTICIPANT;

/* the race being set up */
typedef struct
{
	char track_name[0x10];
	int laps;
	char unknown_14[0xc];
	int number_of_players;
	char unknown_24[4];
	int number_of_cars;
	char unknown_2c[4];
	int gameplay_type;
	char unknown_34[0x10];
	RACE_PARTICIPANT *participants;
} RACE_SETUP;

/* the game flow's state, 0xca4 bytes */
typedef struct
{
	RACE_SETUP race_setup;
	RACE_SETUP next_race_setup;
	char unknown_90[0x328];
	char body_models[0x7d8];
	int gameflow_type;
	int previous_gameflow_type;
	int ford_racing_type;
	int data_b9c;
	int current_stage;
	char unknown_ba4[4];
	int current_ui_module;
	int previous_ui_modules[MAX_PREVIOUS_UI_MODULES];
	int number_of_previous_ui_modules;
	int new_render_set_type;
	int render_set_type;
	char unknown_c08[8];
	int race_state;
	char unknown_c14[0x24];
	int events;
	char unknown_c3c[0x68];
} GAMEFLOW;

typedef struct
{
	char unknown_0[0x48];
	float data_48;
	char unknown_4c[0x48];
	int data_94;
} TRACK_DATA;

extern GAMEFLOW *gameflow;

extern TRACK_DATA *do_not_use_externd_ai_track;

extern RACE_SETUP *get_gameflow_race_setup(void);
extern RACE_SETUP *get_gameflow_next_race_setup(void);
extern void copy_gameflow_next_race_setup(void);
extern void reset_gameflow_race_setups(void);
extern int get_gameflow_number_of_players(void);
extern int get_gameflow_number_of_cars(void);
extern int get_gameflow_number_of_previous_ui_modules(void);
extern void *get_gameflow_race_results_ptr(void);
extern int get_gameflow_current_ui_module_type(void);
extern void initialise_quick_race(int *p);
extern void deinitialise_quick_race(int *p);
extern void advance_quick_race(int *p);
extern char *get_quick_race_name(int *p);
extern void set_gameloop_iteration_scale(int x);
extern void model_events(void);
extern void deinitialise_time_acceleration_system(void);
extern void add_race_setup_trigger(RACE_SETUP *setup, int x, float y, int z, int w);
extern void create_race_entities(RACE_SETUP *setup);
extern void position_race_setup_participants(RACE_SETUP *setup);
extern void load_race_setup_script(RACE_SETUP *setup, char *filename, int x);
extern void set_gameflow_elements_from_race_setup(RACE_SETUP *setup);
extern void set_race_setup_participant_liveries(RACE_SETUP *setup);
extern void destroy_race_entities(void);
extern void reset_replay(void);
extern ENTITY *create_session_entity(void);
extern void destroy_session_entity(void);
extern void initialise_session_data(ENTITY *session_en, int number_of_players, int car_group);
extern void initialise_director_dependant_session_data(ENTITY *session_en);
extern void set_session_speed_limit(ENTITY *session, float value);
extern void create_session_directors(ENTITY *session);
extern void initialise_session_directors(ENTITY *session);
extern ENTITY *create_track_entity(void);
extern void destroy_track_entity(void);
extern void create_gameplay_entity(void);
extern void destroy_gameplay_entity(void);
extern void initialise_gameplay_system(int game_type);
extern void deinitialise_gameplay_system(void);
extern void initialise_obstacle_entities(void);
extern void reset_obstacle_entities(void);
extern void destroy_director_entities(void);
extern int report_entities_in_use(void);
extern void initialise_object_fader_system(void);
extern void deinitialise_object_fader_system(void);
extern void set_initial_time_acceleration(float initial_time_acceleration);
extern void initialise_physics_cubes(void);
extern void free_physics_cubes(void);
extern void load_ingame_sounds(void);
extern void unload_ingame_sounds(void);
extern SOUND_BANK *get_misc_sound_bank(void);
extern void load_any_sound(int type, SOUND_BANK bank, int number_of_sounds);
extern void attach_first_trigger_to_cars(void);
extern void build_application_dynamic_object_lists(void);
extern void clear_highscore_flags(void);
extern void reset_vibrations(void);
extern void set_local_network_race_machine_state(int state);
extern void add_body_model(void *list, char *filename, char *name);
extern void load_body_models(void *list);
extern void unload_body_models(void *list);
extern void initialise_track_surface_database(void);
extern void deinitialise_track_surface_database(void);
extern void initialise_body_database_sub_object_ids(int database_id);
extern void walk_body_database(void);
extern void initialise_material_database_sub_object_ids(int database_id);
extern void walk_material_database(void);
extern int get_track_database_id(void);
extern void load_track(char *track_name, int single_player);
extern void initialise_track_sector_textures(void);
extern void unload_current_track(void);
extern void preload_track_texture_lists(void);
extern void validate_3d_ground_elevation_cache_system(void);
extern void reset_particle_system(void);
extern void set_particle_density(float value);
extern void reset_network_race(void);
extern int get_network_connection_type(void);
extern void set_show_static_wheels_flag(int x);
extern void calculate_player_cars_average_performance(void);
extern void set_disable_all_physics_flag(int x);
extern void initialise_ground_surface_types(void);
extern void deinitialise_application_misc_objects(void);
extern void initialise_application_tyremarks(void);
extern void load_ai_track(char *track_name);
extern void unload_ai_track(void);
extern void initialise_hud(void);
extern void reset_hud(void);
extern void deinitialise_hud(void);

void create_session_sound_effect_entities(ENTITY *session);
void initialise_3d_object_data(RACE_PARTICIPANT *participant);
void deinitialise_3d_object_data(void);
void application_load_track(void);
void application_unload_track(void);
void set_gameflow_current_stage(int stage);
void set_gameflow_previous_gameflow_type(int gameflow_type);

// FUNCTION: 0x49f5c0
void initialise_next_race_setup(void)
{
	RACE_SETUP *setup = get_gameflow_next_race_setup();
	char filename[32];

	add_race_setup_trigger(setup, 4, 1.0f, 0, 0);
	switch (setup->gameplay_type)
	{
		case 9:
			safe_sprintf(filename, sizeof(filename), "GATE\\MAIN\\%s", setup->track_name);
			load_race_setup_script(setup, filename, 0);
			break;
		case 10:
			safe_sprintf(filename, sizeof(filename), "BONUS\\%s", setup->track_name);
			load_race_setup_script(setup, filename, 0);
			break;
	}
	set_race_setup_participant_liveries(setup);
	copy_gameflow_next_race_setup();
	set_gameflow_race_state(4);
}

// FUNCTION: 0x49f640
void initialise_race_components(int restart)
{
	RACE_SETUP *setup = get_gameflow_race_setup();
	int number_of_players;
	int number_of_cars;
	int gameplay_type;
	ENTITY *session;
	SOUND_BANK *bank;
	int number_of_sounds;

	set_gameflow_elements_from_race_setup(setup);
	set_gameflow_race_state(2);
	number_of_cars = get_gameflow_number_of_cars();
	number_of_players = get_gameflow_number_of_players();
	gameplay_type = get_gameflow_gameplay_type();
	reset_replay();
	session = create_session_entity();
	initialise_session_data(session, number_of_players, setup->participants->car->car_group);
	create_track_entity();
	if (!restart)
	{
		application_load_track();
		initialise_ground_surface_types();
	}
	else
		initialise_track_sector_textures();
	initialise_application_tyremarks();
	register_particle_flare_and_skid_textures();
	if (!restart)
		position_race_setup_participants(setup);
	create_session_directors(session);
	initialise_director_dependant_session_data(session);
	if (!restart)
		initialise_3d_object_data(setup->participants);
	load_ingame_sounds();
	create_race_entities(setup);
	create_session_sound_effect_entities(session);
	set_initial_time_acceleration(1.0f);
	initialise_session_directors(session);
	initialise_physics_cubes();
	initialise_obstacle_entities();
	if (restart)
		reset_hud();
	else
		initialise_hud();
	create_gameplay_entity();
	initialise_gameplay_system(gameplay_type);
	calculate_player_cars_average_performance();
	initialise_object_fader_system();
	bank = get_misc_sound_bank();
	number_of_sounds = CLAMP(number_of_cars, 1, 3);
	load_any_sound(1, *bank, 1);
	load_any_sound(2, *bank, 1);
	load_any_sound(3, *bank, 1);
	load_any_sound(4, *bank, 1);
	load_any_sound(5, *bank, 1);
	if (setup->gameplay_type == 2 || setup->gameplay_type == 7)
		load_any_sound(6, *bank, number_of_sounds);
	load_any_sound(7, *bank, number_of_sounds);
	load_any_sound(8, *bank, number_of_sounds);
	load_any_sound(9, *bank, 1);
	load_any_sound(10, *bank, 1);
	load_any_sound(11, *bank, 1);
	load_any_sound(12, *bank, number_of_sounds);
	load_any_sound(13, *bank, number_of_sounds);
	load_any_sound(14, *bank, number_of_sounds);
	load_any_sound(15, *bank, number_of_sounds);
	load_any_sound(16, *bank, number_of_sounds);
	load_any_sound(17, *bank, number_of_sounds);
	attach_first_trigger_to_cars();
	reset_particle_system();
	if (number_of_players == 2)
		set_particle_density(0.5f);
	else
		set_particle_density(1.0f);
	build_application_dynamic_object_lists();
	set_show_static_wheels_flag(0);
	set_session_speed_limit(session, 200.0f);
	set_disable_all_physics_flag(0);
	memset(get_gameflow_race_results_ptr(), 0, SESSION_CLEAR_SIZE);
	preload_track_texture_lists();
	clear_highscore_flags();
}

// FUNCTION: 0x49f910
void gf_main_stub_49f910(void)
{
}

// FUNCTION: 0x49f920
void deinitialise_race_components(int restart)
{
	set_gameloop_iteration_scale(1);
	if (get_network_connection_type())
		set_local_network_race_machine_state(5);
	reset_network_race();
	deinitialise_application_misc_objects();
	if (restart)
		reset_obstacle_entities();
	deinitialise_object_fader_system();
	if (!restart)
		deinitialise_hud();
	deinitialise_gameplay_system();
	destroy_gameplay_entity();
	free_physics_cubes();
	reset_vibrations();
	destroy_race_entities();
	destroy_director_entities();
	if (!restart)
		application_unload_track();
	destroy_track_entity();
	if (!restart)
		deinitialise_3d_object_data();
	destroy_session_entity();
	unload_ingame_sounds();
	set_gameflow_race_state(4);
	report_entities_in_use();
	clear_highscore_flags();
}

// FUNCTION: 0x49f9c0
void create_session_sound_effect_entities(ENTITY *session)
{
	create_sound_effect_entity(session, 2);
	create_sound_effect_entity(session, 3);
	create_sound_effect_entity(session, 1);
}

// FUNCTION: 0x49f9f0
void initialise_game_events(void)
{
	get_gameflow_number_of_players();
	push_stop_events();
	push_overlay_events(model_events, "Model Events");
	push_overlay_events(deinitialise_time_acceleration_system, "Time acceleration Events");
}

// FUNCTION: 0x49fa20
void deinitialise_game_events(void)
{
	while (get_event_stack_head())
		pop_to_stop_events();
}

// FUNCTION: 0x49fa40
void initialise_3d_object_data(RACE_PARTICIPANT *participants)
{
	void *body_models = gameflow->body_models;
	RACE_PARTICIPANT *participant = participants;
	char filename[256];

	while (participant)
	{
		safe_sprintf(filename, sizeof(filename), "3ddata\\cars\\%s", participant->car->body->name);
		add_body_model(body_models, filename, participant->car->body->name);
		participant = participant->next;
	}
	load_body_models(body_models);
}

// FUNCTION: 0x49fac0
void deinitialise_3d_object_data(void)
{
	unload_body_models(gameflow->body_models);
}

// FUNCTION: 0x49fad0
void initialise_gameflow(void)
{
	gameflow = safe_malloc_aligned_memory(get_game_memory_pool(0x35), sizeof(GAMEFLOW), 0);
	memset(gameflow, 0, sizeof(GAMEFLOW));
	gameflow->data_b9c = -1;
	initialise_quick_race(&gameflow->events);
	set_game_focus_lost_function();
	set_gameflow_race_state(4);
	set_gameflow_current_stage(1);
}

// FUNCTION: 0x49fb30
void deinitialise_gameflow(void)
{
	deinitialise_quick_race(&gameflow->events);
	reset_gameflow_race_setups();
	safe_free(get_game_memory_pool(0x35), gameflow);
	gameflow = NULL;
}

// FUNCTION: 0x49fb70
void application_load_track(void)
{
	char *track_name = get_gameflow_track_name();

	get_gameflow_current_track_element();
	if (get_gameflow_number_of_players() <= 1)
		load_track(track_name, 1);
	else
		load_track(track_name, 0);
	initialise_track_surface_database();
	load_ai_track(track_name);
	initialise_body_database_sub_object_ids(get_track_database_id());
	initialise_material_database_sub_object_ids(get_track_database_id());
	initialise_track_racing_line(do_not_use_externd_ai_track->data_48, do_not_use_externd_ai_track->data_94);
}

// FUNCTION: 0x49fbe0
void application_unload_track(void)
{
	unload_ai_track();
	walk_material_database();
	walk_body_database();
	deinitialise_track_racing_line();
	unload_current_track();
	deinitialise_track_surface_database();
	validate_3d_ground_elevation_cache_system();
}

// FUNCTION: 0x49fc10
void prepare_race_setup_for_next_race(void)
{
	int *events = &gameflow->events;
	RACE_SETUP *setup;
	char name[32];
	char filename[32];

	safe_sprintf(name, sizeof(name), get_quick_race_name(events));
	reset_gameflow_race_setups();
	setup = get_gameflow_next_race_setup();
	safe_sprintf(filename, sizeof(filename), "gameplay\\%s", name);
	load_race_setup_script(setup, filename, 0);
	advance_quick_race(events);
}

// FUNCTION: 0x49fc80
void set_gameflow_render_set_type(int type)
{
	gameflow->render_set_type = type;
}

// FUNCTION: 0x49fc90
void set_gameflow_render_set_type_invalid(void)
{
	gameflow->render_set_type = GAME_RENDER_SET_TYPE_INVALID;
}

// FUNCTION: 0x49fca0
void set_gameflow_new_render_set_type(int type)
{
	gameflow->new_render_set_type = type;
}

// FUNCTION: 0x49fcb0
void update_gameflow_render_set_type(void)
{
	if (gameflow->render_set_type != gameflow->new_render_set_type)
	{
		set_gameflow_render_set_type(gameflow->new_render_set_type);
		initialise_game_render_set(gameflow->render_set_type);
	}
}

// FUNCTION: 0x49fcf0
void set_render_set_type_from_gameflow_stored_render_set(void)
{
	set_gameflow_new_render_set_type(gameflow->render_set_type);
}

// FUNCTION: 0x49fd00
void set_gameflow_current_stage(int stage)
{
	gameflow->current_stage = stage;
}

// FUNCTION: 0x49fd10
void set_gameflow_gameflow_type(int gameflow_type)
{
	int current_type = get_gameflow_gameflow_type();

	if (gameflow_type == 4)
	{
		if (current_type > 0 && current_type < 8)
			set_gameflow_previous_gameflow_type(get_gameflow_gameflow_type());
		else
			set_gameflow_previous_gameflow_type(gameflow_type);
	}
	gameflow->gameflow_type = gameflow_type;
}

// FUNCTION: 0x49fd60
void set_gameflow_previous_gameflow_type(int gameflow_type)
{
	gameflow->previous_gameflow_type = gameflow_type;
}

// FUNCTION: 0x49fd70
void set_gameflow_ford_racing_type(int ford_racing_type)
{
	gameflow->ford_racing_type = ford_racing_type;
}

// FUNCTION: 0x49fd80
void initialise_gameflow_previous_ui_modules(void)
{
	memset(gameflow->previous_ui_modules, 0, sizeof(gameflow->previous_ui_modules));
	gameflow->number_of_previous_ui_modules = 0;
}

// FUNCTION: 0x49fdb0
void set_gameflow_current_ui_module(int module_type)
{
	gameflow->current_ui_module = module_type;
}

// FUNCTION: 0x49fdc0
void set_gameflow_current_ui_module_to_previous(void)
{
	int index = get_gameflow_number_of_previous_ui_modules() - 1;
	int previous_module_type = gameflow->previous_ui_modules[index];

	gameflow->previous_ui_modules[index] = 0;
	gameflow->number_of_previous_ui_modules = CLAMP(index, 0, MAX_PREVIOUS_UI_MODULES - 1);
	set_gameflow_current_ui_module(previous_module_type);
}

// FUNCTION: 0x49fe10
int get_ui_module_already_in_previous_ui_modules(int ui_module)
{
	int last_index = get_gameflow_number_of_previous_ui_modules() - 1;
	int return_value = 0;
	int index;

	for (index = last_index; index >= 0; index--)
		if (gameflow->previous_ui_modules[index] == ui_module)
			return_value = 1;
	return return_value;
}

// FUNCTION: 0x49fe50
void set_gameflow_current_ui_module_to_previous_instance(int ui_module)
{
	while (1)
	{
		int index = get_gameflow_number_of_previous_ui_modules();
		int current_ui_module = get_gameflow_current_ui_module_type();

		if (!index || current_ui_module == ui_module)
			return;
		set_gameflow_current_ui_module_to_previous();
	}
}

// FUNCTION: 0x49fe80
void add_gameflow_previous_ui_module(int module_type)
{
	int index = get_gameflow_number_of_previous_ui_modules();

	gameflow->previous_ui_modules[index] = module_type;
	index++;
	gameflow->number_of_previous_ui_modules = CLAMP(index, 0, MAX_PREVIOUS_UI_MODULES - 1);
}

// FUNCTION: 0x49fed0
void remove_gameflow_previous_ui_module(void)
{
	int index = get_gameflow_number_of_previous_ui_modules() - 1;

	gameflow->previous_ui_modules[index] = 0;
	gameflow->number_of_previous_ui_modules = CLAMP(index, 0, MAX_PREVIOUS_UI_MODULES - 1);
}

// FUNCTION: 0x49ff20
void reset_gameflow_previous_ui_modules(void)
{
	initialise_gameflow_previous_ui_modules();
	add_gameflow_previous_ui_module(0x3e);
	add_gameflow_previous_ui_module(0x13);
}
