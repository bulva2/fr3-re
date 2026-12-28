/* \modules5\network\net.c - the network system: hosting and joining sessions, sending and receiving packets, system
   messages. Original range 0x430050-0x431b86. Names are ours. */

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <mmsystem.h>
#include <debug.h>
#include <network.h>

#define BUFFER_SIZE 0x8000

void deinitialise_network_system(void);
void set_network_state(int state);
int send_network_packet(NETWORK_MACHINE *machine, NETWORK_PACKET *packet, int store);
void update_network_session(float time);
int send_unsent_network_packets(NETWORK_MACHINE *machine, int *number_of_packets, int *number_of_bytes);
void add_local_network_message(NETWORK_SESSION *session, NETWORK_MACHINE *machine, int type, void *data, int size);
void answer_network_session_searches(NETWORK_MACHINE *machine);
int allocate_network_packet_slot(int *sent, int *received, int *slot);
void receive_network_client_packets(NETWORK_MACHINE *machine);
void receive_network_server_packets(NETWORK_MACHINE *machine);
int process_network_packet_id(NETWORK_MACHINE *machine, NETWORK_PACKET_ID *id, NETWORK_PACKET_ID *packet_id);
int get_network_packet_ordered(NETWORK_MACHINE *machine, NETWORK_PACKET *packet);
void order_received_network_packets(NETWORK_MACHINE *machine);
void process_network_system_message(NETWORK_MACHINE *machine, void *message, int size);
int process_network_join_request(NETWORK_MACHINE *machine, void *data, int size);
void process_network_machine_left(NETWORK_MACHINE *machine, unsigned char *data, int size);
void drop_network_machine(NETWORK_MACHINE *machine);

MEMORY_POOL network_memory_pool = NO_MEMORY_POOL;
int network_system_initialised = 0;
int network_option = 0;
int network_state = 0;
int network_update_count = 0;
DWORD network_last_update_time = 0;
char send_buffer[BUFFER_SIZE];
char receive_buffer[BUFFER_SIZE];
NETWORK_SESSION *current_session;
float disconnect_timer;

// FUNCTION: 0x430050
int initialise_network_system(int unused, float unused_time)
{
	if (network_system_initialised)
		deinitialise_network_system();
	network_memory_pool = create_memory_pool("Network system");
	if (!initialise_winsock())
		return 0;
	network_system_initialised = 1;
	current_session = 0;
	initialise_network_packets();
	initialise_network_sessions();
	initialise_network_players();
	set_network_state(NETWORK_STATE_IDLE);
	return 1;
}

// FUNCTION: 0x4300c0
void deinitialise_network_system(void)
{
	if (network_system_initialised)
	{
		deinitialise_winsock();
		deinitialise_network_packets();
	}
}

// FUNCTION: 0x4300e0
void close_network_session(void)
{
	if (current_session)
	{
		remove_all_network_session_players(current_session);
		destroy_network_session_machines(current_session);
		current_session->server = 0;
		current_session->local_machine = 0;
		free_network_session(current_session);
		current_session = 0;
		set_network_state(NETWORK_STATE_IDLE);
	}
}

// FUNCTION: 0x430130
void update_network_system(float time)
{
	update_network_session_searches(time);
	update_network_session(time);
}

// FUNCTION: 0x430150
int get_network_role(void)
{
	return current_session ? current_session->role : 0;
}

// FUNCTION: 0x430170
int get_local_network_machine_id(void)
{
	return current_session->local_machine->id;
}

// FUNCTION: 0x430180
int get_free_network_machine_id(void)
{
	int id;

	for (id = 1; id < 256; id++)
	{
		NETWORK_MACHINE *machine;
		int found = 0;

		for (machine = get_network_session_first_machine(current_session); machine && !found; machine = get_network_session_next_machine(current_session, machine))
			if (id == machine->id)
				found = 1;

		if (!found)
			return id;
	}

#line 348 "\modules5\network\net.c"
	set_error_location(__FILE__, __LINE__, 0);
	error_printf("Run out of connection IDs");
	return -1;
}

// FUNCTION: 0x430200
int get_network_system_initialised(void)
{
	return network_system_initialised;
}

// FUNCTION: 0x430210
NETWORK_SESSION *get_current_network_session(void)
{
	return current_session;
}

