/* cr_ai.c (our name; the original's isn't known): how fast the computer's cars drive. The function names in comments are FR2's. */

#include <float.h>
#include <math.h>
#include <entity.h>
#include <ent_data.h>
#include <gameflow.h>
#include <db_track.h>
#include "../fr3/source/database/db_car.h"

#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CAR_DATA(en) ((CAR_ENTITY *)(en)->data)
#define SESSION_DATA(en) ((SESSION_ENTITY *)(en)->data)
#define TRACK_DATA() ((DATABASE_TRACK *)(get_gameflow_current_track_element() + 0x20))	/* the element of the track's list, its data follows */
#define MAX_PLAYERS 2
#define GAMEPLAY_TYPE_6 6
#define GAMEPLAY_TYPE_7 7

enum CAR_CONTROL_TYPES
{
	CAR_CONTROL_TYPE_1 = 1,
	CAR_CONTROL_TYPE_2,
	CAR_CONTROL_TYPE_PLAYER = 5
};

/* known members only */
typedef struct
{
	char data_0[0xa0];
	float lateral_force;
	float longitudinal_force;
} CAR_TYRE;

typedef struct
{
	char data_0[0x100];
	CAR_TYRE *tyre;
	char data_104[0x2];
	unsigned char surface;
	char data_107[0x5];
} CAR_WHEEL;

typedef struct
{
	char data_0[0x14];
	float one_over_mass;
	char data_18[0x84];
	CAR_WHEEL *wheels;
} CAR_MODEL;

typedef struct
{
	CAR_MODEL *model;
	char data_4[0x2c];
	float brake;
	float accelerator;
} CAR_MODEL_CONTROL;

typedef struct
{
	char data_0[0x48];
	float length;
} TRACK_LENGTH_DATA;

extern TRACK_LENGTH_DATA *do_not_use_externd_ai_track;

extern int get_car_model_drive_type(CAR_MODEL_CONTROL *car_model);
extern void set_car_model_performance_tuning_value(CAR_MODEL_CONTROL *car_model, int type, float value);
extern float get_surface_type_wetness(int index);
extern int get_game_skill_level(void);

float get_ai_car_maximum_acceleration(ENTITY *car_en);
float get_car_pack_index(ENTITY *car_en, int ai_count, int player_count);
float get_car_max_longitudinal_acceleration(ENTITY *car_en);

