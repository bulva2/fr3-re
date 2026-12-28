/* Starting and stopping everything the game consists of. Original range 0x51c9e0-0x51cc02; file name unknown. Names are FR2's. */

#include <app3d.h>
#include <file_tag.h>
#include <pack.h>
#include <screen.h>
#include <ui_sys.h>
#include <misc3d.h>
#include <snd_init.h>
#include <ui_scrns.h>
#include <backrend.h>
#include <gf_extrn.h>
#include <parser.h>
#include <ui_init.h>
#include <trackdb.h>
#include <tracklin.h>

extern void allocate_language_database(void);
extern void deinitialise_application_databases(void);
extern void deinitialise_entity_system(void);
extern void deinitialise_game_memory_pools(void);
extern void deinitialise_joystick_list(void);
extern void deinitialise_language_database(void);
extern void deinitialise_linked_list_system(void);
extern void deinitialise_save_game(void);
extern void deinitialise_ui_objects(void);
extern void deinitialise_ui_system(void);
extern void free_language_database(void);
extern void initialise_application_databases(void);
extern void initialise_application_file_tag_system(void);
extern void initialise_entity_system(int number_of_entities);
extern void initialise_joystick_list(void);
extern int initialise_language(void);
extern void initialise_language_database(int language);
extern void initialise_linked_list_system(void);
extern void initialise_save_game(void);
extern void initialise_time_acceleration_system(void);
extern void initialise_ui_objects(void);
extern void initialise_ui_system(int num_ui_objects);
extern void load_controller_database(const char *filename);
extern void load_frontend_sounds(void);
extern void set_event_stack_debug_output(int active);
extern int end_loading_screen_display(void);
extern void hide_screen_border(void);
extern void set_texture_graphic_current_usage(int x);
extern void initialise_network_race_system(void);
extern void deinitialise_network_race_system(void);
extern void reset_sound_bank_cache(void);
extern void initialise_application_controls(void);
extern void deinitialise_application_controls(void);
extern void initialise_vibration_system(void);
extern void deinitialise_vibration_system(void);
extern void initialise_unlocking_list(void);
extern void deinitialise_unlocking_list(void);
extern void initialise_objective_list(void);
extern void deinitialise_objective_list(void);
extern void load_objectives(void);
extern void initialise_attract_mode(void);
extern void create_loading_screen_graphics(void);
extern void destroy_loading_screen_graphics(void);
extern void start_loading_screen(float a, int b);
extern void initialise_problem_log(void);
extern void deinitialise_problem_log(void);
extern void initialise_rigid_body_system(void);
extern void deinitialise_rigid_body_system(void);
extern void initialise_car_model_system(void);
extern void deinitialise_car_model_system(void);
extern void initialise_replay_system(void);
extern void deinitialise_replay_system(void);
extern void initialise_race_system(void);
extern void deinitialise_race_system(void);
extern void initialise_hud_system(void);
extern void deinitialise_hud_system(void);
extern int calc_current_vertex(float interpolant, int vertex);
extern void get_unconstrained_position_with_offset_on_racing_line(float interpolant, int vertex, float offset, VECTOR *position);
extern float find_interpolant_on_track_for_point(VECTOR *position, int first_vertex, int last_vertex);

// FUNCTION: 0x51c9e0
void initialise_game_systems(void)
{
	hide_screen_border();
	set_texture_graphic_current_usage(1);
	create_loading_screen_graphics();
	initialise_problem_log();
	initialise_linked_list_system();
	set_event_stack_debug_output(1);
	initialise_file_tag_system();
	initialise_application_file_tag_system();
	allocate_language_database();
	initialise_language_database(initialise_language());
	start_loading_screen(0.0f, 1);
	initialise_time_acceleration_system();
	initialise_application_effects();
	initialise_application_3d_system();
	initialise_network_race_system();
	initialise_application_sound_system();
	reset_sound_bank_cache();
	initialise_application_databases();
	initialise_vibration_system();
	initialise_challenge_ptr_array();
	load_difficulty_multipliers();
	load_target_lap_times();
	initialise_pack_system();
	initialise_save_game();
	initialise_replay_system();
	initialise_entity_system(2000);
	initialise_track_system("3ddata\\tracks", 4000.0f);
	initialise_track_particle_effects("data\\ascii\\trk_part.tpe");
	initialise_track_racing_line_system(calc_current_vertex, get_unconstrained_position_with_offset_on_racing_line, find_interpolant_on_track_for_point);
	initialise_application_track_system();
	initialise_application_controls();
	load_controller_database("data\\ascii\\ctrllers\\ctrllers.cdb");
	initialise_ui_system(1710);
	ui_set_master_viewport(0.0f, 0.0f, (float)get_screen_width(main_screen), (float)get_screen_height(main_screen));
	initialise_game_render_set(GAME_RENDER_SET_TYPE_EMPTY);
	initialise_rigid_body_system();
	initialise_car_model_system();
	initialise_unlocking_list();
	initialise_objective_list();
	load_objectives();
	initialise_race_system();
	initialise_game_components();
	initialise_joystick_list();
	initialise_hud_system();
	initialise_attract_mode();
	initialise_application_ui_system();
	initialise_ui_objects();
	initialise_ui_screens();
	load_frontend_sounds();
	end_loading_screen_display();
}

// FUNCTION: 0x51cb60
void deinitialise_game_systems(void)
{
	deinitialise_joystick_list();
	deinitialise_network_race_system();
	deinitialise_hud_system();
	deinitialise_game_components();
	deinitialise_race_system();
	deinitialise_unlocking_list();
	deinitialise_objective_list();
	deinitialise_car_model_system();
	deinitialise_rigid_body_system();
	destroy_render_lists();
	deinitialise_ui_objects();
	deinitialise_application_ui_system();
	deinitialise_ui_system();
	deinitialise_language_database();
	free_language_database();
	deinitialise_application_controls();
	deinitialise_entity_system();
	deinitialise_replay_system();
	deinitialise_save_game();
	deinitialise_pack_system();
	deinitialise_application_databases();
	deinitialise_challenge_ptr_array();
	deinitialise_vibration_system();
	deinitialise_application_sound_system();
	deinitialise_file_tag_system();
	deinitialise_application_effects();
	deinitialise_application_3d_system();
	set_event_stack_debug_output(0);
	deinitialise_linked_list_system();
	deinitialise_problem_log();
	destroy_loading_screen_graphics();
	deinitialise_game_memory_pools();
}
