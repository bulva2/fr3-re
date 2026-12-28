/* \fr3\source\entity\gameplay\gamemode\eliminat.c (name ours, after the game type): elimination. Every lap the last two cars are
   taken out, as soon as the car in front of them finishes it. Names are FR2's where it has them. Original range 0x4f27b0-0x4f2dad. */

#include <stdlib.h>
#include <string.h>
#include <safemem.h>
#include <gamepool.h>
#include <entity.h>
#include <ent_data.h>
#include <gameflow.h>
#include <translat.h>
#include <gp_misc.h>

#define GAME_POOL_ELIMINATION 0x36
#define MAXIMUM_PLAYERS 2
#define ELIMINATION_LAPS 3

typedef struct
{
	int player_finished[MAXIMUM_PLAYERS];
	int player_eliminated[MAXIMUM_PLAYERS];
	int eliminate_called_this_frame_flag;
	int number_of_laps;
	int number_of_players;
	int previous_number_of_eliminated_cars;		/* the three for the overlay's list of cars, once for each player */
	int number_of_lists_to_show;
	int previous_number_of_cars;
	int number_of_cars;
	int number_of_eliminated_cars;
	ENTITY *last;
	ENTITY *winner;
	ENTITY *runner_up;
	ENTITY *eliminator;							/* when it finishes its lap, the two behind it are out */
	ENTITY **car_ptr_array;
	ENTITY *player_entity[MAXIMUM_PLAYERS];
} ELIMINATION_DATA;

extern int maximum_local_players;

extern int get_gameflow_number_of_players(void);
extern int get_gameflow_number_of_cars(void);
extern int get_driver_profile_screen_mode(void);
extern void insert_session_lap_times_into_highscores(ENTITY *session);
extern void set_current_hud_layout(int player);
extern void set_hud_gameplay_function_ptr(void (*function)(ENTITY *car, int player));
extern void hud_draw_position(int text, int position, int count, int a);
extern void hud_draw_lap(int text, int lap, int number_of_laps);
extern void hud_draw_lap_times(float lap_time, float last_lap_time, float best_lap_time);
extern void hud_show_elimination_cars_left(ENTITY **cars, int number_of_cars);
extern void hud_show_elimination_cars_right(ENTITY **cars, int number_of_cars);
extern void hud_show_message(wchar_t *text);
extern void give_car_to_player(ENTITY *car);
extern void play_application_ingame_speech(int speech, int always);
extern void set_joystick_force(int i, float force);
extern void set_all_gameplay_function_ptrs_to_null(void);
extern void set_gameplay_per_lap_function_ptr(void (*function)(ENTITY *car));
extern void set_gameplay_end_race_function_ptr(void (*function)(void));
extern void set_gameplay_end_of_messages_function_ptr(void (*function)(void));

void elimination_per_lap(ENTITY *sender);
void elimination_end_of_messages(void);
void elimination_end_race(void);
void elimination_generate_results(void);
void elimination_update_race_positions(void);
void elimination_eliminate_car(ENTITY *car_en);
void elimination_overlay(ENTITY *car_en, int player);

ELIMINATION_DATA elimination_data;

// FUNCTION: 0x4f27b0
void initialise_elimination_gameplay(void)
{
	ENTITY *car_en;
	int loop;

	memset(&elimination_data, 0, sizeof(elimination_data));
	elimination_data.number_of_laps = ELIMINATION_LAPS;
	elimination_data.number_of_players = get_gameflow_number_of_players();
	elimination_data.number_of_cars = get_gameflow_number_of_cars();
	elimination_data.car_ptr_array = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_ELIMINATION),
		elimination_data.number_of_cars * sizeof(ENTITY *), 0);
	car_en = fn_get_entity_first_child[get_session_entity()->type][LIST_TYPE_SESSION_CAR](get_session_entity(), LIST_TYPE_SESSION_CAR);
	for (loop = 0; loop < elimination_data.number_of_cars; loop++)
	{
		elimination_data.car_ptr_array[loop] = car_en;
		car_en = fn_get_entity_child_succ[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR);
	}
	for (loop = 0; loop < elimination_data.number_of_players; loop++)
		elimination_data.player_entity[loop] = gameplay_get_player(loop);
	set_gameplay_per_lap_function_ptr(elimination_per_lap);
	set_gameplay_end_race_function_ptr(elimination_end_race);
	set_gameplay_end_of_messages_function_ptr(elimination_end_of_messages);
	set_hud_gameplay_function_ptr(elimination_overlay);
}

