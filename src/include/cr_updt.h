/* \fr3\source\entity\mobile\vehicle\car\cr_updt.c: updates a car each frame, moves the cars of other machines and passes the computer
   drivers' decisions to the car's model. Header name is ours. */
#ifndef CR_UPDT_H
#define CR_UPDT_H

#include <ai.h>
#include <entity.h>

extern void overload_car_update_functions(void);
extern void update_driver_inputs_to_car(ENTITY *car_en, AI_ACTION *action);
extern void disable_network_car(ENTITY *car_en);
extern void enable_network_car(ENTITY *car_en);
extern void network_car_fade_in_finished(ENTITY *car_en);

#endif