/* source uncertain: performance_value also holds the last result, only for the stack slots */
// FUNCTION: 0x4e0d70
void update_ai_car_model(ENTITY *car_en)
{
	float force_min;
	int difficulty_level;
	float performance_value;
	float skill;
	int gameplay_type;
	float max_tyre_lateral_acc;
	ENTITY *session_en;
	float catchup_factor;
	float car_speed;
	float base_value;
	float modifier;
	CAR_MODEL_CONTROL *car_model;

	car_model = (CAR_MODEL_CONTROL *)CAR_DATA(car_en)->car_model;
	session_en = get_session_entity();
	difficulty_level = SESSION_DATA(session_en)->difficulty_level;
	base_value = 0.0f;
	skill = CAR_DATA(car_en)->catchup_value;
	get_gameflow_current_track_element();
	gameplay_type = get_gameflow_gameplay_type();
	if (gameplay_type == GAMEPLAY_TYPE_6)
		base_value = SESSION_DATA(session_en)->difficulty[difficulty_level][16];
	else if (gameplay_type == GAMEPLAY_TYPE_7)
		base_value = SESSION_DATA(session_en)->difficulty[difficulty_level][17];
	if (gameplay_type == GAMEPLAY_TYPE_6 || GAMEPLAY_TYPE_7 == gameplay_type)
	{
		float tuning_value = SESSION_DATA(session_en)->ai_tuning_value;

		if (tuning_value != 0.0f)
			base_value = tuning_value;
	}
	car_speed = CAR_DATA(car_en)->speed;
	catchup_factor = CAR_DATA(car_en)->catchup_factor;
	if (catchup_factor > 0.0f)
	{
		force_min = SESSION_DATA(session_en)->difficulty[3][0] - SESSION_DATA(session_en)->difficulty[1][0];
		performance_value = force_min * skill + SESSION_DATA(session_en)->difficulty[1][0];
		performance_value += base_value;
		force_min = SESSION_DATA(session_en)->difficulty[3][2] - SESSION_DATA(session_en)->difficulty[1][2];
		performance_value += (force_min * skill + SESSION_DATA(session_en)->difficulty[1][2]) * catchup_factor;
	}
	else
	{
		force_min = SESSION_DATA(session_en)->difficulty[3][1] - SESSION_DATA(session_en)->difficulty[1][1];
		performance_value = force_min * skill + SESSION_DATA(session_en)->difficulty[1][1];
		performance_value += base_value;
		force_min = SESSION_DATA(session_en)->difficulty[3][3] - SESSION_DATA(session_en)->difficulty[1][3];
		performance_value += (force_min * skill + SESSION_DATA(session_en)->difficulty[1][3]) * catchup_factor;
	}
	if (car_speed < 25.0f)
	{
		modifier = 1.0f - car_speed / 25.0f;
		performance_value = performance_value + (MAX(performance_value, 1.0f) - performance_value) * modifier;
	}
	if (gameplay_type != GAMEPLAY_TYPE_7)
		performance_value = CLAMP(performance_value, 0.0f, 2.0f);
	else
		performance_value = CLAMP(performance_value, 0.0f, 10.0f);
	set_car_model_performance_tuning_value(car_model, 2, performance_value);
	if (skill >= 0.9f && CAR_DATA(car_en)->car_data->car_group_type != 3)
		set_car_model_performance_tuning_value(car_model, 1, 1.2f);
	max_tyre_lateral_acc = get_ai_car_maximum_acceleration(car_en);
	CAR_DATA(car_en)->max_tyre_lateral_acc = max_tyre_lateral_acc;
	performance_value = get_car_max_longitudinal_acceleration(car_en);
	CAR_DATA(car_en)->maximum_deceleration = performance_value;
}
// FUNCTION: 0x4e1040
float get_car_pack_index(ENTITY *car_en, int ai_count, int player_count)
{
	float index;
	int difficulty_level;
	ENTITY *session_en;
	float index_modifier;
	float pack_rate_of_change_per_lap;
	int lap;

	session_en = get_session_entity();
	fn_get_entity_parent[car_en->type][LIST_TYPE_CAR](car_en, LIST_TYPE_CAR);
	difficulty_level = get_game_skill_level();
	if (get_gameflow_gameplay_type() == GAMEPLAY_TYPE_6)
		difficulty_level = 1;
	pack_rate_of_change_per_lap = SESSION_DATA(session_en)->difficulty[difficulty_level][10];
	index = CAR_DATA(car_en)->position;
	index_modifier = CAR_DATA(car_en)->total_interpolant * pack_rate_of_change_per_lap;
	lap = (int)index_modifier % 3 - 1;
	index_modifier = (float)lap;
	index_modifier *= 0.5f;
	index += index_modifier;
	index = CLAMP(index, 0.0f, (float)ai_count);
	index = CLAMP(index, 0.0f, (float)(player_count + ai_count));
	return index;
}

