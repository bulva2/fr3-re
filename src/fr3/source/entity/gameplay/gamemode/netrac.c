/* \fr3\source\entity\gameplay\gamemode\netrac.c: the network race. The server collects the laps and times of every machine
   and sends out the standings. File name from the error messages, the other names are ours. */

#include <stddef.h>
#include <string.h>
#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <gameflow.h>
#include <gf_extrn.h>
#include <netgame.h>
#include <safestr.h>
#include <ui_inter.h>
#include <gp_misc.h>

#define TIME_TO_FINISH 90.0f			/* what the others get after the first car */

typedef struct
{
	wchar_t name[16];
	int id;
	int latency;
	int position;
	float time;
} STANDING;

typedef struct
{
	int finished;
	int everyone_finished;
	int number_of_laps;
	int winner;
	int number_of_machines;
	int number_retired;
	int number_finished;
	float time_left;
	int x20[6];
	int connection_type;
} NETWORK_RACE;

extern int get_gameflow_number_of_laps(void);
extern int get_gameflow_number_of_cars(void);
extern int get_gameflow_current_ui_module_type(void);
extern void set_gameflow_race_results_player_won_flag(int won);
extern void update_race_results_standings(void);
extern void insert_session_lap_times_into_highscores(ENTITY *session);
extern void give_car_to_player(ENTITY *car);
extern void bubble_sort(void *data, int count, int size, int (*compare)(STANDING *a, STANDING *b));
extern void set_hud_gameplay_function_ptr(void (*function)(ENTITY *car, int unused));
extern void hud_draw_position(int text, int position, int count, int a);
extern void hud_draw_lap(int text, int lap, int number_of_laps);
extern void hud_draw_lap_times(float lap_time, float last_lap_time, float best_lap_time);
extern void set_gameplay_per_lap_function_ptr(void (*function)(ENTITY *car));
extern void set_gameplay_per_frame_function_ptr(void (*function)(void));
extern void set_gameplay_end_race_function_ptr(void (*function)(void));
extern void set_all_gameplay_function_ptrs_to_null(void);
extern ENTITY *get_gameplay_entity(void);

void deinitialise_network_race(void);
void update_network_race_server(void);
void update_network_race_client(void);
void count_network_race_cars(void);
int get_network_race_machine_finished(int id);
void end_network_race_server(void);
void end_network_race_client(void);
void network_race_lap(ENTITY *car);
void finish_network_race(void);
void set_network_race_winner(void);
void reset_network_race_machines(void);
void receive_network_race_results(RESULTS_MESSAGE *results);
void set_standing(int id, int position, float time);
void receive_network_race_latencies(LATENCIES_MESSAGE *latencies);
void set_standing_latency(int id, int latency);
void receive_network_race_end(void);
void receive_network_race_lap(int id, int laps_completed, float lap_time, float race_time, int finished);
void check_network_race_finished(void);
void set_standing_time(int id, float time);
void sort_standings(void);
int compare_standings(STANDING *a, STANDING *b);
void send_network_race_results(void);
void draw_network_race(ENTITY *car, int unused);

int number_of_standings = 0;
STANDING standings[MAXIMUM_RACE_MACHINES];
NETWORK_RACE network_race;

// FUNCTION: 0x4f69c0
void initialise_network_race(void)
{
	memset(&network_race, 0, sizeof(network_race));
	network_race.winner = -1;
	network_race.number_of_laps = get_gameflow_number_of_laps();
	network_race.connection_type = get_network_connection_type();
	network_race.number_of_machines = get_gameflow_number_of_cars();
	reset_network_race_machines();
	set_gameplay_per_lap_function_ptr(network_race_lap);
	switch (network_race.connection_type)
	{
		case NETWORK_CONNECTION_CLIENT:
			set_network_race_finishing_positions_function(receive_network_race_results);
			set_network_race_player_rankings_function(receive_network_race_latencies);
			set_network_race_end_race_function(receive_network_race_end);
			set_gameplay_per_frame_function_ptr(update_network_race_client);
			set_gameplay_end_race_function_ptr(end_network_race_client);
			break;
		case NETWORK_CONNECTION_SERVER:
			set_network_race_lap_function(receive_network_race_lap);
			set_gameplay_per_frame_function_ptr(update_network_race_server);
			set_gameplay_end_race_function_ptr(end_network_race_server);
			break;
		default:
#line 183 "\fr3\source\entity\gameplay\gamemode\netrac.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid NETWORK_CONNECTION_TYPE %d", network_race.connection_type);
			break;
	}
	set_hud_gameplay_function_ptr(draw_network_race);
}

