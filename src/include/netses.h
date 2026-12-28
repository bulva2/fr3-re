/* \modules5\network\netses.c: network sessions, their players and machines. Header name is ours. */
#ifndef NETSES_H
#define NETSES_H

#include <network.h>
#include <stddef.h>

extern int get_network_session_criteria(NETWORK_SESSION *session, int index);
extern void set_network_session_criteria(NETWORK_SESSION *session, int index, int value);
extern void set_network_session_open_slots(NETWORK_SESSION *session, int value);
extern void set_network_session_open_private_slots(NETWORK_SESSION *session, int value);
extern int get_network_session_number_of_players(NETWORK_SESSION *session);
extern int get_network_session_maximum_players(NETWORK_SESSION *session);
extern wchar_t *get_network_session_name(NETWORK_SESSION *session);
extern void set_network_session_name(NETWORK_SESSION *session, const wchar_t *name);
extern NETWORK_MACHINE *get_network_session_local_machine(NETWORK_SESSION *session);
extern void set_network_session_local_machine(NETWORK_SESSION *session, NETWORK_MACHINE *machine);
extern void set_network_session_server(NETWORK_SESSION *session, NETWORK_MACHINE *machine);
extern int get_network_session_player_count(NETWORK_SESSION *session);
extern NETWORK_PLAYER *get_network_session_first_player(NETWORK_SESSION *session);
extern NETWORK_PLAYER *get_network_session_next_player(NETWORK_SESSION *session, NETWORK_PLAYER *player);

#endif
