/* \modules5\network\net.c - the network system: hosting and joining sessions, sending and receiving packets, system
   messages. Original range 0x430050-0x431b86. Names are ours. */

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <mmsystem.h>
#include <debug.h>
#include <network.h>

#define BUFFER_SIZE 0x8000

void func_4300c0(void);
void func_430970(int state);
int func_430990(NETWORK_MACHINE *machine, NETWORK_PACKET *packet, int store);
void func_430a50(float time);
int func_430fb0(NETWORK_MACHINE *machine, int *number_of_packets, int *number_of_bytes);
void func_4310f0(NETWORK_SESSION *session, NETWORK_MACHINE *machine, int type, void *data, int size);
void func_4311b0(NETWORK_MACHINE *machine);
int func_4311d0(int *sent, int *received, int *slot);
void func_431210(NETWORK_MACHINE *machine);
void func_4312b0(NETWORK_MACHINE *machine);
int func_431340(NETWORK_MACHINE *machine, NETWORK_PACKET_ID *id, NETWORK_PACKET_ID *packet_id);
int func_4314a0(NETWORK_MACHINE *machine, NETWORK_PACKET *packet);
void func_4314c0(NETWORK_MACHINE *machine);
void func_4315c0(NETWORK_MACHINE *machine, void *message, int size);
int func_4317f0(NETWORK_MACHINE *machine, void *data, int size);
void func_4319e0(NETWORK_MACHINE *machine, unsigned char *data, int size);
void func_431b10(NETWORK_MACHINE *machine);

MEMORY_POOL network_memory_pool = NO_MEMORY_POOL;
int data_58f658 = 0;
int data_58f65c = 0;
int data_58f660 = 0;
int data_58f664 = 0;
DWORD data_58f668 = 0;
char send_buffer[BUFFER_SIZE];
char receive_buffer[BUFFER_SIZE];
NETWORK_SESSION *current_session;
float disconnect_timer;

// FUNCTION: 0x430050
int func_430050(int unused, float unused_time)
{
	if (data_58f658)
		func_4300c0();
	network_memory_pool = create_memory_pool("Network system");
	if (!func_432fb0())
		return 0;
	data_58f658 = 1;
	current_session = 0;
	func_432e00();
	func_431b90();
	func_432cf0();
	func_430970(NETWORK_STATE_IDLE);
	return 1;
}

// FUNCTION: 0x4300c0
void func_4300c0(void)
{
	if (data_58f658)
	{
		func_433180();
		func_432e90();
	}
}

// FUNCTION: 0x4300e0
void func_4300e0(void)
{
	if (current_session)
	{
		func_432130(current_session);
		func_4321b0(current_session);
		current_session->server = 0;
		current_session->local_machine = 0;
		func_431bf0(current_session);
		current_session = 0;
		func_430970(NETWORK_STATE_IDLE);
	}
}

// FUNCTION: 0x430130
void func_430130(float time)
{
	func_434050(time);
	func_430a50(time);
}

// FUNCTION: 0x430150
int func_430150(void)
{
	return current_session ? current_session->role : 0;
}

// FUNCTION: 0x430170
int func_430170(void)
{
	return current_session->local_machine->id;
}

