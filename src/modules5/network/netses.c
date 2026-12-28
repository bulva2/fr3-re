/* \modules5\network\netses.c - network sessions, their players and machines. Original range 0x431b90-0x4322a6.
   Names are ours. */

#include <string.h>
#include <debug.h>
#include <network.h>
#include <safestr.h>

int get_network_session_old_player_count(NETWORK_SESSION *session);
NETWORK_PLAYER *get_network_session_first_player(NETWORK_SESSION *session);
NETWORK_PLAYER *get_network_session_first_old_player(NETWORK_SESSION *session);
NETWORK_PLAYER *get_network_session_next_player(NETWORK_SESSION *session, NETWORK_PLAYER *player);

NETWORK_SESSION network_sessions[16];
LIST unused_network_sessions;

// FUNCTION: 0x431b90
void initialise_network_sessions(void)
{
	int i;

	memset(network_sessions, 0, sizeof(network_sessions));
	initialise_list(&unused_network_sessions);

	for (i = 0; i < 16; i++)
	{
		initialise_list_node(&network_sessions[i].node, &network_sessions[i]);
		insert_list_node(&unused_network_sessions, &network_sessions[i].node, 0);
	}
}

// FUNCTION: 0x431bf0
void free_network_session(NETWORK_SESSION *session)
{
	if (session->node.list)
		remove_list_node(session->node.list, &session->node);
	insert_list_node(&unused_network_sessions, &session->node, 0);
}

// FUNCTION: 0x431c30
NETWORK_SESSION *get_unused_network_session(void)
{
	NETWORK_SESSION *session = 0;
	LIST_NODE *node = get_list_first_node(&unused_network_sessions);

	if (node)
	{
		remove_list_node(&unused_network_sessions, node);
		session = get_list_node_data(node);
	}
	return session;
}

// FUNCTION: 0x431c70
NETWORK_SESSION *create_network_session(void)
{
	NETWORK_SESSION *session = get_unused_network_session();

	if (session)
	{
		int i;

		initialise_pc_network_session(session);
		session->in_use = 1;

		for (i = 0; i < 10; i++)
			session->criteria[i] = 0;

		session->open_slots = 4;
		session->used_slots = 0;
		session->open_private_slots = 0;
		session->used_private_slots = 0;
		initialise_list(&session->players);
		initialise_list(&session->old_players);
		initialise_list(&session->machines);
	}
	return session;
}

// FUNCTION: 0x431cf0
int get_network_session_in_progress(NETWORK_SESSION *session)
{
	return session->in_progress;
}

// FUNCTION: 0x431d00
void set_network_session_in_progress(NETWORK_SESSION *session, int value)
{
	session->criteria[9] = session->in_progress = value;
}

// FUNCTION: 0x431d10
int get_network_session_criteria(NETWORK_SESSION *session, int index)
{
	return session->criteria[index];
}

// FUNCTION: 0x431d20
void set_network_session_criteria(NETWORK_SESSION *session, int index, int value)
{
	session->criteria[index] = value;
	session->criteria_changed = 1;
}

// FUNCTION: 0x431d30
int get_network_session_open_slots(NETWORK_SESSION *session)
{
	return session->open_slots;
}

// FUNCTION: 0x431d40
void set_network_session_open_slots(NETWORK_SESSION *session, int value)
{
	session->open_slots = value;
}

// FUNCTION: 0x431d50
int get_network_session_open_private_slots(NETWORK_SESSION *session)
{
	return session->open_private_slots;
}

// FUNCTION: 0x431d60
void set_network_session_open_private_slots(NETWORK_SESSION *session, int value)
{
	session->open_private_slots = value;
}

// FUNCTION: 0x431d70
int get_network_session_number_of_players(NETWORK_SESSION *session)
{
	return session->used_private_slots + session->used_slots;
}

// FUNCTION: 0x431d80
int get_network_session_maximum_players(NETWORK_SESSION *session)
{
	int total = session->open_private_slots + session->used_private_slots;

	total += session->open_slots;
	total += session->used_slots;
	return total;
}

