/* The machines of a network race and the messages between them (0x492260-0x494000; the machine list is netmem.c, the
   shared variables netvar.c, the rest is not decompiled yet). Header and names are ours. */
#ifndef NETGAME_H
#define NETGAME_H

#include <network.h>

/* func_492a30: how this race is connected */
enum
{
	NETWORK_CONNECTION_NONE,
	NETWORK_CONNECTION_SERVER,
	NETWORK_CONNECTION_CLIENT
};

/* messages of a race, see func_4924e0 */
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
	int x00;
	int x04;
	int variables_received;
	NETWORK_MACHINE *machine;
	int state;
	int x14;
	int x18;
	int x1c;
	int race_data[11];
	void *x4c;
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

extern void func_4924e0(NETWORK_MACHINE *machine, int type, int id, void *data, int size);
extern int func_492a30(void);
extern void func_492aa0(void (*function)(int id, int laps_completed, float lap_time, float race_time, int finished));
extern void func_492ab0(void (*function)(RESULTS_MESSAGE *results));
extern void func_492ac0(void (*function)(LATENCIES_MESSAGE *latencies));
extern void func_492ad0(void (*function)(void));
extern void func_493070(NETWORK_MACHINE *machine);
extern NETWORK_RACE_MACHINE *func_493400(int id);
extern NETWORK_RACE_MACHINE *func_493450(void);
extern NETWORK_RACE_MACHINE *func_4934a0(void);
extern int func_4934b0(void);

#endif
