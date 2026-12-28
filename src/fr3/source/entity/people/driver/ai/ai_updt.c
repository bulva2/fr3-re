/* \fr3\source\entity\people\driver\ai\ai_updt.c: one step of a computer driver: perceive, decide, then steer, accelerate and brake.
   Names are FR2's. Original range 0x4e6cc0-0x4e6e4e. */

#include <debug.h>
#include <entity.h>
#include <gametype.h>
#include <gameflow.h>
#include <vector.h>
#include <ai.h>

extern void update_driver_inputs_to_car(ENTITY *car_en, AI_ACTION *action);
extern void limit_acceleration_of_slipping_wheels(ENTITY *car_en, AI_ACTION *action);
extern void steer_against_slide(ENTITY *car_en, AI_ACTION *action);
extern void update_relay_car_behaviour(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
extern void block_overtaking_car(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
extern void vector_xyz_normalise_function(VECTOR *result, VECTOR *vector);

void combine_and_finalise_ai_input(ENTITY *car_en, AI_ACTION *actions);

// FUNCTION: 0x4e6cc0
void race_ai_car(ENTITY *driver_en)
{
	ENTITY *car_en = fn_get_entity_first_child[driver_en->type][LIST_TYPE_CAR](driver_en, LIST_TYPE_CAR);
	AI_PERCEPTION perceptions;
	AI_ACTION action;

	initialise_ai_perception(&perceptions);
	initialise_ai_action(&action);
	ai_generate_intention(car_en, &perceptions, &action);
	if (get_gameflow_gameplay_type() == GAME_TYPE_OVERTAKE)
		block_overtaking_car(car_en, &perceptions, &action);
	else if (get_gameflow_gameplay_type() == GAME_TYPE_RELAY)
		update_relay_car_behaviour(car_en, &perceptions, &action);
	combine_and_finalise_ai_input(car_en, &action);
	update_driver_inputs_to_car(car_en, &action);
}

// FUNCTION: 0x4e6d80
void combine_and_finalise_ai_input(ENTITY *car_en, AI_ACTION *actions)
{
	switch (actions->behaviour_output_steering_type)
	{
		case AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_DONE:
			break;
		case AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_OFFSET:
		case AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_OFFSET_AND_LOOKAHEAD:
			calculate_ai_racing_steering(car_en, actions);
			break;
		case AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_VECTOR:
			vector_xyz_normalise_function(&actions->steering, &actions->steering);
			actions->behaviour_output_steering_type = AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_DONE;
			break;
		default:
#line 147 "\fr3\source\entity\people\driver\ai\ai_updt.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("Illegal ai_behaviour_output_steering_type %d!", actions->behaviour_output_steering_type);
			break;
	}
	switch (actions->behaviour_output_acceleration_type)
	{
		case AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_DONE:
		case AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_2:
			break;
		case AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_3:
			calculate_ai_racing_accelerations(car_en, actions);
			limit_acceleration_of_slipping_wheels(car_en, actions);
			steer_against_slide(car_en, actions);
			break;
		default:
#line 177 "\fr3\source\entity\people\driver\ai\ai_updt.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("Illegal ai_behaviour_output_accceleration_type %d!", actions->behaviour_output_acceleration_type);
			break;
	}
	if (actions->behaviour_output_acceleration_type == AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_2)
		actions->behaviour_output_acceleration_type = AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_DONE;
	if (get_gameflow_gameplay_type() == GAME_TYPE_OVERTAKE)
		actions->braking = 0.0f;
}
