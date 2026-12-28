/* \modules5\network\pc\netmat.c - searching for network sessions. Original range 0x433d60-0x434246. Names are ours. */

#include <string.h>
#include <winsock2.h>
#include <debug.h>
#include <network.h>
#include <safemem.h>
#include <safestr.h>

LIST network_session_searches;

// FUNCTION: 0x433d60
NETWORK_SESSION_SEARCH *create_network_session_search(MEMORY_POOL pool)
{
	NETWORK_SESSION_SEARCH *search;
	int i;

	if (!get_network_system_initialised())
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
	initialise_list(&search->sessions);
	initialise_list_node(&search->node, search);
	search->state = 1;
	return search;
}

// FUNCTION: 0x433e10
void destroy_network_session_search(MEMORY_POOL pool, NETWORK_SESSION_SEARCH *search)
{
	safe_free(pool, search);
}

// FUNCTION: 0x433e20
void reset_network_session_search(MEMORY_POOL pool, NETWORK_SESSION_SEARCH *search)
{
	LIST *sessions = &search->sessions;
	LIST_NODE *node;

	search->state = 1;

	for (node = get_list_first_node(sessions); node; node = get_list_first_node(sessions))
	{
		remove_list_node(sessions, node);
		free_network_session(get_list_node_data(node));
	}
}

// FUNCTION: 0x433e60
void set_network_session_search_criteria(NETWORK_SESSION_SEARCH *search, int index, int value)
{
	search->criteria[index] = value;
}

// FUNCTION: 0x433e70
int get_network_session_search_criteria(NETWORK_SESSION_SEARCH *search, int index)
{
	return search->criteria[index];
}

// FUNCTION: 0x433e80
void start_network_session_search(NETWORK_SESSION_SEARCH *search)
{
	if (!search->use_address_name)
	{
		if (!open_network_search_sockets(search))
		{
#line 139 "\modules5\network\pc\netmat.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to start a network session search. Error opening a socket to listen for results");
		}
		else
		{
			NETWORK_PACKET_HEADER header;

			header.system = 1;
			header.slot = NO_SLOT;
			header.sequence = 0;
			header.length = 0;
			header.type = MESSAGE_SEARCH_REQUEST;
			header.sub_sequence = 0;
			header.count = 1;
			sendto(search->send_socket, (char *)&header, sizeof(header), 0, &search->broadcast_address,
				sizeof(search->broadcast_address));
		}
	}
	search->time = 0.0f;
	search->state = 2;
	add_active_network_session_search(search);
}

// FUNCTION: 0x433f30
int get_network_session_search_state(NETWORK_SESSION_SEARCH *search)
{
	return search->state;
}

// FUNCTION: 0x433f40
int get_network_session_search_number_of_sessions(NETWORK_SESSION_SEARCH *search)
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

	for (node = get_list_first_node(&search->sessions); node; node = get_list_next_node(node))
		count++;

	return count;
}

// FUNCTION: 0x433f90
NETWORK_SESSION *get_network_session_search_first_session(NETWORK_SESSION_SEARCH *search)
{
	return get_list_node_data(get_list_first_node(&search->sessions));
}

// FUNCTION: 0x433fa0
NETWORK_SESSION *get_network_session_search_next_session(NETWORK_SESSION_SEARCH *search, NETWORK_SESSION *session)
{
	NETWORK_SESSION *next = 0;
	LIST_NODE *node = get_list_next_node(&session->node);

	if (node)
		next = get_list_node_data(node);
	return next;
}

// FUNCTION: 0x433fc0
void set_network_session_search_address_name(NETWORK_SESSION_SEARCH *search, const char *address_name)
{
	safe_strcpy(search->address_name, sizeof(search->address_name), address_name);
	search->use_address_name = 1;
}

// FUNCTION: 0x433fe0
void add_active_network_session_search(NETWORK_SESSION_SEARCH *search)
{
	insert_list_node(&network_session_searches, &search->node, 0);
}

// FUNCTION: 0x434000
void remove_active_network_session_search(NETWORK_SESSION_SEARCH *search)
{
	remove_list_node(&network_session_searches, &search->node);
}

// FUNCTION: 0x434020
void add_network_session_search_session(NETWORK_SESSION_SEARCH *search, NETWORK_SESSION *session)
{
	insert_list_node(&search->sessions, &session->node, 0);
}

// FUNCTION: 0x434040
void remove_network_session_search_session(NETWORK_SESSION_SEARCH *search, NETWORK_SESSION *session)
{
	remove_list_node(&search->sessions, &session->node);
}

// FUNCTION: 0x434050
void update_network_session_searches(float time)
{
	LIST_NODE *node;
	LIST_NODE *next;

	for (node = get_list_first_node(&network_session_searches); node; node = next)
	{
		NETWORK_SESSION_SEARCH *search;

		next = get_list_next_node(node);
		search = get_list_node_data(node);
		switch (search->state)
		{
			NETWORK_SESSION *session;

			case 2:
				if (search->use_address_name)
				{
					search->state = 5;
					session = create_network_session();
					session->role = NETWORK_ROLE_CLIENT;
					session->local_machine = 0;
					session->server = 0;
					session->unread_flag = 0;
					session->use_address_name = 1;
					safe_strcpy(session->address_name, sizeof(session->address_name), search->address_name);
					add_network_session_search_session(search, session);
					remove_active_network_session_search(search);
				}
				else
				{
					NETWORK_PACKET packet;
					NETWORK_ADDRESS address;

					search->time += time;

					while (receive_network_packet_from(search->receive_socket, &packet, &address))
					{
						if (packet.header.type == MESSAGE_SEARCH_REPLY)
						{
							char *data = packet.data;

							session = create_network_session();
							session->in_use = 2;
							session->role = NETWORK_ROLE_CLIENT;
							session->local_machine = 0;
							session->server = 0;
							session->unread_flag = 0;
							session->use_address_name = 0;
							session->address = address;
							session->port = READ_INT(data);
							memcpy(session->name, data, sizeof(session->name));
							data += sizeof(session->name);
							memcpy(session->criteria, data, sizeof(session->criteria));
							data += sizeof(session->criteria);
							session->open_slots = READ_INT(data);
							session->used_slots = READ_INT(data);
							session->open_private_slots = READ_INT(data);
							session->used_private_slots = READ_INT(data);
							add_network_session_search_session(search, session);
						}
					}

					if (search->time > 1.0f)
					{
						search->state = 5;
						remove_active_network_session_search(search);
						close_network_search_sockets(search);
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