// FUNCTION: 0x431da0
wchar_t *get_network_session_name(NETWORK_SESSION *session)
{
	return session->name;
}

// FUNCTION: 0x431db0
void set_network_session_name(NETWORK_SESSION *session, const wchar_t *name)
{
	safe_wcscpy(session->name, 16, name);
}

// FUNCTION: 0x431dd0
NETWORK_MACHINE *get_network_session_local_machine(NETWORK_SESSION *session)
{
	return session->local_machine;
}

// FUNCTION: 0x431de0
void set_network_session_local_machine(NETWORK_SESSION *session, NETWORK_MACHINE *machine)
{
	session->local_machine = machine;
	insert_list_node(&session->players, &get_network_machine_first_player(machine)->session_node, 0);
	session->open_slots--;
	session->used_slots++;
}

// FUNCTION: 0x431e10
NETWORK_MACHINE *get_network_session_server(NETWORK_SESSION *session)
{
	return session->server;
}

// FUNCTION: 0x431e20
void set_network_session_server(NETWORK_SESSION *session, NETWORK_MACHINE *machine)
{
	session->server = machine;
}

// FUNCTION: 0x431e30
NETWORK_MACHINE *get_network_session_machine(NETWORK_SESSION *session, int id)
{
	NETWORK_MACHINE *machine;

	for (machine = get_network_session_first_machine(session); machine; machine = get_network_session_next_machine(session, machine))
		if (id == machine->id)
			return machine;

	return 0;
}

// FUNCTION: 0x431e60
void add_network_session_machine(NETWORK_SESSION *session, NETWORK_MACHINE *machine)
{
	insert_list_node(&session->machines, &machine->node, get_list_last_node(&session->machines));
}

// FUNCTION: 0x431e90
void remove_network_session_machine(NETWORK_SESSION *session, NETWORK_MACHINE *machine)
{
	get_list_last_node(&session->machines);
	remove_list_node(&session->machines, &machine->node);
}

// FUNCTION: 0x431eb0
void add_network_session_players(NETWORK_SESSION *session, NETWORK_MACHINE *machine, int private_slot)
{
	LIST_NODE *last;
	NETWORK_PLAYER *player;
	NETWORK_PLAYER *next;

	machine->time_since_received = 0.0f;
	set_network_machine_state(machine, MACHINE_STATE_CONNECTED);
	last = get_list_last_node(&session->players);

	for (player = get_network_machine_first_player(machine); player; player = next)
	{
		if (private_slot)
		{
			session->open_private_slots--;
			session->used_private_slots++;
		}
		else
		{
			session->open_slots--;
			session->used_slots++;
		}
		next = get_network_machine_next_player(player);
		insert_list_node(&session->players, &player->session_node, last);
	}
}

// FUNCTION: 0x431f40
void remove_network_session_players(NETWORK_SESSION *session, NETWORK_MACHINE *machine)
{
	NETWORK_PLAYER *player;
	NETWORK_PLAYER *next;

	set_network_machine_state(machine, MACHINE_STATE_LEAVING);

	for (player = get_network_machine_first_player(machine); player; player = next)
	{
		next = get_network_machine_next_player(player);
		session->open_slots++;
		session->used_slots--;
		remove_list_node(&session->players, &player->session_node);

		while (get_network_session_old_player_count(session) >= 10)
		{
			NETWORK_PLAYER *old = get_list_node_data(get_list_last_node(&session->old_players));

			remove_list_node(&session->old_players, &old->session_node);
			old->in_use = 0;
		}

		insert_list_node(&session->old_players, &player->session_node, 0);
		remove_network_machine_player(player->machine, player);
	}
}

// FUNCTION: 0x431ff0
NETWORK_MACHINE *get_network_session_first_machine(NETWORK_SESSION *session)
{
	LIST_NODE *node = get_list_first_node(&session->machines);
	NETWORK_MACHINE *machine = 0;

	if (node)
		machine = get_list_node_data(node);
	return machine;
}

