/* \modules5\network\pc\netsys.c - the network system on Winsock: sockets, addresses, sending and receiving.
   Original range 0x432f50-0x433bda. Names are ours. */

#include <string.h>
#include <winsock2.h>
#include <debug.h>
#include <network.h>
#include <safestr.h>
#include <fpu.h>

#define SEARCH_PORT 0x1001

unsigned short swap_network_short(int value);
SOCKET create_network_socket(void);

int winsock_major_version = 2;
int winsock_minor_version = 0;
unsigned long local_address = INADDR_NONE;
unsigned long preferred_address = INADDR_NONE;
int network_default_port = 2300;
char local_address_name[0x400];
char network_mask_name[0x400];
char computer_name[0x400];
unsigned long broadcast_address;
int unread_network_system_value;
unsigned long network_mask;

// FUNCTION: 0x432f50
void set_network_interface_address(const char *address)
{
	preferred_address = INADDR_NONE;
	preferred_address = inet_addr(address);
	if (preferred_address == INADDR_NONE)
	{
		HOSTENT *host = gethostbyname(address);

		if (host)
			preferred_address = *(unsigned long *)host->h_addr_list[0];
	}
}

// FUNCTION: 0x432f90
void set_network_default_port(void)
{
	network_default_port = 2300;
}

// FUNCTION: 0x432fa0
int get_network_port(NETWORK_SESSION *session)
{
	return network_default_port;
}

// FUNCTION: 0x432fb0
int initialise_winsock(void)
{
	WSADATA data;
	SOCKET s;
	INTERFACE_INFO interfaces[64];
	unsigned long size;
	int number_of_interfaces;
	int found;
	int i;

	if (WSAStartup(MAKEWORD(winsock_major_version, winsock_minor_version), &data))
		return 0;
	if (LOBYTE(data.wVersion) != winsock_major_version || HIBYTE(data.wVersion) != winsock_minor_version)
		return 0;
	s = WSASocketA(AF_INET, SOCK_DGRAM, 0, 0, 0, 0);
	if (s == SOCKET_ERROR)
		return 0;
	if (WSAIoctl(s, SIO_GET_INTERFACE_LIST, 0, 0, interfaces, sizeof(interfaces), &size, 0, 0) == SOCKET_ERROR)
		return 0;
	number_of_interfaces = size / sizeof(INTERFACE_INFO);
	found = 0;

	for (i = 0; i < number_of_interfaces; i++)
	{
		unsigned long flags = interfaces[i].iiFlags;

		if (!(flags & IFF_LOOPBACK))
			if (preferred_address == INADDR_NONE || (preferred_address != INADDR_NONE && local_address != preferred_address))
			{
				SOCKADDR_IN *address = (SOCKADDR_IN *)&interfaces[i].iiAddress;

				safe_strcpy(local_address_name, sizeof(local_address_name), inet_ntoa(address->sin_addr));
				address = (SOCKADDR_IN *)&interfaces[i].iiNetmask;
				safe_strcpy(network_mask_name, sizeof(network_mask_name), inet_ntoa(address->sin_addr));
				local_address = inet_addr(local_address_name);
				network_mask = inet_addr(network_mask_name);
				broadcast_address = (local_address & network_mask) | ~network_mask;
				found = 1;
			}
	}

	if (!found)
		return 0;
	if (gethostname(computer_name, sizeof(computer_name)) == SOCKET_ERROR)
		return 0;
	set_fpu_control_word();
	return 1;
}

// FUNCTION: 0x433180
void deinitialise_winsock(void)
{
	WSACleanup();
}

// FUNCTION: 0x433190
void close_network_machine_sockets(NETWORK_MACHINE *machine)
{
	shutdown(machine->socket, SD_BOTH);
	closesocket(machine->socket);
	if (machine->is_server)
	{
		shutdown(machine->search_socket, SD_BOTH);
		closesocket(machine->search_socket);
	}
}

// FUNCTION: 0x4331e0
NETWORK_MACHINE *create_network_server(NETWORK_MACHINE *machine, int port, int unused)
{
	NETWORK_MACHINE *server;
	SOCKET s;
	SOCKET search_socket;
	NETWORK_ADDRESS address;

	if (!get_network_system_initialised())
	{
#line 332 "\modules5\network\pc\netsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Trying to setup a server listening socket, but network system is not initialised");
		return 0;
	}
	if (port < 0x400 || port > 0xffff)
		return 0;
	s = create_network_socket();
	memset(&address, 0, sizeof(address));
	address.address = local_address;
	address.family = AF_INET;
	address.port = swap_network_short(port);
	if (bind(s, &address, sizeof(address)) == SOCKET_ERROR)
	{
		WSAGetLastError();
		return 0;
	}
	server = machine;
	if (!server)
		server = create_network_machine();
	server->socket = s;
	server->address = address;
	server->is_server = 1;
	search_socket = create_network_socket();
	memset(&address, 0, sizeof(address));
	address.address = local_address;
	address.family = AF_INET;
	address.port = swap_network_short(SEARCH_PORT);
	if (bind(search_socket, &address, sizeof(address)) == SOCKET_ERROR)
	{
		WSAGetLastError();
		return 0;
	}
	server->search_socket = search_socket;
	server->search_address = address;
	server->reply_socket = create_network_socket();
	return server;
}

