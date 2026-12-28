/* Object 251: variables shared between the machines of a network race. Each machine has a list of them; the local
   machine's values are packed into one buffer for sending, and a received buffer is unpacked into the previous and
   latest copies of each variable. Sixteen slots come from a pool. Names are ours. */

#include <string.h>
#include <safemem.h>
#include <gamepool.h>
#include <netgame.h>

#define NUMBER_OF_NETWORK_VARIABLES 16

typedef struct NETWORK_VARIABLE_STRUCT
{
	void *data;
	void (*pack)(struct NETWORK_VARIABLE_STRUCT *variable);
	void (*update)(struct NETWORK_VARIABLE_STRUCT *variable);
	int copy_received;
	void *previous;
	void *latest;
	int size;
	float previous_time;
	float time;
	int update_type;
	int id;
	struct NETWORK_VARIABLE_STRUCT *next;
	struct NETWORK_VARIABLE_STRUCT *prev;
} NETWORK_VARIABLE;

/* the start of a message carrying a machine's variables */
typedef struct
{
	float time;
	char x4;
	unsigned char machine_id;
} NETWORK_VARIABLES_HEADER;

extern void set_network_car_active(void *x, int y);

int network_variables_initialised = 0;
NETWORK_VARIABLE *free_network_variables;
NETWORK_VARIABLE *network_variable_pool;

void add_network_variable_to_list(NETWORK_VARIABLE **list, NETWORK_VARIABLE *variable);

// FUNCTION: 0x493760
void initialise_network_variables(void)
{
	int i;

	network_variable_pool = safe_malloc_aligned_memory(get_game_memory_pool(0x3c), sizeof(NETWORK_VARIABLE) * NUMBER_OF_NETWORK_VARIABLES, 0);
	memset(network_variable_pool, 0, sizeof(NETWORK_VARIABLE) * NUMBER_OF_NETWORK_VARIABLES);
	free_network_variables = network_variable_pool;
	for (i = 0; i < NUMBER_OF_NETWORK_VARIABLES; i++)
	{
		if (i > 0)
			network_variable_pool[i].prev = &network_variable_pool[i - 1];
		if (i < NUMBER_OF_NETWORK_VARIABLES - 1)
			network_variable_pool[i].next = &network_variable_pool[i + 1];
	}
	network_variables_initialised = 1;
}

// FUNCTION: 0x493800
void reset_network_variables(void)
{
	if (network_variable_pool)
	{
		int i;

		for (i = 0; i < NUMBER_OF_NETWORK_VARIABLES; i++)
		{
			if (network_variable_pool[i].previous)
				safe_free(get_game_memory_pool(0x3c), network_variable_pool[i].previous);
			if (network_variable_pool[i].latest)
				safe_free(get_game_memory_pool(0x3c), network_variable_pool[i].latest);
			memset(&network_variable_pool[i], 0, sizeof(NETWORK_VARIABLE));
			if (i > 0)
				network_variable_pool[i].prev = &network_variable_pool[i - 1];
			if (i < NUMBER_OF_NETWORK_VARIABLES - 1)
				network_variable_pool[i].next = &network_variable_pool[i + 1];
		}
		free_network_variables = network_variable_pool;
	}
}

// FUNCTION: 0x4938d0
void deinitialise_network_variables(void)
{
	reset_network_variables();
	if (network_variable_pool)
	{
		safe_free(get_game_memory_pool(0x3c), network_variable_pool);
		network_variable_pool = 0;
		free_network_variables = 0;
	}
	network_variables_initialised = 0;
}

// FUNCTION: 0x493920
NETWORK_VARIABLE *get_free_network_variable(void)
{
	NETWORK_VARIABLE *variable = 0;

	if (free_network_variables)
	{
		variable = free_network_variables;
		free_network_variables = free_network_variables->next;
		free_network_variables->prev = 0;
		variable->next = 0;
		variable->prev = 0;
	}
	return variable;
}

