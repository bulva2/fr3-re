/* Object 102: PC part of the network machines (next to \modules5\network\pc\netsys.c); original names and file unknown. */

#include <network.h>
#include <safemem.h>

// FUNCTION: 0x433c00
int initialise_pc_network_machine(NETWORK_MACHINE *machine)
{
	machine->is_server = 0;
	return 1;
}

// FUNCTION: 0x433c10
void destroy_pc_network_machine(NETWORK_MACHINE *machine)
{
	LIST_NODE *node;
	LIST_NODE *next;
	NETWORK_PACKET *packet;
	int i;

	safe_free(network_memory_pool, machine->buffer);
	machine->buffer = 0;
	close_network_machine_sockets(machine);

	for (i = 0; i < 32; i++)
	{
		packet = machine->sent_packets[i];
		if (packet)
		{
			remove_sent_network_packet(machine, packet);
			destroy_network_packet(packet);
		}
		packet = machine->received_packets[i];
		if (packet)
		{
			remove_received_network_packet(machine, packet);
			destroy_network_packet(packet);
		}
	}

	for (node = get_list_first_node(&machine->unsent_packets); node; node = next)
	{
		next = get_list_next_node(node);
		packet = get_list_node_data(node);
		remove_list_node(&machine->unsent_packets, node);
		destroy_network_packet(packet);
	}

	for (node = get_list_first_node(&machine->ordered_packets); node; node = next)
	{
		next = get_list_next_node(node);
		packet = get_list_node_data(node);
		remove_list_node(&machine->ordered_packets, node);
		destroy_network_packet(packet);
	}

	for (node = get_list_first_node(&machine->local_packets); node; node = next)
	{
		next = get_list_next_node(node);
		packet = get_list_node_data(node);
		remove_list_node(&machine->local_packets, node);
		destroy_network_packet(packet);
	}

	safe_free(network_memory_pool, machine);
}

// FUNCTION: 0x433d50
void network_stub_433d50(NETWORK_MACHINE *machine, int *x)
{
}
