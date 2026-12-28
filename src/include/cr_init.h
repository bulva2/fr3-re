/* \fr3\source\entity\mobile\vehicle\car\cr_init.c: setting up a car entity. Header name is ours. */
#ifndef CR_INIT_H
#define CR_INIT_H

#include <entity.h>

extern void initialise_car_entity(ENTITY *en);
extern void deinitialise_car_entity(ENTITY *en);
extern void initialise_car_catchup_values(ENTITY *car_en);

#endif
