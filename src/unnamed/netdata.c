/* Network: packs the machines and players of a session into one block for the network, and unpacks it. Object 104,
   original range 0x434250-0x43450a. Names are ours. */

#include <network.h>
#include <safestr.h>

SESSION_DATA data_751310;

// FUNCTION: 0x434250
void func_434250(NETWORK_MACHINE *machine, MACHINE_DATA *data)
{
	NETWORK_PLAYER *player;
	int i = 0;

	data->id = machine->id;
	data->number_of_players = machine->number_of_players;
	for (player = func_432610(machine); player; player = func_432630(player))
	{
		data->players[i].id = player->id;
		data->players[i].x34 = player->x34;
		safe_wcscpy(data->players[i].name, 16, player->name);
		i++;
	}
}

// FUNCTION: 0x4342b0
MACHINE_DATA *func_4342b0(NETWORK_MACHINE *machine)
{
	NETWORK_PLAYER *player;
	int i = 0;

	data_751310.machines[0].id = machine->id;
	data_751310.machines[0].number_of_players = machine->number_of_players;
	for (player = func_432610(machine); player; player = func_432630(player))
	{
		data_751310.machines[0].players[i].id = player->id;
		data_751310.machines[0].players[i].x34 = player->x34;
		safe_wcscpy(data_751310.machines[0].players[i].name, 16, player->name);
		i++;
	}
	return &data_751310.machines[0];
}

// FUNCTION: 0x434330
SESSION_DATA *func_434330(NETWORK_SESSION *session, int id)
{
	NETWORK_MACHINE *machine;
	MACHINE_DATA *data = data_751310.machines;

	data_751310.number_of_machines = 0;
	data_751310.id = id;
	func_434250(func_431e10(session), data);
	machine = func_431ff0(session);
	data++;
	data_751310.number_of_machines++;
	for (; machine; machine = func_432010(session, machine))
		if (machine->state == MACHINE_STATE_CONNECTED)
		{
			func_434250(machine, data);
			data++;
			data_751310.number_of_machines++;
		}
	return &data_751310;
}

// FUNCTION: 0x4343c0
void func_4343c0(NETWORK_MACHINE *machine, void *void_data)
{
	int i;
	MACHINE_DATA *data = void_data;

	machine->id = data->id;
	for (i = 0; i < data->number_of_players; i++)
	{
		NETWORK_PLAYER *player = func_432d80(network_memory_pool);

		player->id = data->players[i].id;
		player->x34 = data->players[i].x34;
		safe_wcscpy(player->name, 16, data->players[i].name);
		func_432650(machine, player);
	}
}

// FUNCTION: 0x434450
void func_434450(NETWORK_SESSION *session, void *void_data)
{
	SESSION_DATA *data = void_data;
	MACHINE_DATA *machine_data = data->machines;
	NETWORK_MACHINE *machine;
	int i;

	session->local_machine->id = data->id;
	machine = func_431e10(session);
	func_4343c0(machine, machine_data);
	func_431e60(session, machine);
	func_431eb0(session, machine, 0);
	machine_data++;
	for (i = 1; i < data->number_of_machines; i++)
	{
		machine = func_432330();
		func_4343c0(machine, machine_data);
		func_431e60(session, machine);
		func_431eb0(session, machine, 0);
		machine_data++;
	}
}

// FUNCTION: 0x434500
void func_434500(NETWORK_MACHINE *machine, MACHINE_DATA *data)
{
	data->id = machine->id;
}
