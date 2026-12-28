/* Object 101: PC part of the network sessions (after \modules5\network\pc\netsys.c); original names and file unknown. */

#include <network.h>

// FUNCTION: 0x433be0
int initialise_pc_network_session(NETWORK_SESSION *session)
{
	session->criteria_changed = 0;
	session->port = get_network_port(session);
	return 1;
}
