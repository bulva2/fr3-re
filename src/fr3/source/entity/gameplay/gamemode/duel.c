/* \fr3\source\entity\gameplay\gamemode\duel.c (name ours, after the game type): the duel. The player races one car, then after
   each lap won one more, up to three. gameplay_setup_next_car is FR2's name, the others ours. Original range 0x4f2310-0x4f27ab. */

#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <entity.h>
#include <ent_data.h>
#include <gameflow.h>
#include <translat.h>

#define MAXIMUM_DUEL_LAPS 3
#define MAXIMUM_DUEL_CARS 6
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

/* The track being raced on; known members only. */
typedef struct
{
	char unknown_0[0x48];
	float length;
	float one_over_length;
} TRACK_LENGTH_DATA;

typedef struct
{
	int won;
	int show_opponents;
	int number_of_opponents;
	int next_opponent;
	int number_of_players;
	int number_of_ai_cars;
	int number_of_cars_beaten;
	int number_of_cars;
	int opponent_ids[7];
	float track_length;
	int unknown_40[16];
	ENTITY *winner;
	ENTITY *player_one;
	ENTITY *opponents[MAXIMUM_DUEL_CARS - 1];
	ENTITY *cars[MAXIMUM_DUEL_CARS];
} DUEL_DATA;

extern TRACK_LENGTH_DATA *data_8f9e70;

extern int func_49c5c0(void);
extern void func_49c900(int number_of_cars_beaten);
extern void func_4ec8b0(ENTITY *session);
extern int func_4f0980(void);
extern ENTITY *gameplay_get_player(int player);
extern int func_4f0aa0(const void *a, const void *b);
extern void func_4f0ca0(ENTITY *car, float a);
extern int func_4f1130(ENTITY *car, int number_of_laps);
extern void func_4f12a0(void);
extern ENTITY *gameplay_setup_next_car(ENTITY *car, int id, float distance, int a);
extern void func_4f16a0(ENTITY *winner, int number_of_players);
extern void func_4f1710(int player, int won, int position, float best_lap_time);
extern void func_52dac0(void (*function)(ENTITY *car, int unused));
extern void func_52fd80(int text, int position, int count, int a);
extern void func_52fee0(int text, int lap, int number_of_laps);
extern void func_52ff80(float lap_time, float last_lap_time, float best_lap_time);
extern void func_531430(ENTITY **cars, int number_of_cars);
extern void func_531730(ENTITY **cars, int number_of_cars);
extern void func_5320f0(wchar_t *text);
extern void set_gameplay_per_lap_function_ptr(void (*function)(ENTITY *car));
extern void set_gameplay_end_race_function_ptr(void (*function)(void));
extern void set_all_gameplay_function_ptrs_to_null(void);

void duel_per_lap(ENTITY *sender);
void duel_end_race(void);
void duel_generate_results(void);
void duel_overlay(ENTITY *car_en, int unused);

DUEL_DATA duel_data;

// FUNCTION: 0x4f2310
void initialise_duel_gameplay(void)
{
	ENTITY *session;
	ENTITY *car;
	int count;
	float distance;

	memset(&duel_data, 0, sizeof(duel_data));
	duel_data.number_of_opponents = 1;
	duel_data.number_of_cars = func_4f0980();
	duel_data.track_length = data_8f9e70->length;
	duel_data.number_of_players = func_49c5c0();
	duel_data.player_one = gameplay_get_player(0);
	func_4f12a0();
	session = get_session_entity();
	count = 0;
	car = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR);
	while (car)
	{
		int control_type = ((CAR_ENTITY *)car->data)->control_type;

		if (control_type == 2)
		{
			ENTITY *driver = fn_get_entity_parent[car->type][LIST_TYPE_CAR](car, LIST_TYPE_CAR);

			duel_data.opponent_ids[duel_data.number_of_ai_cars] = ((DRIVER_ENTITY *)driver->data)->data_2c;
			duel_data.number_of_ai_cars++;
		}
		duel_data.cars[count] = car;
		count++;
		car = fn_get_entity_child_succ[car->type][LIST_TYPE_SESSION_CAR](car, LIST_TYPE_SESSION_CAR);
	}
	distance = data_8f9e70->one_over_length * 20.0f;
	duel_data.opponents[0] = gameplay_setup_next_car(duel_data.player_one, duel_data.opponent_ids[duel_data.next_opponent], distance, 0);
	set_gameplay_per_lap_function_ptr(duel_per_lap);
	set_gameplay_end_race_function_ptr(duel_end_race);
	func_52dac0(duel_overlay);
}

