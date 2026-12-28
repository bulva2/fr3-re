/* \fr3\source\appnet\netmem.c: the machines taking part in a network race, kept in a list, with the local machine and the server picked
   out. Header name is ours. */
#ifndef NETMEM_H
#define NETMEM_H

#include <netgame.h>
#include <network.h>

extern void clear_network_race_machine_flags(void);
extern NETWORK_RACE_MACHINE *add_network_race_machine(NETWORK_MACHINE *network_machine, int server);
extern void remove_network_race_machine(NETWORK_RACE_MACHINE *machine);
extern void remove_all_network_race_machines(void);
extern NETWORK_RACE_MACHINE *find_network_race_machine(NETWORK_MACHINE *network_machine);
extern void clear_network_race_machine_cars(void);
extern int get_number_of_network_race_machines(void);
extern void set_local_network_race_machine(NETWORK_RACE_MACHINE *machine);
extern NETWORK_RACE_MACHINE *get_server_network_race_machine(void);
extern void set_local_network_race_machine_state(int state);
extern void set_network_race_machine_state(int id, int state);
extern int all_network_race_clients_in_state(int state);
extern void set_network_race_machine_received(NETWORK_RACE_MACHINE *machine, int x);
extern int get_network_race_clients_received(int *received);
extern int local_network_race_machine_in_state(int state);
extern int server_network_race_machine_in_state(int state);
extern void set_local_network_race_machine_car(int a, int b);

#endif