// FUNCTION: 0x4f6ab0
void deinitialise_network_race(void)
{
	set_all_gameplay_function_ptrs_to_null();
}

// FUNCTION: 0x4f6ac0
void update_network_race_server(void)
{
	if (network_race.time_left > 0.0f)
	{
		network_race.time_left -= game_delta_time;
		network_race.time_left = network_race.time_left < 0.0f ? 0.0f : network_race.time_left;
		if (network_race.time_left == 0.0f)
		{
			ENTITY *session = get_session_entity();
			int data_50 = ((SESSION_ENTITY *)session->data)->ingame_paused_flag;

			if (data_50 && get_gameflow_gameflow_type() == 6)
			{
				if (get_gameflow_current_ui_module_type() == UI_MODULE_PAUSE_OPTIONS_PLAYER_1)
				{
					stop_ui_module(get_gameflow_current_ui_module_type());
					gameflow_unpause_race();
					notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
				}
			}
			else
				notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
		}
	}
	check_network_race_finished();
	if (network_race.everyone_finished)
		notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
}

// FUNCTION: 0x4f6ba0
void update_network_race_client(void)
{
	NETWORK_RACE_MACHINE *machine;

	network_race.number_of_machines = 0;
	for (machine = get_first_network_race_machine(); machine; machine = machine->next)
	{
		if (machine->state == 2)
			network_race.number_of_machines++;
	}
	count_network_race_cars();
}

// FUNCTION: 0x4f6bd0
void count_network_race_cars(void)
{
	ENTITY *session;
	ENTITY *car;
	int number_of_cars;
	int number_finished;

	network_race.number_retired = 0;
	network_race.number_finished = 0;
	number_of_cars = 0;
	number_finished = 0;
	session = get_session_entity();
	if (!session)
		return;
	car = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR);
	while (car)
	{
		number_of_cars++;
		if (get_network_race_machine_finished(((CAR_ENTITY *)car->data)->machine_id)
			&& ((CAR_ENTITY *)car->data)->control_type == 2)
			number_finished++;
		car = fn_get_entity_child_succ[car->type][LIST_TYPE_SESSION_CAR](car, LIST_TYPE_SESSION_CAR);
	}
	if (number_of_cars > network_race.number_of_machines)
	{
		network_race.number_finished = number_finished;
		network_race.number_retired = number_of_cars - network_race.number_of_machines;
	}
}

// FUNCTION: 0x4f6c80
int get_network_race_machine_finished(int id)
{
	int i;

	for (i = 0; i < MAXIMUM_RACE_MACHINES; i++)
	{
		if (standings[i].id == id)
		{
			if (standings[i].position > -1)
				return 1;
			break;
		}
	}
	return 0;
}

// FUNCTION: 0x4f6cc0
void end_network_race_server(void)
{
	finish_network_race();
	deinitialise_network_race();
}

// FUNCTION: 0x4f6cd0
void end_network_race_client(void)
{
	finish_network_race();
	deinitialise_network_race();
}

// FUNCTION: 0x4f6ce0
void network_race_lap(ENTITY *car)
{
	int control_type = ((CAR_ENTITY *)car->data)->control_type;
	int finished = ((CAR_ENTITY *)car->data)->finished_flag;

	if ((control_type == 5 || control_type == 1) && !finished)
	{
		int lap = ((CAR_ENTITY *)car->data)->number_of_laps;
		float lap_time;
		float race_time;

		lap++;
		((CAR_ENTITY *)car->data)->number_of_laps = lap;
		lap_time = ((CAR_ENTITY *)car->data)->lap_time;
		((CAR_ENTITY *)car->data)->last_lap_time = lap_time;
		gameplay_update_best_lap(car);
		race_time = ((CAR_ENTITY *)car->data)->race_time;
		if (lap > network_race.number_of_laps)
		{
			network_race.finished = 1;
			((CAR_ENTITY *)car->data)->finished_flag = 1;
			give_car_to_player(car);
			finished = 1;
			if (network_race.connection_type == NETWORK_CONNECTION_SERVER)
				notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
		}
		switch (network_race.connection_type)
		{
			default:
#line 562 "\fr3\source\entity\gameplay\gamemode\netrac.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unhandled network connection type");
				break;
			case NETWORK_CONNECTION_CLIENT:
			{
				LAP_MESSAGE message;
				int id = get_local_network_race_machine()->machine->id;

				message.laps_completed = lap - 2;
				message.lap_time = lap_time;
				message.race_time = race_time;
				message.finished = finished;
				send_network_race_message(NULL, NETWORK_RACE_MESSAGE_LAP, id, &message, sizeof(message));
				break;
			}
			case NETWORK_CONNECTION_SERVER:
				receive_network_race_lap(0, lap - 2, lap_time, race_time, finished);
				break;
		}
		((CAR_ENTITY *)car->data)->lap_time = 0.0f;
	}
}

