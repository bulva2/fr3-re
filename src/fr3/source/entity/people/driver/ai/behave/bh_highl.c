/* \fr3\source\entity\people\driver\ai\behave\bh_highl.c: what a computer driver can do ("high level behaviours"): each function
   fills in the action for one of them. Names are FR2's where it has them. Original range 0x4e6e50-0x4e86f0. */

#include <math.h>
#include <stddef.h>
#include <ai.h>
#include <bh_prcv.h>
#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <gd_funcs.h>
#include <vector.h>
#include "../../../../../database/db_car.h"

#define PI 3.1415926535897932f
#define TWO_PI (2.0f * PI)
#define DRIVE_TYPE_FRONT_WHEELS 1
#define DRIVE_TYPE_REAR_WHEELS 2
#define DRIVE_TYPE_ALL_WHEELS 3
#define NUMBER_OF_WHEELS 4
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define SIGN(x) ((x) >= 0.0f ? 1.0f : -1.0f)

#define CAR_DATA(en) ((CAR_ENTITY *)(en)->data)
#define DRIVER_DATA(en) ((DRIVER_ENTITY *)(en)->data)
#define CAR_DATABASE_DATA(en) ((DATABASE_CAR *)CAR_DATA(en)->car_data)
#define SESSION_DATA(en) ((SESSION_ENTITY *)(en)->data)

typedef enum
{
	HANDBRAKE_TURN_INVALID,
	HANDBRAKE_TURN_LEFT,
	HANDBRAKE_TURN_OFF,
	HANDBRAKE_TURN_RIGHT,
	HANDBRAKE_TURN_4							/* turns to the right too */
} HANDBRAKE_TURN_TYPES;

/* The track being raced on; known members only. */
typedef struct
{
	char unknown_0[0x8];
	VECTOR *tangents;
	char unknown_c[0x1c];
	float *widths;
	float *racing_line_offsets;
	float *radii;
	char unknown_34[0x14];
	float length;
	float one_over_length;
} TRACK_DATA;

/* A car's physical model; known members only. */
typedef struct
{
	VECTOR axle;
	VECTOR unknown_10;
	VECTOR forward;
} CAR_WHEEL;

typedef struct
{
	char unknown_0[0x100];
	CAR_WHEEL *wheel;
	char unknown_104[0x8];
} CAR_WHEEL_POINT;

typedef struct
{
	VIEWPOINT attitude;
	char unknown_40[0x4f0];
	VECTOR angular_velocity;
} PHYSICS_STATE;

typedef struct
{
	char unknown_0[0x2c];
	PHYSICS_STATE *state;
	char unknown_30[0x6c];
	CAR_WHEEL_POINT *wheels;
} PHYSICS;

typedef struct
{
	PHYSICS *physics;
	char unknown_4[0x8c];
	float flywheel_angle;
} CAR_MODEL;

typedef struct
{
	char unknown_0[0x4c];
	float width;
} CAR_BODY;

extern TRACK_DATA *do_not_use_externd_ai_track;
extern float rigid_body_delta_time;							/* the physics time step */

extern void vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *vector);
extern float normalise_interpolant(float interpolant);
extern int calc_current_vertex(float interpolant, int vertex);
extern void get_position_on_centre_line_from_param(float interpolant, int vertex, VECTOR *position);
extern float get_racing_line_offset_from_interpolant(float interpolant, int vertex);
extern void set_car_model_gameplay_modification_override(CAR_MODEL *car_model, int type, int flag);
extern float get_car_wheel_longitudinal_slip_value(CAR_MODEL *car_model, int wheel);
extern float get_car_wheel_lateral_slip_value(CAR_MODEL *car_model, int wheel);
extern void model_hand_brake_on(CAR_MODEL *car_model, void *ev);
extern void model_hand_brake_off(CAR_MODEL *car_model, void *ev);

