/* \modules5\network\netmac.c - the machines in a network session and their packets. Original range
   0x4322b0-0x432ce9. Names are ours. */

#include <stdlib.h>
#include <string.h>
#include <debug.h>
#include <network.h>
#include <safemem.h>

LIST *get_network_session_machines(NETWORK_SESSION *session);
void set_network_machine_unread_value(NETWORK_MACHINE *machine, int value);
void free_network_machine_packets(NETWORK_MACHINE *machine);

NETWORK_MACHINE network_machines[10];
int number_of_network_machines;

// FUNCTION: 0x4322b0
void initialise_network_machines(void)
{
	int i;

	memset(network_machines, 0, sizeof(network_machines));

	for (i = 0; i < 10; i++)
		initialise_list_node(&network_machines[i].node, &network_machines[i]);

	number_of_network_machines = 0;
}

// FUNCTION: 0x432300
NETWORK_MACHINE *get_unused_network_machine(void)
{
	int i;

	for (i = 0; i < 10; i++)
		if (!network_machines[i].in_use)
			return &network_machines[i];

	return 0;
}

// FUNCTION: 0x432330
NETWORK_MACHINE *create_network_machine(void)
{
	NETWORK_MACHINE *machine = get_unused_network_machine();

	machine->in_use = 1;
	initialise_pc_network_machine(machine);
	machine->id = 0;
	machine->number_of_players = 0;
	machine->buffer_size = 0x4000;
	machine->buffer_used = 0;
	machine->buffer = safe_malloc_aligned_memory(network_memory_pool, machine->buffer_size, 0);
	initialise_list(&machine->unsent_packets);
	initialise_list(&machine->ordered_packets);
	initialise_list(&machine->unordered_packets);
	initialise_list(&machine->local_packets);
	initialise_list(&machine->players);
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
	initialise_list_node(&machine->node, machine);
	set_network_machine_state(machine, MACHINE_STATE_NEW);
	set_network_machine_unread_value(machine, 0);
	return machine;
}

// FUNCTION: 0x432460
void destroy_network_machine(NETWORK_MACHINE *machine)
{
	free_network_machine_packets(machine);
	close_network_machine_sockets(machine);
	safe_free(network_memory_pool, machine->buffer);
	machine->buffer = 0;
	machine->buffer_used = 0;
	machine->in_use = 0;
}

// FUNCTION: 0x4324a0
void resend_network_machine_packets(NETWORK_MACHINE *machine, float time)
{
	int i;

	for (i = 0; i < 32; i++)
		if (machine->sent_packets[i])
		{
			int send = 0;

			machine->sent_packets[i]->time += time;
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
				transmit_network_packet(machine, machine->sent_packets[i]);
			}
		}
}

// FUNCTION: 0x432540
NETWORK_MACHINE *get_network_machine_from_id(NETWORK_SESSION *session, int id)
{
	LIST_NODE *node;

	for (node = get_list_first_node(get_network_session_machines(session)); node; node = get_list_next_node(node))
	{
		NETWORK_MACHINE *machine = get_list_node_data(node);

		if (id == machine->id)
			return machine;
	}

	return 0;
}

// FUNCTION: 0x432580
void remove_network_machine_from_id(NETWORK_SESSION *session, int id)
{
	LIST *machines = get_network_session_machines(session);

	remove_list_node(machines, &get_network_machine_from_id(session, id)->node);
	number_of_network_machines--;
}

// FUNCTION: 0x4325b0
LIST *get_network_session_machines(NETWORK_SESSION *session)
{
	return &session->machines;
}

// FUNCTION: 0x4325c0
int get_number_of_network_machines(void)
{
	return number_of_network_machines;
}

// FUNCTION: 0x4325d0
NETWORK_MACHINE *get_first_network_machine(NETWORK_SESSION *session)
{
	LIST_NODE *node = get_list_first_node(&session->machines);
	NETWORK_MACHINE *machine = 0;

	if (node)
		machine = get_list_node_data(node);
	return machine;
}

// FUNCTION: 0x4325f0
NETWORK_MACHINE *get_next_network_machine(NETWORK_MACHINE *machine)
{
	LIST_NODE *node = get_list_next_node(&machine->node);
	NETWORK_MACHINE *next = 0;

	if (node)
		next = get_list_node_data(node);
	return next;
}