// FUNCTION: 0x430220
void send_network_data(NETWORK_SESSION *session, NETWORK_MACHINE *machine, int system, int type, const char *data, int size,
	int guaranteed)
{
	int number_of_packets = (float)ceil((float)size / PACKET_DATA_SIZE);
	int sub_sequence;

	if (!number_of_packets)
		number_of_packets++;
	sub_sequence = 0;

	while (size || !sub_sequence)
	{
		NETWORK_PACKET *packet = create_network_packet();

		packet->header.system = system;
		packet->header.length = size < PACKET_DATA_SIZE ? size : PACKET_DATA_SIZE;
		packet->header.type = type;
		packet->header.sequence = machine->next_sequence;
		packet->header.sub_sequence = sub_sequence;
		packet->header.count = number_of_packets;
		if (guaranteed)
			packet->header.slot = 1;
		else
		{
			packet->header.sequence = 0;
			packet->header.slot = 0;
		}
		if (data)
			memcpy(packet->data, data, packet->header.length);
		data += packet->header.length;
		size -= packet->header.length;
		sub_sequence++;
		insert_list_node(&machine->unsent_packets, &packet->machine_node, get_list_last_node(&machine->unsent_packets));
	}

	if (guaranteed)
	{
		machine->next_sequence++;

		while (machine->next_sequence >= MAXIMUM_SEQUENCE)
			machine->next_sequence -= MAXIMUM_SEQUENCE;
	}
}

// FUNCTION: 0x4303c0
void send_unreliable_network_packet(NETWORK_MACHINE *machine, int system, int type, const void *data, int size)
{
	NETWORK_PACKET *packet = create_network_packet();

	packet->header.system = system;
	packet->header.length = size;
	packet->header.type = type;
	packet->header.sub_sequence = 0;
	packet->header.count = 1;
	packet->header.sequence = 0;
	if (data)
		memcpy(packet->data, data, packet->header.length);
	send_network_packet(machine, packet, 0);
	destroy_network_packet(packet);
}

// FUNCTION: 0x430440
int receive_network_data(NETWORK_SESSION *session, NETWORK_MACHINE **from, int system_only, char *buffer, int *size)
{
	NETWORK_MACHINE *machine;

	if (!system_only)
	{
		NETWORK_MACHINE *local_machine = current_session->local_machine;
		LIST_NODE *first_node = get_list_first_node(&local_machine->local_packets);

		if (first_node)
		{
			LIST_NODE *node = first_node;
			NETWORK_PACKET *packet = get_list_node_data(node);

			if (from)
				*from = local_machine;
			memcpy(buffer, &packet->header, packet->header.length + sizeof(NETWORK_PACKET_HEADER));
			*size = packet->header.length + sizeof(NETWORK_PACKET_HEADER);
			get_list_next_node(node);
			remove_list_node(&local_machine->local_packets, node);
			destroy_network_packet(packet);
			return RECEIVED_LOCAL_MESSAGE;
		}
	}
	if (current_session->role == NETWORK_ROLE_SERVER)
		machine = get_network_session_first_machine(session);
	else
		machine = get_network_session_server(session);

	while (machine)
	{
		LIST_NODE *node = get_list_first_node(&machine->ordered_packets);
		LIST_NODE *first_node;
		NETWORK_PACKET *packet;
		NETWORK_PACKET *next_packet;
		int count;

		if (node)
		{
			first_node = node;
			packet = get_list_node_data(node);
			count = 1;
			node = get_list_next_node(node);
			if (node)
				next_packet = get_list_node_data(node);

			while (node && next_packet->header.sequence == packet->header.sequence &&
				next_packet->header.sub_sequence < next_packet->header.count)
			{
				node = get_list_next_node(node);
				count++;
				if (node)
					next_packet = get_list_node_data(node);
			}

			if (system_only && !packet->header.system)
				packet = 0;
		}
		else
			packet = 0;
		if (packet && packet->header.count == count)
		{
			char *data;
			int total;

			if (from)
				*from = machine;
			memcpy(buffer, &packet->header, packet->header.length + sizeof(NETWORK_PACKET_HEADER));
			data = buffer + (packet->header.length + sizeof(NETWORK_PACKET_HEADER));
			total = packet->header.length + sizeof(NETWORK_PACKET_HEADER);
			node = get_list_next_node(first_node);
			remove_list_node(&machine->ordered_packets, first_node);
			if (!get_network_packet_received(machine, packet))
				destroy_network_packet(packet);

			while (node)
			{
				LIST_NODE *next = get_list_next_node(node);
				NETWORK_PACKET *next_packet = get_list_node_data(node);

				if (next_packet->header.sequence == packet->header.sequence &&
					next_packet->header.sub_sequence < next_packet->header.count)
				{
					memcpy(data, next_packet->data, next_packet->header.length);
					data += next_packet->header.length;
					total += next_packet->header.length;
					remove_list_node(&machine->ordered_packets, node);
					if (!get_network_packet_received(machine, next_packet))
						destroy_network_packet(next_packet);
				}
				node = next;
			}

			*size = total;
			if (!packet->header.system)
				return RECEIVED_MESSAGE;
			process_network_system_message(machine, buffer, total);
			return RECEIVED_SYSTEM_MESSAGE;
		}
		node = get_list_first_node(&machine->unordered_packets);
		if (node)
		{
			packet = get_list_node_data(node);
			if (system_only && !packet->header.system)
				packet = 0;
		}
		else
			packet = 0;
		if (packet)
		{
			int total;

			if (from)
				*from = machine;
			memcpy(buffer, &packet->header, packet->header.length + sizeof(NETWORK_PACKET_HEADER));
			total = packet->header.length + sizeof(NETWORK_PACKET_HEADER);
			remove_list_node(&machine->unordered_packets, node);
			destroy_network_packet(packet);
			*size = total;
			if (!packet->header.system)
				return RECEIVED_MESSAGE;
			process_network_system_message(machine, buffer, total);
			return RECEIVED_SYSTEM_MESSAGE;
		}
		if (current_session->role == NETWORK_ROLE_SERVER)
			machine = get_network_session_next_machine(session, machine);
		else
			machine = 0;
	}

	return RECEIVED_NOTHING;
}

