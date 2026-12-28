/* The start of each message in a packet of a network race, and the message with the variables of a car (netvar.c). Header name is ours. */
#ifndef NETMSG_H
#define NETMSG_H

/* the start of each message in a packet */
typedef struct
{
	float time;
	unsigned char type;
	unsigned char machine_id;
	unsigned short size;
} NETWORK_MESSAGE;

extern void unpack_network_variables(NETWORK_MESSAGE *message, char *buffer);

#endif
