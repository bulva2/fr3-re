/* Object 102: PC part of the network machines (next to \modules5\network\pc\netsys.c); original names and file unknown. */

#include <network.h>

extern void safe_free(int pool, void *ptr);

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

	safe_free(data_58f654, machine->buffer);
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
	for (node = func_42f120(&machine->x288); node; node = next)
	{
		next = func_42f130(node);
		packet = func_42f060(node);
		func_42f0d0(&machine->x288, node);
		func_432f20(packet);
	}
	for (node = func_42f120(&machine->x294); node; node = next)
	{
		next = func_42f130(node);
		packet = func_42f060(node);
		func_42f0d0(&machine->x294, node);
		func_432f20(packet);
	}
	for (node = func_42f120(&machine->x2ac); node; node = next)
	{
		next = func_42f130(node);
		packet = func_42f060(node);
		func_42f0d0(&machine->x2ac, node);
		func_432f20(packet);
	}
	safe_free(data_58f654, machine);
}

// FUNCTION: 0x433d50
void func_433d50(void)
{
}
