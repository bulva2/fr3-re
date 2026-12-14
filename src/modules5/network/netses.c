/* \modules5\network\netses.c - network sessions, their players and machines. Original range 0x431b90-0x4322a6.
   Names are ours. */

#include <string.h>
#include <debug.h>
#include <network.h>
#include <safestr.h>

int func_432040(NETWORK_SESSION *session);
NETWORK_PLAYER *func_432050(NETWORK_SESSION *session);
NETWORK_PLAYER *func_432070(NETWORK_SESSION *session);
NETWORK_PLAYER *func_432090(NETWORK_SESSION *session, NETWORK_PLAYER *player);

NETWORK_SESSION network_sessions[16];
LIST unused_network_sessions;

// FUNCTION: 0x431b90
void func_431b90(void)
{
	int i;

	memset(network_sessions, 0, sizeof(network_sessions));
	func_42f020(&unused_network_sessions);
	for (i = 0; i < 16; i++)
	{
		func_42f040(&network_sessions[i].node, &network_sessions[i]);
		func_42f090(&unused_network_sessions, &network_sessions[i].node, 0);
	}
}

// FUNCTION: 0x431bf0
void func_431bf0(NETWORK_SESSION *session)
{
	if (session->node.list)
		func_42f0d0(session->node.list, &session->node);
	func_42f090(&unused_network_sessions, &session->node, 0);
}

// FUNCTION: 0x431c30
NETWORK_SESSION *func_431c30(void)
{
	NETWORK_SESSION *session = 0;
	LIST_NODE *node = func_42f120(&unused_network_sessions);

	if (node)
	{
		func_42f0d0(&unused_network_sessions, node);
		session = func_42f060(node);
	}
	return session;
}

// FUNCTION: 0x431c70
NETWORK_SESSION *func_431c70(void)
{
	NETWORK_SESSION *session = func_431c30();

	if (session)
	{
		int i;

		func_433be0(session);
		session->in_use = 1;
		for (i = 0; i < 10; i++)
			session->criteria[i] = 0;
		session->open_slots = 4;
		session->used_slots = 0;
		session->open_private_slots = 0;
		session->used_private_slots = 0;
		func_42f020(&session->players);
		func_42f020(&session->old_players);
		func_42f020(&session->machines);
	}
	return session;
}

// FUNCTION: 0x431cf0
int func_431cf0(NETWORK_SESSION *session)
{
	return session->x50;
}

// FUNCTION: 0x431d00
void func_431d00(NETWORK_SESSION *session, int value)
{
	session->criteria[9] = session->x50 = value;
}

// FUNCTION: 0x431d10
int func_431d10(NETWORK_SESSION *session, int index)
{
	return session->criteria[index];
}

// FUNCTION: 0x431d20
void func_431d20(NETWORK_SESSION *session, int index, int value)
{
	session->criteria[index] = value;
	session->criteria_changed = 1;
}

// FUNCTION: 0x431d30
int func_431d30(NETWORK_SESSION *session)
{
	return session->open_slots;
}

// FUNCTION: 0x431d40
void func_431d40(NETWORK_SESSION *session, int value)
{
	session->open_slots = value;
}

// FUNCTION: 0x431d50
int func_431d50(NETWORK_SESSION *session)
{
	return session->open_private_slots;
}

// FUNCTION: 0x431d60
void func_431d60(NETWORK_SESSION *session, int value)
{
	session->open_private_slots = value;
}

// FUNCTION: 0x431d70
int func_431d70(NETWORK_SESSION *session)
{
	return session->used_private_slots + session->used_slots;
}

// FUNCTION: 0x431d80
int func_431d80(NETWORK_SESSION *session)
{
	int total = session->open_private_slots + session->used_private_slots;

	total += session->open_slots;
	total += session->used_slots;
	return total;
}

// FUNCTION: 0x431da0
wchar_t *func_431da0(NETWORK_SESSION *session)
{
	return session->name;
}

// FUNCTION: 0x431db0
void func_431db0(NETWORK_SESSION *session, const wchar_t *name)
{
	safe_wcscpy(session->name, 16, name);
}

// FUNCTION: 0x431dd0
NETWORK_MACHINE *func_431dd0(NETWORK_SESSION *session)
{
	return session->local_machine;
}

// FUNCTION: 0x431de0
void func_431de0(NETWORK_SESSION *session, NETWORK_MACHINE *machine)
{
	session->local_machine = machine;
	func_42f090(&session->players, &func_432610(machine)->session_node, 0);
	session->open_slots--;
	session->used_slots++;
}

// FUNCTION: 0x431e10
NETWORK_MACHINE *func_431e10(NETWORK_SESSION *session)
{
	return session->server;
}

// FUNCTION: 0x431e20
void func_431e20(NETWORK_SESSION *session, NETWORK_MACHINE *machine)
{
	session->server = machine;
}

// FUNCTION: 0x431e30
NETWORK_MACHINE *func_431e30(NETWORK_SESSION *session, int id)
{
	NETWORK_MACHINE *machine;

	for (machine = func_431ff0(session); machine; machine = func_432010(session, machine))
		if (id == machine->id)
			return machine;
	return 0;
}

// FUNCTION: 0x431e60
void func_431e60(NETWORK_SESSION *session, NETWORK_MACHINE *machine)
{
	func_42f090(&session->machines, &machine->node, func_42f150(&session->machines));
}