// FUNCTION: 0x432010
NETWORK_MACHINE *get_network_session_next_machine(NETWORK_SESSION *session, NETWORK_MACHINE *machine)
{
	NETWORK_MACHINE *next = 0;
	LIST_NODE *node = get_list_next_node(&machine->node);

	if (node)
		next = get_list_node_data(node);
	return next;
}

// FUNCTION: 0x432030
int get_network_session_player_count(NETWORK_SESSION *session)
{
	return get_list_count(&session->players);
}

// FUNCTION: 0x432040
int get_network_session_old_player_count(NETWORK_SESSION *session)
{
	return get_list_count(&session->old_players);
}

// FUNCTION: 0x432050
NETWORK_PLAYER *get_network_session_first_player(NETWORK_SESSION *session)
{
	LIST_NODE *node = get_list_first_node(&session->players);
	NETWORK_PLAYER *player = 0;

	if (node)
		player = get_list_node_data(node);
	return player;
}

// FUNCTION: 0x432070
NETWORK_PLAYER *get_network_session_first_old_player(NETWORK_SESSION *session)
{
	LIST_NODE *node = get_list_first_node(&session->old_players);
	NETWORK_PLAYER *player = 0;

	if (node)
		player = get_list_node_data(node);
	return player;
}

// FUNCTION: 0x432090
NETWORK_PLAYER *get_network_session_next_player(NETWORK_SESSION *session, NETWORK_PLAYER *player)
{
	NETWORK_PLAYER *next = 0;
	LIST_NODE *node = get_list_next_node(&player->session_node);

	if (node)
		next = get_list_node_data(node);
	return next;
}

// FUNCTION: 0x4320b0
NETWORK_PLAYER *get_network_session_player_from_id(NETWORK_SESSION *session, int list_type, __int64 id)
{
	NETWORK_PLAYER *player;

	if (list_type == 1)
		player = get_network_session_first_player(session);
	else if (list_type == 2)
		player = get_network_session_first_old_player(session);
	else
	{
#line 826 "\modules5\network\netses.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Bad player list type");
	}

	while (player)
	{
		if (player->id == id)
			return player;
		player = get_network_session_next_player(session, player);
	}

	return 0;
}

// FUNCTION: 0x432130
void remove_all_network_session_players(NETWORK_SESSION *session)
{
	NETWORK_PLAYER *player;
	NETWORK_PLAYER *next;

	for (player = get_network_session_first_old_player(session); player; player = next)
	{
		next = get_network_session_next_player(session, player);
		remove_list_node(&session->old_players, &player->session_node);
		player->in_use = 0;
	}

	for (player = get_network_session_first_player(session); player; player = next)
	{
		next = get_network_session_next_player(session, player);
		remove_list_node(&session->players, &player->session_node);
		player->in_use = 0;
	}
}

// FUNCTION: 0x4321b0
void destroy_network_session_machines(NETWORK_SESSION *session)
{
	NETWORK_MACHINE *machine;
	NETWORK_MACHINE *next_machine;

	for (machine = get_network_session_first_machine(session); machine; machine = next_machine)
	{
		NETWORK_PLAYER *player;
		NETWORK_PLAYER *next;

		next_machine = get_network_session_next_machine(session, machine);

		for (player = get_network_machine_first_player(machine); player; player = next)
		{
			next = get_network_machine_next_player(player);
			remove_list_node(&machine->players, &player->machine_node);
			player->in_use = 0;
		}

		remove_list_node(&session->machines, &machine->node);
		destroy_network_machine(machine);
	}
}

// FUNCTION: 0x432240
void network_stub_432240(void)
{
}

// FUNCTION: 0x432250
int pack_network_session_criteria(NETWORK_SESSION *session, void *data)
{
	memcpy(data, session->criteria, sizeof(session->criteria));
	return sizeof(session->criteria);
}

// FUNCTION: 0x432280
int unpack_network_session_criteria(NETWORK_SESSION *session, const void *data)
{
	memcpy(session->criteria, data, sizeof(session->criteria));
	return sizeof(session->criteria);
}
