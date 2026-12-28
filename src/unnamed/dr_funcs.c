/* Entity system, dr_funcs.c (our name, after FR2's file layout). overload_driver_functions is FR2's name, the others are
   ours. */

#include <entity.h>
#include <ent_data.h>
#include <ev_push.h>
#include <director.h>

extern void overload_driver_create_functions(void);
extern void overload_driver_destroy_functions(void);
extern void overload_driver_list_functions(void);
extern void overload_driver_update_functions(void);

void give_car_to_player(ENTITY *car);

// FUNCTION: 0x4e6290
void overload_driver_functions(void)
{
	overload_driver_create_functions();
	overload_driver_destroy_functions();
	overload_driver_list_functions();
	overload_driver_update_functions();
}

// FUNCTION: 0x4e62b0
void give_cars_to_players(void)
{
	ENTITY *session = get_session_entity();
	ENTITY *car = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR);

	while (car)
	{
		give_car_to_player(car);
		car = fn_get_entity_child_succ[car->type][LIST_TYPE_SESSION_CAR](car, LIST_TYPE_SESSION_CAR);
	}
	pop_to_stop_events();
}

/* Ends the computer's control of a player's car. */
// FUNCTION: 0x4e6310
void give_car_to_player(ENTITY *car)
{
	ENTITY *session = get_session_entity();
	int control_type = ((CAR_ENTITY *)car->data)->control_type;

	if (control_type == 5 || control_type == 6)
	{
		ENTITY *driver = fn_get_entity_parent[car->type][LIST_TYPE_CAR](car, LIST_TYPE_CAR);

		if (((DRIVER_ENTITY *)driver->data)->player_index != -1)
		{
			int player_index = ((DRIVER_ENTITY *)driver->data)->player_index;

			((CAR_ENTITY *)car->data)->control_type = 1;
			clear_car_model_inputs(((CAR_ENTITY *)car->data)->car_model);
			set_controller_vibration(player_index, 0);
		}
	}
}

/* Lets the computer drive a player's car, for example after the race. */
// FUNCTION: 0x4e6390
void give_car_to_computer(ENTITY *car)
{
	ENTITY *session = get_session_entity();
	int control_type = ((CAR_ENTITY *)car->data)->control_type;

	if (control_type == 1 || control_type == 2)
	{
		ENTITY *driver = fn_get_entity_parent[car->type][LIST_TYPE_CAR](car, LIST_TYPE_CAR);

		if (((DRIVER_ENTITY *)driver->data)->player_index != -1)
		{
			int player_index = ((DRIVER_ENTITY *)driver->data)->player_index;

			((CAR_ENTITY *)car->data)->control_type = 5;
			clear_car_model_inputs(((CAR_ENTITY *)car->data)->car_model);
			set_controller_vibration(player_index, 1);
		}
	}
}