// FUNCTION: 0x4f6e20
void finish_network_race(void)
{
	insert_session_lap_times_into_highscores(get_session_entity());
	set_network_race_winner();
}

// FUNCTION: 0x4f6e30
void set_network_race_winner(void)
{
	if (network_race.winner != -1)
	{
		if (network_race.winner == get_local_network_race_machine()->machine->id)
			set_gameflow_race_results_player_won_flag(1);
		else
			set_gameflow_race_results_player_won_flag(0);
	}
}

// FUNCTION: 0x4f6e70
void reset_network_race_machines(void)
{
	NETWORK_RACE_MACHINE *machine;

	for (machine = get_first_network_race_machine(); machine; machine = machine->next)
		memset(machine->race_data, 0, sizeof(machine->race_data));
}

// FUNCTION: 0x4f6ea0
int get_number_of_standings(void)
{
	return number_of_standings;
}

// FUNCTION: 0x4f6eb0
int get_standing_id(int index)
{
	return standings[index].id;
}

// FUNCTION: 0x4f6ed0
int get_standing_position(int index)
{
	return standings[index].position;
}

// FUNCTION: 0x4f6ef0
int get_standing_latency(int index)
{
	return standings[index].latency;
}

// FUNCTION: 0x4f6f10
float get_standing_time(int index)
{
	return standings[index].time;
}

// FUNCTION: 0x4f6f30
wchar_t *get_standing_name(int index)
{
	return standings[index].name;
}

/* The time of a machine that didn't finish is its position, negative. */
// FUNCTION: 0x4f6f50
void receive_network_race_results(RESULTS_MESSAGE *results)
{
	int i;

	if (!number_of_standings)
		number_of_standings = results->count;
	for (i = 0; i < results->count; i++)
	{
		int id = results->ids[i];
		int position = results->positions[i];
		float time = results->times[i];

		if (time == 0.0f)
			time = -position;
		set_standing(id, position, time);
	}
	set_network_race_winner();
	update_race_results_standings();
}

// FUNCTION: 0x4f6fd0
void set_standing(int id, int position, float time)
{
	int i;

	for (i = 0; i < MAXIMUM_RACE_MACHINES; i++)
	{
		if (standings[i].id == id)
		{
			standings[i].position = position;
			standings[i].time = time;
			if (position == 1)
				network_race.winner = id;
			break;
		}
	}
}

// FUNCTION: 0x4f7020
void receive_network_race_latencies(LATENCIES_MESSAGE *latencies)
{
	int i;

	if (!number_of_standings)
		number_of_standings = latencies->count;
	for (i = 0; i < latencies->count; i++)
	{
		int id = latencies->ids[i];
		int latency = latencies->latencies[i];

		set_standing_latency(id, latency);
	}
}

// FUNCTION: 0x4f7060
void set_standing_latency(int id, int latency)
{
	int i;

	for (i = 0; i < MAXIMUM_RACE_MACHINES; i++)
	{
		if (standings[i].id == id)
		{
			standings[i].latency = latency;
			break;
		}
	}
}

// FUNCTION: 0x4f7090
void receive_network_race_end(void)
{
	notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
}

// FUNCTION: 0x4f70b0
void receive_network_race_lap(int id, int laps_completed, float lap_time, float race_time, int finished)
{
	NETWORK_RACE_MACHINE *machine = get_network_race_machine_from_id(id);

	if (finished == 1)
	{
		set_standing_time(id, race_time);
		if (network_race.time_left == 0.0f)
			network_race.time_left = TIME_TO_FINISH;
		sort_standings();
		send_network_race_results();
		if (machine)
			send_network_race_finished(machine->machine);
		check_network_race_finished();
	}
}