// FUNCTION: 0x4307c0
int host_network_session(NETWORK_SESSION *session)
{
	NETWORK_MACHINE *machine = create_network_server(session->server, session->port, 16);

	current_session = session;
	session->server = machine;
	session->role = NETWORK_ROLE_SERVER;
	set_network_state(NETWORK_STATE_CONNECTED);
	return 1;
}

// FUNCTION: 0x430800
int join_network_session(NETWORK_SESSION *session, int id)
{
	NETWORK_PLAYER *player;
	void *data;

	current_session = session;
	session->role = NETWORK_ROLE_CLIENT;

	while (!session->server)
	{
		if (session->use_address_name)
			session->server = connect_to_network_server(session->address_name, 0, session->port);
		else
			session->server = connect_to_network_server(0, &session->address, session->port);
	}

	session->local_machine->id = id;

	for (player = get_network_machine_first_player(session->local_machine); player; player = get_network_machine_next_player(player))
		player->machine_id = id;

	data = pack_local_network_machine(session->local_machine);
	send_network_data(current_session, session->server, 1, MESSAGE_JOIN_REQUEST, data, sizeof(MACHINE_DATA), 1);
	return 1;
}

// FUNCTION: 0x4308b0
void leave_network_session(int tell_others)
{
	set_network_state(NETWORK_STATE_LEAVING);
	if (tell_others)
	{
		disconnect_timer = 0.0f;
		if (get_network_role() == NETWORK_ROLE_CLIENT)
		{
			NETWORK_MACHINE *server = current_session->server;
			NETWORK_MACHINE *machine = current_session->local_machine;

			send_network_data(current_session, server, 1, MESSAGE_MACHINE_LEFT, (char *)&machine->id, sizeof(machine->id), 1);
		}
		if (get_network_role() == NETWORK_ROLE_SERVER)
		{
			NETWORK_MACHINE *machine;

			for (machine = get_network_session_first_machine(current_session); machine; machine = get_network_session_next_machine(current_session, machine))
				if (machine->state == MACHINE_STATE_CONNECTED)
					send_network_data(current_session, machine, 1, MESSAGE_SESSION_CLOSED, 0, 0, 1);
		}
	}
	else
		disconnect_timer = 1.0f;
	update_network_system(0.0f);
}

// FUNCTION: 0x430970
void set_network_state(int state)
{
	network_state = state;
}

// FUNCTION: 0x430980
int get_network_state(void)
{
	return network_state;
}