// FUNCTION: 0x4f28c0
void deinitialise_elimination_gameplay(void)
{
	set_all_gameplay_function_ptrs_to_null();
	safe_free(get_game_memory_pool(GAME_POOL_ELIMINATION), elimination_data.car_ptr_array);
	elimination_data.car_ptr_array = NULL;
}

// FUNCTION: 0x4f28f0
void elimination_per_lap(ENTITY *sender)
{
	ENTITY *driver = fn_get_entity_parent[sender->type][LIST_TYPE_CAR](sender, LIST_TYPE_CAR);
	int player_index = ((DRIVER_ENTITY *)driver->data)->player_index;
	int all_players_eliminated_flag;
	int car_finished;
	int loop;

	elimination_update_race_positions();
	if (sender == elimination_data.eliminator && !elimination_data.eliminate_called_this_frame_flag)
	{
		elimination_data.number_of_lists_to_show = elimination_data.number_of_players;
		elimination_data.previous_number_of_eliminated_cars = elimination_data.number_of_eliminated_cars;
		elimination_data.previous_number_of_cars = elimination_data.number_of_cars;
		elimination_data.eliminate_called_this_frame_flag = 1;
		elimination_eliminate_car(elimination_data.runner_up);
		elimination_data.runner_up = NULL;
		elimination_eliminate_car(elimination_data.last);
		elimination_data.last = NULL;
		if (elimination_data.number_of_cars - elimination_data.number_of_eliminated_cars == 1)
		{
			elimination_data.winner = sender;
			notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
		}
		else
		{
			all_players_eliminated_flag = 1;
			for (loop = 0; loop < elimination_data.number_of_players; loop++)
			{
				if (!elimination_data.player_eliminated[loop])
				{
					all_players_eliminated_flag = 0;
					break;
				}
			}
			if (all_players_eliminated_flag)
			{
				for (loop = 0; loop < elimination_data.number_of_players; loop++)
				{
					set_current_hud_layout(loop);
					hud_show_message(get_text(0x229));
				}
				notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
			}
			else
			{
				if (elimination_data.number_of_eliminated_cars == 2)
					play_application_ingame_speech(0x51, 0);
				else if (elimination_data.number_of_eliminated_cars == 4)
					play_application_ingame_speech(0x50, 0);
			}
		}
	}
	gameplay_update_best_lap(sender);
	car_finished = gameplay_lap(sender, elimination_data.number_of_laps);
	((CAR_ENTITY *)sender->data)->finished_flag = car_finished;
	if (car_finished == 1)
	{
		if (player_index >= 0 && player_index < maximum_local_players)
			elimination_data.player_finished[player_index] = 1;
		if (!elimination_data.winner)
			elimination_data.winner = sender;
		if (((CAR_ENTITY *)sender->data)->control_type == 5)
			set_joystick_force(player_index, 0.0f);
		give_car_to_player(sender);
		for (loop = 0; loop < elimination_data.number_of_players; loop++)
		{
			car_finished = ((CAR_ENTITY *)elimination_data.player_entity[loop]->data)->finished_flag;
			if (car_finished == -1 || car_finished == 0)
				return;
		}
		notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
	}
}

// FUNCTION: 0x4f2b10
void elimination_end_of_messages(void)
{
	elimination_data.eliminate_called_this_frame_flag = 0;
}

// FUNCTION: 0x4f2b20
void elimination_end_race(void)
{
	elimination_generate_results();
	deinitialise_elimination_gameplay();
}