// FUNCTION: 0x433340
NETWORK_MACHINE *connect_to_network_server(const char *address_name, NETWORK_ADDRESS *server_address, int port)
{
	NETWORK_MACHINE *machine;
	SOCKET s;
	NETWORK_ADDRESS address;
	int connected;
	int ok = 1;

	if (!get_network_system_initialised())
	{
#line 447 "\modules5\network\pc\netsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Trying to connect to a server socket, but network system is not initialised");
		ok = 0;
	}
	if (port < 0x400 || port > 0xffff)
		ok = 0;
	if (address_name)
	{
		unsigned long ip;

		memset(&address, 0, sizeof(address));
		ip = inet_addr(address_name);
		if (ip == INADDR_NONE)
		{
			HOSTENT *host = gethostbyname(address_name);

			if (host)
				ip = *(unsigned long *)host->h_addr_list[0];
		}
		if (ip == INADDR_NONE)
			ok = 0;
		address.address = ip;
	}
	else if (server_address)
		address = *server_address;
	else
	{
#line 498 "\modules5\network\pc\netsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Server and remote server have both not been specified");
	}
	address.family = AF_INET;
	address.port = swap_network_short(port);
	if (ok)
	{
		s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
		if (s == INVALID_SOCKET)
			;
		else
		{
			unsigned long nonblocking = 1;

			if (!ioctlsocket(s, FIONBIO, &nonblocking))
			{
				connected = 0;
				if (connect(s, &address, sizeof(address)) == SOCKET_ERROR)
					if (WSAGetLastError() == WSAEWOULDBLOCK)
					{
						FD_SET set;
						TIMEVAL timeout;
						int yes = 1;	/* a plain connected = 1 lets the compiler fold the loop test away */

						set.fd_array[0] = s;
						set.fd_count = 1;
						timeout.tv_sec = 0;
						timeout.tv_usec = 0;

						while (!connected)
						{
							Sleep(100);
							select(0, 0, &set, 0, &timeout);
							if (__WSAFDIsSet(s, &set))
								connected = yes;
						}
					}
			}
		}
	}
	machine = create_network_machine();
	machine->is_server = 0;
	if (ok)
	{
		machine->socket = s;
		machine->address = address;
	}
	else
		machine->socket = INVALID_SOCKET;
	return machine;
}

// FUNCTION: 0x433550
int open_network_search_sockets(NETWORK_SESSION_SEARCH *search)
{
	SOCKET s;
	unsigned long nonblocking;
	NETWORK_ADDRESS address;

	if (!get_network_system_initialised())
	{
#line 614 "\modules5\network\pc\netsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Trying to setup a search listening socket, but network system is not initialised");
		return 0;
	}
	s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (s == INVALID_SOCKET)
	{
		WSAGetLastError();
		return 0;
	}
	nonblocking = 1;
	if (ioctlsocket(s, FIONBIO, &nonblocking))
		return 0;
	memset(&address, 0, sizeof(address));
	address.family = AF_INET;
	address.address = local_address;
	address.port = swap_network_short(SEARCH_PORT);
	if (bind(s, &address, sizeof(address)) == SOCKET_ERROR)
	{
		nonblocking = WSAGetLastError();
		return 0;
	}
	search->receive_socket = s;
	search->receive_address = address;
	s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (s == INVALID_SOCKET)
		return 0;
	nonblocking = 1;
	if (ioctlsocket(s, FIONBIO, &nonblocking))
		return 0;
	memset(&address, 0, sizeof(address));
	address.family = AF_INET;
	address.address = broadcast_address;
	address.port = swap_network_short(SEARCH_PORT);
	search->send_socket = s;
	search->broadcast_address = address;
	return 1;
}

// FUNCTION: 0x4336c0
void close_network_search_sockets(NETWORK_SESSION_SEARCH *search)
{
	if (!get_network_system_initialised())
	{
#line 739 "\modules5\network\pc\netsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Trying to destroy a search listening socket, but network system is not initialised");
	}
	else
	{
		closesocket(search->receive_socket);
		search->receive_socket = INVALID_SOCKET;
		closesocket(search->send_socket);
		search->send_socket = INVALID_SOCKET;
	}
}

// FUNCTION: 0x433720
NETWORK_MACHINE *receive_network_server_packet(NETWORK_MACHINE *server, NETWORK_PACKET *packet)
{
	NETWORK_ADDRESS address;
	int address_size = sizeof(address);
	NETWORK_SESSION *session;
	NETWORK_MACHINE *machine;
	int size = recvfrom(server->socket, (char *)&packet->header, sizeof(packet->header) + sizeof(packet->data), 0,
		&address, &address_size);

	if (size == SOCKET_ERROR || size == 0)
		return 0;
	session = get_current_network_session();

	for (machine = get_network_session_first_machine(session); machine; machine = get_network_session_next_machine(session, machine))
		if (!memcmp(&machine->address, &address, sizeof(address)))
		{
			machine->time_since_received = 0.0f;
			return machine;
		}

	machine = create_network_machine();
	machine->state = MACHINE_STATE_NEW;
	machine->is_server = 0;
	machine->socket = INVALID_SOCKET;
	machine->address = address;
	machine->server = server;
	insert_list_node(&session->machines, &machine->node, 0);
	initialise_list(&machine->unsent_packets);
	return machine;
}