// FUNCTION: 0x493960
void add_network_variable_to_list(NETWORK_VARIABLE **list, NETWORK_VARIABLE *variable)
{
	variable->prev = 0;
	variable->next = *list;
	*list = variable;
	if (variable->next)
		variable->next->prev = variable;
}

// FUNCTION: 0x493980
NETWORK_VARIABLE *add_network_variable(int machine_id, int id, void *data, int size, int copy_received)
{
	NETWORK_RACE_MACHINE *machine = get_network_race_machine_from_id(machine_id);

	if (machine)
	{
		NETWORK_VARIABLE *variable = get_free_network_variable();


		variable->id = id;
		variable->size = size;
		variable->data = data;
		variable->copy_received = copy_received;
		variable->pack = 0;
		variable->update_type = 2;
		variable->update = 0;
		variable->previous = safe_malloc_aligned_memory(get_game_memory_pool(0x3c), size, 0);
		memset(variable->previous, 0, size);
		variable->latest = safe_malloc_aligned_memory(get_game_memory_pool(0x3c), size, 0);
		memset(variable->latest, 0, size);
		add_network_variable_to_list((NETWORK_VARIABLE **)&machine->variables, variable);
		return variable;
	}
	return 0;
}

// FUNCTION: 0x493a20
void set_network_variable_pack_function(NETWORK_VARIABLE *variable, void (*pack)(NETWORK_VARIABLE *variable))
{
	variable->pack = pack;
}

// FUNCTION: 0x493a30
void set_network_variable_update_function(NETWORK_VARIABLE *variable, void (*update)(NETWORK_VARIABLE *variable), int type)
{
	variable->update = update;
	variable->update_type = type;
}

// FUNCTION: 0x493a40
int pack_network_variables(char *buffer, int unused)
{
	int size = 0;
	NETWORK_VARIABLE *variable;

	for (variable = get_local_network_race_machine()->variables; variable; variable = variable->next)
	{
		void *data;
		void *previous;

		if (variable->pack)
			variable->pack(variable);
		data = variable->data;
		previous = variable->previous;
		memcpy(previous, data, variable->size);
		memcpy(buffer + size, data, variable->size);
		size += variable->size;
	}
	return size;
}

// FUNCTION: 0x493ac0
void unpack_network_variables(NETWORK_VARIABLES_HEADER *header, char *buffer)
{
	NETWORK_RACE_MACHINE *machine = get_network_race_machine_from_id(header->machine_id);
	NETWORK_VARIABLE *variable;

	for (variable = machine->variables; variable; variable = variable->next)
	{
		void *data = variable->data;
		void *previous = variable->previous;
		void *latest = variable->latest;
		int size = variable->size;

		variable->previous_time = variable->time;
		variable->time = header->time;
		memcpy(previous, latest, size);
		memcpy(latest, buffer, size);
		buffer += size;
		if (!machine->variables_received)
		{
			memcpy(previous, latest, size);
			machine->variables_received = 1;
			set_network_car_active(machine->x4c, 1);
		}
		if (variable->copy_received)
			memcpy(data, latest, size);
	}
}

// FUNCTION: 0x493bc0
void update_received_network_variables(int machine_id)
{
	NETWORK_VARIABLE *variable;

	for (variable = get_network_race_machine_from_id(machine_id)->variables; variable; variable = variable->next)
		if (variable->update && variable->update_type == 3)
			variable->update(variable);
}

// FUNCTION: 0x493bf0
void update_remote_network_variables(void)
{
	NETWORK_RACE_MACHINE *local = get_local_network_race_machine();
	NETWORK_RACE_MACHINE *machine;

	for (machine = get_first_network_race_machine(); machine; machine = machine->next)
		if (machine != local)
		{
			NETWORK_VARIABLE *variable;

			for (variable = machine->variables; variable; variable = variable->next)
				if (variable->update && variable->update_type == 1)
					variable->update(variable);
		}
}
