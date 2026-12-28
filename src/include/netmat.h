/* \modules5\network\pc\netmat.c: searching for network sessions. Header name is ours. */
#ifndef NETMAT_H
#define NETMAT_H

#include <memalloc.h>
#include <network.h>

extern NETWORK_SESSION_SEARCH *create_network_session_search(MEMORY_POOL pool);
extern void destroy_network_session_search(MEMORY_POOL pool, NETWORK_SESSION_SEARCH *search);
extern void reset_network_session_search(MEMORY_POOL pool, NETWORK_SESSION_SEARCH *search);
extern NETWORK_SESSION *get_network_session_search_first_session(NETWORK_SESSION_SEARCH *search);
extern NETWORK_SESSION *get_network_session_search_next_session(NETWORK_SESSION_SEARCH *search, NETWORK_SESSION *session);

#endif