// FUNCTION: 0x4f7110
void check_network_race_finished(void)
{
	NETWORK_RACE_MACHINE *machine;

	network_race.everyone_finished = 1;
	network_race.number_of_machines = 0;
	for (machine = get_first_network_race_machine(); machine; machine = machine->next)
	{
		if (machine->state == 2)
		{
			if (machine->race_data[0] != 1)
				network_race.everyone_finished = 0;
			network_race.number_of_machines++;
		}
	}
	count_network_race_cars();
}

// FUNCTION: 0x4f7160
void initialise_standings(void)
{
	NETWORK_RACE_MACHINE *machine;
	int i;

	memset(standings, 0, sizeof(STANDING));
	i = 0;
	for (machine = get_first_network_race_machine(); machine; machine = machine->next)
	{
		int id = machine->machine->id;

		safe_wcscpy(standings[i].name, 16, get_network_machine_first_player(machine->machine)->name);
		standings[i].id = id;
		standings[i].position = -1;
		standings[i].latency = -1;
		standings[i].time = 0.0f;
		i++;
	}
	number_of_standings = i;
}

// FUNCTION: 0x4f7200
void set_standing_time(int id, float time)
{
	int i;

	for (i = 0; i < MAXIMUM_RACE_MACHINES; i++)
	{
		if (standings[i].id == id)
		{
			standings[i].time = time;
			break;
		}
	}
}

// FUNCTION: 0x4f7240
void sort_standings(void)
{
	int i;

	bubble_sort(standings, number_of_standings, sizeof(STANDING), compare_standings);
	for (i = 0; i < number_of_standings; i++)
	{
		if (i == 0)
			network_race.winner = standings[i].id;
		standings[i].position = i + 1;
	}
	set_network_race_winner();
	update_race_results_standings();
}

/* Whether a comes before b: machines without a time go last. */
// FUNCTION: 0x4f72b0
int compare_standings(STANDING *a, STANDING *b)
{
	unsigned char before = b->time == 0.0f || (a->time != 0.0f && a->time < b->time);

	return before;
}

// FUNCTION: 0x4f72e0
void send_network_race_results(void)
{
	RESULTS_MESSAGE message;
	int i;
	int id;

	memset(&message, 0, sizeof(message));
	message.count = number_of_standings;
	for (i = 0; i < number_of_standings; i++)
	{
		message.ids[i] = standings[i].id;
		message.times[i] = standings[i].time;
		message.positions[i] = standings[i].position;
		if (message.times[i] == 0.0f)
			message.times[i] = -message.positions[i];
	}
	id = get_local_network_race_machine_id();
	send_network_race_message(NULL, NETWORK_RACE_MESSAGE_RESULTS, id, &message, sizeof(message));
}

// FUNCTION: 0x4f7380
void send_network_race_latencies(void)
{
	LATENCIES_MESSAGE message;
	int i;
	int id;

	memset(&message, 0, sizeof(message));
	message.count = number_of_standings;
	for (i = 0; i < number_of_standings; i++)
	{
		message.ids[i] = standings[i].id;
		message.latencies[i] = standings[i].latency > 0 ? standings[i].latency : 0;
	}
	id = get_local_network_race_machine_id();
	send_network_race_message(NULL, NETWORK_RACE_MESSAGE_LATENCIES, id, &message, sizeof(message));
}

// FUNCTION: 0x4f7400
void draw_network_race(ENTITY *car, int unused)
{
	int finished = ((CAR_ENTITY *)car->data)->finished_flag;
	int lap;
	int position;
	float lap_time;
	float last_lap_time;
	float best_lap_time;

	if (finished == 1)
		return;
	position = ((CAR_ENTITY *)car->data)->position;
	hud_draw_position(0x30a, network_race.number_finished + position, network_race.number_of_machines + network_race.number_retired, 0);
	lap = ((CAR_ENTITY *)car->data)->number_of_laps;
	lap = lap < 1 ? 1 : lap > network_race.number_of_laps ? network_race.number_of_laps : lap;
	hud_draw_lap(0x306, lap, network_race.number_of_laps);
	lap_time = ((CAR_ENTITY *)car->data)->lap_time;
	last_lap_time = ((CAR_ENTITY *)car->data)->last_lap_time;
	best_lap_time = ((CAR_ENTITY *)car->data)->best_lap_time;
	hud_draw_lap_times(lap_time, last_lap_time, best_lap_time);
}