// FUNCTION: 0x432610
NETWORK_PLAYER *get_network_machine_first_player(NETWORK_MACHINE *machine)
{
	LIST_NODE *node = get_list_first_node(&machine->players);
	NETWORK_PLAYER *player = 0;

	if (node)
		player = get_list_node_data(node);
	return player;
}

// FUNCTION: 0x432630
NETWORK_PLAYER *get_network_machine_next_player(NETWORK_PLAYER *player)
{
	LIST_NODE *node = get_list_next_node(&player->machine_node);
	NETWORK_PLAYER *next = 0;

	if (node)
		next = get_list_node_data(node);
	return next;
}

// FUNCTION: 0x432650
void add_network_machine_player(NETWORK_MACHINE *machine, NETWORK_PLAYER *player)
{
	LIST *players = &machine->players;

	insert_list_node(players, &player->machine_node, 0);
	player->machine = machine;
	machine->number_of_players++;
}

// FUNCTION: 0x432680
void remove_network_machine_player(NETWORK_MACHINE *machine, NETWORK_PLAYER *player)
{
	LIST *players = &machine->players;

	remove_list_node(players, &player->machine_node);
	player->machine = 0;
}

// FUNCTION: 0x4326a0
int get_network_packet_received(NETWORK_MACHINE *machine, NETWORK_PACKET *packet)
{
	int i;

	for (i = 0; i < 32; i++)
		if (packet == machine->received_packets[i])
			return 1;

	return 0;
}

// FUNCTION: 0x4326e0
NETWORK_PACKET *get_received_network_packet(NETWORK_MACHINE *machine, int sequence, int sub_sequence)
{
	int i;

	for (i = 0; i < 32; i++)
		if (machine->received_packets[i] && machine->received_packets[i]->header.sequence == sequence &&
			machine->received_packets[i]->header.sub_sequence == sub_sequence)
			return machine->received_packets[i];

	return 0;
}

// FUNCTION: 0x432720
void remove_sent_network_packet(NETWORK_MACHINE *machine, NETWORK_PACKET *packet)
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
void remove_received_network_packet(NETWORK_MACHINE *machine, NETWORK_PACKET *packet)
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
int get_network_machine_state(NETWORK_MACHINE *machine)
{
	return machine->state;
}

// FUNCTION: 0x432850
void set_network_machine_state(NETWORK_MACHINE *machine, int state)
{
	machine->state = state;
}

// FUNCTION: 0x432860
int get_network_machine_unread_value(NETWORK_MACHINE *machine)
{
	return machine->unread_value;
}

// FUNCTION: 0x432870
void set_network_machine_unread_value(NETWORK_MACHINE *machine, int value)
{
	machine->unread_value = value;
}

// FUNCTION: 0x432880
int get_network_machine_has_joined_player(NETWORK_MACHINE *machine)
{
	NETWORK_PLAYER *player;

	if (!machine->id)
		return 1;

	for (player = get_network_machine_first_player(machine); player; player = get_network_machine_next_player(player))
		if (player->machine_id)
			return 1;

	return 0;
}

// FUNCTION: 0x4328b0
void free_network_machine_packets(NETWORK_MACHINE *machine)
{
	LIST_NODE *node;
	int i;

	for (node = get_list_first_node(&machine->unsent_packets); node; node = get_list_first_node(&machine->unsent_packets))
	{
		NETWORK_PACKET *packet = get_list_node_data(node);

		for (i = 0; i < 32; i++)
			;

		destroy_network_packet(packet);
		remove_list_node(&machine->unsent_packets, node);
	}

	for (i = 0; i < 32; i++)
	{
		NETWORK_PACKET *packet = machine->sent_packets[i];

		if (packet)
		{
			remove_sent_network_packet(machine, packet);
			destroy_network_packet(packet);
		}
	}

	for (node = get_list_first_node(&machine->ordered_packets); node; node = get_list_first_node(&machine->ordered_packets))
	{
		NETWORK_PACKET *packet = get_list_node_data(node);

		if (get_network_packet_received(machine, packet))
			remove_received_network_packet(machine, packet);
		destroy_network_packet(packet);
		remove_list_node(&machine->ordered_packets, node);
	}

	for (i = 0; i < 32; i++)
	{
		NETWORK_PACKET *packet = machine->received_packets[i];

		if (packet)
		{
			remove_received_network_packet(machine, packet);
			destroy_network_packet(packet);
		}
	}

	for (node = get_list_first_node(&machine->unordered_packets); node; node = get_list_first_node(&machine->unordered_packets))
	{
		destroy_network_packet(get_list_node_data(node));
		remove_list_node(&machine->unordered_packets, node);
	}

	for (node = get_list_first_node(&machine->local_packets); node; node = get_list_first_node(&machine->local_packets))
	{
		destroy_network_packet(get_list_node_data(node));
		remove_list_node(&machine->local_packets, node);
	}
}

