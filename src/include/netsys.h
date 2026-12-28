/* \modules5\network\pc\netsys.c: the network system on Winsock: sockets, addresses, sending and receiving. Header name is ours. */
#ifndef NETSYS_H
#define NETSYS_H

extern void set_network_interface_address(const char *address);
extern void set_network_default_port(void);
extern int *get_unread_network_system_value(void);

#endif
