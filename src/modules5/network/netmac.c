/* \modules5\network\netmac.c - the machines in a network session and their packets. Original range
   0x4322b0-0x432ce9. Names are ours. */

#include <stdlib.h>
#include <string.h>
#include <debug.h>
#include <network.h>
#include <safemem.h>

LIST *func_4325b0(NETWORK_SESSION *session);
void func_432870(NETWORK_MACHINE *machine, int value);
void func_4328b0(NETWORK_MACHINE *machine);

NETWORK_MACHINE network_machines[10];
int number_of_network_machines;

// FUNCTION: 0x4322b0
void func_4322b0(void)
{
	int i;

	memset(network_machines, 0, sizeof(network_machines));
	for (i = 0; i < 10; i++)
		func_42f040(&network_machines[i].node, &network_machines[i]);
	number_of_network_machines = 0;
}

// FUNCTION: 0x432300
NETWORK_MACHINE *func_432300(void)
{
	int i;

	for (i = 0; i < 10; i++)
		if (!network_machines[i].in_use)
			return &network_machines[i];
	return 0;
}

// FUNCTION: 0x432330
NETWORK_MACHINE *func_432330(void)
{
	NETWORK_MACHINE *machine = func_432300();

	machine->in_use = 1;
	func_433c00(machine);
	machine->id = 0;
	machine->number_of_players = 0;
	machine->buffer_size = 0x4000;
	machine->buffer_used = 0;
	machine->buffer = safe_malloc_aligned_memory(network_memory_pool, machine->buffer_size, 0);
	func_42f020(&machine->unsent_packets);
	func_42f020(&machine->ordered_packets);
	func_42f020(&machine->unordered_packets);
	func_42f020(&machine->local_packets);
	func_42f020(&machine->players);
	machine->next_sequence = 0;
	machine->expected_sequence = 0;
	machine->time_since_sent = 0.0f;
	machine->time_since_received = 0.0f;
	machine->packet_id.received = 0;
	machine->packet_id.released = 0xffff;
	machine->packet_id.sent = 0;
	machine->packet_id.acknowledged = 0;
	memset(machine->sent_packets, 0, sizeof(machine->sent_packets));
	memset(machine->received_packets, 0, sizeof(machine->received_packets));
	func_42f040(&machine->node, machine);
	func_432850(machine, MACHINE_STATE_NEW);
	func_432870(machine, 0);
	return machine;
}

// FUNCTION: 0x432460
void func_432460(NETWORK_MACHINE *machine)
{
	func_4328b0(machine);
	func_433190(machine);
	safe_free(network_memory_pool, machine->buffer);
	machine->buffer = 0;
	machine->buffer_used = 0;
	machine->in_use = 0;
}

// FUNCTION: 0x4324a0
void func_4324a0(NETWORK_MACHINE *machine, float time)
{
	int i;

	for (i = 0; i < 32; i++)
		if (machine->sent_packets[i])
		{
			int send = 0;

			machine->sent_packets[i]->time = time + machine->sent_packets[i]->time;
			if (machine->sent_packets[i]->resend)
			{
				if (machine->sent_packets[i]->time > 0.1f)
				{
					machine->sent_packets[i]->time = -0.1f;
					machine->sent_packets[i]->times_sent++;
					send = 1;
				}
			}
			else if (machine->sent_packets[i]->time > 1.0f)
			{
				machine->sent_packets[i]->time = 0.0f;
				machine->sent_packets[i]->times_sent++;
				send = 1;
			}
			if (send)
			{
				machine->sent_packets[i]->header.id = machine->packet_id;
				func_4338c0(machine, machine->sent_packets[i]);
			}
		}
}

// FUNCTION: 0x432540
NETWORK_MACHINE *func_432540(NETWORK_SESSION *session, int id)
{
	LIST_NODE *node;

	for (node = func_42f120(func_4325b0(session)); node; node = func_42f130(node))
	{
		NETWORK_MACHINE *machine = func_42f060(node);

		if (id == machine->id)
			return machine;
	}
	return 0;
}

// FUNCTION: 0x432580
void func_432580(NETWORK_SESSION *session, int id)
{
	LIST *machines = func_4325b0(session);

	func_42f0d0(machines, &func_432540(session, id)->node);
	number_of_network_machines--;
}

// FUNCTION: 0x4325b0
LIST *func_4325b0(NETWORK_SESSION *session)
{
	return &session->machines;
}

// FUNCTION: 0x4325c0
int func_4325c0(void)
{
	return number_of_network_machines;
}

// FUNCTION: 0x4325d0
NETWORK_MACHINE *func_4325d0(NETWORK_SESSION *session)
{
	LIST_NODE *node = func_42f120(&session->machines);
	NETWORK_MACHINE *machine = 0;

	if (node)
		machine = func_42f060(node);
	return machine;
}

