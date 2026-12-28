/* \fr3\source\appnet\netmem.c: the machines taking part in a network race, kept in a list, with the local machine and
   the server picked out. Names are ours. */

#include <string.h>
#include <debug.h>
#include <safemem.h>
#include <gamepool.h>
#include <ent_data.h>
#include <netgame.h>

extern void set_network_car_active(ENTITY *car, int x);
extern void set_network_race_machine_default_car(NETWORK_RACE_MACHINE *machine);
extern void set_network_race_machine_car(int a, int b, NETWORK_RACE_MACHINE *machine);
extern void send_local_network_race_participant(int x);
extern NETWORK_SESSION *get_network_race_session(void);
extern void get_gameflow_next_race_setup(void);

int number_of_network_race_machines = 0;
NETWORK_RACE_MACHINE *server_network_race_machine = 0;
NETWORK_RACE_MACHINE *local_network_race_machine = 0;
NETWORK_RACE_MACHINE *network_race_machines = 0;

void set_local_network_race_machine(NETWORK_RACE_MACHINE *machine);
void set_server_network_race_machine(NETWORK_RACE_MACHINE *machine);
void set_network_race_machine_state(int id, int state);

// FUNCTION: 0x493240
void network_race_machines_stub_493240(void)
{
}

// FUNCTION: 0x493250
void clear_network_race_machine_flags(void)
{
	NETWORK_RACE_MACHINE *machine;

	for (machine = network_race_machines; machine; machine = machine->next)
	{
		machine->received_flag = 0;
		machine->variables_received = 0;
		machine->variables = 0;
	}
}

// FUNCTION: 0x493270
void network_race_machines_stub_493270(void)
{
}

// FUNCTION: 0x493280
NETWORK_RACE_MACHINE *add_network_race_machine(NETWORK_MACHINE *network_machine, int server)
{
	NETWORK_RACE_MACHINE *machine;

	for (machine = network_race_machines; machine; machine = machine->next)
		if (network_machine == machine->machine)
			return 0;
	machine = safe_malloc_aligned_memory(get_game_memory_pool(0x17), sizeof(NETWORK_RACE_MACHINE), 0);
	memset(machine, 0, sizeof(NETWORK_RACE_MACHINE));
	machine->state = 5;
	machine->car_id = -1;
	machine->livery = 0;
	machine->machine = network_machine;
	machine->is_server = server;
	if (server)
		set_server_network_race_machine(machine);
	machine->prev = 0;
	machine->next = network_race_machines;
	if (network_race_machines)
		network_race_machines->prev = machine;
	network_race_machines = machine;
	number_of_network_race_machines++;
	return machine;
}

// FUNCTION: 0x493340
void remove_network_race_machine(NETWORK_RACE_MACHINE *machine)
{
	if (machine->prev)
		machine->prev->next = machine->next;
	if (machine->next)
		machine->next->prev = machine->prev;
	if (machine == network_race_machines)
		network_race_machines = machine->next;
	if (machine == local_network_race_machine)
		set_local_network_race_machine(0);
	else if (local_network_race_machine && local_network_race_machine->state == 2)
	{
		ENTITY *car = machine->car;

		if (car)
		{
			set_network_car_active(car, 0);
			((CAR_ENTITY *)car->data)->finished_flag = -2;
		}
	}
	if (machine == server_network_race_machine)
		set_server_network_race_machine(0);
	safe_free(get_game_memory_pool(0x17), machine);
	number_of_network_race_machines--;
}

// FUNCTION: 0x4933e0
void remove_all_network_race_machines(void)
{
	while (network_race_machines)
		remove_network_race_machine(network_race_machines);
}

// FUNCTION: 0x493400
NETWORK_RACE_MACHINE *get_network_race_machine_from_id(int id)
{
	NETWORK_RACE_MACHINE *machine;

	for (machine = network_race_machines; machine; machine = machine->next)
		if (id == machine->machine->id)
			break;
	return machine;
}

// FUNCTION: 0x493430
NETWORK_RACE_MACHINE *find_network_race_machine(NETWORK_MACHINE *network_machine)
{
	NETWORK_RACE_MACHINE *machine;

	for (machine = network_race_machines; machine; machine = machine->next)
		if (network_machine == machine->machine)
			break;
	return machine;
}

// FUNCTION: 0x493450
NETWORK_RACE_MACHINE *get_first_network_race_machine(void)
{
	return network_race_machines;
}

// FUNCTION: 0x493460
void clear_network_race_machine_cars(void)
{
	NETWORK_RACE_MACHINE *machine;

	for (machine = network_race_machines; machine; machine = machine->next)
		machine->car = 0;
}

// FUNCTION: 0x493480
int get_number_of_network_race_machines(void)
{
	return number_of_network_race_machines;
}

