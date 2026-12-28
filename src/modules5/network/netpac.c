/* \modules5\network\netpac.c - the pool of network packets. Original range 0x432e00-0x432f44. Names are ours. */

#include <string.h>
#include <debug.h>
#include <network.h>
#include <safemem.h>

#define NUMBER_OF_PACKETS 1536

NETWORK_PACKET *network_packets = 0;
LIST unused_network_packets;
LIST used_network_packets;

// FUNCTION: 0x432e00
void initialise_network_packets(void)
{
	int i;

	network_packets = safe_malloc_aligned_memory(network_memory_pool, NUMBER_OF_PACKETS * sizeof(NETWORK_PACKET), 0);
	memset(network_packets, 0, NUMBER_OF_PACKETS * sizeof(NETWORK_PACKET));
	initialise_list(&unused_network_packets);
	initialise_list(&used_network_packets);

	for (i = 0; i < NUMBER_OF_PACKETS; i++)
	{
		initialise_list_node(&network_packets[i].machine_node, &network_packets[i]);
		initialise_list_node(&network_packets[i].pool_node, &network_packets[i]);
		insert_list_node(&unused_network_packets, &network_packets[i].pool_node, 0);
	}
}

// FUNCTION: 0x432e90
void deinitialise_network_packets(void)
{
	safe_free(network_memory_pool, network_packets);
}

// FUNCTION: 0x432eb0
int get_number_of_unused_network_packets(void)
{
	return get_list_count(&unused_network_packets);
}

// FUNCTION: 0x432ec0
NETWORK_PACKET *create_network_packet(void)
{
	LIST_NODE *node = get_list_first_node(&unused_network_packets);

	if (!node)
	{
#line 85 "\modules5\network\netpac.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to get a free network packet, the pool has been exhausted");
	}
	remove_list_node(&unused_network_packets, node);
	insert_list_node(&used_network_packets, node, 0);
	return get_list_node_data(node);
}

// FUNCTION: 0x432f20
void destroy_network_packet(NETWORK_PACKET *packet)
{
	remove_list_node(&used_network_packets, &packet->pool_node);
	insert_list_node(&unused_network_packets, &packet->pool_node, 0);
}
