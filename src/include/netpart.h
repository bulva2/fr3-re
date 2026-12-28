/* Parts of the network code that only appnet.c uses. Header name is ours. */
#ifndef NETPART_H
#define NETPART_H

#include <network.h>

extern void set_network_player_name(NETWORK_PLAYER *player, const wchar_t *name);
extern void network_stub_433d50(NETWORK_MACHINE *machine, int *x);

#endif
