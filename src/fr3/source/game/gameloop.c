/* \fr3\source\game\gameloop.c: the loop the game runs in, and one step of it. Function and variable names from FR2's gameloop.c;
   the time a step takes comes from timeaccl.c. */

#include <asyncf.h>
#include <backrend.h>
#include <control.h>
#include <debug.h>
#include <entity.h>
#include <frametime.h>
#include <game.h>
#include <inputsys.h>
#include <soundsys.h>

#define RACE_STATE_TYPE_PAUSED 4

typedef struct FIXED_FRAME_RATE
{
	int iterations;
	float frame_rate;
	float delta_time;
	float iteration_delta_time;
} FIXED_FRAME_RATE;

extern unsigned long last_high_precision_system_timer_value;
extern float game_delta_time;
extern FIXED_FRAME_RATE fixed_frame_rates[];

extern void set_time_acceleration(float time_accel);
extern int get_time_acceleration_loop_iterations(void);
extern void reset_fixed_frame_rate_index(void);
extern int get_fixed_frame_rate_index(void);
extern int get_number_of_fixed_frame_rates(void);
extern void set_game_delta_time(float delta_time);
extern void game_delta_time_begin_frame(void);
extern void game_delta_time_end_frame(void);
extern void time_acceleration_stub_4f9580(void);
extern unsigned long get_time_in_tenths_of_milliseconds(void);
extern void update_asynchronous_file_system(int allow_new_file_load);
extern void memory_card_begin_batch_processing();
extern void memory_card_end_batch_processing();
extern void update_vibrations(void);
extern void update_entities(int list_index);
extern void update_object_fader_list(void);
extern void update_car_model(int iteration);
extern void update_multiplayer_catchup(void);
extern int get_loading_screen_displayed(void);
extern void begin_graphics_frame(void);
extern void end_graphics_frame(void);
extern void flip_graphics_frame(void);
extern void update_asynchronous_texture_graphic_system(void);
extern void update_network_system(float time);
extern void update_network_race_system(void);
extern void update_car_sounds(void);
extern int get_gameflow_race_state(void);
extern void sort_session_cars(void);
extern void update_session_car_translucencies(void);
extern void fade_network_cars(void);
extern void calculate_ai_car_catchup_values(void);
extern void update_physics_pre_stage(int iteration);
extern void update_rigid_bodies(int iteration, int number_of_iterations);
extern int get_disable_all_physics_flag(void);
extern void collision_check_rigid_body_and_obstacle_entities(void);
extern void check_cars_with_bonuses(void);
extern void update_application_effects(float delta_time);
extern void update_hud(void);
extern void gameflow_manager(void);

struct GAMEFLOW *gameflow = 0;
int gameloop_exit_flag = 0;
int gameloop_reset_flag = 0;
int gameloop_iteration_scale = 1;
float game_loop_time = 0.0f;
int exit_gameloop_in_progress = 0;
int gameloop_draw_flag = 0;

void gameloop(void);
void begin_gameloop(void);
void end_gameloop(void);
void game_inner_loop(int update_visual, int update_entity);
int gameloop_get_rigid_body_iterations(void);
void update_ingame_once_per_frame(void);
void gameloop_stub_49a850(void);

// FUNCTION: 0x49a500
void start_gameloop(void)
{
	gameloop();
}

// FUNCTION: 0x49a510
void gameloop(void)
{
	initialise_timer();
	set_time_acceleration(1.0f);
	game_loop_time = 0.0f;
	gameloop_exit_flag = 0;
	while (!gameloop_exit_flag)
	{
		begin_gameloop();
		asynchronous_file_system_idle();
		update_asynchronous_file_system(1);
		update_asynchronous_texture_graphic_system();
		memory_card_begin_batch_processing();
		update_input_system();
		update_vibrations();
		update_sound_system();
		gameflow_manager();
		memory_card_end_batch_processing();
		if (gameloop_exit_flag)
			break;
		if (gameloop_reset_flag)
		{
			initialise_timer();
			last_high_precision_system_timer_value = get_time_in_tenths_of_milliseconds();
			set_game_delta_time(frame_time);
		}
		else
		{
			int iterations;

			if (get_loading_screen_displayed())
			{
#line 234 "\fr3\source\game\gameloop.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Automatic screen update function prohibited at this point");
			}
			begin_graphics_frame();
			update_network_race_system();
			reset_fixed_frame_rate_index();
			iterations = gameloop_iteration_scale * get_time_acceleration_loop_iterations();
			if (iterations == 0)
				game_inner_loop(1, 0);
			else
			{
				int loop;

				gameloop_draw_flag = 1;
				game_inner_loop(1, 1);
				for (loop = 1; loop < iterations; loop++)
					game_inner_loop(0, gameloop_draw_flag);
			}
			update_entities(ENTITY_SUB_TYPE_UPDATE_SOUND_EFFECT);
			update_car_sounds();
			end_graphics_frame();
			end_gameloop();
		}
	}
}

