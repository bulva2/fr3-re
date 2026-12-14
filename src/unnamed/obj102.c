/* Object 102: PC part of the network machines (next to \modules5\network\pc\netsys.c); original names and file unknown. */

#include <network.h>
#include <safemem.h>

// FUNCTION: 0x433c00
int func_433c00(NETWORK_MACHINE *machine)
{
	machine->is_server = 0;
	return 1;
}

// FUNCTION: 0x433c10
void func_433c10(NETWORK_MACHINE *machine)
{
	LIST_NODE *node;
	LIST_NODE *next;
	NETWORK_PACKET *packet;
	int i;

	safe_free(network_memory_pool, machine->buffer);
	machine->buffer = 0;
	func_433190(machine);
	for (i = 0; i < 32; i++)
	{
		packet = machine->sent_packets[i];
		if (packet)
		{
			func_432720(machine, packet);
			func_432f20(packet);
		}
		packet = machine->received_packets[i];
		if (packet)
		{
			func_4327b0(machine, packet);
			func_432f20(packet);
		}
	}
	for (node = func_42f120(&machine->unsent_packets); node; node = next)
	{
		next = func_42f130(node);
		packet = func_42f060(node);
		func_42f0d0(&machine->unsent_packets, node);
		func_432f20(packet);
	}
	for (node = func_42f120(&machine->ordered_packets); node; node = next)
	{
		next = func_42f130(node);
		packet = func_42f060(node);
		func_42f0d0(&machine->ordered_packets, node);
		func_432f20(packet);
	}
	for (node = func_42f120(&machine->local_packets); node; node = next)
	{
		next = func_42f130(node);
		packet = func_42f060(node);
		func_42f0d0(&machine->local_packets, node);
		func_432f20(packet);
	}
	safe_free(network_memory_pool, machine);
}

// FUNCTION: 0x433d50
void func_433d50(void)
{
}