// FUNCTION: 0x4f2450
void deinitialise_duel_gameplay(void)
{
	set_all_gameplay_function_ptrs_to_null();
}

// FUNCTION: 0x4f2460
void duel_per_lap(ENTITY *sender)
{
	int position = ((CAR_ENTITY *)sender->data)->position;

	if (position == 1)
	{
		if (sender == duel_data.player_one)
		{
			int loop;
			int opponent;
			float distance;
			float track_length;
			float lap_time;
			float best_lap_time;

			for (loop = 0; loop < duel_data.number_of_opponents; loop++)
			{
				func_4f0ca0(duel_data.opponents[loop], 2.0f);
				duel_data.number_of_cars_beaten++;
			}
			qsort(duel_data.cars, duel_data.number_of_cars, sizeof(ENTITY *), func_4f0aa0);
			func_531430(duel_data.cars, duel_data.number_of_opponents + 1);
			distance = 100.0f;
			track_length = data_8f9e70->length;
			duel_data.number_of_opponents++;
			for (opponent = 0; opponent < duel_data.number_of_opponents; opponent++)
			{
				duel_data.next_opponent++;
				if (duel_data.next_opponent >= duel_data.number_of_ai_cars)
					duel_data.next_opponent = 0;
				duel_data.opponents[opponent] = NULL;
				duel_data.opponents[opponent] = gameplay_setup_next_car(duel_data.player_one,
					duel_data.opponent_ids[duel_data.next_opponent], distance / track_length, 1);
				distance += 25.0f;
			}
			best_lap_time = ((CAR_ENTITY *)sender->data)->best_lap_time;
			lap_time = ((CAR_ENTITY *)sender->data)->lap_time;
			if (best_lap_time == 0.0f || lap_time < best_lap_time)
				((CAR_ENTITY *)sender->data)->best_lap_time = lap_time;
			if (duel_data.number_of_opponents > MAXIMUM_DUEL_LAPS)
			{
				duel_data.winner = duel_data.player_one;
				duel_data.won = 1;
				notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
			}
			else
				func_4f1130(sender, duel_data.number_of_cars - duel_data.number_of_players);
		}
		else
		{
			func_5320f0(get_text(0x229));
			duel_data.won = 1;
			notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
		}
	}
}

// FUNCTION: 0x4f2640
void duel_end_race(void)
{
	duel_generate_results();
	deinitialise_duel_gameplay();
}

// FUNCTION: 0x4f2650
void duel_generate_results(void)
{
	int position;
	float best_lap_time;
	int number_of_cars_beaten;

	func_4f16a0(duel_data.winner, duel_data.number_of_players);
	position = ((CAR_ENTITY *)duel_data.player_one->data)->position;
	best_lap_time = ((CAR_ENTITY *)duel_data.player_one->data)->best_lap_time;
	number_of_cars_beaten = 0;
	if (position > 1)
		number_of_cars_beaten = duel_data.number_of_opponents + 1 - position;
	number_of_cars_beaten += duel_data.number_of_cars_beaten;
	func_49c900(number_of_cars_beaten);
	func_4f1710(0, duel_data.won, position, best_lap_time);
	func_4ec8b0(get_session_entity());
}

// FUNCTION: 0x4f26c0
void duel_overlay(ENTITY *car_en, int unused)
{
	int position = ((CAR_ENTITY *)car_en->data)->position;
	int not_first;
	int lap;
	float lap_time;
	float last_lap_time;
	float best_lap_time;

	position = MIN(position, duel_data.number_of_opponents + 1);
	not_first = 0;
	if (position > 1)
		not_first = 1;
	func_52fd80(0x30a, position, duel_data.number_of_opponents + 1, not_first);
	lap = ((CAR_ENTITY *)car_en->data)->number_of_laps;
	lap = CLAMP(lap, 1, MAXIMUM_DUEL_LAPS);
	func_52fee0(0x306, lap, MAXIMUM_DUEL_LAPS);
	lap_time = ((CAR_ENTITY *)car_en->data)->lap_time;
	last_lap_time = ((CAR_ENTITY *)car_en->data)->last_lap_time;
	best_lap_time = ((CAR_ENTITY *)car_en->data)->best_lap_time;
	func_52ff80(lap_time, last_lap_time, best_lap_time);
	if (duel_data.show_opponents)
	{
		func_531730(duel_data.opponents, duel_data.number_of_opponents);
		duel_data.show_opponents = 0;
	}
}

// FUNCTION: 0x4f27a0
void show_duel_opponents(void)
{
	duel_data.show_opponents = 1;
}
