/* Network: packs the machines and players of a session into one block for the network, and unpacks it. Object 104,
   original range 0x434250-0x43450a. Names are ours. */

#include <network.h>
#include <safestr.h>

SESSION_DATA network_session_data;

// FUNCTION: 0x434250
void pack_network_machine(NETWORK_MACHINE *machine, MACHINE_DATA *data)
{
	NETWORK_PLAYER *player;
	int i = 0;

	data->id = machine->id;
	data->number_of_players = machine->number_of_players;

	for (player = get_network_machine_first_player(machine); player; player = get_network_machine_next_player(player))
	{
		data->players[i].id = player->id;
		data->players[i].user_value = player->user_value;
		safe_wcscpy(data->players[i].name, 16, player->name);
		i++;
	}
}

// FUNCTION: 0x4342b0
MACHINE_DATA *pack_local_network_machine(NETWORK_MACHINE *machine)
{
	NETWORK_PLAYER *player;
	int i = 0;

	network_session_data.machines[0].id = machine->id;
	network_session_data.machines[0].number_of_players = machine->number_of_players;

	for (player = get_network_machine_first_player(machine); player; player = get_network_machine_next_player(player))
	{
		network_session_data.machines[0].players[i].id = player->id;
		network_session_data.machines[0].players[i].user_value = player->user_value;
		safe_wcscpy(network_session_data.machines[0].players[i].name, 16, player->name);
		i++;
	}

	return &network_session_data.machines[0];
}

// FUNCTION: 0x434330
SESSION_DATA *pack_network_session(NETWORK_SESSION *session, int id)
{
	NETWORK_MACHINE *machine;
	MACHINE_DATA *data = network_session_data.machines;

	network_session_data.number_of_machines = 0;
	network_session_data.id = id;
	pack_network_machine(get_network_session_server(session), data);
	machine = get_network_session_first_machine(session);
	data++;
	network_session_data.number_of_machines++;

	for (; machine; machine = get_network_session_next_machine(session, machine))
		if (machine->state == MACHINE_STATE_CONNECTED)
		{
			pack_network_machine(machine, data);
			data++;
			network_session_data.number_of_machines++;
		}

	return &network_session_data;
}

// FUNCTION: 0x4343c0
void unpack_network_machine(NETWORK_MACHINE *machine, void *void_data)
{
	int i;
	MACHINE_DATA *data = void_data;

	machine->id = data->id;

	for (i = 0; i < data->number_of_players; i++)
	{
		NETWORK_PLAYER *player = create_network_player(network_memory_pool);

		player->id = data->players[i].id;
		player->user_value = data->players[i].user_value;
		safe_wcscpy(player->name, 16, data->players[i].name);
		add_network_machine_player(machine, player);
	}
}

// FUNCTION: 0x434450
void unpack_network_session(NETWORK_SESSION *session, void *void_data)
{
	SESSION_DATA *data = void_data;
	MACHINE_DATA *machine_data = data->machines;
	NETWORK_MACHINE *machine;
	int i;

	session->local_machine->id = data->id;
	machine = get_network_session_server(session);
	unpack_network_machine(machine, machine_data);
	add_network_session_machine(session, machine);
	add_network_session_players(session, machine, 0);
	machine_data++;

	for (i = 1; i < data->number_of_machines; i++)
	{
		machine = create_network_machine();
		unpack_network_machine(machine, machine_data);
		add_network_session_machine(session, machine);
		add_network_session_players(session, machine, 0);
		machine_data++;
	}
}

// FUNCTION: 0x434500
void pack_network_machine_id(NETWORK_MACHINE *machine, MACHINE_DATA *data)
{
	data->id = machine->id;
}