// FUNCTION: 0x430180
int func_430180(void)
{
	int id;

	for (id = 1; id < 256; id++)
	{
		NETWORK_MACHINE *machine;
		int found = 0;

		for (machine = func_431ff0(current_session); machine && !found; machine = func_432010(current_session, machine))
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
int func_430200(void)
{
	return data_58f658;
}

// FUNCTION: 0x430210
NETWORK_SESSION *func_430210(void)
{
	return current_session;
}

// FUNCTION: 0x430220
void func_430220(NETWORK_SESSION *session, NETWORK_MACHINE *machine, int system, int type, const char *data, int size,
	int guaranteed)
{
	int number_of_packets = (float)ceil((float)size / PACKET_DATA_SIZE);
	int sub_sequence;

	if (!number_of_packets)
		number_of_packets++;
	sub_sequence = 0;
	while (size || !sub_sequence)
	{
		NETWORK_PACKET *packet = func_432ec0();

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
		func_42f090(&machine->unsent_packets, &packet->machine_node, func_42f150(&machine->unsent_packets));
	}
	if (guaranteed)
	{
		machine->next_sequence++;
		while (machine->next_sequence >= MAXIMUM_SEQUENCE)
			machine->next_sequence -= MAXIMUM_SEQUENCE;
	}
}

// FUNCTION: 0x4303c0
void func_4303c0(NETWORK_MACHINE *machine, int system, int type, const void *data, int size)
{
	NETWORK_PACKET *packet = func_432ec0();

	packet->header.system = system;
	packet->header.length = size;
	packet->header.type = type;
	packet->header.sub_sequence = 0;
	packet->header.count = 1;
	packet->header.sequence = 0;
	if (data)
		memcpy(packet->data, data, packet->header.length);
	func_430990(machine, packet, 0);
	func_432f20(packet);
}

// FUNCTION: 0x430440
int func_430440(NETWORK_SESSION *session, NETWORK_MACHINE **from, int system_only, char *buffer, int *size)
{
	NETWORK_MACHINE *machine;

	if (!system_only)
	{
		NETWORK_MACHINE *local_machine = current_session->local_machine;
		LIST_NODE *first_node = func_42f120(&local_machine->local_packets);

		if (first_node)
		{
			LIST_NODE *node = first_node;
			NETWORK_PACKET *packet = func_42f060(node);

			if (from)
				*from = local_machine;
			memcpy(buffer, &packet->header, packet->header.length + sizeof(NETWORK_PACKET_HEADER));
			*size = packet->header.length + sizeof(NETWORK_PACKET_HEADER);
			func_42f130(node);
			func_42f0d0(&local_machine->local_packets, node);
			func_432f20(packet);
			return RECEIVED_LOCAL_MESSAGE;
		}
	}
	if (current_session->role == NETWORK_ROLE_SERVER)
		machine = func_431ff0(session);
	else
		machine = func_431e10(session);
	while (machine)
	{
		LIST_NODE *node = func_42f120(&machine->ordered_packets);
		LIST_NODE *first_node;
		NETWORK_PACKET *packet;
		NETWORK_PACKET *next_packet;
		int count;

		if (node)
		{
			first_node = node;
			packet = func_42f060(node);
			count = 1;
			node = func_42f130(node);
			if (node)
				next_packet = func_42f060(node);
			while (node && next_packet->header.sequence == packet->header.sequence &&
				next_packet->header.sub_sequence < next_packet->header.count)
			{
				node = func_42f130(node);
				count++;
				if (node)
					next_packet = func_42f060(node);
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
			node = func_42f130(first_node);
			func_42f0d0(&machine->ordered_packets, first_node);
			if (!func_4326a0(machine, packet))
				func_432f20(packet);
			while (node)
			{
				LIST_NODE *next = func_42f130(node);
				NETWORK_PACKET *next_packet = func_42f060(node);

				if (next_packet->header.sequence == packet->header.sequence &&
					next_packet->header.sub_sequence < next_packet->header.count)
				{
					memcpy(data, next_packet->data, next_packet->header.length);
					data += next_packet->header.length;
					total += next_packet->header.length;
					func_42f0d0(&machine->ordered_packets, node);
					if (!func_4326a0(machine, next_packet))
						func_432f20(next_packet);
				}
				node = next;
			}
			*size = total;
			if (!packet->header.system)
				return RECEIVED_MESSAGE;
			func_4315c0(machine, buffer, total);
			return RECEIVED_SYSTEM_MESSAGE;
		}
		node = func_42f120(&machine->unordered_packets);
		if (node)
		{
			packet = func_42f060(node);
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
			func_42f0d0(&machine->unordered_packets, node);
			func_432f20(packet);
			*size = total;
			if (!packet->header.system)
				return RECEIVED_MESSAGE;
			func_4315c0(machine, buffer, total);
			return RECEIVED_SYSTEM_MESSAGE;
		}
		if (current_session->role == NETWORK_ROLE_SERVER)
			machine = func_432010(session, machine);
		else
			machine = 0;
	}
	return RECEIVED_NOTHING;
}

// FUNCTION: 0x4307c0
int func_4307c0(NETWORK_SESSION *session)
{
	NETWORK_MACHINE *machine = func_4331e0(session->server, session->port, 16);

	current_session = session;
	session->server = machine;
	session->role = NETWORK_ROLE_SERVER;
	func_430970(NETWORK_STATE_CONNECTED);
	return 1;
}

// FUNCTION: 0x430800
int func_430800(NETWORK_SESSION *session, int id)
{
	NETWORK_PLAYER *player;
	void *data;

	current_session = session;
	session->role = NETWORK_ROLE_CLIENT;
	while (!session->server)
	{
		if (session->use_address_name)
			session->server = func_433340(session->address_name, 0, session->port);
		else
			session->server = func_433340(0, &session->address, session->port);
	}
	session->local_machine->id = id;
	for (player = func_432610(session->local_machine); player; player = func_432630(player))
		player->x38 = id;
	data = func_4342b0(session->local_machine);
	func_430220(current_session, session->server, 1, MESSAGE_JOIN_REQUEST, data, sizeof(MACHINE_DATA), 1);
	return 1;
}

// FUNCTION: 0x4308b0
void func_4308b0(int tell_others)
{
	func_430970(NETWORK_STATE_LEAVING);
	if (tell_others)
	{
		disconnect_timer = 0.0f;
		if (func_430150() == NETWORK_ROLE_CLIENT)
		{
			NETWORK_MACHINE *server = current_session->server;
			NETWORK_MACHINE *machine = current_session->local_machine;

			func_430220(current_session, server, 1, MESSAGE_MACHINE_LEFT, (char *)&machine->id, sizeof(machine->id), 1);
		}
		if (func_430150() == NETWORK_ROLE_SERVER)
		{
			NETWORK_MACHINE *machine;

			for (machine = func_431ff0(current_session); machine; machine = func_432010(current_session, machine))
				if (machine->state == MACHINE_STATE_CONNECTED)
					func_430220(current_session, machine, 1, MESSAGE_SESSION_CLOSED, 0, 0, 1);
		}
	}
	else
		disconnect_timer = 1.0f;
	func_430130(0.0f);
}

// FUNCTION: 0x430970
void func_430970(int state)
{
	data_58f660 = state;
}

// FUNCTION: 0x430980
int func_430980(void)
{
	return data_58f660;
}

// FUNCTION: 0x430990
int func_430990(NETWORK_MACHINE *machine, NETWORK_PACKET *packet, int store)
{
	int slot = NO_SLOT;

	if (store && !func_4311d0(&machine->packet_id.sent, &machine->packet_id.acknowledged, &slot))
		return 0;
	packet->header.id = machine->packet_id;
	packet->header.slot = slot;
	func_4338c0(machine, packet);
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
void func_430a50(float time)
{
	NETWORK_MACHINE *machine;
	NETWORK_MACHINE *next;
	DWORD now;
	int size;

	if (!current_session)
		return;
	data_58f664++;
	now = timeGetTime();
	if (now / 1000 != data_58f668 / 1000)
	{
		NETWORK_MACHINE *server = current_session->server;
		int i;

		for (i = 3; i >= 0; i--)
			memcpy(&server->statistics_history[i + 1], &server->statistics_history[i], sizeof(NETWORK_STATISTICS));
		memcpy(&server->statistics_history[0], &server->statistics, sizeof(NETWORK_STATISTICS));
		memset(&server->statistics, 0, sizeof(NETWORK_STATISTICS));
		if (current_session->role == NETWORK_ROLE_SERVER)
			for (machine = func_431ff0(current_session); machine; machine = func_432010(current_session, machine))
			{
				for (i = 3; i >= 0; i--)
					memcpy(&machine->statistics_history[i + 1], &machine->statistics_history[i],
						sizeof(NETWORK_STATISTICS));
				memcpy(&machine->statistics_history[0], &machine->statistics, sizeof(NETWORK_STATISTICS));
				memset(&machine->statistics, 0, sizeof(NETWORK_STATISTICS));
			}
	}
	data_58f668 = now;
	switch (current_session->role)
	{
		int result;

		case NETWORK_ROLE_SERVER:
			func_4312b0(current_session->server);
			for (machine = func_431ff0(current_session); machine; machine = next)
			{
				int number_of_bytes;
				int number_of_packets;
				int packets_left;

				if (current_session->criteria_changed)
				{
					size = func_432250(current_session, receive_buffer);
					func_430220(current_session, machine, 1, MESSAGE_CRITERIA, receive_buffer, size, 1);
				}
				next = func_432010(current_session, machine);
				func_4324a0(machine, time);
				packets_left = func_430fb0(machine, &number_of_packets, &number_of_bytes);
				func_4314c0(machine);
				if (machine->time_since_sent > 0.2f)
				{
					func_4303c0(machine, 1, MESSAGE_KEEP_ALIVE, 0, 0);
					machine->statistics.x00[8]++;
				}
				machine->time_since_sent += time;
				machine->time_since_received += time;
				if (machine->time_since_received >= 20.0f || packets_left > 64)
				{
					func_432850(machine, MACHINE_STATE_LEAVING);
					func_431b10(machine);
					func_4310f0(current_session, current_session->local_machine, LOCAL_MESSAGE_MACHINE_LEFT,
						&machine->id, sizeof(machine->id));
				}
				if (func_432840(machine) == MACHINE_STATE_LEAVING)
				{
					func_431e90(current_session, machine);
					func_432850(machine, MACHINE_STATE_LEFT);
				}
				if (func_432840(machine) == MACHINE_STATE_LEFT)
				{
					NETWORK_PLAYER *player;
					NETWORK_PLAYER *next_player;

					for (player = func_432610(machine); player; player = next_player)
					{
						next_player = func_432630(player);
						func_42f0d0(&machine->players, &player->machine_node);
						player->in_use = 0;
					}
					func_432460(machine);
				}
			}
			current_session->criteria_changed = 0;
			for (result = 0; result != RECEIVED_NOTHING; result = RECEIVED_NOTHING)
				while (func_430440(current_session, 0, 1, receive_buffer, &size) != RECEIVED_NOTHING);
			if (func_430980() == NETWORK_STATE_LEAVING)
				func_430970(NETWORK_STATE_LEFT);
			func_4311b0(current_session->server);
			break;
		case NETWORK_ROLE_CLIENT:
			func_431210(current_session->server);
			for (result = 0; result != RECEIVED_NOTHING; result = RECEIVED_NOTHING)
				while (func_430440(current_session, 0, 1, receive_buffer, &size) != RECEIVED_NOTHING);
			func_4324a0(current_session->server, time);
			{
				int number_of_bytes;
				int number_of_packets;

				func_430fb0(current_session->server, &number_of_packets, &number_of_bytes);
			}
			func_4314c0(current_session->server);
			if (current_session->server->time_since_sent > 0.2f)
			{
				func_4303c0(current_session->server, 1, MESSAGE_KEEP_ALIVE, 0, 0);
				current_session->server->statistics.x00[8]++;
			}
			current_session->server->time_since_sent += time;
			if (func_430980() == NETWORK_STATE_LEAVING)
			{
				disconnect_timer += time;
				if (disconnect_timer >= 1.0f)
					func_430970(NETWORK_STATE_LEFT);
			}
			else
			{
				current_session->server->time_since_received += time;
				if (current_session->server->time_since_received >= 20.0f)
				{
					func_431f40(current_session, current_session->server);
					if (current_session->server->node.list)
						func_431e90(current_session, current_session->server);
					func_432850(current_session->server, MACHINE_STATE_LEFT);
					func_430970(NETWORK_STATE_LEFT);
					func_4310f0(current_session, current_session->local_machine, LOCAL_MESSAGE_SESSION_LOST, 0, 0);
				}
			}
			for (machine = func_431ff0(current_session); machine; machine = next)
			{
				next = func_432010(current_session, machine);
				if (func_432840(machine) == MACHINE_STATE_LEAVING)
				{
					func_431e90(current_session, machine);
					func_432850(machine, MACHINE_STATE_LEFT);
				}
				if (func_432840(machine) == MACHINE_STATE_LEFT)
					func_432460(machine);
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
int func_430fb0(NETWORK_MACHINE *machine, int *number_of_packets, int *number_of_bytes)
{
	LIST_NODE *node;
	LIST_NODE *next;
	int packets = 0;
	int bytes = 0;
	int count;

	for (node = func_42f120(&machine->unsent_packets); node; node = next)
	{
		NETWORK_PACKET *packet;
		int store;

		next = func_42f130(node);
		packet = func_42f060(node);
		store = packet->header.slot == 1;
		if (func_430990(machine, packet, store))
		{
			bytes += packet->header.length + sizeof(NETWORK_PACKET_HEADER);
			packets++;
			func_42f0d0(&machine->unsent_packets, node);
			if (!store)
				func_432f20(packet);
		}
		else
			break;
	}
	if (number_of_packets)
		*number_of_packets = packets;
	if (number_of_bytes)
		*number_of_bytes = bytes;
	count = 0;
	for (node = func_42f120(&machine->unsent_packets); node; node = func_42f130(node))
		count++;
	return count;
}

// FUNCTION: 0x431090
int func_431090(NETWORK_MACHINE *machine, NETWORK_PACKET *packet)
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
void func_4310f0(NETWORK_SESSION *session, NETWORK_MACHINE *machine, int type, void *data, int size)
{
	int number_of_packets = ceil((float)size / PACKET_DATA_SIZE);
	NETWORK_PACKET *packet;

	if (!number_of_packets)
		number_of_packets++;
	packet = func_432ec0();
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
	func_42f090(&machine->local_packets, &packet->machine_node, func_42f150(&machine->local_packets));
}

// FUNCTION: 0x4311b0
void func_4311b0(NETWORK_MACHINE *machine)
{
	func_433980(current_session, machine);
}

// FUNCTION: 0x4311d0
int func_4311d0(int *sent, int *received, int *slot)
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
void func_431210(NETWORK_MACHINE *machine)
{
	NETWORK_PACKET *packet;

	while (1)
	{
		packet = func_432ec0();
		if (func_433820(machine, packet) <= 0)
			break;
		func_431340(machine, &machine->packet_id, &packet->header.id);
		if (packet->header.slot == NO_SLOT)
			func_42f090(&machine->unordered_packets, &packet->machine_node, func_42f150(&machine->unordered_packets));
		else if (machine->received_packets[packet->header.slot])
			func_432f20(packet);
		else
			machine->received_packets[packet->header.slot] = packet;
	}
	func_432f20(packet);
}

// FUNCTION: 0x4312b0
void func_4312b0(NETWORK_MACHINE *server)
{
	NETWORK_PACKET *packet;

	while (1)
	{
		NETWORK_MACHINE *machine;

		packet = func_432ec0();
		if ((machine = func_433720(server, packet)) == 0)
			break;
		func_431340(machine, &machine->packet_id, &packet->header.id);
		if (packet->header.slot == NO_SLOT)
			func_42f090(&machine->unordered_packets, &packet->machine_node, func_42f150(&machine->unordered_packets));
		else if (machine->received_packets[packet->header.slot])
			func_432f20(packet);
		else
			machine->received_packets[packet->header.slot] = packet;
	}
	func_432f20(packet);
}

// FUNCTION: 0x431340
int func_431340(NETWORK_MACHINE *machine, NETWORK_PACKET_ID *id, NETWORK_PACKET_ID *packet_id)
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

			if (func_431090(machine, packet))
			{
				id->received &= ~mask;
				id->released |= mask;
				func_4327b0(machine, packet);
				if (!func_4314a0(machine, packet))
					func_432f20(packet);
			}
		}
		if ((packet_id->received & mask) && (id->sent & mask))
		{
			NETWORK_PACKET *packet;

			id->sent &= ~mask;
			id->acknowledged |= mask;
			packet = machine->sent_packets[i];
			func_432a20(machine, packet->header.sequence, packet->header.sub_sequence);
			func_432720(machine, packet);
			func_432f20(packet);
		}
		else if ((packet_id->released & mask) && (id->acknowledged & mask))
			id->acknowledged &= ~mask;
	}
	return result;
}

// FUNCTION: 0x4314a0
int func_4314a0(NETWORK_MACHINE *machine, NETWORK_PACKET *packet)
{
	return func_42f080(&packet->machine_node) == &machine->ordered_packets;
}

// FUNCTION: 0x4314c0
void func_4314c0(NETWORK_MACHINE *machine)
{
	NETWORK_PACKET *packet;

	while ((packet = func_4326e0(machine, machine->expected_sequence, machine->expected_sub_sequence)) != 0)
	{
		func_42f090(&machine->ordered_packets, &packet->machine_node, func_42f150(&machine->ordered_packets));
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
void func_4315c0(NETWORK_MACHINE *machine, void *message, int size)
{
	NETWORK_PACKET_HEADER *header = message;
	char *data = (char *)(header + 1);

	switch (header->type)
	{
		case MESSAGE_MACHINE_LEFT:
			func_4319e0(machine, (unsigned char *)data, size);
			break;
		case MESSAGE_JOIN_ACCEPTED:
			func_432850(machine, MACHINE_STATE_CONNECTED);
			func_430970(NETWORK_STATE_CONNECTED);
			func_434450(current_session, data);
			func_432280(current_session, data + sizeof(SESSION_DATA));
			func_4310f0(current_session, current_session->local_machine, LOCAL_MESSAGE_JOINED,
				&current_session->local_machine->id, sizeof(current_session->local_machine->id));
			func_4310f0(current_session, current_session->local_machine, LOCAL_MESSAGE_CRITERIA_CHANGED, 0, 0);
			break;
		case MESSAGE_SESSION_CLOSED:
			func_431f40(current_session, machine);
			func_4310f0(current_session, current_session->local_machine, LOCAL_MESSAGE_SESSION_LOST, 0, 0);
			break;
		case MESSAGE_JOIN_REQUEST:
			if (current_session->role == NETWORK_ROLE_SERVER && func_4317f0(machine, data, size))
				func_4310f0(current_session, current_session->local_machine, LOCAL_MESSAGE_MACHINE_JOINED,
					&machine->id, sizeof(machine->id));
			break;
		case MESSAGE_MACHINE_JOINED:
			machine = func_432330();
			func_4343c0(machine, data);
			func_431e60(current_session, machine);
			func_431eb0(current_session, machine, 0);
			func_4310f0(current_session, current_session->local_machine, LOCAL_MESSAGE_MACHINE_JOINED, &machine->id,
				sizeof(machine->id));
			break;
		case MESSAGE_JOIN_REFUSED:
			func_431f40(current_session, current_session->server);
			if (current_session->server->node.list)
				func_431e90(current_session, current_session->server);
			func_432850(current_session->server, MACHINE_STATE_LEFT);
			func_430970(NETWORK_STATE_LEFT);
			func_4310f0(current_session, current_session->local_machine, LOCAL_MESSAGE_SESSION_LOST, 0, 0);
			break;
		case MESSAGE_CRITERIA:
			if (current_session->role == NETWORK_ROLE_CLIENT)
			{
				func_432280(current_session, data);
				func_4310f0(current_session, current_session->local_machine, LOCAL_MESSAGE_CRITERIA_CHANGED, 0, 0);
			}
			break;
		case MESSAGE_SLOTS:
			current_session->open_slots = ((int *)data)[0];
			current_session->used_slots = ((int *)data)[1];
			current_session->open_private_slots = ((int *)data)[2];
			current_session->used_private_slots = ((int *)data)[3];
			func_4310f0(current_session, current_session->local_machine, LOCAL_MESSAGE_SLOTS_CHANGED, 0, 0);
			break;
		case MESSAGE_KEEP_ALIVE:
			machine->statistics.x00[9]++;
			break;
		default:
#line 2726 "\modules5\network\net.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid system_message %d", header->type);
			break;
	}
}

// FUNCTION: 0x4317f0
int func_4317f0(NETWORK_MACHINE *machine, void *data, int size)
{
	int private_slot;

	if (func_430980() != NETWORK_STATE_CONNECTED)
		return 0;
	private_slot = 0;
	if (func_431d30(current_session) >= 1)
	{
		int id = func_430180();
		NETWORK_MACHINE *other;
		int buffer_size;
		char *buffer;
		NETWORK_SESSION *session;

		machine->id = id;
		func_434500(machine, data);
		for (other = func_431ff0(current_session); other; other = func_432010(current_session, other))
			if (other->state == MACHINE_STATE_CONNECTED)
				func_430220(current_session, other, 1, MESSAGE_MACHINE_JOINED, data, size, 1);
		buffer = send_buffer;
		memcpy(buffer, func_434330(current_session, id), sizeof(SESSION_DATA));
		buffer_size = func_432250(current_session, buffer + sizeof(SESSION_DATA)) + sizeof(SESSION_DATA);
		func_430220(current_session, machine, 1, MESSAGE_JOIN_ACCEPTED, buffer, buffer_size, 1);
		func_4343c0(machine, data);
		func_431eb0(current_session, machine, private_slot);
		func_432850(machine, MACHINE_STATE_CONNECTED);
		session = current_session;
		WRITE_INT(buffer, session->open_slots);
		WRITE_INT(buffer, session->used_slots);
		WRITE_INT(buffer, session->open_private_slots);
		WRITE_INT(buffer, session->used_private_slots);
		for (other = func_431ff0(current_session); other; other = func_432010(current_session, other))
			if (other->state == MACHINE_STATE_CONNECTED)
				func_430220(current_session, other, 1, MESSAGE_SLOTS, send_buffer, 16, 1);
		func_4310f0(current_session, current_session->local_machine, LOCAL_MESSAGE_SLOTS_CHANGED, 0, 0);
		return 1;
	}
	func_430220(current_session, machine, 1, MESSAGE_JOIN_REFUSED, 0, 0, 0);
	func_432850(machine, MACHINE_STATE_LEAVING);
	return 0;
}

// FUNCTION: 0x4319d0
void func_4319d0(void)
{
}

// FUNCTION: 0x4319e0
void func_4319e0(NETWORK_MACHINE *machine, unsigned char *data, int size)
{
	if (current_session->role == NETWORK_ROLE_SERVER)
	{
		NETWORK_MACHINE *other;

		if (!func_431e30(current_session, *data))
			return;
		for (other = func_431ff0(current_session); other; other = func_432010(current_session, other))
			if (other->state == MACHINE_STATE_CONNECTED)
				func_430220(current_session, other, 1, MESSAGE_MACHINE_LEFT, data, size, 1);
		func_431f40(current_session, machine);
		func_4310f0(current_session, current_session->local_machine, LOCAL_MESSAGE_MACHINE_LEFT, data, 4);
	}
	if (current_session->role == NETWORK_ROLE_CLIENT)
	{
		if (*data == current_session->local_machine->id)
			func_430970(NETWORK_STATE_LEFT);
		else
		{
			NETWORK_MACHINE *other = func_431e30(current_session, *data);

			if (other == current_session->local_machine)
			{
#line 3065 "\modules5\network\net.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("IOSDBODV");
			}
			func_431f40(current_session, other);
			func_4310f0(current_session, current_session->local_machine, LOCAL_MESSAGE_MACHINE_LEFT, data, 4);
		}
	}
}

// FUNCTION: 0x431b10
void func_431b10(NETWORK_MACHINE *machine)
{
	NETWORK_MACHINE *other;

	for (other = func_431ff0(current_session); other; other = func_432010(current_session, other))
		if (other->state == MACHINE_STATE_CONNECTED)
			func_430220(current_session, other, 1, MESSAGE_MACHINE_LEFT, (char *)&machine->id, sizeof(machine->id), 1);
	func_431f40(current_session, machine);
}

// FUNCTION: 0x431b80
void func_431b80(int value)
{
	data_58f65c = value;
}