// FUNCTION: 0x4f2b30
void elimination_generate_results(void)
{
	int loop;

	gameplay_set_results(elimination_data.winner, elimination_data.number_of_players);
	for (loop = 0; loop < elimination_data.number_of_players; loop++)
	{
		float best_lap_time = ((CAR_ENTITY *)elimination_data.player_entity[loop]->data)->best_lap_time;
		int position = ((CAR_ENTITY *)elimination_data.player_entity[loop]->data)->position;

		gameplay_set_player_results(loop, elimination_data.player_finished[loop], position, best_lap_time);
	}
	insert_session_lap_times_into_highscores(get_session_entity());
}

// FUNCTION: 0x4f2ba0
void elimination_update_race_positions(void)
{
	int count = 0;
	int index;
	ENTITY *car_en;

	elimination_data.last = NULL;
	elimination_data.runner_up = NULL;
	elimination_data.eliminator = NULL;
	qsort(elimination_data.car_ptr_array, elimination_data.number_of_cars, sizeof(ENTITY *), gameplay_sort_by_position);
	index = elimination_data.number_of_cars - 1;
	car_en = elimination_data.car_ptr_array[index];
	while (index >= 0)
	{
		int car_control_type = ((CAR_ENTITY *)car_en->data)->control_type;

		if (car_control_type == 1 || car_control_type == 5)
		{
			elimination_data.last = elimination_data.runner_up;
			elimination_data.runner_up = elimination_data.eliminator;
			elimination_data.eliminator = car_en;
			count++;
			if (count == 3)
				break;
		}
		index--;
		car_en = elimination_data.car_ptr_array[index];
	}
}

// FUNCTION: 0x4f2c40
void elimination_eliminate_car(ENTITY *car_en)
{
	ENTITY *driver;
	int player_index;

	if (!car_en)
		return;
	driver = fn_get_entity_parent[car_en->type][LIST_TYPE_CAR](car_en, LIST_TYPE_CAR);
	player_index = ((DRIVER_ENTITY *)driver->data)->player_index;
	gameplay_deactivate_car(car_en, 3.0f);
	if (player_index >= 0 && player_index < maximum_local_players)
	{
		elimination_data.player_finished[player_index] = 1;
		elimination_data.player_eliminated[player_index] = 1;
	}
	elimination_data.number_of_eliminated_cars++;
}

// FUNCTION: 0x4f2cb0
void elimination_overlay(ENTITY *car_en, int player)
{
	int position;
	int number_of_cars_left;

	hud_draw_lap(0x306, ((CAR_ENTITY *)car_en->data)->number_of_laps, ELIMINATION_LAPS);
	position = ((CAR_ENTITY *)car_en->data)->position;
	number_of_cars_left = elimination_data.number_of_cars - elimination_data.number_of_eliminated_cars;
	if (position <= number_of_cars_left)
	{
		int colour = 0;
		float lap_time;
		float last_lap_time;
		float best_lap_time;

		if (number_of_cars_left - position < 2)
			colour = 1;
		if (number_of_cars_left == 2 && position == 1)
			colour = 0;
		hud_draw_position(0x30a, position, number_of_cars_left, colour);
		lap_time = ((CAR_ENTITY *)car_en->data)->lap_time;
		last_lap_time = ((CAR_ENTITY *)car_en->data)->last_lap_time;
		best_lap_time = ((CAR_ENTITY *)car_en->data)->best_lap_time;
		hud_draw_lap_times(lap_time, last_lap_time, best_lap_time);
		if (elimination_data.number_of_lists_to_show)
		{
			int split_screen = get_driver_profile_screen_mode();
			int number_of_cars = elimination_data.previous_number_of_cars - elimination_data.previous_number_of_eliminated_cars;

			if (split_screen == 1 || player == 0)
				hud_show_elimination_cars_left(elimination_data.car_ptr_array, number_of_cars);
			else if (player == 1)
				hud_show_elimination_cars_right(elimination_data.car_ptr_array, number_of_cars);
			elimination_data.number_of_lists_to_show--;
		}
	}
}