int behave_pullback(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
int behave_return_to_racing_line(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
int behave_overtake(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
int behave_stop(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
int behave_handbrake_turn_around(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
int behave_slow_turn_around(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
int stop_steering_if_car_rolling_in_direction(ENTITY *car_en, AI_ACTION *action, float direction);

float race_start_frequency = 0.01f;
float maximum_steering_dp = 0.97f;

// FUNCTION: 0x4e6e50
void update_chosen_gap(ENTITY *car_en, AI_PERCEPTION *perceptions)
{
	ENTITY *driver_en = fn_get_entity_parent[car_en->type][LIST_TYPE_CAR](car_en, LIST_TYPE_CAR);
	int current_gap_index = DRIVER_DATA(driver_en)->chosen_gap;
	int prev_gap_index = DRIVER_DATA(driver_en)->previous_chosen_gap;
	int gap_available = perceptions->gap_available;

	if (!perceptions->inside_gap)
	{
		if (gap_available)
		{
			if (prev_gap_index > -1)
			{
				if (current_gap_index != prev_gap_index)
				{
					if (perceptions->time_available_to_avoid > 0.5f)
						prev_gap_index = current_gap_index;
					else
						gap_available = 0;
				}
			}
			else if (perceptions->time_available_to_avoid > 0.5f)
				prev_gap_index = current_gap_index;
			else
				gap_available = 0;
			perceptions->gap_available = gap_available;
		}
	}
	else
		perceptions->gap_available = 1;
	DRIVER_DATA(driver_en)->previous_chosen_gap = prev_gap_index;
}

// FUNCTION: 0x4e6ee0
int behave_avoidance(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action)
{
	float car_speed = CAR_DATA(car_en)->speed;
	float target_radius;
	int return_value = 0;
	float current_track_radius;
	float radius_scaling_factor = 1.0f;
	int overtaking_allowed = 0;
	int current_vertex;

	if (perceptions->obstacle)
	{
		if (perceptions->gap_available != 0)
		{
			float radius;
			float tightest_radius_of_travel;
			float evasion_cornering_limit;
			CAR_BODY *car_body_data = CAR_DATA(car_en)->car_data->body;
			float half_car_width;
			float time_required_to_obtain_offset;
			float target_offset;
			float dp;
			float arc_length;

			evasion_cornering_limit = 1.0f * CAR_DATA(car_en)->maximum_deceleration;
			half_car_width = 0.5f * car_body_data->width;
			if (evasion_cornering_limit > 0.0f)
				tightest_radius_of_travel = car_speed * car_speed / evasion_cornering_limit;
			else
				tightest_radius_of_travel = 0.0f;
			tightest_radius_of_travel = tightest_radius_of_travel + half_car_width;
			tightest_radius_of_travel = CLAMP(tightest_radius_of_travel, 5.0f, 1000.0f);
			target_radius = tightest_radius_of_travel;
			target_offset = perceptions->gap_target_offset_from_centre_line - get_car_offset_from_centre_line(car_en);
			overtaking_allowed = get_car_inside_chosen_gap(car_en, perceptions);
			perceptions->inside_gap = overtaking_allowed;
			if (perceptions->relative_speed > 0.0f)
			{
				dp = (target_radius - (float)fabs(target_offset * 0.5f)) / target_radius;
				if (dp > 0.0f)
					dp = (float)sqrt(dp);
				else
					dp = 0.0f;
				arc_length = (float)acos(dp) * (1.0f / TWO_PI) * (target_radius * TWO_PI);
				time_required_to_obtain_offset = arc_length * 2.0f / car_speed;
				time_required_to_obtain_offset += 0.5f;
				perceptions->time_available_to_avoid = perceptions->time_until_obstacle_approach - time_required_to_obtain_offset;
				if (perceptions->time_available_to_avoid < 10.0f)
				{
					float result_22;

					if (perceptions->time_until_obstacle_approach > time_required_to_obtain_offset && time_required_to_obtain_offset != 0.0f)
						radius_scaling_factor = perceptions->time_until_obstacle_approach / time_required_to_obtain_offset;
					result_22 = CLAMP(radius_scaling_factor, 0.5f, 100.0f);
					radius = target_radius * result_22;
					radius_scaling_factor = result_22;
					perceptions->target_radius = radius;
				}
				overtaking_allowed = 1;
			}
			update_chosen_gap(car_en, perceptions);
		}
		if (!perceptions->inside_gap)
		{
			current_track_radius = do_not_use_externd_ai_track->radii[CAR_DATA(car_en)->current_vertex];
			if (current_track_radius < 500.0f)
			{
				int gap_sign = (int)SIGN((perceptions->chosen_gap[1] - perceptions->chosen_gap[0]) * 0.5f + perceptions->chosen_gap[0]);
				int track_sign = (int)SIGN(current_track_radius);

				if (gap_sign == track_sign)
				{
					if (radius_scaling_factor <= 0.5f)
						return_value = behave_pullback(car_en, perceptions, action);
					return return_value;
				}
			}
		}
		if (!return_value)
		{
			if (overtaking_allowed && perceptions->gap_available)
				return_value = behave_overtake(car_en, perceptions, action);
			else
				return_value = behave_pullback(car_en, perceptions, action);
		}
	}
	return return_value;
}

// FUNCTION: 0x4e71f0
int behave_pullback(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action)
{
	float la_interpolant;
	float car_speed;
	int return_value = 0;
	float speed_limit;
	float scaling_factor;
	float half_distance;
	float car_max_dcc;

	car_speed = CAR_DATA(car_en)->speed;
	car_max_dcc = CAR_DATA(car_en)->maximum_deceleration;
	if (perceptions->obstacle)
	{
		float obstacle_speed = CAR_DATA(perceptions->obstacle)->speed;
		float distance_between = perceptions->distance_between_cars;
		float minimum_distance_between_cars = 5.0f;

		if (car_max_dcc > 0.0f)
			minimum_distance_between_cars = perceptions->relative_speed * (perceptions->relative_speed / car_max_dcc) + 5.0f;
		if (distance_between < 5.0f && car_speed > 5.0f)
			return_value = behave_stop(car_en, perceptions, action);
		else if (distance_between < minimum_distance_between_cars)
		{
			float target_offset = get_car_offset_from_centre_line(car_en);
			int la_vertex;
			float la_distance = MAX(1.0f, car_speed);

			la_interpolant = CAR_DATA(car_en)->interpolant;
			la_vertex = CAR_DATA(car_en)->current_vertex;
			la_interpolant += (la_distance * do_not_use_externd_ai_track->one_over_length);
			la_interpolant = normalise_interpolant(la_interpolant);
			la_vertex = calc_current_vertex(la_interpolant, la_vertex);
			target_offset -= get_racing_line_offset_from_interpolant(la_interpolant, la_vertex);
			action->desired_offset = target_offset;
			action->behaviour_output_steering_type = AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_OFFSET;
			behave_return_to_racing_line(car_en, perceptions, action);
			half_distance = minimum_distance_between_cars * 0.5f;
			if (distance_between < half_distance || perceptions->relative_speed > car_max_dcc * 0.5f)
			{
				action->speed_limit = car_speed - perceptions->relative_speed * 1.1f;
				action->speed_limit = MAX(action->speed_limit, 0.0f);
			}
			else
			{
				scaling_factor = (distance_between - half_distance) / half_distance;
				scaling_factor = CLAMP(scaling_factor, 0.0f, 1.0f);
				action->speed_limit = obstacle_speed + (car_speed - obstacle_speed) * scaling_factor;
				if (!(action->speed_limit > 0.0f))
					speed_limit = 0.0f;
				else
					speed_limit = action->speed_limit;
				action->speed_limit = speed_limit;
			}
			action->behaviour_output_acceleration_type = AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_3;
			action->behaviour_type = AI_BEHAVIOUR_TYPE_PULL_BACK;
			action->intention_stage = AI_INTENTION_STAGE_INTENT_DECIDED;
			return_value = 1;
		}
	}
	return return_value;
}

// FUNCTION: 0x4e7420
int behave_return_to_racing_line(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action)
{
	float high;
	ENTITY *driver_en;
	float minimum;
	float max_offset;
	float return_to_line_factor;
	ENTITY *session_en = get_session_entity();
	float min_offset_2;
	float limit;
	float speed_factor;
	float max_offset_2;
	int return_value = 1;
	float car_interpolant;
	float variation_magnitude;
	float car_additional_offset;
	float line_variation;
	float min_offset;
	float limit_offset;
	float line_target;
	float line_offset;
	float factor;
	float target_offset;
	float index;
	float low;
	int difficulty_level;
	float maximum;
	float desired_offset;

	driver_en = fn_get_entity_parent[car_en->type][LIST_TYPE_CAR](car_en, LIST_TYPE_CAR);
	difficulty_level = get_game_skill_level();
	car_interpolant = CAR_DATA(car_en)->interpolant;
	car_additional_offset = CAR_DATA(car_en)->offset;
	speed_factor = (CAR_DATA(car_en)->speed - 10.0f) / 30.0f;
	if (speed_factor < 0.0f)
		factor = 0.0f;
	else
		factor = speed_factor > 1.0f ? 1.0f : speed_factor;
	return_to_line_factor = factor;
	variation_magnitude = SESSION_DATA(session_en)->difficulty[difficulty_level][11];
	index = DRIVER_DATA(driver_en)->participant_index * 0.16f * 14.0f;
	index += car_interpolant;
	index = normalise_interpolant(index);
	if (index > 0.5f)
		high = index;
	else
		high = 0.5f;
	limit = high - 0.5f;
	if (index < 0.5f)
		low = index;
	else
		low = 0.5f;
	line_variation = low - limit;
	line_variation = line_variation * 2.0f * 2.0f - 1.0f;
	line_variation *= variation_magnitude;
	limit_offset = MAX(perceptions->half_track_width - 1.0f, 0.0f);
	maximum = limit_offset;
	minimum = -limit_offset;
	line_offset = CAR_DATA(car_en)->racing_line_offset;
	max_offset = MAX(maximum, line_offset);
	if (minimum < line_offset)
		min_offset = minimum;
	else
		min_offset = line_offset;
	if (line_variation < min_offset)
		line_target = min_offset;
	else
		line_target = line_variation > max_offset ? max_offset : line_variation;
	target_offset = car_additional_offset + (line_target - car_additional_offset) * return_to_line_factor;
	max_offset_2 = MAX(limit_offset, car_additional_offset);
	if (minimum < car_additional_offset)
		min_offset_2 = minimum;
	else
		min_offset_2 = car_additional_offset;
	desired_offset = CLAMP(target_offset, min_offset_2, max_offset_2);
	action->behaviour_output_steering_type = AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_OFFSET;
	action->desired_offset = desired_offset;
	action->speed_limit = SESSION_DATA(get_session_entity())->speed_limit;
	action->behaviour_output_acceleration_type = AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_3;
	action->behaviour_type = AI_BEHAVIOUR_TYPE_RACE;
	action->intention_stage = AI_INTENTION_STAGE_INTENT_DECIDED;
	return return_value;
}

// FUNCTION: 0x4e7710
int behave_maintain_offset(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action)
{
	float lookahead_distance;
	float racing_line_offset_at_lookahead_distance;
	float target_offset;
	float la_interpolant;
	float speed = CAR_DATA(car_en)->speed;
	int la_vertex;

	if (!(1.0f > speed))
		lookahead_distance = speed;
	else
		lookahead_distance = 1.0f;
	la_interpolant = CAR_DATA(car_en)->interpolant + lookahead_distance * do_not_use_externd_ai_track->one_over_length;
	la_interpolant = normalise_interpolant(la_interpolant);
	la_vertex = calc_current_vertex(la_interpolant, CAR_DATA(car_en)->current_vertex);
	racing_line_offset_at_lookahead_distance = do_not_use_externd_ai_track->racing_line_offsets[la_vertex];
	target_offset = CLAMP(perceptions->gap_target_offset_from_centre_line - racing_line_offset_at_lookahead_distance, perceptions->chosen_gap[0],
		perceptions->chosen_gap[1]);
	action->desired_offset = target_offset;
	action->behaviour_output_steering_type = AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_OFFSET;
	action->speed_limit = SESSION_DATA(get_session_entity())->speed_limit;
	action->behaviour_output_acceleration_type = AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_3;
	action->behaviour_type = AI_BEHAVIOUR_TYPE_MAINTAIN_OFFSET;
	action->intention_stage = AI_INTENTION_STAGE_INTENT_DECIDED;
	return 1;
}

// FUNCTION: 0x4e7800
int behave_overtake(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action)
{
	float adj_length;
	float la_interpolant;
	float car_speed = CAR_DATA(car_en)->speed;
	float la_distance;
	int return_value = 0;
	float car_offset_from_centre_line = get_car_offset_from_centre_line(car_en);
	float target_offset;

	if (perceptions->obstacle)
	{
		if (!perceptions->inside_gap)
		{
			adj_length = perceptions->target_radius * perceptions->target_radius - car_speed * car_speed;
			adj_length = MAX(adj_length, 1.0f);
			adj_length = perceptions->target_radius - (float)sqrt(adj_length);
			target_offset = MAX(adj_length, 0.0f);
			adj_length = SIGN(perceptions->gap_target_offset_from_centre_line - car_offset_from_centre_line);
			target_offset = adj_length * target_offset;
		}
		else
		{
			float racing_line_offset;
			int la_vertex;
			float lookahead_distance = car_speed * 0.5f;

			if (1.0f > lookahead_distance)
				la_distance = 1.0f;
			else
				la_distance = lookahead_distance;
			la_interpolant = CAR_DATA(car_en)->interpolant + la_distance * do_not_use_externd_ai_track->one_over_length;
			la_interpolant = normalise_interpolant(la_interpolant);
			la_vertex = calc_current_vertex(la_interpolant, CAR_DATA(car_en)->current_vertex);
			lookahead_distance = do_not_use_externd_ai_track->racing_line_offsets[la_vertex];
			racing_line_offset = CAR_DATA(car_en)->racing_line_offset + CAR_DATA(car_en)->offset;
			target_offset = racing_line_offset - lookahead_distance;
		}
		action->desired_offset = target_offset;
		action->behaviour_output_steering_type = AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_OFFSET;
		action->speed_limit = SESSION_DATA(get_session_entity())->speed_limit;
		action->behaviour_output_acceleration_type = AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_3;
		action->behaviour_type = AI_BEHAVIOUR_TYPE_AVOID;
		action->intention_stage = AI_INTENTION_STAGE_INTENT_DECIDED;
		return_value = 1;
	}
	return return_value;
}

// FUNCTION: 0x4e7980
int behave_stop(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action)
{
	float car_additional_offset = CAR_DATA(car_en)->offset;

	action->speed_limit = 0.0f;
	action->desired_offset = car_additional_offset;
	action->behaviour_output_acceleration_type = AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_3;
	action->desired_offset = car_additional_offset;
	action->behaviour_output_steering_type = AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_OFFSET;
	action->behaviour_type = AI_BEHAVIOUR_TYPE_STOP;
	action->intention_stage = AI_INTENTION_STAGE_INTENT_DECIDED;
	return 1;
}

// FUNCTION: 0x4e79c0
int behave_180_donut_turn_around(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action)
{
	float handbrake_sign = 1.0f;
	int current_vertex;
	int return_value = 0;
	CAR_MODEL *car_model;
	float lookahead;
	ENTITY *driver_en = fn_get_entity_parent[car_en->type][LIST_TYPE_CAR](car_en, LIST_TYPE_CAR);
	VECTOR angular_velocity;
	float target_offset;
	VECTOR *car_xv;
	float car_speed;
	int handbrake_latch;

	car_model = (CAR_MODEL *)CAR_DATA(car_en)->car_model;
	handbrake_latch = DRIVER_DATA(driver_en)->handbrake_latch;
	car_speed = CAR_DATA(car_en)->speed;
	multiply_3d_transpose_matrix_vector(&angular_velocity, &car_model->physics->state->attitude, &car_model->physics->state->angular_velocity);
	current_vertex = CAR_DATA(car_en)->current_vertex;
	stop_steering_if_car_rolling_in_direction(car_en, action, -1.0f);
	if (HANDBRAKE_TURN_OFF == handbrake_latch)
	{
		float sign;

		target_offset = SIGN(get_car_offset_from_centre_line(car_en)) * do_not_use_externd_ai_track->widths[current_vertex] * 0.5f;
		sign = SIGN(target_offset);
		target_offset -= sign * 2.0f;
		action->desired_offset = target_offset - CAR_DATA(car_en)->racing_line_offset;
		lookahead = CLAMP(car_speed / 15.0f, 0.0f, 1.0f) * -15.0f - 5.0f;
		action->steering_lookahead_distance = lookahead;
		action->behaviour_output_steering_type = AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_OFFSET_AND_LOOKAHEAD;
	}
	else
	{
		switch (handbrake_latch)
		{
			case HANDBRAKE_TURN_LEFT:
				handbrake_sign = -1.0f;
				break;
			case HANDBRAKE_TURN_RIGHT:
				handbrake_sign = 1.0f;
				break;
			case HANDBRAKE_TURN_4:
				handbrake_sign = 1.0f;
				break;
			default:
#line 1096 "\fr3\source\entity\people\driver\ai\behave\bh_highl.c"
				set_error_location(__FILE__, __LINE__, 0); error_printf("Illegal handbrake turn type: %d!", handbrake_latch);
				break;
		}
		set_car_model_gameplay_modification_override(car_model, 6, 0);
		set_car_model_gameplay_modification_override(car_model, 1, 0);
		car_xv = &CAR_DATA(car_en)->viewpoint.xv;
		action->steering.x = car_xv->x * handbrake_sign;
		action->steering.y = car_xv->y * handbrake_sign;
		action->steering.z = car_xv->z * handbrake_sign;
		action->steering.w = car_xv->w * handbrake_sign;
		action->behaviour_output_steering_type = AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_VECTOR;
	}
	action->speed_limit = 10.0f;
	action->behaviour_output_acceleration_type = AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_3;
	if (car_speed > 9.0f)
	{
		handbrake_sign = SIGN(perceptions->offset_from_centre_line);
		if ((int)-handbrake_sign == -1)
			handbrake_latch = HANDBRAKE_TURN_LEFT;
		else
			handbrake_latch = HANDBRAKE_TURN_RIGHT;
	}
	if (!(perceptions->direction_dp > 0.407f || (handbrake_latch != HANDBRAKE_TURN_OFF && car_speed < 5.0f)))
	{
		action->behaviour_type = AI_BEHAVIOUR_TYPE_TURN_AROUND;
		action->intention_stage = AI_INTENTION_STAGE_INTENT_DECIDED;
		return_value = 1;
	}
	else
	{
		handbrake_latch = HANDBRAKE_TURN_OFF;
		action->intention_stage = AI_INTENTION_STAGE_RACING;
	}
	DRIVER_DATA(driver_en)->handbrake_latch = handbrake_latch;
	return return_value;
}

// FUNCTION: 0x4e7cb0
int behave_handbrake_turn_around(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action)
{
	float car_speed;
	CAR_MODEL *car_model;
	VECTOR local_angular_velocity;
	float handbrake_sign = 0.0f;
	int sign;
	int handbrake_latch;
	float target_offset;
	ENTITY *driver_en;
	int current_vertex;
	float angular_velocity;
	int return_value = 0;

	driver_en = fn_get_entity_parent[car_en->type][LIST_TYPE_CAR](car_en, LIST_TYPE_CAR);
	car_model = (CAR_MODEL *)CAR_DATA(car_en)->car_model;
	handbrake_latch = DRIVER_DATA(driver_en)->handbrake_latch;
	car_speed = CAR_DATA(car_en)->speed;
	multiply_3d_transpose_matrix_vector(&local_angular_velocity, &car_model->physics->state->attitude, &car_model->physics->state->angular_velocity);
	angular_velocity = (float)fabs(local_angular_velocity.y);
	current_vertex = CAR_DATA(car_en)->current_vertex;
	stop_steering_if_car_rolling_in_direction(car_en, action, -1.0f);
	if (HANDBRAKE_TURN_OFF != handbrake_latch)
	{
		VECTOR *car_xv;

		switch (handbrake_latch)
		{
			case HANDBRAKE_TURN_LEFT:
				handbrake_sign = -1.0f;
				break;
			case HANDBRAKE_TURN_RIGHT:
				handbrake_sign = 1.0f;
				break;
			case HANDBRAKE_TURN_4:
				handbrake_sign = 1.0f;
				break;
			default:
#line 1246 "\fr3\source\entity\people\driver\ai\behave\bh_highl.c"
				set_error_location(__FILE__, __LINE__, 0); error_printf("Illegal handbrake turn type: %d!", handbrake_latch);
				break;
		}
		set_car_model_gameplay_modification_override(car_model, 6, 0);
		set_car_model_gameplay_modification_override(car_model, 1, 0);
		car_xv = &CAR_DATA(car_en)->viewpoint.xv;
		action->steering.x = car_xv->x * handbrake_sign;
		action->steering.y = car_xv->y * handbrake_sign;
		action->steering.z = car_xv->z * handbrake_sign;
		action->steering.w = car_xv->w * handbrake_sign;
		action->behaviour_output_steering_type = AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_VECTOR;
	}
	else
	{
		float speed_factor;

		target_offset = SIGN(get_car_offset_from_centre_line(car_en)) * do_not_use_externd_ai_track->widths[current_vertex] * 0.5f;
		target_offset -= SIGN(target_offset) * 3.5f;
		action->desired_offset = target_offset - CAR_DATA(car_en)->racing_line_offset;
		speed_factor = CLAMP(car_speed / 15.0f, 0.0f, 1.0f);
		action->steering_lookahead_distance = speed_factor * -15.0f - 5.0f;
		action->behaviour_output_steering_type = AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_OFFSET_AND_LOOKAHEAD;
	}
	if (perceptions->direction_dp < -0.25)
		action->speed_limit = 30.0f;
	else
		action->speed_limit = 5.0f;
	if (car_speed > 22.0f)
	{
		sign = (int)-SIGN(perceptions->offset_from_centre_line);
		if (sign == -1)
			handbrake_latch = HANDBRAKE_TURN_LEFT;
		else
			handbrake_latch = HANDBRAKE_TURN_RIGHT;
	}
	if (angular_velocity > 2.5f || car_speed < 5.0f)
		handbrake_latch = HANDBRAKE_TURN_OFF;
	if (perceptions->direction_dp > 0.707f || (perceptions->direction_dp > 0.2f && angular_velocity < 0.25f))
	{
		action->intention_stage = AI_INTENTION_STAGE_RACING;
		handbrake_latch = HANDBRAKE_TURN_OFF;
	}
	else
	{
		action->behaviour_output_acceleration_type = AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_3;
		action->behaviour_type = AI_BEHAVIOUR_TYPE_TURN_AROUND;
		action->intention_stage = AI_INTENTION_STAGE_INTENT_DECIDED;
		return_value = 1;
	}
	if (HANDBRAKE_TURN_OFF == handbrake_latch)
		model_hand_brake_off(car_model, NULL);
	else
		model_hand_brake_on(car_model, NULL);
	DRIVER_DATA(driver_en)->handbrake_latch = handbrake_latch;
	return return_value;
}

// FUNCTION: 0x4e8010
int behave_slow_turn_around(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action)
{
	float car_offset = get_car_offset_from_centre_line(car_en);

	action->steering.x = CAR_DATA(car_en)->viewpoint.xv.x;
	action->steering.y = CAR_DATA(car_en)->viewpoint.xv.y;
	action->steering.z = CAR_DATA(car_en)->viewpoint.xv.z;
	action->steering.w = CAR_DATA(car_en)->viewpoint.xv.w;
	action->steering.x *= 10.0f;
	action->steering.y *= 10.0f;
	action->steering.z *= 10.0f;
	action->steering.w *= 10.0f;
	action->acceleration = 10.0f - CAR_DATA(car_en)->speed;
	if (action->acceleration < 0.0f)
	{
		action->braking = action->acceleration;
		action->acceleration = 0.0f;
	}
	action->behaviour_output_steering_type = AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_DONE;
	action->behaviour_output_acceleration_type = AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_DONE;
	return 1;
}

/* source uncertain: the original keeps the string "Illegal Drive Type: %d" but no code that uses it. FR2 has the locals gearbox_data
   and drive_type here, so there was a switch on the driven wheels which FR3 can't reach; its exact form is a guess. */
// FUNCTION: 0x4e80b0
int behave_turn_around(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action)
{
	int return_value;

	if (stop_steering_if_car_rolling_in_direction(car_en, action, -1.0f))
		return_value = behave_stop(car_en, perceptions, action);
	else
	{
		return_value = 1;
		behave_slow_turn_around(car_en, perceptions, action);
		if (!return_value)
		{
			int drive_type = CAR_DATABASE_DATA(car_en)->gearbox->drive_type;

			switch (drive_type)
			{
				case DRIVE_TYPE_REAR_WHEELS:
					return_value = behave_180_donut_turn_around(car_en, perceptions, action);
					break;
				case DRIVE_TYPE_FRONT_WHEELS:
				case DRIVE_TYPE_ALL_WHEELS:
					return_value = behave_handbrake_turn_around(car_en, perceptions, action);
					break;
				default:
					set_error_location(__FILE__, __LINE__, 0); error_printf("Illegal Drive Type: %d", drive_type);
					break;
			}
		}
	}
	return return_value;
}

// FUNCTION: 0x4e80f0
int behave_return_to_track(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action)
{
	VECTOR target_pos;
	float distance_to_target;
	int la_vertex;
	VECTOR *car_zv = &CAR_DATA(car_en)->viewpoint.zv;
	int return_value = 0;
	VECTOR *car_pos = &CAR_DATA(car_en)->viewpoint.position;
	int current_vertex = CAR_DATA(car_en)->current_vertex;
	float la_interpolant;
	float la_distance;
	float required_offset = get_car_offset_from_centre_line(car_en);
	VECTOR direction;
	VECTOR target_direction;

	required_offset = -(required_offset - SIGN(required_offset) * perceptions->half_track_width);
	distance_to_target = (float)fabs(required_offset);
	distance_to_target = CLAMP(distance_to_target, 0.0f, 5.0f);
	la_distance = 1.0f - distance_to_target / 5.0f;
	la_interpolant = la_distance * 10.0f;
	la_distance = la_interpolant;
	la_distance *= do_not_use_externd_ai_track->one_over_length;
	la_interpolant = la_distance;
	la_interpolant += CAR_DATA(car_en)->interpolant;
	la_interpolant = normalise_interpolant(la_interpolant);
	la_vertex = calc_current_vertex(la_interpolant, current_vertex);
	get_position_on_centre_line_from_param(la_interpolant, la_vertex, &target_pos);
	direction.x = target_pos.x - car_pos->x;
	direction.y = target_pos.y - car_pos->y;
	direction.z = target_pos.z - car_pos->z;
	direction.w = target_pos.w - car_pos->w;
	vector_xyz_safe_normalise_function(&target_direction, &direction);
	if (vector_xyz_dot_product_function(car_zv, &target_direction) < 0.5f)
		return_value = behave_handbrake_turn_around(car_en, perceptions, action);
	if (!return_value)
	{
		action->behaviour_output_steering_type = AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_OFFSET;
		action->desired_offset = required_offset;
		action->speed_limit = SESSION_DATA(get_session_entity())->speed_limit;
		action->behaviour_output_acceleration_type = AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_3;
		action->behaviour_type = AI_BEHAVIOUR_TYPE_RETURN_TO_TRACK;
		action->intention_stage = AI_INTENTION_STAGE_INTENT_DECIDED;
		return_value = 1;
	}
	return return_value;
}

// FUNCTION: 0x4e8290
int behave_reverse(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action)
{
	ENTITY *driver_en = fn_get_entity_parent[car_en->type][LIST_TYPE_CAR](car_en, LIST_TYPE_CAR);
	int return_value = 1;

	stop_steering_if_car_rolling_in_direction(car_en, action, 1.0f);
	if (action->behaviour_output_steering_type != AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_DONE)
	{
		float timer = DRIVER_DATA(driver_en)->reverse_time;
		VECTOR *car_zv = &CAR_DATA(car_en)->viewpoint.zv;
		int current_vertex = CAR_DATA(car_en)->current_vertex;
		VECTOR tangent;

		tangent.x = do_not_use_externd_ai_track->tangents[current_vertex].x;
		tangent.y = do_not_use_externd_ai_track->tangents[current_vertex].y;
		tangent.z = do_not_use_externd_ai_track->tangents[current_vertex].z;
		tangent.w = do_not_use_externd_ai_track->tangents[current_vertex].w;
		timer -= rigid_body_delta_time;
		if (!(vector_xyz_dot_product_function(car_zv, &tangent) > 0.92f))
		{
			float scale;

			action->steering.x = CAR_DATA(car_en)->viewpoint.xv.x;
			action->steering.y = CAR_DATA(car_en)->viewpoint.xv.y;
			action->steering.z = CAR_DATA(car_en)->viewpoint.xv.z;
			action->steering.w = CAR_DATA(car_en)->viewpoint.xv.w;
			scale = -10.0f;
			action->steering.x *= scale;
			action->steering.y *= scale;
			action->steering.z *= scale;
			action->steering.w *= scale;
		}
		else
		{
			timer = 0.0f;
			action->steering.x = car_zv->x;
			action->steering.y = car_zv->y;
			action->steering.z = car_zv->z;
			action->steering.w = car_zv->w;
		}
		action->behaviour_output_steering_type = AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_DONE;
		DRIVER_DATA(driver_en)->reverse_time = timer;
	}
	action->speed_limit = 10.0f;
	action->braking = -CAR_DATA(car_en)->maximum_deceleration;
	action->behaviour_output_acceleration_type = AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_DONE;
	action->behaviour_type = AI_BEHAVIOUR_TYPE_REVERSE;
	action->intention_stage = AI_INTENTION_STAGE_INTENT_DECIDED;
	return return_value;
}

// FUNCTION: 0x4e8400
int behave_static_race_start(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action)
{
	int return_value = 0;
	ENTITY *session_en = get_session_entity();
	ENTITY *driver_en = fn_get_entity_parent[car_en->type][LIST_TYPE_CAR](car_en, LIST_TYPE_CAR);
	CAR_ENTITY *car = car_en->data;
	CAR_MODEL *car_model = (CAR_MODEL *)car->car_model;
	float race_start_time;

	action->steering.x = car->viewpoint.zv.x;
	action->steering.y = car->viewpoint.zv.y;
	action->steering.z = car->viewpoint.zv.z;
	action->steering.w = car->viewpoint.zv.w;
	action->behaviour_output_steering_type = AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_DONE;
	race_start_time = SESSION_DATA(session_en)->race_timer;
	race_start_time = MIN(race_start_time, 1.0f);
	action->acceleration = ((float)sin(race_start_frequency * car_model->flywheel_angle) + 1.0f) * 0.5f * CAR_DATA(car_en)->maximum_deceleration;
	action->braking = 0.0f;
	action->behaviour_output_acceleration_type = AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_2;
	action->behaviour_type = AI_BEHAVIOUR_TYPE_RACE_START;
	action->intention_stage = AI_INTENTION_STAGE_INTENT_DECIDED;
	return return_value;
}

// FUNCTION: 0x4e84c0
int stop_steering_if_car_rolling_in_direction(ENTITY *car_en, AI_ACTION *action, float direction)
{
	CAR_MODEL *car_model;
	VECTOR *car_zv = &CAR_DATA(car_en)->viewpoint.zv;

	if (vector_xyz_dot_product_function(car_zv, &CAR_DATA(car_en)->velocity) * direction <= 1.0f)
		return 0;
	car_model = (CAR_MODEL *)CAR_DATA(car_en)->car_model;
	action->steering.x = car_model->physics->wheels[0].wheel->forward.x + car_model->physics->wheels[1].wheel->forward.x;
	action->steering.y = car_model->physics->wheels[0].wheel->forward.y + car_model->physics->wheels[1].wheel->forward.y;
	action->steering.z = car_model->physics->wheels[0].wheel->forward.z + car_model->physics->wheels[1].wheel->forward.z;
	action->steering.w = car_model->physics->wheels[0].wheel->forward.w + car_model->physics->wheels[1].wheel->forward.w;
	vector_xyz_safe_normalise_function(&action->steering, &action->steering);
	action->behaviour_output_steering_type = AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_DONE;
	return 1;
}

// FUNCTION: 0x4e8590
void limit_acceleration_of_slipping_wheels(ENTITY *car_en, AI_ACTION *action)
{
	CAR_MODEL *car_model = (CAR_MODEL *)CAR_DATA(car_en)->car_model;
	float maximum_longitudinal_slip = 0.0f;
	float maximum_lateral_slip = 0.0f;
	int loop;

	for (loop = 0; loop < NUMBER_OF_WHEELS; loop++)
	{
		float lateral_slip = get_car_wheel_lateral_slip_value(car_model, loop);
		float longitudinal_slip = get_car_wheel_longitudinal_slip_value(car_model, loop);

		if (longitudinal_slip > maximum_longitudinal_slip)
			maximum_longitudinal_slip = longitudinal_slip;
		if (lateral_slip > maximum_lateral_slip)
			maximum_lateral_slip = lateral_slip;
	}
	if (maximum_lateral_slip >= maximum_longitudinal_slip && maximum_longitudinal_slip > 0.5f)
		action->acceleration = 0.5f;
}

// FUNCTION: 0x4e8620
void steer_against_slide(ENTITY *car_en, AI_ACTION *action)
{
	VECTOR direction;
	VECTOR *car_zv = &CAR_DATA(car_en)->viewpoint.zv;
	VECTOR steering;
	float dp;
	float speed;

	vector_xyz_safe_normalise_function(&direction, &CAR_DATA(car_en)->velocity);
	dp = (float)fabs(vector_xyz_dot_product_function(&direction, car_zv));
	if (CAR_DATA(car_en)->speed > 5.0f && dp < maximum_steering_dp)
	{
		steering.x = direction.x, steering.y = direction.y, steering.z = direction.z, steering.w = direction.w;
		steering.x = direction.x - car_zv->x, steering.y = direction.y - car_zv->y, steering.z = direction.z - car_zv->z, steering.w = direction.w - car_zv->w;
		steering.x = car_zv->x + steering.x;
		steering.y = car_zv->y + steering.y;
		steering.z = car_zv->z + steering.z;
		steering.w = car_zv->w + steering.w;
		action->acceleration = 0.0f;
		vector_xyz_safe_normalise_function(&action->steering, &steering);
	}
}
