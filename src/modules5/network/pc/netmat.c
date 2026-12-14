/* \modules5\network\pc\netmat.c - searching for network sessions. Original range 0x433d60-0x434246. Names are ours. */

#include <string.h>
#include <winsock2.h>
#include <debug.h>
#include <network.h>

extern void *safe_malloc_aligned_memory(int pool, int size, int align);
extern void safe_free(int pool, void *ptr);
extern int safe_sprintf(char *dst, int size, const char *format, ...);
extern char *safe_strcpy(char *dst, int size, const char *src);

#define READ_INT(p) ((p) += 4, *(int *)((p) - 4))

LIST data_751300;

// FUNCTION: 0x433d60
NETWORK_SESSION_SEARCH *func_433d60(int pool)
{
	NETWORK_SESSION_SEARCH *search;
	int i;

	if (!func_430200())
	{
#line 36 "\modules5\network\pc\netmat.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to create a network_session_search as the network system has not been initialised yet");
		return 0;
	}
	search = safe_malloc_aligned_memory(pool, sizeof(NETWORK_SESSION_SEARCH), 0);
	memset(search, 0, sizeof(NETWORK_SESSION_SEARCH));
	for (i = 0; i < 10; i++)
		search->criteria[i] = -1;
	search->use_address_name = 0;
	safe_sprintf(search->address_name, sizeof(search->address_name), "");
	func_42f020(&search->sessions);
	func_42f040(&search->node, search);
	search->state = 1;
	return search;
}

// FUNCTION: 0x433e10
void func_433e10(int pool, NETWORK_SESSION_SEARCH *search)
{
	safe_free(pool, search);
}

// FUNCTION: 0x433e20
void func_433e20(int pool, NETWORK_SESSION_SEARCH *search)
{
	LIST *sessions = &search->sessions;
	LIST_NODE *node;

	search->state = 1;
	for (node = func_42f120(sessions); node; node = func_42f120(sessions))
	{
		func_42f0d0(sessions, node);
		func_431bf0(func_42f060(node));
	}
}

// FUNCTION: 0x433e60
void func_433e60(NETWORK_SESSION_SEARCH *search, int index, int value)
{
	search->criteria[index] = value;
}

// FUNCTION: 0x433e70
int func_433e70(NETWORK_SESSION_SEARCH *search, int index)
{
	return search->criteria[index];
}

// FUNCTION: 0x433e80
void func_433e80(NETWORK_SESSION_SEARCH *search)
{
	if (!search->use_address_name)
	{
		if (!func_433550(search))
		{
#line 139 "\modules5\network\pc\netmat.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to start a network session search. Error opening a socket to listen for results");
		}
		else
		{
			NETWORK_PACKET_HEADER header;

			header.system = 1;
			header.slot = 0xfff;
			header.sequence = 0;
			header.length = 0;
			header.type = 8;
			header.sub_sequence = 0;
			header.count = 1;
			sendto(search->send_socket, (char *)&header, sizeof(header), 0, &search->broadcast_address, 16);
		}
	}
	search->time = 0.0f;
	search->state = 2;
	func_433fe0(search);
}

// FUNCTION: 0x433f30
int func_433f30(NETWORK_SESSION_SEARCH *search)
{
	return search->state;
}

// FUNCTION: 0x433f40
int func_433f40(NETWORK_SESSION_SEARCH *search)
{
	LIST_NODE *node;
	int count;

	if (search->state != 5)
	{
#line 208 "\modules5\network\pc\netmat.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Trying to get number of sessions from a network session search, but the search has not got the resuls ready yet");
	}
	count = 0;
	for (node = func_42f120(&search->sessions); node; node = func_42f130(node))
		count++;
	return count;
}

// FUNCTION: 0x433f90
NETWORK_SESSION *func_433f90(NETWORK_SESSION_SEARCH *search)
{
	return func_42f060(func_42f120(&search->sessions));
}

// FUNCTION: 0x433fa0
NETWORK_SESSION *func_433fa0(NETWORK_SESSION_SEARCH *search, NETWORK_SESSION *session)
{
	LIST_NODE *node;
	NETWORK_SESSION *next = 0;

	node = func_42f130(&session->node);
	if (node)
		next = func_42f060(node);
	return next;
}

// FUNCTION: 0x433fc0
void func_433fc0(NETWORK_SESSION_SEARCH *search, const char *address_name)
{
	safe_strcpy(search->address_name, sizeof(search->address_name), address_name);
	search->use_address_name = 1;
}

// FUNCTION: 0x433fe0
void func_433fe0(NETWORK_SESSION_SEARCH *search)
{
	func_42f090(&data_751300, &search->node, 0);
}

// FUNCTION: 0x434000
void func_434000(NETWORK_SESSION_SEARCH *search)
{
	func_42f0d0(&data_751300, &search->node);
}

// FUNCTION: 0x434020
void func_434020(NETWORK_SESSION_SEARCH *search, NETWORK_SESSION *session)
{
	func_42f090(&search->sessions, &session->node, 0);
}

// FUNCTION: 0x434040
void func_434040(NETWORK_SESSION_SEARCH *search, NETWORK_SESSION *session)
{
	func_42f0d0(&search->sessions, &session->node);
}

// FUNCTION: 0x434050
void func_434050(float time)
{
	LIST_NODE *node;
	LIST_NODE *next;
	NETWORK_SESSION_SEARCH *search;
	NETWORK_SESSION *session;

	for (node = func_42f120(&data_751300); node; node = next)
	{
		next = func_42f130(node);
		search = func_42f060(node);
		switch (search->state)
		{
			case 2:
				if (search->use_address_name)
				{
					search->state = 5;
					session = func_431c70();
					session->x64 = 2;
					session->x6c = 0;
					session->x68 = 0;
					session->x70 = 0;
					session->x74 = 1;
					safe_strcpy(session->address_name, sizeof(session->address_name), search->address_name);
					func_434020(search, session);
					func_434000(search);
				}
				else
				{
					NETWORK_PACKET packet;
					NETWORK_ADDRESS address;

					search->time += time;
					while (func_433860(search->receive_socket, &packet, &address))
					{
						if (packet.header.type == 9)
						{
							char *data = packet.data;

							session = func_431c70();
							session->in_use = 2;
							session->x64 = 2;
							session->x6c = 0;
							session->x68 = 0;
							session->x70 = 0;
							session->x74 = 0;
							session->address = address;
							session->x78 = READ_INT(data);
							memcpy(session->name, data, sizeof(session->name));
							data += sizeof(session->name);
							memcpy(session->criteria, data, sizeof(session->criteria));
							data += sizeof(session->criteria);
							session->x54 = READ_INT(data);
							session->x58 = READ_INT(data);
							session->x5c = READ_INT(data);
							session->x60 = READ_INT(data);
							func_434020(search, session);
						}
					}
					if (search->time > 1.0f)
					{
						search->state = 5;
						func_434000(search);
						func_4336c0(search);
					}
				}
				break;
			case 5:
#line 471 "\modules5\network\pc\netmat.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("There is a network session search on the network system update list, but it already has results ready. This is illegal");
				break;
		}
	}
}
