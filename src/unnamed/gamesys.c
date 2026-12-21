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
extern int func_40f380(void);
extern void func_413e90(void);
extern void func_421650(int x);
extern void func_45dac0(char *directory, float range);
extern void func_45dcd0(char *filename);
extern void func_467f10(void (*a)(void), void (*b)(void), void (*c)(void));
extern void func_491ab0(void);
extern void func_491b00(void);
extern void reset_sound_bank_cache(void);
extern void func_495a70(void);
extern void func_495ad0(void);
extern void func_497970(void);
extern void func_4979e0(void);
extern void initialise_unlocking_list(void);
extern void deinitialise_unlocking_list(void);
extern void initialise_objective_list(void);
extern void deinitialise_objective_list(void);
extern void load_objectives(void);
extern void initialise_attract_mode(void);
extern void func_49eda0(void);
extern void func_49edc0(void);
extern void func_4a5290(void);
extern void func_4a53b0(void);
extern void create_loading_screen_graphics(void);
extern void destroy_loading_screen_graphics(void);
extern void start_loading_screen(float a, int b);
extern void func_4d16a0(void);
extern void func_4d1830(void);
extern void func_4d1ba0(void);
extern void func_4d1c00(void);
extern void func_4f8000(void);
extern void func_4f8010(void);
extern void func_4f9f00(void);
extern void func_4fa070(void);
extern void func_50b3f0(void);
extern void func_50b430(void);
extern void initialise_replay_system(void);
extern void deinitialise_replay_system(void);
extern void func_525cb0(void);
extern void func_525cd0(void);
extern void func_52ae90(void);
extern void func_52b0e0(void);
extern void func_528750(void);
extern void func_528fc0(void);
extern void func_52a220(void);

// FUNCTION: 0x51c9e0
void initialise_game_systems(void)
{
	func_413e90();
	func_421650(1);
	create_loading_screen_graphics();
	func_4f8000();
	initialise_linked_list_system();
	set_event_stack_debug_output(1);
	initialise_file_tag_system();
	initialise_application_file_tag_system();
	allocate_language_database();
	initialise_language_database(initialise_language());
	start_loading_screen(0.0f, 1);
	initialise_time_acceleration_system();
	func_5151a0();
	initialise_application_3d_system();
	func_491ab0();
	initialise_application_sound_system();
	reset_sound_bank_cache();
	initialise_application_databases();
	func_497970();
	func_4d1ba0();
	func_4d16a0();
	func_4d1830();
	initialise_pack_system();
	initialise_save_game();
	initialise_replay_system();
	initialise_entity_system(2000);
	func_45dac0("3ddata\\tracks", 4000.0f);
	func_45dcd0("data\\ascii\\trk_part.tpe");
	func_467f10(func_528750, func_528fc0, func_52a220);
	initialise_application_track_system();
	func_495a70();
	load_controller_database("data\\ascii\\ctrllers\\ctrllers.cdb");
	initialise_ui_system(1710);
	ui_set_master_viewport(0.0f, 0.0f, (float)get_screen_width(main_screen), (float)get_screen_height(main_screen));
	initialise_game_render_set(GAME_RENDER_SET_TYPE_EMPTY);
	func_4f9f00();
	func_50b3f0();
	initialise_unlocking_list();
	initialise_objective_list();
	load_objectives();
	func_525cb0();
	func_49eda0();
	initialise_joystick_list();
	func_52ae90();
	initialise_attract_mode();
	func_4a5290();
	initialise_ui_objects();
	initialise_ui_screens();
	load_frontend_sounds();
	func_40f380();
}

// FUNCTION: 0x51cb60
void deinitialise_game_systems(void)
{
	deinitialise_joystick_list();
	func_491b00();
	func_52b0e0();
	func_49edc0();
	func_525cd0();
	deinitialise_unlocking_list();
	deinitialise_objective_list();
	func_50b430();
	func_4fa070();
	destroy_render_lists();
	deinitialise_ui_objects();
	func_4a53b0();
	deinitialise_ui_system();
	deinitialise_language_database();
	free_language_database();
	func_495ad0();
	deinitialise_entity_system();
	deinitialise_replay_system();
	deinitialise_save_game();
	deinitialise_pack_system();
	deinitialise_application_databases();
	func_4d1c00();
	func_4979e0();
	deinitialise_application_sound_system();
	deinitialise_file_tag_system();
	func_5151d0();
	deinitialise_application_3d_system();
	set_event_stack_debug_output(0);
	deinitialise_linked_list_system();
	func_4f8010();
	destroy_loading_screen_graphics();
	deinitialise_game_memory_pools();
}
