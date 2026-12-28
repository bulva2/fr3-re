/* dr_funcs.c: drivers, and which player has which car. Header name is ours. */
#ifndef DR_FUNCS_H
#define DR_FUNCS_H

#include <entity.h>

extern void overload_driver_functions(void);
extern void give_cars_to_players(void);
extern void give_car_to_player(ENTITY *car);

#endif