// FUNCTION: 0x430990
int send_network_packet(NETWORK_MACHINE *machine, NETWORK_PACKET *packet, int store)
{
	int slot = NO_SLOT;

	if (store && !allocate_network_packet_slot(&machine->packet_id.sent, &machine->packet_id.acknowledged, &slot))
		return 0;
	packet->header.id = machine->packet_id;
	packet->header.slot = slot;
	transmit_network_packet(machine, packet);
	if (store)
	{
		machine->sent_packets[slot] = packet;
		packet->time = 0.0f;
		packet->times_sent = 0;
		packet->resend = 0;
	}
	return 1;
}

// FUNCTION: 0x430a50
void update_network_session(float time)
{
	NETWORK_MACHINE *machine;
	NETWORK_MACHINE *next;
	DWORD now;
	int size;

	if (!current_session)
		return;
	network_update_count++;
	now = timeGetTime();
	if (now / 1000 != network_last_update_time / 1000)
	{
		NETWORK_MACHINE *server = current_session->server;
		int i;

		for (i = 3; i >= 0; i--)
			memcpy(&server->statistics_history[i + 1], &server->statistics_history[i], sizeof(NETWORK_STATISTICS));

		memcpy(&server->statistics_history[0], &server->statistics, sizeof(NETWORK_STATISTICS));
		memset(&server->statistics, 0, sizeof(NETWORK_STATISTICS));
		if (current_session->role == NETWORK_ROLE_SERVER)
			for (machine = get_network_session_first_machine(current_session); machine; machine = get_network_session_next_machine(current_session, machine))
			{
				for (i = 3; i >= 0; i--)
					memcpy(&machine->statistics_history[i + 1], &machine->statistics_history[i],
						sizeof(NETWORK_STATISTICS));

				memcpy(&machine->statistics_history[0], &machine->statistics, sizeof(NETWORK_STATISTICS));
				memset(&machine->statistics, 0, sizeof(NETWORK_STATISTICS));
			}
	}
	network_last_update_time = now;
	switch (current_session->role)
	{
		int result;

		case NETWORK_ROLE_SERVER:
			receive_network_server_packets(current_session->server);

			for (machine = get_network_session_first_machine(current_session); machine; machine = next)
			{
				int number_of_bytes;
				int number_of_packets;
				int packets_left;

				if (current_session->criteria_changed)
				{
					size = pack_network_session_criteria(current_session, receive_buffer);
					send_network_data(current_session, machine, 1, MESSAGE_CRITERIA, receive_buffer, size, 1);
				}
				next = get_network_session_next_machine(current_session, machine);
				resend_network_machine_packets(machine, time);
				packets_left = send_unsent_network_packets(machine, &number_of_packets, &number_of_bytes);
				order_received_network_packets(machine);
				if (machine->time_since_sent > 0.2f)
				{
					send_unreliable_network_packet(machine, 1, MESSAGE_KEEP_ALIVE, 0, 0);
					machine->statistics.counters[8]++;
				}
				machine->time_since_sent += time;
				machine->time_since_received += time;
				if (machine->time_since_received >= 20.0f || packets_left > 64)
				{
					set_network_machine_state(machine, MACHINE_STATE_LEAVING);
					drop_network_machine(machine);
					add_local_network_message(current_session, current_session->local_machine, LOCAL_MESSAGE_MACHINE_LEFT,
						&machine->id, sizeof(machine->id));
				}
				if (get_network_machine_state(machine) == MACHINE_STATE_LEAVING)
				{
					remove_network_session_machine(current_session, machine);
					set_network_machine_state(machine, MACHINE_STATE_LEFT);
				}
				if (get_network_machine_state(machine) == MACHINE_STATE_LEFT)
				{
					NETWORK_PLAYER *player;
					NETWORK_PLAYER *next_player;

					for (player = get_network_machine_first_player(machine); player; player = next_player)
					{
						next_player = get_network_machine_next_player(player);
						remove_list_node(&machine->players, &player->machine_node);
						player->in_use = 0;
					}

					destroy_network_machine(machine);
				}
			}

			current_session->criteria_changed = 0;

			for (result = 0; result != RECEIVED_NOTHING; result = RECEIVED_NOTHING)
				while (receive_network_data(current_session, 0, 1, receive_buffer, &size) != RECEIVED_NOTHING);

			if (get_network_state() == NETWORK_STATE_LEAVING)
				set_network_state(NETWORK_STATE_LEFT);
			answer_network_session_searches(current_session->server);
			break;
		case NETWORK_ROLE_CLIENT:
			receive_network_client_packets(current_session->server);

			for (result = 0; result != RECEIVED_NOTHING; result = RECEIVED_NOTHING)
				while (receive_network_data(current_session, 0, 1, receive_buffer, &size) != RECEIVED_NOTHING);

			resend_network_machine_packets(current_session->server, time);
			{
				int number_of_bytes;
				int number_of_packets;

				send_unsent_network_packets(current_session->server, &number_of_packets, &number_of_bytes);
			}
			order_received_network_packets(current_session->server);
			if (current_session->server->time_since_sent > 0.2f)
			{
				send_unreliable_network_packet(current_session->server, 1, MESSAGE_KEEP_ALIVE, 0, 0);
				current_session->server->statistics.counters[8]++;
			}
			current_session->server->time_since_sent += time;
			if (get_network_state() == NETWORK_STATE_LEAVING)
			{
				disconnect_timer += time;
				if (disconnect_timer >= 1.0f)
					set_network_state(NETWORK_STATE_LEFT);
			}
			else
			{
				current_session->server->time_since_received += time;
				if (current_session->server->time_since_received >= 20.0f)
				{
					remove_network_session_players(current_session, current_session->server);
					if (current_session->server->node.list)
						remove_network_session_machine(current_session, current_session->server);
					set_network_machine_state(current_session->server, MACHINE_STATE_LEFT);
					set_network_state(NETWORK_STATE_LEFT);
					add_local_network_message(current_session, current_session->local_machine, LOCAL_MESSAGE_SESSION_LOST, 0, 0);
				}
			}

			for (machine = get_network_session_first_machine(current_session); machine; machine = next)
			{
				next = get_network_session_next_machine(current_session, machine);
				if (get_network_machine_state(machine) == MACHINE_STATE_LEAVING)
				{
					remove_network_session_machine(current_session, machine);
					set_network_machine_state(machine, MACHINE_STATE_LEFT);
				}
				if (get_network_machine_state(machine) == MACHINE_STATE_LEFT)
					destroy_network_machine(machine);
			}

			break;
		default:
#line 1644 "\modules5\network\net.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Active network session not server or client");
			break;
	}
}

