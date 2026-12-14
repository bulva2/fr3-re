/* Object 101: PC part of the network sessions (after \modules5\network\pc\netsys.c); original names and file unknown. */

#include <network.h>

// FUNCTION: 0x433be0
int func_433be0(NETWORK_SESSION *session)
{
	session->x4c = 0;
	session->x78 = func_432fa0(session);
	return 1;
}