/* source uncertain: the steps of the four interpolated distances and fades */
// FUNCTION: 0x4e1180
void calculate_ai_car_catchup_values(void)
{
	float ahead_distance;
	int ai_count;
	float average_ai_interpolant;
	int player_count;
	ENTITY *session_en;
	int control_type;
	float fade_min;
	ENTITY *car_en;
	float minimum_interpolant;
	float average_player_interpolant;
	float maximum_interpolant;
	float fade_value;
	float player_interpolants[MAX_PLAYERS];
	float fade_range;
	float target_interpolant;
	float fade_out_value;
	float catchup_factor;
	float behind_distance;

	session_en = get_session_entity();
	ai_count = 0;
	player_count = 0;
	fade_out_value = 0.0f;
	average_ai_interpolant = 0.0f;
	average_player_interpolant = 0.0f;
	ahead_distance = 0.0f;
	behind_distance = 0.0f;
	fade_min = 0.0f;
	fade_range = 0.0f;
	car_en = fn_get_entity_first_child[session_en->type][LIST_TYPE_SESSION_CAR](session_en, LIST_TYPE_SESSION_CAR);
	while (car_en)
	{
		float skill;

		skill = CAR_DATA(car_en)->catchup_value;
		ahead_distance = SESSION_DATA(session_en)->difficulty[3][4] - SESSION_DATA(session_en)->difficulty[1][4];
		ahead_distance = SESSION_DATA(session_en)->difficulty[1][4] + ahead_distance * skill;
		behind_distance = SESSION_DATA(session_en)->difficulty[3][5] - SESSION_DATA(session_en)->difficulty[1][5];
		behind_distance = SESSION_DATA(session_en)->difficulty[1][5] + behind_distance * skill;
		fade_min = SESSION_DATA(session_en)->difficulty[1][6] + (SESSION_DATA(session_en)->difficulty[3][6] - SESSION_DATA(session_en)->difficulty[1][6]) * skill;
		fade_range = SESSION_DATA(session_en)->difficulty[3][7] - SESSION_DATA(session_en)->difficulty[1][7] - (SESSION_DATA(session_en)->difficulty[3][6] - SESSION_DATA(session_en)->difficulty[1][6]);
		fade_range = fade_range * skill + SESSION_DATA(session_en)->difficulty[1][7];
		car_en = fn_get_entity_child_succ[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR);
	}
	car_en = fn_get_entity_first_child[session_en->type][LIST_TYPE_SESSION_CAR](session_en, LIST_TYPE_SESSION_CAR);
	get_gameflow_gameplay_type();
	minimum_interpolant = FLT_MAX;
	maximum_interpolant = -10000.0f;
	while (car_en)
	{
		control_type = CAR_DATA(car_en)->control_type;
		if (control_type == CAR_CONTROL_TYPE_PLAYER)
		{
			player_interpolants[player_count] = CAR_DATA(car_en)->total_interpolant;
			average_player_interpolant += player_interpolants[player_count];
			player_count++;
		}
		else if (control_type == CAR_CONTROL_TYPE_1 || control_type == CAR_CONTROL_TYPE_2)
		{
			average_ai_interpolant += CAR_DATA(car_en)->total_interpolant;
			if (CAR_DATA(car_en)->total_interpolant > maximum_interpolant)
				maximum_interpolant = CAR_DATA(car_en)->total_interpolant;
			if (CAR_DATA(car_en)->total_interpolant < minimum_interpolant)
				minimum_interpolant = CAR_DATA(car_en)->total_interpolant;
			ai_count++;
		}
		car_en = fn_get_entity_child_succ[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR);
	}
	if (player_count > 0)
		average_player_interpolant /= player_count;
	else
		average_player_interpolant = 0.0f;
	if (ai_count > 0)
		average_ai_interpolant /= ai_count;
	else
		average_ai_interpolant = 0.0f;
	if (player_count > 0)
		target_interpolant = average_player_interpolant;
	else
		target_interpolant = average_ai_interpolant;
	car_en = fn_get_entity_first_child[session_en->type][LIST_TYPE_SESSION_CAR](session_en, LIST_TYPE_SESSION_CAR);
	while (car_en)
	{
		float value;

		if (fade_out_value != 0.0f)
			catchup_factor = 0.0f;
		else
		{
			int control_type = CAR_DATA(car_en)->control_type;

			if (control_type == CAR_CONTROL_TYPE_1 || control_type == CAR_CONTROL_TYPE_2)
			{
				float distance_to_target;
				float pack_index;

				distance_to_target = target_interpolant - CAR_DATA(car_en)->total_interpolant;
				distance_to_target = -distance_to_target * do_not_use_externd_ai_track->length;
				pack_index = get_car_pack_index(car_en, ai_count, player_count);
				if (distance_to_target > 0.0f)
				{
					value = -distance_to_target / ahead_distance;
					catchup_factor = CLAMP(value, -1.0f, 0.0f);
					fade_value = (distance_to_target - fade_min) / fade_range;
					fade_value = CLAMP(fade_value, 0.0f, 1.0f);
					catchup_factor *= 1.0f - fade_value;
				}
				else
				{
					float behind_value;

					behind_value = -distance_to_target / behind_distance;
					catchup_factor = CLAMP(behind_value, 0.0f, 1.0f);
				}
			}
			else
				catchup_factor = 0.0f;
		}
		CAR_DATA(car_en)->catchup_factor = CLAMP(catchup_factor, -1.0f, 1.0f);
		car_en = fn_get_entity_child_succ[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR);
	}
}