// FUNCTION: 0x431e90
void func_431e90(NETWORK_SESSION *session, NETWORK_MACHINE *machine)
{
	func_42f150(&session->machines);
	func_42f0d0(&session->machines, &machine->node);
}

// FUNCTION: 0x431eb0
void func_431eb0(NETWORK_SESSION *session, NETWORK_MACHINE *machine, int private_slot)
{
	LIST_NODE *last;
	NETWORK_PLAYER *player;
	NETWORK_PLAYER *next;

	machine->time_since_received = 0.0f;
	func_432850(machine, MACHINE_STATE_CONNECTED);
	last = func_42f150(&session->players);
	for (player = func_432610(machine); player; player = next)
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
		next = func_432630(player);
		func_42f090(&session->players, &player->session_node, last);
	}
}

// FUNCTION: 0x431f40
void func_431f40(NETWORK_SESSION *session, NETWORK_MACHINE *machine)
{
	NETWORK_PLAYER *player;
	NETWORK_PLAYER *next;

	func_432850(machine, MACHINE_STATE_LEAVING);
	for (player = func_432610(machine); player; player = next)
	{
		next = func_432630(player);
		session->open_slots++;
		session->used_slots--;
		func_42f0d0(&session->players, &player->session_node);
		while (func_432040(session) >= 10)
		{
			NETWORK_PLAYER *old = func_42f060(func_42f150(&session->old_players));

			func_42f0d0(&session->old_players, &old->session_node);
			old->in_use = 0;
		}
		func_42f090(&session->old_players, &player->session_node, 0);
		func_432680(player->machine, player);
	}
}

// FUNCTION: 0x431ff0
NETWORK_MACHINE *func_431ff0(NETWORK_SESSION *session)
{
	LIST_NODE *node = func_42f120(&session->machines);
	NETWORK_MACHINE *machine = 0;

	if (node)
		machine = func_42f060(node);
	return machine;
}

// FUNCTION: 0x432010
NETWORK_MACHINE *func_432010(NETWORK_SESSION *session, NETWORK_MACHINE *machine)
{
	NETWORK_MACHINE *next = 0;
	LIST_NODE *node = func_42f130(&machine->node);

	if (node)
		next = func_42f060(node);
	return next;
}

// FUNCTION: 0x432030
int func_432030(NETWORK_SESSION *session)
{
	return func_42f070(&session->players);
}

// FUNCTION: 0x432040
int func_432040(NETWORK_SESSION *session)
{
	return func_42f070(&session->old_players);
}

// FUNCTION: 0x432050
NETWORK_PLAYER *func_432050(NETWORK_SESSION *session)
{
	LIST_NODE *node = func_42f120(&session->players);
	NETWORK_PLAYER *player = 0;

	if (node)
		player = func_42f060(node);
	return player;
}

// FUNCTION: 0x432070
NETWORK_PLAYER *func_432070(NETWORK_SESSION *session)
{
	LIST_NODE *node = func_42f120(&session->old_players);
	NETWORK_PLAYER *player = 0;

	if (node)
		player = func_42f060(node);
	return player;
}

// FUNCTION: 0x432090
NETWORK_PLAYER *func_432090(NETWORK_SESSION *session, NETWORK_PLAYER *player)
{
	NETWORK_PLAYER *next = 0;
	LIST_NODE *node = func_42f130(&player->session_node);

	if (node)
		next = func_42f060(node);
	return next;
}

// FUNCTION: 0x4320b0
NETWORK_PLAYER *func_4320b0(NETWORK_SESSION *session, int list_type, __int64 id)
{
	NETWORK_PLAYER *player;

	if (list_type == 1)
		player = func_432050(session);
	else if (list_type == 2)
		player = func_432070(session);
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
		player = func_432090(session, player);
	}
	return 0;
}

// FUNCTION: 0x432130
void func_432130(NETWORK_SESSION *session)
{
	NETWORK_PLAYER *player;
	NETWORK_PLAYER *next;

	for (player = func_432070(session); player; player = next)
	{
		next = func_432090(session, player);
		func_42f0d0(&session->old_players, &player->session_node);
		player->in_use = 0;
	}
	for (player = func_432050(session); player; player = next)
	{
		next = func_432090(session, player);
		func_42f0d0(&session->players, &player->session_node);
		player->in_use = 0;
	}
}

// FUNCTION: 0x4321b0
void func_4321b0(NETWORK_SESSION *session)
{
	NETWORK_MACHINE *machine;
	NETWORK_MACHINE *next_machine;

	for (machine = func_431ff0(session); machine; machine = next_machine)
	{
		NETWORK_PLAYER *player;
		NETWORK_PLAYER *next;

		next_machine = func_432010(session, machine);
		for (player = func_432610(machine); player; player = next)
		{
			next = func_432630(player);
			func_42f0d0(&machine->players, &player->machine_node);
			player->in_use = 0;
		}
		func_42f0d0(&session->machines, &machine->node);
		func_432460(machine);
	}
}

// FUNCTION: 0x432240
void func_432240(void)
{
}

// FUNCTION: 0x432250
int func_432250(NETWORK_SESSION *session, void *data)
{
	memcpy(data, session->criteria, sizeof(session->criteria));
	return sizeof(session->criteria);
}

// FUNCTION: 0x432280
int func_432280(NETWORK_SESSION *session, const void *data)
{
	memcpy(session->criteria, data, sizeof(session->criteria));
	return sizeof(session->criteria);
}