// FUNCTION: 0x4325f0
NETWORK_MACHINE *func_4325f0(NETWORK_MACHINE *machine)
{
	LIST_NODE *node = func_42f130(&machine->node);
	NETWORK_MACHINE *next = 0;

	if (node)
		next = func_42f060(node);
	return next;
}

// FUNCTION: 0x432610
NETWORK_PLAYER *func_432610(NETWORK_MACHINE *machine)
{
	LIST_NODE *node = func_42f120(&machine->players);
	NETWORK_PLAYER *player = 0;

	if (node)
		player = func_42f060(node);
	return player;
}

// FUNCTION: 0x432630
NETWORK_PLAYER *func_432630(NETWORK_PLAYER *player)
{
	LIST_NODE *node = func_42f130(&player->machine_node);
	NETWORK_PLAYER *next = 0;

	if (node)
		next = func_42f060(node);
	return next;
}

// FUNCTION: 0x432650
void func_432650(NETWORK_MACHINE *machine, NETWORK_PLAYER *player)
{
	LIST *players = &machine->players;

	func_42f090(players, &player->machine_node, 0);
	player->machine = machine;
	machine->number_of_players++;
}

// FUNCTION: 0x432680
void func_432680(NETWORK_MACHINE *machine, NETWORK_PLAYER *player)
{
	LIST *players = &machine->players;

	func_42f0d0(players, &player->machine_node);
	player->machine = 0;
}

// FUNCTION: 0x4326a0
int func_4326a0(NETWORK_MACHINE *machine, NETWORK_PACKET *packet)
{
	int i;

	for (i = 0; i < 32; i++)
		if (packet == machine->received_packets[i])
			return 1;
	return 0;
}

// FUNCTION: 0x4326e0
NETWORK_PACKET *func_4326e0(NETWORK_MACHINE *machine, int sequence, int sub_sequence)
{
	int i;

	for (i = 0; i < 32; i++)
		if (machine->received_packets[i] && machine->received_packets[i]->header.sequence == sequence &&
			machine->received_packets[i]->header.sub_sequence == sub_sequence)
			return machine->received_packets[i];
	return 0;
}

// FUNCTION: 0x432720
void func_432720(NETWORK_MACHINE *machine, NETWORK_PACKET *packet)
{
	int i;
	int removed = 0;

	for (i = 0; i < 32; i++)
		if (packet == machine->sent_packets[i])
		{
			if (removed)
			{
#line 494 "\modules5\network\netmac.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Trying to remove a sent packet, but it is in more than one slot");
			}
			else
			{
				machine->sent_packets[i] = 0;
				removed = 1;
			}
		}
	if (!removed)
	{
#line 507 "\modules5\network\netmac.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Trying to remove a sent packet from a machine, but it isn't present?");
	}
}

// FUNCTION: 0x4327b0
void func_4327b0(NETWORK_MACHINE *machine, NETWORK_PACKET *packet)
{
	int i;
	int removed = 0;

	for (i = 0; i < 32; i++)
		if (packet == machine->received_packets[i])
		{
			if (removed)
			{
#line 532 "\modules5\network\netmac.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Trying to remove a received packet, but it is in more than one slot");
			}
			else
			{
				machine->received_packets[i] = 0;
				removed = 1;
			}
		}
	if (!removed)
	{
#line 545 "\modules5\network\netmac.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Trying to remove a received packet from a machine, but it isn't present?");
	}
}

// FUNCTION: 0x432840
int func_432840(NETWORK_MACHINE *machine)
{
	return machine->state;
}

// FUNCTION: 0x432850
void func_432850(NETWORK_MACHINE *machine, int state)
{
	machine->state = state;
}

// FUNCTION: 0x432860
int func_432860(NETWORK_MACHINE *machine)
{
	return machine->x08;
}

// FUNCTION: 0x432870
void func_432870(NETWORK_MACHINE *machine, int value)
{
	machine->x08 = value;
}

// FUNCTION: 0x432880
int func_432880(NETWORK_MACHINE *machine)
{
	NETWORK_PLAYER *player;

	if (!machine->id)
		return 1;
	for (player = func_432610(machine); player; player = func_432630(player))
		if (player->x38)
			return 1;
	return 0;
}