/* the sideways acceleration a car's tyres can hold; the target of the two gameplay modes' cars too */
/* source uncertain: acceleration also holds the front force minimum and rear_weight the front brake grip, only for the stack slots */
// FUNCTION: 0x4e15a0
float get_ai_car_maximum_acceleration(ENTITY *car_en)
{
	float rear_accelerator_grip;
	float force_range;
	float force_min;
	float rear_brake_grip;
	float acceleration;
	float rear_weight;
	float wetness;
	int surface;
	DATABASE_TRACK *track_data;
	float rear_lateral_force;
	float front_lateral_force;
	CAR_MODEL_CONTROL *car_model;
	float rear_grip;
	float front_weight;
	int difficulty_level;
	float front_grip;
	float front_accelerator_grip;
	ENTITY *session_en;

	car_model = (CAR_MODEL_CONTROL *)CAR_DATA(car_en)->car_model;
	get_car_model_drive_type(car_model);
	track_data = TRACK_DATA();
	surface = car_model->model->wheels[0].surface;
	session_en = get_session_entity();
	difficulty_level = SESSION_DATA(session_en)->difficulty_level;
	wetness = get_surface_type_wetness(surface);
	acceleration = MIN(car_model->model->wheels[0].tyre->lateral_force, car_model->model->wheels[1].tyre->lateral_force);
	force_range = MAX(car_model->model->wheels[0].tyre->lateral_force, car_model->model->wheels[1].tyre->lateral_force) - acceleration;
	front_lateral_force = (wetness * force_range + acceleration) * 2.0f;
	force_min = MIN(car_model->model->wheels[2].tyre->lateral_force, car_model->model->wheels[3].tyre->lateral_force);
	force_range = MAX(car_model->model->wheels[2].tyre->lateral_force, car_model->model->wheels[3].tyre->lateral_force) - force_min;
	rear_lateral_force = (wetness * force_range + force_min) * 2.0f;
	rear_weight = car_model->brake * 0.66f + 0.33f;
	front_accelerator_grip = (1.0f - car_model->accelerator) * 0.5f;
	if (rear_weight < front_accelerator_grip)
		front_grip = rear_weight;
	else
		front_grip = front_accelerator_grip;
	front_weight = CLAMP(front_grip, 0.0f, 1.0f);
	front_weight = 0.66f + front_weight * 0.33f;
	rear_accelerator_grip = car_model->accelerator * 0.66f + 0.33f;
	rear_brake_grip = (1.0f - car_model->brake) * 0.5f;
	if (rear_accelerator_grip < rear_brake_grip)
		rear_grip = rear_accelerator_grip;
	else
		rear_grip = rear_brake_grip;
	rear_weight = CLAMP(rear_grip, 0.0f, 1.0f);
	rear_weight = 0.66f + rear_weight * 0.33f;
	if (surface == 0x20 || surface == 0x1f)
	{
		front_lateral_force = 24000.0f;
		rear_lateral_force = 24000.0f;
	}
	acceleration = (front_weight * front_lateral_force + rear_weight * rear_lateral_force) * car_model->model->one_over_mass;
	acceleration *= track_data->difficulty_data[2][difficulty_level] + 1.0f;
	return acceleration;
}

/* source uncertain: the front and rear halves are spelled differently, only for the stack slots */
// FUNCTION: 0x4e1890
float get_car_max_longitudinal_acceleration(ENTITY *car_en)
{
	float wetness;
	float force_min;
	float force_range;
	float front_longitudinal_force;
	int surface;
	CAR_MODEL_CONTROL *car_model;
	float force;
	float rear_longitudinal_force;

	car_model = (CAR_MODEL_CONTROL *)CAR_DATA(car_en)->car_model;
	get_car_model_drive_type(car_model);
	surface = car_model->model->wheels[0].surface;
	wetness = get_surface_type_wetness(surface);
	force_min = MIN(car_model->model->wheels[0].tyre->longitudinal_force, car_model->model->wheels[1].tyre->longitudinal_force);
	force_range = MAX(car_model->model->wheels[0].tyre->longitudinal_force, car_model->model->wheels[1].tyre->longitudinal_force) - force_min;
	front_longitudinal_force = (wetness * force_range + force_min) * 1.9f;
	force_min = MIN(car_model->model->wheels[2].tyre->longitudinal_force, car_model->model->wheels[3].tyre->longitudinal_force);
	force_range = MAX(car_model->model->wheels[2].tyre->longitudinal_force, car_model->model->wheels[3].tyre->longitudinal_force);
	force_range -= force_min;
	force = wetness * force_range + force_min;
	rear_longitudinal_force = force * 1.9f;
	if (surface == 0x20 || surface == 0x1f)
		front_longitudinal_force = 24000.0f;
	return 2.0f * front_longitudinal_force * car_model->model->one_over_mass;
}