// FUNCTION: 0x430fb0
int send_unsent_network_packets(NETWORK_MACHINE *machine, int *number_of_packets, int *number_of_bytes)
{
	LIST_NODE *node;
	LIST_NODE *next;
	int packets = 0;
	int bytes = 0;
	int count;

	for (node = get_list_first_node(&machine->unsent_packets); node; node = next)
	{
		NETWORK_PACKET *packet;
		int store;

		next = get_list_next_node(node);
		packet = get_list_node_data(node);
		store = packet->header.slot == 1;
		if (send_network_packet(machine, packet, store))
		{
			bytes += packet->header.length + sizeof(NETWORK_PACKET_HEADER);
			packets++;
			remove_list_node(&machine->unsent_packets, node);
			if (!store)
				destroy_network_packet(packet);
		}
		else
			break;
	}

	if (number_of_packets)
		*number_of_packets = packets;
	if (number_of_bytes)
		*number_of_bytes = bytes;
	count = 0;

	for (node = get_list_first_node(&machine->unsent_packets); node; node = get_list_next_node(node))
		count++;

	return count;
}

// FUNCTION: 0x431090
int get_network_packet_expected(NETWORK_MACHINE *machine, NETWORK_PACKET *packet)
{
	int next_sequence = machine->expected_sequence;
	int next_sub_sequence = machine->expected_sub_sequence;
	int sequence = packet->header.sequence;
	int sub_sequence = packet->header.sub_sequence;
	int difference = abs(next_sequence - sequence);

	if (difference > 96)
	{
		if (sequence < next_sequence)
			sequence += MAXIMUM_SEQUENCE;
		else
			next_sequence += MAXIMUM_SEQUENCE;
		difference = abs(next_sequence - sequence);
	}
	if (sequence < next_sequence || (sequence == next_sequence && sub_sequence < next_sub_sequence))
		return 1;
	return 0;
}

