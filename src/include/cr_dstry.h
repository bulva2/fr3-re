/* \fr3\source\entity\mobile\vehicle\car\cr_dstry.c: destroying cars. Header name is ours. */
#ifndef CR_DSTRY_H
#define CR_DSTRY_H

#include <entity.h>

extern void overload_car_destroy_functions(void);
extern void destroy_car_entities(void);
extern void free_car_entity_data(ENTITY *en);

#endif
