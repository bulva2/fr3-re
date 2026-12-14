/* \modules5\network\netpac.c - the pool of network packets. Original range 0x432e00-0x432f44. Names are ours. */

#include <string.h>
#include <debug.h>
#include <network.h>

#define NUMBER_OF_PACKETS 1536

extern void *safe_malloc_aligned_memory(int pool, int size, int align);
extern void safe_free(int pool, void *ptr);

NETWORK_PACKET *data_58f66c = 0;
LIST unused_network_packets;
LIST used_network_packets;

// FUNCTION: 0x432e00
void func_432e00(void)
{
	int i;

	data_58f66c = safe_malloc_aligned_memory(data_58f654, NUMBER_OF_PACKETS * sizeof(NETWORK_PACKET), 0);
	memset(data_58f66c, 0, NUMBER_OF_PACKETS * sizeof(NETWORK_PACKET));
	func_42f020(&unused_network_packets);
	func_42f020(&used_network_packets);
	for (i = 0; i < NUMBER_OF_PACKETS; i++)
	{
		func_42f040(&data_58f66c[i].machine_node, &data_58f66c[i]);
		func_42f040(&data_58f66c[i].pool_node, &data_58f66c[i]);
		func_42f090(&unused_network_packets, &data_58f66c[i].pool_node, 0);
	}
}

// FUNCTION: 0x432e90
void func_432e90(void)
{
	safe_free(data_58f654, data_58f66c);
}

// FUNCTION: 0x432eb0
int func_432eb0(void)
{
	return func_42f070(&unused_network_packets);
}

// FUNCTION: 0x432ec0
NETWORK_PACKET *func_432ec0(void)
{
	LIST_NODE *node;

	node = func_42f120(&unused_network_packets);
	if (!node)
	{
#line 85 "\modules5\network\netpac.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to get a free network packet, the pool has been exhausted");
	}
	func_42f0d0(&unused_network_packets, node);
	func_42f090(&used_network_packets, node, 0);
	return func_42f060(node);
}

// FUNCTION: 0x432f20
void func_432f20(NETWORK_PACKET *packet)
{
	func_42f0d0(&used_network_packets, &packet->pool_node);
	func_42f090(&unused_network_packets, &packet->pool_node, 0);
}
