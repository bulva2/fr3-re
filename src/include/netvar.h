/* netvar.c: the variables the machines of a network game send each other. Header name is ours. */
#ifndef _NETVAR_H
#define _NETVAR_H

#include <entity.h>

typedef struct NETWORK_VARIABLE_STRUCT
{
	void *data;
	void (*pack)(struct NETWORK_VARIABLE_STRUCT *variable);
	void (*update)(struct NETWORK_VARIABLE_STRUCT *variable);
	int copy_received;
	void *previous;
	void *latest;
	int size;
	float previous_time;
	float time;
	int update_type;
	ENTITY *id;
	struct NETWORK_VARIABLE_STRUCT *next;
	struct NETWORK_VARIABLE_STRUCT *prev;
} NETWORK_VARIABLE;

extern NETWORK_VARIABLE *add_network_variable(int machine_id, ENTITY *id, void *data, int size, int copy_received);
extern void set_network_variable_pack_function(NETWORK_VARIABLE *variable, void (*pack)(NETWORK_VARIABLE *variable));
extern void set_network_variable_update_function(NETWORK_VARIABLE *variable, void (*update)(NETWORK_VARIABLE *variable), int type);

#endif
