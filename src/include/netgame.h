/* The machines of a network race and the messages between them (0x492260-0x494000; the machine list is netmem.c, the
   shared variables netvar.c, the rest is not decompiled yet). Header and names are ours. */
#ifndef NETGAME_H
#define NETGAME_H

#include <network.h>

/* get_network_connection_type: how this race is connected */
enum
{
	NETWORK_CONNECTION_NONE,
	NETWORK_CONNECTION_SERVER,
	NETWORK_CONNECTION_CLIENT
};

/* messages of a race, see send_network_race_message */
enum
{
	NETWORK_RACE_MESSAGE_LATENCIES = 12,
	NETWORK_RACE_MESSAGE_LAP,
	NETWORK_RACE_MESSAGE_RESULTS,
	NETWORK_RACE_MESSAGE_FINISHED
};

#define MAXIMUM_RACE_MACHINES 6

typedef struct NETWORK_RACE_MACHINE_STRUCT
{
	int is_server;
	int received_flag;
	int variables_received;
	NETWORK_MACHINE *machine;
	int state;
	int start_position;
	int car_id;
	int livery;
	int race_data[11];
	void *car;
	void *variables;		/* NETWORK_VARIABLE list, netvar.c */
	struct NETWORK_RACE_MACHINE_STRUCT *next;
	struct NETWORK_RACE_MACHINE_STRUCT *prev;
} NETWORK_RACE_MACHINE;

/* a client's lap */
typedef struct
{
	int laps_completed;
	float lap_time;
	float race_time;
	int finished;
} LAP_MESSAGE;

typedef struct
{
	int count;
	int ids[MAXIMUM_RACE_MACHINES];
	int latencies[MAXIMUM_RACE_MACHINES];
} LATENCIES_MESSAGE;

typedef struct
{
	int count;
	int ids[MAXIMUM_RACE_MACHINES];
	int positions[MAXIMUM_RACE_MACHINES];
	float times[MAXIMUM_RACE_MACHINES];
} RESULTS_MESSAGE;

extern void send_network_race_message(NETWORK_MACHINE *machine, int type, int id, void *data, int size);
extern int get_network_connection_type(void);
extern void set_network_race_lap_function(void (*function)(int id, int laps_completed, float lap_time, float race_time, int finished));
extern void set_network_race_finishing_positions_function(void (*function)(RESULTS_MESSAGE *results));
extern void set_network_race_player_rankings_function(void (*function)(LATENCIES_MESSAGE *latencies));
extern void set_network_race_end_race_function(void (*function)(void));
extern void send_network_race_finished(NETWORK_MACHINE *machine);
extern NETWORK_RACE_MACHINE *get_network_race_machine_from_id(int id);
extern NETWORK_RACE_MACHINE *get_first_network_race_machine(void);
extern NETWORK_RACE_MACHINE *get_local_network_race_machine(void);
extern int get_local_network_race_machine_id(void);

#endif
