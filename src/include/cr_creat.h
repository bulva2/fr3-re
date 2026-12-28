/* \fr3\source\entity\mobile\vehicle\car\cr_creat.c: creating the cars of a race, and what the machines of a network race send each other
   about them. Header name is ours. */
#ifndef CR_CREAT_H
#define CR_CREAT_H

#include <ent_data.h>
#include <entity.h>

extern ENTITY *create_car_entity(ENTITY *driver_en, DATABASE_CAR *car_data, int livery, int control_type, float total_interpolant,
	float offset, int position, int machine_id);
extern void overload_car_create_functions(void);
extern void calculate_player_cars_average_performance(void);

#endif
