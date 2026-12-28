/* \fr3\source\appnet\appnet.c: a network race. Header name is ours. */
#ifndef APPNET_H
#define APPNET_H

#include <entity.h>
#include <netgame.h>
#include <network.h>

extern void initialise_network_race_system(void);
extern void reset_network_race(void);
extern void deinitialise_network_race_system(void);
extern void start_network_race(void);
extern void update_network_race_system(void);
extern void set_network_car_active(ENTITY *car, int x);
extern void set_network_race_session(NETWORK_SESSION *session);
extern NETWORK_SESSION *get_network_race_session(void);
extern void set_network_race_search(NETWORK_SESSION_SEARCH *search);
extern NETWORK_SESSION_SEARCH *get_network_race_search(void);
extern float get_network_race_time(void);
extern void update_network_race_settings(void);
extern void set_network_race_machine_default_car(NETWORK_RACE_MACHINE *machine);
extern void set_network_race_machine_car(int car_id, int livery, NETWORK_RACE_MACHINE *machine);
extern void send_local_network_race_participant(NETWORK_MACHINE *machine);
extern void send_invalidate_network_race_participants(void);
extern void send_start_network_race_countdown(void);
extern void toggle_network_race_paused(void);
extern void destroy_network_race_search(void);
extern void join_network_race_session(int id);
extern void host_network_race_session(void);

#endif