// FUNCTION: 0x432a20
void acknowledge_network_packets(NETWORK_MACHINE *machine, int sequence, int sub_sequence)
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
int get_number_of_sent_network_packets(NETWORK_MACHINE *machine)
{
	int i;
	int count = 0;

	for (i = 0; i < 32; i++)
		if (machine->sent_packets[i])
			count++;

	return count;
}

// FUNCTION: 0x432af0
int get_number_of_unsent_network_packets(NETWORK_MACHINE *machine)
{
	LIST_NODE *node;
	int count = 0;

	for (node = get_list_first_node(&machine->unsent_packets); node; node = get_list_next_node(node))
		count++;

	return count;
}

// FUNCTION: 0x432b10
int get_network_machine_average_statistic_3(NETWORK_MACHINE *machine)
{
	int i;
	int total = 0;

	for (i = 0; i < 5; i++)
		total += machine->statistics_history[i].counters[3];

	return total / 5;
}

// FUNCTION: 0x432b40
int get_network_machine_average_statistic_2(NETWORK_MACHINE *machine)
{
	int i;
	int total = 0;

	for (i = 0; i < 5; i++)
		total += machine->statistics_history[i].counters[2];

	return total / 5;
}

// FUNCTION: 0x432b70
int get_network_machine_average_statistic_7(NETWORK_MACHINE *machine)
{
	int i;
	int total = 0;

	for (i = 0; i < 5; i++)
		total += machine->statistics_history[i].counters[7];

	return total / 5;
}

// FUNCTION: 0x432ba0
int get_network_machine_average_statistic_6(NETWORK_MACHINE *machine)
{
	int i;
	int total = 0;

	for (i = 0; i < 5; i++)
		total += machine->statistics_history[i].counters[6];

	return total / 5;
}

// FUNCTION: 0x432bd0
int get_network_machine_average_keep_alives_received(NETWORK_MACHINE *machine)
{
	int i;
	int total = 0;

	for (i = 0; i < 5; i++)
		total += machine->statistics_history[i].counters[9];

	return total / 5;
}

// FUNCTION: 0x432c00
int get_network_machine_average_statistic_1(NETWORK_MACHINE *machine)
{
	int i;
	int total = 0;

	for (i = 0; i < 5; i++)
		total += machine->statistics_history[i].counters[1];

	return total / 5;
}

// FUNCTION: 0x432c30
int get_network_machine_average_statistic_0(NETWORK_MACHINE *machine)
{
	int i;
	int total = 0;

	for (i = 0; i < 5; i++)
		total += machine->statistics_history[i].counters[0];

	return total / 5;
}

// FUNCTION: 0x432c60
int get_network_machine_average_statistic_5(NETWORK_MACHINE *machine)
{
	int i;
	int total = 0;

	for (i = 0; i < 5; i++)
		total += machine->statistics_history[i].counters[5];

	return total / 5;
}

// FUNCTION: 0x432c90
int get_network_machine_average_statistic_4(NETWORK_MACHINE *machine)
{
	int i;
	int total = 0;

	for (i = 0; i < 5; i++)
		total += machine->statistics_history[i].counters[4];

	return total / 5;
}

// FUNCTION: 0x432cc0
int get_network_machine_average_keep_alives_sent(NETWORK_MACHINE *machine)
{
	int i;
	int total = 0;

	for (i = 0; i < 5; i++)
		total += machine->statistics_history[i].counters[8];

	return total / 5;
}
