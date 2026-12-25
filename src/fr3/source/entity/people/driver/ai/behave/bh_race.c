/* \fr3\source\entity\people\driver\ai\behave\bh_race.c (the path is FR2's): how a computer driver steers and brakes when it just
   follows the racing line. Names are FR2's. Original range 0x4e9e90-0x4ea114. */

#include <stddef.h>
#include <math.h>
#include <entity.h>
#include <ent_data.h>
#include <vector.h>

#define TIME_TO_MAX_BRAKING 0.01f
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define MAX(x, y) ((x) > (y) ? (x) : (y))

typedef enum
{
	AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_INVALID,
	AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_DONE,
	AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_OFFSET,
	AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_OFFSET_AND_LOOKAHEAD,
	AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_VECTOR,
	NUM_AI_BEHAVIOUR_OUTPUT_STEERING_TYPES
} AI_BEHAVIOUR_OUTPUT_STEERING_TYPES;

typedef enum
{
	AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_INVALID,
	AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_DONE
} AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPES;

typedef struct
{
	VECTOR steering;
	float braking;
	float speed_limit;
	float acceleration;
	float desired_offset;
	float radius_modifier;
	float steering_lookahead_distance;
	int intention_stage;
	int behaviour_type;
	AI_BEHAVIOUR_OUTPUT_STEERING_TYPES behaviour_output_steering_type;
	AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPES behaviour_output_acceleration_type;
} AI_ACTION;

/* The track being raced on; known members only. */
typedef struct
{
	char unknown_0[0x48];
	float length;
	float one_over_length;
} TRACK_LENGTH_DATA;

extern TRACK_LENGTH_DATA *do_not_use_externd_ai_track;
extern float normalise_interpolant(float interpolant);		/* normalise_interpolant */
extern void vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *vector);
extern void stop_steering_if_car_rolling_in_direction(ENTITY *car_en, AI_ACTION *action, float speed);
extern int calc_current_vertex(float interpolant, int vertex);
extern void get_position_with_offset_on_racing_line(float param, int start_vertex, float offset, VECTOR *position, int limiting_flag);
extern void calc_braking_time_and_distance(ENTITY *en, float current_speed, float target_speed, float max_dcc, float dcc_avail,
	float time_to_max_braking, float *lookahead_time, float *lookahead_distance);
extern float get_smallest_lookahead_acceleration(ENTITY *car_en, int *target_vertex, float *target_distance, float lookahead_distance,
	float max_dcc, float time_to_max_braking, float radius_modifier);

// FUNCTION: 0x4e9e90
float get_steering_lookahead_distance(ENTITY *car_en)
{
	float speed;
	float lookahead_distance;
	float factor;

	speed = ((CAR_ENTITY *)car_en->data)->speed;
	factor = CLAMP((speed - 7.0f) / 75.0f, 0.0f, 1.0f);
	factor *= 0.6f;
	if (factor > 0.0f)
		factor = (float)sqrt(factor) * 0.5f + 0.5f;
	else
		factor = 1.0f;
	lookahead_distance = speed * factor;
	lookahead_distance = MAX(1.0f, lookahead_distance);
	return lookahead_distance;
}

// FUNCTION: 0x4e9f70
void calculate_ai_racing_steering(ENTITY *car_en, AI_ACTION *action)
{
	stop_steering_if_car_rolling_in_direction(car_en, action, -1.0f);
	if (action->behaviour_output_steering_type != AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_DONE)
	{
		VECTOR car_position = ((CAR_ENTITY *)car_en->data)->viewpoint.position;
		VECTOR target_position;
		float interpolant = ((CAR_ENTITY *)car_en->data)->interpolant;
		int current_vertex = ((CAR_ENTITY *)car_en->data)->current_vertex;
		float la_interpolant;
		float lookahead_distance;
		int la_vertex;

		if (action->behaviour_output_steering_type == AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_OFFSET_AND_LOOKAHEAD)
			lookahead_distance = action->steering_lookahead_distance;
		else
			lookahead_distance = get_steering_lookahead_distance(car_en);
		la_interpolant = lookahead_distance * do_not_use_externd_ai_track->one_over_length + interpolant;
		la_interpolant = normalise_interpolant(la_interpolant);
		la_vertex = calc_current_vertex(la_interpolant, current_vertex);
		get_position_with_offset_on_racing_line(la_interpolant, la_vertex, action->desired_offset, &target_position, 0);
		action->steering.x = target_position.x - car_position.x;
		action->steering.y = target_position.y - car_position.y;
		action->steering.z = target_position.z - car_position.z;
		action->steering.w = target_position.w - car_position.w;
		vector_xyz_safe_normalise_function(&action->steering, &action->steering);
		action->behaviour_output_steering_type = AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_DONE;
	}
}

// FUNCTION: 0x4ea040
void calculate_ai_racing_accelerations(ENTITY *car_en, AI_ACTION *action)
{
	float car_max_dcc;
	float speed_change_required;
	float speed_limit;
	float lookahead_time;
	float radius_modifier;
	float target_distance;
	float lookahead_distance;
	float car_speed;
	int target_vertex;

	get_session_entity();
	speed_limit = action->speed_limit;
	radius_modifier = action->radius_modifier;
	car_max_dcc = ((CAR_ENTITY *)car_en->data)->maximum_deceleration;
	car_speed = ((CAR_ENTITY *)car_en->data)->speed;
	calc_braking_time_and_distance(car_en, car_speed, 0.0f, car_max_dcc, car_max_dcc, TIME_TO_MAX_BRAKING, &lookahead_time,
		&lookahead_distance);
	speed_change_required = get_smallest_lookahead_acceleration(car_en, &target_vertex, &target_distance, lookahead_distance,
		car_max_dcc, TIME_TO_MAX_BRAKING, radius_modifier);
	if (speed_limit < car_speed)
	{
		float limit_difference = speed_limit - car_speed;

		if (limit_difference < speed_change_required)
			speed_change_required = limit_difference;
	}
	if (speed_change_required < 0.0f)
	{
		action->acceleration = 0.0f;
		action->braking = speed_change_required;
	}
	else
	{
		action->braking = 0.0f;
		action->acceleration = speed_change_required;
	}
	action->behaviour_output_acceleration_type = AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_DONE;
}
