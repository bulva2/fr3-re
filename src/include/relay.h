/* \fr3\source\entity\gameplay\gamemode\relay.c: a relay race. Header name is ours. */
#ifndef RELAY_H
#define RELAY_H

#include <entity.h>

extern void initialise_relay(void);
extern ENTITY *relay_get_next_car(ENTITY *car_en);
extern ENTITY *relay_get_current_car(ENTITY *car_en);
extern float relay_get_handover_offset(ENTITY *car_en);

#endif
