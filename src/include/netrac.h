/* \fr3\source\entity\gameplay\gamemode\netrac.c: the network race. Header name is ours. */
#ifndef NETRAC_H
#define NETRAC_H

#include <stddef.h>

extern void initialise_network_race(void);
extern int get_number_of_standings(void);
extern int get_standing_id(int index);
extern int get_standing_position(int index);
extern int get_standing_latency(int index);
extern float get_standing_time(int index);
extern wchar_t *get_standing_name(int index);
extern void initialise_standings(void);

#endif