// FUNCTION: 0x4310f0
void add_local_network_message(NETWORK_SESSION *session, NETWORK_MACHINE *machine, int type, void *data, int size)
{
	int number_of_packets = ceil((float)size / PACKET_DATA_SIZE);
	NETWORK_PACKET *packet;

	if (!number_of_packets)
		number_of_packets++;
	packet = create_network_packet();
	packet->header.system = 0;
	packet->header.length = size < PACKET_DATA_SIZE ? size : PACKET_DATA_SIZE;
	packet->header.type = type;
	packet->header.sequence = 0;
	packet->header.sub_sequence = 0;
	packet->header.count = 1;
	packet->header.sequence = 0;
	packet->header.slot = 0;
	if (data)
		memcpy(packet->data, data, packet->header.length);
	insert_list_node(&machine->local_packets, &packet->machine_node, get_list_last_node(&machine->local_packets));
}

// FUNCTION: 0x4311b0
void answer_network_session_searches(NETWORK_MACHINE *machine)
{
	reply_to_network_searches(current_session, machine);
}

// FUNCTION: 0x4311d0
int allocate_network_packet_slot(int *sent, int *received, int *slot)
{
	int mask;

	*slot = 0;

	for (mask = 1; mask; mask <<= 1)
	{
		if ((*sent & mask) || (*received & mask))
			(*slot)++;
		else
		{
			*sent |= mask;
			return 1;
		}
	}

	return 0;
}

// FUNCTION: 0x431210
void receive_network_client_packets(NETWORK_MACHINE *machine)
{
	NETWORK_PACKET *packet;

	while (1)
	{
		packet = create_network_packet();
		if (receive_network_client_packet(machine, packet) <= 0)
			break;
		process_network_packet_id(machine, &machine->packet_id, &packet->header.id);
		if (packet->header.slot == NO_SLOT)
			insert_list_node(&machine->unordered_packets, &packet->machine_node, get_list_last_node(&machine->unordered_packets));
		else if (machine->received_packets[packet->header.slot])
			destroy_network_packet(packet);
		else
			machine->received_packets[packet->header.slot] = packet;
	}

	destroy_network_packet(packet);
}

// FUNCTION: 0x4312b0
void receive_network_server_packets(NETWORK_MACHINE *server)
{
	NETWORK_PACKET *packet;

	while (1)
	{
		NETWORK_MACHINE *machine;

		packet = create_network_packet();
		if ((machine = receive_network_server_packet(server, packet)) == 0)
			break;
		process_network_packet_id(machine, &machine->packet_id, &packet->header.id);
		if (packet->header.slot == NO_SLOT)
			insert_list_node(&machine->unordered_packets, &packet->machine_node, get_list_last_node(&machine->unordered_packets));
		else if (machine->received_packets[packet->header.slot])
			destroy_network_packet(packet);
		else
			machine->received_packets[packet->header.slot] = packet;
	}

	destroy_network_packet(packet);
}

// FUNCTION: 0x431340
int process_network_packet_id(NETWORK_MACHINE *machine, NETWORK_PACKET_ID *id, NETWORK_PACKET_ID *packet_id)
{
	int result = 0;
	int i;

	for (i = 0; i < 32; i++)
	{
		int mask = 1 << i;

		if ((packet_id->sent & mask) && !(id->received & mask))
		{
			if (machine->received_packets[i])
			{
				id->received |= mask;
				id->released &= ~mask;
				result = 1;
			}
		}
		else if ((packet_id->acknowledged & mask) && (id->received & mask))
		{
			NETWORK_PACKET *packet = machine->received_packets[i];

			if (get_network_packet_expected(machine, packet))
			{
				id->received &= ~mask;
				id->released |= mask;
				remove_received_network_packet(machine, packet);
				if (!get_network_packet_ordered(machine, packet))
					destroy_network_packet(packet);
			}
		}
		if ((packet_id->received & mask) && (id->sent & mask))
		{
			NETWORK_PACKET *packet;

			id->sent &= ~mask;
			id->acknowledged |= mask;
			packet = machine->sent_packets[i];
			acknowledge_network_packets(machine, packet->header.sequence, packet->header.sub_sequence);
			remove_sent_network_packet(machine, packet);
			destroy_network_packet(packet);
		}
		else if ((packet_id->released & mask) && (id->acknowledged & mask))
			id->acknowledged &= ~mask;
	}

	return result;
}

// FUNCTION: 0x4314a0
int get_network_packet_ordered(NETWORK_MACHINE *machine, NETWORK_PACKET *packet)
{
	return get_list_node_list(&packet->machine_node) == &machine->ordered_packets;
}