// FUNCTION: 0x493490
void set_local_network_race_machine(NETWORK_RACE_MACHINE *machine)
{
	local_network_race_machine = machine;
	if (machine)
		set_network_race_machine_default_car(machine);
}

// FUNCTION: 0x4934a0
NETWORK_RACE_MACHINE *get_local_network_race_machine(void)
{
	return local_network_race_machine;
}

// FUNCTION: 0x4934b0
int get_local_network_race_machine_id(void)
{
	return local_network_race_machine->machine->id;
}

// FUNCTION: 0x4934c0
void set_server_network_race_machine(NETWORK_RACE_MACHINE *machine)
{
	server_network_race_machine = machine;
}

// FUNCTION: 0x4934d0
NETWORK_RACE_MACHINE *get_server_network_race_machine(void)
{
	return server_network_race_machine;
}

// FUNCTION: 0x4934e0
void set_local_network_race_machine_state(int state)
{
	if (local_network_race_machine && state != local_network_race_machine->state)
	{
		int connection;

		set_network_race_machine_state(local_network_race_machine->machine->id, state);
		connection = get_network_connection_type();
		switch (connection)
		{
			case NETWORK_CONNECTION_SERVER:
				send_network_race_message(0, 9, local_network_race_machine->machine->id, &state, sizeof(state));
				break;
			case NETWORK_CONNECTION_CLIENT:
				{
					NETWORK_MACHINE *server = get_network_session_server(get_network_race_session());

					send_network_race_message(server, 9, local_network_race_machine->machine->id, &state, sizeof(state));
				}
				break;
			default:
#line 463 "\fr3\source\appnet\netmem.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Invalid network connection type %d", connection);
				break;
		}
	}
}

// FUNCTION: 0x4935b0
int get_local_network_race_machine_state(void)
{
	NETWORK_RACE_MACHINE *machine = get_local_network_race_machine();

	if (machine)
		return machine->state;
	return 0;
}

// FUNCTION: 0x4935c0
void set_network_race_machine_state(int id, int state)
{
	NETWORK_RACE_MACHINE *machine = get_network_race_machine_from_id(id);

	machine->state = state;
	if (state != 2)
	{
		ENTITY *car = machine->car;

		if (car)
		{
			set_network_car_active(car, 0);
			((CAR_ENTITY *)car->data)->finished_flag = -2;
		}
	}
}

// FUNCTION: 0x4935f0
int get_network_race_machine_state(int id)
{
	return get_network_race_machine_from_id(id)->state;
}

// FUNCTION: 0x493600
int all_network_race_clients_in_state(int state)
{
	NETWORK_RACE_MACHINE *machine;
	int count = 0;

	for (machine = network_race_machines; machine; machine = machine->next)
		if (state == machine->state && !machine->is_server)
			count++;
	if (count && count == number_of_network_race_machines - 1)
		return 1;
	return 0;
}

// FUNCTION: 0x493640
void set_network_race_machine_received(NETWORK_RACE_MACHINE *machine, int x)
{
	if (machine)
		machine->received_flag = x;
}

// FUNCTION: 0x493650
int get_network_race_machine_received(NETWORK_RACE_MACHINE *machine)
{
	if (machine)
		return machine->received_flag;
	return 0;
}

// FUNCTION: 0x493660
int get_network_race_clients_received(int *received)
{
	NETWORK_RACE_MACHINE *machine;
	int ready = 0;
	int count = 0;

	for (machine = network_race_machines; machine; machine = machine->next)
		if (!machine->is_server)
		{
			if (get_network_race_machine_received(machine))
				ready++;
			if (machine->variables_received)
				count++;
		}
	*received = count;
	return count == ready;
}

// FUNCTION: 0x4936b0
int local_network_race_machine_in_state(int state)
{
	NETWORK_RACE_MACHINE *machine = get_local_network_race_machine();

	if (machine && state == machine->state)
		return 1;
	return 0;
}

// FUNCTION: 0x4936d0
int server_network_race_machine_in_state(int state)
{
	return state == get_server_network_race_machine()->state;
}

// FUNCTION: 0x4936f0
void set_local_network_race_machine_car(int a, int b)
{
	NETWORK_RACE_MACHINE *machine = get_local_network_race_machine();

	if (machine)
	{
		set_network_race_machine_car(a, b, machine);
		send_local_network_race_participant(0);
	}
}

// FUNCTION: 0x493720
void reset_network_race_machine_states(void)
{
	NETWORK_RACE_MACHINE *machine;

	get_gameflow_next_race_setup();
	for (machine = network_race_machines; machine; machine = machine->next)
	{
		machine->car_id = -1;
		machine->livery = 0;
		if (machine->state == 3)
			machine->state = 5;
	}
	set_local_network_race_machine_state(5);
}