// FUNCTION: 0x4328b0
void func_4328b0(NETWORK_MACHINE *machine)
{
	LIST_NODE *node;
	int i;

	for (node = func_42f120(&machine->unsent_packets); node; node = func_42f120(&machine->unsent_packets))
	{
		NETWORK_PACKET *packet = func_42f060(node);

		for (i = 0; i < 32; i++)
			;
		func_432f20(packet);
		func_42f0d0(&machine->unsent_packets, node);
	}
	for (i = 0; i < 32; i++)
	{
		NETWORK_PACKET *packet = machine->sent_packets[i];

		if (packet)
		{
			func_432720(machine, packet);
			func_432f20(packet);
		}
	}
	for (node = func_42f120(&machine->ordered_packets); node; node = func_42f120(&machine->ordered_packets))
	{
		NETWORK_PACKET *packet = func_42f060(node);

		if (func_4326a0(machine, packet))
			func_4327b0(machine, packet);
		func_432f20(packet);
		func_42f0d0(&machine->ordered_packets, node);
	}
	for (i = 0; i < 32; i++)
	{
		NETWORK_PACKET *packet = machine->received_packets[i];

		if (packet)
		{
			func_4327b0(machine, packet);
			func_432f20(packet);
		}
	}
	for (node = func_42f120(&machine->unordered_packets); node; node = func_42f120(&machine->unordered_packets))
	{
		func_432f20(func_42f060(node));
		func_42f0d0(&machine->unordered_packets, node);
	}
	for (node = func_42f120(&machine->local_packets); node; node = func_42f120(&machine->local_packets))
	{
		func_432f20(func_42f060(node));
		func_42f0d0(&machine->local_packets, node);
	}
}

// FUNCTION: 0x432a20
void func_432a20(NETWORK_MACHINE *machine, int sequence, int sub_sequence)
{
	int i;

	for (i = 0; i < 32; i++)
	{
		NETWORK_PACKET *packet = machine->sent_packets[i];

		if (packet)
		{
			int packet_sub_sequence = packet->header.sub_sequence;
			int last_sub_sequence = sub_sequence;
			int packet_sequence = packet->header.sequence;
			int last_sequence = sequence;

			if (abs(packet_sequence - last_sequence) > 96)
			{
				if (packet_sequence < last_sequence)
					packet_sequence += MAXIMUM_SEQUENCE;
				else
					last_sequence += MAXIMUM_SEQUENCE;
			}
			if (packet_sequence < last_sequence)
				packet->resend = 1;
			else if (packet_sequence == last_sequence && packet_sub_sequence < last_sub_sequence)
				packet->resend = 1;
		}
	}
}

// FUNCTION: 0x432ac0
int func_432ac0(NETWORK_MACHINE *machine)
{
	int i;
	int count = 0;

	for (i = 0; i < 32; i++)
		if (machine->sent_packets[i])
			count++;
	return count;
}

// FUNCTION: 0x432af0
int func_432af0(NETWORK_MACHINE *machine)
{
	LIST_NODE *node;
	int count = 0;

	for (node = func_42f120(&machine->unsent_packets); node; node = func_42f130(node))
		count++;
	return count;
}

// FUNCTION: 0x432b10
int func_432b10(NETWORK_MACHINE *machine)
{
	int i;
	int total = 0;

	for (i = 0; i < 5; i++)
		total += machine->statistics_history[i].x00[3];
	return total / 5;
}

// FUNCTION: 0x432b40
int func_432b40(NETWORK_MACHINE *machine)
{
	int i;
	int total = 0;

	for (i = 0; i < 5; i++)
		total += machine->statistics_history[i].x00[2];
	return total / 5;
}

// FUNCTION: 0x432b70
int func_432b70(NETWORK_MACHINE *machine)
{
	int i;
	int total = 0;

	for (i = 0; i < 5; i++)
		total += machine->statistics_history[i].x00[7];
	return total / 5;
}

// FUNCTION: 0x432ba0
int func_432ba0(NETWORK_MACHINE *machine)
{
	int i;
	int total = 0;

	for (i = 0; i < 5; i++)
		total += machine->statistics_history[i].x00[6];
	return total / 5;
}

// FUNCTION: 0x432bd0
int func_432bd0(NETWORK_MACHINE *machine)
{
	int i;
	int total = 0;

	for (i = 0; i < 5; i++)
		total += machine->statistics_history[i].x00[9];
	return total / 5;
}

// FUNCTION: 0x432c00
int func_432c00(NETWORK_MACHINE *machine)
{
	int i;
	int total = 0;

	for (i = 0; i < 5; i++)
		total += machine->statistics_history[i].x00[1];
	return total / 5;
}

// FUNCTION: 0x432c30
int func_432c30(NETWORK_MACHINE *machine)
{
	int i;
	int total = 0;

	for (i = 0; i < 5; i++)
		total += machine->statistics_history[i].x00[0];
	return total / 5;
}

// FUNCTION: 0x432c60
int func_432c60(NETWORK_MACHINE *machine)
{
	int i;
	int total = 0;

	for (i = 0; i < 5; i++)
		total += machine->statistics_history[i].x00[5];
	return total / 5;
}

// FUNCTION: 0x432c90
int func_432c90(NETWORK_MACHINE *machine)
{
	int i;
	int total = 0;

	for (i = 0; i < 5; i++)
		total += machine->statistics_history[i].x00[4];
	return total / 5;
}

// FUNCTION: 0x432cc0
int func_432cc0(NETWORK_MACHINE *machine)
{
	int i;
	int total = 0;

	for (i = 0; i < 5; i++)
		total += machine->statistics_history[i].x00[8];
	return total / 5;
}