// FUNCTION: 0x4314c0
void order_received_network_packets(NETWORK_MACHINE *machine)
{
	NETWORK_PACKET *packet;

	while ((packet = get_received_network_packet(machine, machine->expected_sequence, machine->expected_sub_sequence)) != 0)
	{
		insert_list_node(&machine->ordered_packets, &packet->machine_node, get_list_last_node(&machine->ordered_packets));
		if (packet->header.sub_sequence == packet->header.count - 1)
		{
			machine->expected_sequence++;
			machine->expected_sub_sequence = 0;

			while (machine->expected_sequence >= MAXIMUM_SEQUENCE)
				machine->expected_sequence -= MAXIMUM_SEQUENCE;
		}
		else if (packet->header.sub_sequence < packet->header.count - 1)
			machine->expected_sub_sequence++;
		else
		{
#line 2467 "\modules5\network\net.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Got a packet with a sub id greater than its sub count!");
		}
	}
}

// FUNCTION: 0x4315c0
void process_network_system_message(NETWORK_MACHINE *machine, void *message, int size)
{
	NETWORK_PACKET_HEADER *header = message;
	char *data = (char *)(header + 1);

	switch (header->type)
	{
		case MESSAGE_MACHINE_LEFT:
			process_network_machine_left(machine, (unsigned char *)data, size);
			break;
		case MESSAGE_JOIN_ACCEPTED:
			set_network_machine_state(machine, MACHINE_STATE_CONNECTED);
			set_network_state(NETWORK_STATE_CONNECTED);
			unpack_network_session(current_session, data);
			unpack_network_session_criteria(current_session, data + sizeof(SESSION_DATA));
			add_local_network_message(current_session, current_session->local_machine, LOCAL_MESSAGE_JOINED,
				&current_session->local_machine->id, sizeof(current_session->local_machine->id));
			add_local_network_message(current_session, current_session->local_machine, LOCAL_MESSAGE_CRITERIA_CHANGED, 0, 0);
			break;
		case MESSAGE_SESSION_CLOSED:
			remove_network_session_players(current_session, machine);
			add_local_network_message(current_session, current_session->local_machine, LOCAL_MESSAGE_SESSION_LOST, 0, 0);
			break;
		case MESSAGE_JOIN_REQUEST:
			if (current_session->role == NETWORK_ROLE_SERVER && process_network_join_request(machine, data, size))
				add_local_network_message(current_session, current_session->local_machine, LOCAL_MESSAGE_MACHINE_JOINED,
					&machine->id, sizeof(machine->id));
			break;
		case MESSAGE_MACHINE_JOINED:
			machine = create_network_machine();
			unpack_network_machine(machine, data);
			add_network_session_machine(current_session, machine);
			add_network_session_players(current_session, machine, 0);
			add_local_network_message(current_session, current_session->local_machine, LOCAL_MESSAGE_MACHINE_JOINED, &machine->id,
				sizeof(machine->id));
			break;
		case MESSAGE_JOIN_REFUSED:
			remove_network_session_players(current_session, current_session->server);
			if (current_session->server->node.list)
				remove_network_session_machine(current_session, current_session->server);
			set_network_machine_state(current_session->server, MACHINE_STATE_LEFT);
			set_network_state(NETWORK_STATE_LEFT);
			add_local_network_message(current_session, current_session->local_machine, LOCAL_MESSAGE_SESSION_LOST, 0, 0);
			break;
		case MESSAGE_CRITERIA:
			if (current_session->role == NETWORK_ROLE_CLIENT)
			{
				unpack_network_session_criteria(current_session, data);
				add_local_network_message(current_session, current_session->local_machine, LOCAL_MESSAGE_CRITERIA_CHANGED, 0, 0);
			}
			break;
		case MESSAGE_SLOTS:
			current_session->open_slots = ((int *)data)[0];
			current_session->used_slots = ((int *)data)[1];
			current_session->open_private_slots = ((int *)data)[2];
			current_session->used_private_slots = ((int *)data)[3];
			add_local_network_message(current_session, current_session->local_machine, LOCAL_MESSAGE_SLOTS_CHANGED, 0, 0);
			break;
		case MESSAGE_KEEP_ALIVE:
			machine->statistics.counters[9]++;
			break;
		default:
#line 2726 "\modules5\network\net.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid system_message %d", header->type);
			break;
	}
}