// FUNCTION: 0x49a650
void begin_gameloop(void)
{
	gameloop_stub_49a850();
	update_network_system(frame_time);
	gameloop_reset_flag = 0;
}

// FUNCTION: 0x49a670
void end_gameloop(void)
{
	flip_graphics_frame();
	game_delta_time_begin_frame();
}

// FUNCTION: 0x49a680
void game_inner_loop(int update_visual, int update_entity)
{
	if (update_entity)
		game_delta_time_end_frame();
	else
		set_game_delta_time(0.0f);
	if (update_visual)
		update_background(1);
	if (update_entity)
	{
		int gameloop_rb_iterations = gameloop_get_rigid_body_iterations();
		int gameloop_rb_count = 0;

		if (!get_disable_all_physics_flag())
			while (gameloop_rb_count < gameloop_rb_iterations)
			{
				update_physics_pre_stage(gameloop_rb_count);
				update_rigid_bodies(gameloop_rb_count, gameloop_rb_iterations);
				update_car_model(gameloop_rb_count);
				update_entities(ENTITY_SUB_TYPE_UPDATE_CAR);
				update_entities(ENTITY_SUB_TYPE_UPDATE_DRIVER);
				gameloop_rb_count++;
			}
		game_loop_time = game_delta_time + game_loop_time;
		update_entities(ENTITY_SUB_TYPE_UPDATE_GHOST);
		update_entities(ENTITY_SUB_TYPE_UPDATE_MISC);
		if (!get_disable_all_physics_flag())
		{
			update_entities(ENTITY_SUB_TYPE_UPDATE_OBSTACLE);
			collision_check_rigid_body_and_obstacle_entities();
			update_entities(ENTITY_SUB_TYPE_UPDATE_BONUS);
			check_cars_with_bonuses();
		}
		update_object_fader_list();
		update_hud();
		update_application_effects(game_delta_time);
		if (get_gameflow_race_state() != RACE_STATE_TYPE_PAUSED)
			update_ingame_once_per_frame();
	}
	if (update_visual)
	{
		memory_card_begin_batch_processing();
		update_background(2);
		memory_card_end_batch_processing();
	}
	update_entities(ENTITY_SUB_TYPE_UPDATE_DIRECTOR);
	update_session_car_translucencies();
	if (update_entity == 1)
		update_entities(ENTITY_SUB_TYPE_UPDATE_SOUND_EFFECT);
	if (update_entity)
		time_acceleration_stub_4f9580();
}

// FUNCTION: 0x49a7b0
void exit_gameloop(EVENT *ev)
{
	gameloop_exit_flag = 1;
	exit_gameloop_in_progress = 1;
}

// FUNCTION: 0x49a7d0
void reset_gameloop(void)
{
	gameloop_reset_flag = 1;
}

// FUNCTION: 0x49a7e0
float get_game_loop_time(void)
{
	return game_loop_time;
}

// FUNCTION: 0x49a7f0
int gameloop_get_rigid_body_iterations(void)
{
	int index = get_fixed_frame_rate_index();
	int number = get_number_of_fixed_frame_rates();

	if (index >= 0 && index < number)
		return fixed_frame_rates[index].iterations;
	return 0;
}

// FUNCTION: 0x49a820
void update_ingame_once_per_frame(void)
{
	sort_session_cars();
	calculate_ai_car_catchup_values();
	update_multiplayer_catchup();
	fade_network_cars();
}

// FUNCTION: 0x49a840
void set_gameloop_iteration_scale(int x)
{
	gameloop_iteration_scale = x;
}

// FUNCTION: 0x49a850
void gameloop_stub_49a850(void)
{
}