// FUNCTION: 0x433820
int receive_network_client_packet(NETWORK_MACHINE *machine, NETWORK_PACKET *packet)
{
	int size;

	if (machine->socket == INVALID_SOCKET)
		return 0;
	size = recv(machine->socket, (char *)&packet->header, sizeof(packet->header) + sizeof(packet->data), 0);
	if (size == SOCKET_ERROR)
	{
		WSAGetLastError();
		return 0;
	}
	machine->time_since_received = 0.0f;
	return size;
}

// FUNCTION: 0x433860
int receive_network_packet_from(int socket, NETWORK_PACKET *packet, NETWORK_ADDRESS *address)
{
	NETWORK_ADDRESS from;
	int from_size = sizeof(from);
	int size = recvfrom(socket, (char *)&packet->header, sizeof(packet->header) + sizeof(packet->data), 0,
		&from, &from_size);

	if (size == SOCKET_ERROR || size < sizeof(NETWORK_PACKET_HEADER))
		return 0;
	*address = from;
	return 1;
}

// FUNCTION: 0x4338c0
void transmit_network_packet(NETWORK_MACHINE *machine, NETWORK_PACKET *packet)
{
	int length = packet->header.length + sizeof(NETWORK_PACKET_HEADER);
	char *data = (char *)&packet->header;
	int size;

	if (machine->server)
	{
		if (machine->server->socket != INVALID_SOCKET)
			size = sendto(machine->server->socket, data, length, 0, &machine->address, sizeof(machine->address));
		else
			size = length;
	}
	else if (machine->socket != INVALID_SOCKET)
		size = send(machine->socket, data, length, 0);
	else
		size = length;
	if (size != SOCKET_ERROR && size == length)
		machine->time_since_sent = 0.0f;
}

// FUNCTION: 0x433940
unsigned short swap_network_short(int value)
{
	unsigned short v = value;
	int result = (unsigned short)(((v & 0xff) << 8) | ((v & 0xff00) >> 8));

	return result;
}

// FUNCTION: 0x433970
int *get_unread_network_system_value(void)
{
	return &unread_network_system_value;
}

#define ADD_TO_LENGTH(header, n) { int new_length = (header).length + (n); (header).length = new_length; }

// FUNCTION: 0x433980
void reply_to_network_searches(NETWORK_SESSION *session, NETWORK_MACHINE *machine)
{
	NETWORK_ADDRESS address;
	char *data;
	NETWORK_PACKET packet;

	while (receive_network_packet_from(machine->search_socket, &packet, &address))
		if (packet.header.type == MESSAGE_SEARCH_REQUEST)
		{
			data = packet.data;
			packet.header.system = 1;
			/* source uncertain (docs/uncertain-matches.md): a test that leaves no code, only the stack slots need it */
			if (packet.times_sent) { }
			packet.header.slot = NO_SLOT;
			packet.header.sequence = 0;
			packet.header.type = MESSAGE_SEARCH_REPLY;
			packet.header.sub_sequence = 0;
			packet.header.length = 0;
			packet.header.count = 1;
			WRITE_INT(data, session->port);
			ADD_TO_LENGTH(packet.header, 4);
			memcpy(data, session->name, sizeof(session->name));
			data += sizeof(session->name);
			packet.header.length += sizeof(session->name);
			memcpy(data, session->criteria, sizeof(session->criteria));
			data += sizeof(session->criteria);
			packet.header.length += sizeof(session->criteria);
			WRITE_INT(data, session->open_slots);
			ADD_TO_LENGTH(packet.header, 4);
			WRITE_INT(data, session->used_slots);
			ADD_TO_LENGTH(packet.header, 4);
			WRITE_INT(data, session->open_private_slots);
			ADD_TO_LENGTH(packet.header, 4);
			WRITE_INT(data, session->used_private_slots);
			ADD_TO_LENGTH(packet.header, 4);
			address.port = swap_network_short(SEARCH_PORT);
			sendto(machine->reply_socket, (char *)&packet.header, packet.header.length + sizeof(NETWORK_PACKET_HEADER), 0,
				&address, sizeof(address));
		}
}

// FUNCTION: 0x433b50
SOCKET create_network_socket(void)
{
	SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	unsigned long nonblocking;

	if (s == INVALID_SOCKET)
	{
#line 1080 "\modules5\network\pc\netsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Socket returned an invalid socket");
		return 0;
	}
	nonblocking = 1;
	if (ioctlsocket(s, FIONBIO, &nonblocking))
	{
#line 1089 "\modules5\network\pc\netsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf(" Unable to set receive socket into non-blocking mode");
		return 0;
	}
	return s;
}