// FUNCTION: 0x4317f0
int process_network_join_request(NETWORK_MACHINE *machine, void *data, int size)
{
	int private_slot;

	if (get_network_state() != NETWORK_STATE_CONNECTED)
		return 0;
	private_slot = 0;
	if (get_network_session_open_slots(current_session) >= 1)
	{
		int id = get_free_network_machine_id();
		NETWORK_MACHINE *other;
		int buffer_size;
		char *buffer;
		NETWORK_SESSION *session;

		machine->id = id;
		pack_network_machine_id(machine, data);

		for (other = get_network_session_first_machine(current_session); other; other = get_network_session_next_machine(current_session, other))
			if (other->state == MACHINE_STATE_CONNECTED)
				send_network_data(current_session, other, 1, MESSAGE_MACHINE_JOINED, data, size, 1);

		buffer = send_buffer;
		memcpy(buffer, pack_network_session(current_session, id), sizeof(SESSION_DATA));
		buffer_size = pack_network_session_criteria(current_session, buffer + sizeof(SESSION_DATA)) + sizeof(SESSION_DATA);
		send_network_data(current_session, machine, 1, MESSAGE_JOIN_ACCEPTED, buffer, buffer_size, 1);
		unpack_network_machine(machine, data);
		add_network_session_players(current_session, machine, private_slot);
		set_network_machine_state(machine, MACHINE_STATE_CONNECTED);
		session = current_session;
		WRITE_INT(buffer, session->open_slots);
		WRITE_INT(buffer, session->used_slots);
		WRITE_INT(buffer, session->open_private_slots);
		WRITE_INT(buffer, session->used_private_slots);

		for (other = get_network_session_first_machine(current_session); other; other = get_network_session_next_machine(current_session, other))
			if (other->state == MACHINE_STATE_CONNECTED)
				send_network_data(current_session, other, 1, MESSAGE_SLOTS, send_buffer, 16, 1);

		add_local_network_message(current_session, current_session->local_machine, LOCAL_MESSAGE_SLOTS_CHANGED, 0, 0);
		return 1;
	}
	send_network_data(current_session, machine, 1, MESSAGE_JOIN_REFUSED, 0, 0, 0);
	set_network_machine_state(machine, MACHINE_STATE_LEAVING);
	return 0;
}

// FUNCTION: 0x4319d0
void network_stub_4319d0(void)
{
}

// FUNCTION: 0x4319e0
void process_network_machine_left(NETWORK_MACHINE *machine, unsigned char *data, int size)
{
	if (current_session->role == NETWORK_ROLE_SERVER)
	{
		NETWORK_MACHINE *other;

		if (!get_network_session_machine(current_session, *data))
			return;

		for (other = get_network_session_first_machine(current_session); other; other = get_network_session_next_machine(current_session, other))
			if (other->state == MACHINE_STATE_CONNECTED)
				send_network_data(current_session, other, 1, MESSAGE_MACHINE_LEFT, data, size, 1);

		remove_network_session_players(current_session, machine);
		add_local_network_message(current_session, current_session->local_machine, LOCAL_MESSAGE_MACHINE_LEFT, data, 4);
	}
	if (current_session->role == NETWORK_ROLE_CLIENT)
	{
		if (*data == current_session->local_machine->id)
			set_network_state(NETWORK_STATE_LEFT);
		else
		{
			NETWORK_MACHINE *other = get_network_session_machine(current_session, *data);

			if (other == current_session->local_machine)
			{
#line 3065 "\modules5\network\net.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("IOSDBODV");
			}
			remove_network_session_players(current_session, other);
			add_local_network_message(current_session, current_session->local_machine, LOCAL_MESSAGE_MACHINE_LEFT, data, 4);
		}
	}
}

// FUNCTION: 0x431b10
void drop_network_machine(NETWORK_MACHINE *machine)
{
	NETWORK_MACHINE *other;

	for (other = get_network_session_first_machine(current_session); other; other = get_network_session_next_machine(current_session, other))
		if (other->state == MACHINE_STATE_CONNECTED)
			send_network_data(current_session, other, 1, MESSAGE_MACHINE_LEFT, (char *)&machine->id, sizeof(machine->id), 1);

	remove_network_session_players(current_session, machine);
}

// FUNCTION: 0x431b80
void set_network_option_58f65c(int value)
{
	network_option = value;
}
