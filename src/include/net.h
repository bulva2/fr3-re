/* \modules5\network\net.c: hosting and joining network sessions, sending and receiving packets. Header name is ours. */
#ifndef NET_H
#define NET_H

#include <network.h>

extern int initialise_network_system(int unused, float unused_time);
extern void deinitialise_network_system(void);
extern void close_network_session(void);
extern void update_network_system(float time);
extern int get_network_role(void);
extern void send_network_data(NETWORK_SESSION *session, NETWORK_MACHINE *machine, int system, int type, const char *data, int size, int guaranteed);
extern int receive_network_data(NETWORK_SESSION *session, NETWORK_MACHINE **from, int system_only, char *buffer, int *size);
extern int host_network_session(NETWORK_SESSION *session);
extern int join_network_session(NETWORK_SESSION *session, int id);
extern void leave_network_session(int tell_others);

#endif
