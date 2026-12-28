/* \fr3\source\entity\gameplay\gp_misc.c: what the game types share: finding the players' cars, counting laps, moving cars in and
   out of the race, and results. Names are FR2's; where it has none (gameplay_set_cars_number_of_boosts, gameplay_sort_by_position,
   gameplay_display_time_difference, gameplay_park_car, gameplay_reset_bonuses, gameplay_set_results, gameplay_set_player_results,
   gameplay_update_best_lap) they are ours. Original range 0x4f0980-0x4f17bf. */

#include <stddef.h>
#include <math.h>
#include <wchar.h>
#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <flag582ab0.h>
#include <fpu.h>
#include <gameflow.h>
#include <gp_misc.h>
#include <safestr.h>
#include <translat.h>
#include <vector.h>

#define FEET_PER_METRE 3.28084f

#define CAR_PLAYER_ID(car_en) \
	(((DRIVER_ENTITY *)fn_get_entity_parent[(car_en)->type][LIST_TYPE_CAR](car_en, LIST_TYPE_CAR)->data)->player_index)

/* The track being raced on; known members only. */
typedef struct
{
	char unknown_0[0x30];
	float *vertex_curvature;
	char unknown_34[0x14];
	float vertex_spacing;
	float track_unit;
} TRACK_DATA;

/* what CAR_ENTITY.data_c0 points to; known members only */
typedef struct
{
	void *cube;
	char unknown_4[0x40];
	int steering_position;
	char unknown_48[8];
	int gear;
} CAR_MODEL;

/* known members only */
typedef struct
{
	char unknown_0[0x10];
	VIEWPOINT vp;
	char unknown_50[0x20];
	unsigned int visible : 1;
	unsigned int unknown_70_1 : 31;
} OBJECT_3D_INSTANCE;

/* known members only */
typedef struct
{
	char unknown_0[0x54];
	float length;
} CAR_BODY_DATA;

extern TRACK_DATA *do_not_use_externd_ai_track;

extern float normalise_interpolant(float interpolant);
extern void vector_xyz_normalise_function(VECTOR *result, VECTOR *vector);
extern void set_controller_vibration(int player_index, int computer);
extern void set_gameflow_race_results_player_won_flag(int won);
extern void set_gameflow_race_results_race_completed_flag(int player, int won);
extern void set_gameflow_race_results_players_best_lap_time(int player, float time);
extern void set_gameflow_race_results_number_of_players(int number_of_players);
extern void set_gameflow_race_results_positions(int player, int position);
extern void set_gameflow_race_results_winner_player_type(int player);
extern int get_driver_profile_speed_units(void);
extern float get_ai_car_maximum_acceleration(ENTITY *car);
extern float get_maximum_corner_speed(ENTITY *car, float curvature, int vertex);
extern float get_car_offset_from_centre_line(ENTITY *car);
extern int get_entity_list_size(ENTITY *en, LIST_TYPES type);
extern void *assign_object_fader(ENTITY *en, int type, float fader_duration, float fader_cycles, float fader_min, float fader_max,
	void (*function)(void *ptr), void *user_variable);
extern void set_rigid_body_active(void *cube, int a);
extern void initialise_car_model(CAR_MODEL *model, float total_interpolant, float offset, VECTOR *direction, VECTOR *motion);
extern void stop_car_model(CAR_MODEL *model);
extern void start_car_model_super_start(CAR_MODEL *model, int gear);
extern void set_application_car_object_translucency_value(ENTITY *en, int player_index, float translucency);
extern int calc_current_vertex(float interpolant, int vertex);
extern void get_position_on_centre_line_from_param(float interpolant, int vertex, VECTOR *position);
extern void get_tangent_on_centre_line_at_param(float interpolant, int vertex, VECTOR *tangent);
extern void get_time_components_from_float_seconds(float time, int *minutes, int *seconds, int *hundredths);
extern void hud_show_two_messages(wchar_t *text, wchar_t *buffer);

// FUNCTION: 0x4f0980
int gameplay_count_cars(void)
{
	return get_entity_list_size(get_session_entity(), LIST_TYPE_SESSION_CAR);
}

// FUNCTION: 0x4f09a0
ENTITY *gameplay_get_player(int player_id)
{
	ENTITY *player_en = NULL;
	ENTITY *car_en = fn_get_entity_first_child[get_session_entity()->type][LIST_TYPE_SESSION_CAR](get_session_entity(), LIST_TYPE_SESSION_CAR);

	while (car_en)
	{
		ENTITY *driver = fn_get_entity_parent[car_en->type][LIST_TYPE_CAR](car_en, LIST_TYPE_CAR);
		int driver_player_id = ((DRIVER_ENTITY *)driver->data)->player_index;

		if (driver_player_id == player_id)
		{
			player_en = car_en;
			break;
		}
		car_en = fn_get_entity_child_succ[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR);
	}
	return player_en;
}

// FUNCTION: 0x4f0a20
int gameplay_get_car_player_id(ENTITY *car_en)
{
	ENTITY *driver = fn_get_entity_parent[car_en->type][LIST_TYPE_CAR](car_en, LIST_TYPE_CAR);

	return ((DRIVER_ENTITY *)driver->data)->player_index;
}

// FUNCTION: 0x4f0a50
void gameplay_set_cars_number_of_boosts(int value)
{
	ENTITY *session = get_session_entity();
	ENTITY *car_en = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR);

	while (car_en)
	{
		((CAR_ENTITY *)car_en->data)->number_of_boosts = value;
		car_en = fn_get_entity_child_succ[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR);
	}
}

// FUNCTION: 0x4f0aa0
int gameplay_sort_by_position(const void *e1, const void *e2)
{
	ENTITY *car1 = *(ENTITY **)e1;
	ENTITY *car2 = *(ENTITY **)e2;
	float score1, score2;

	score1 = ((CAR_ENTITY *)car1->data)->position;
	score1 *= 100000.0f;
	score2 = ((CAR_ENTITY *)car2->data)->position;
	score2 *= 100000.0f;
	if (score1 < score2)
		return -1;
	else if (score1 > score2)
		return 1;
	else
		return 0;
}

// FUNCTION: 0x4f0b10
float gameplay_get_difference_in_normalised_interpolant(float interpolant_one, float interpolant_two)
{
	float difference = interpolant_one - interpolant_two;

	if (difference > 0.5f)
		difference = 1.0f - difference;
	else if (difference < -0.5)
		difference = 1.0f + difference;
	return difference;
}

// FUNCTION: 0x4f0b60
void gameplay_set_best_lap(float *last_lap, float *best_lap)
{
	if (*last_lap < *best_lap || *best_lap == 0.0f)
		*best_lap = *last_lap;
}

// FUNCTION: 0x4f0b80
void gameplay_set_winner(ENTITY *winner)
{
	int player_id;

	if (!winner)
		return;
	player_id = CAR_PLAYER_ID(winner);
	if (player_id >= 0 && player_id < maximum_local_players)
		set_gameflow_race_results_winner_player_type(player_id);
}

// FUNCTION: 0x4f0bd0
void gameplay_make_car_invisible(void *ptr)
{
	((OBJECT_3D_INSTANCE *)ptr)->visible = 0;
}

// FUNCTION: 0x4f0be0
void gameplay_activate_car(ENTITY *car_en, int fade, float translucency)
{
	OBJECT_3D_INSTANCE *instance = ((CAR_ENTITY *)car_en->data)->instance;

	instance->visible = 1;
	((CAR_ENTITY *)car_en->data)->control_type = 1;
	set_rigid_body_active(((CAR_MODEL *)((CAR_ENTITY *)car_en->data)->car_model)->cube, 1);
	((CAR_ENTITY *)car_en->data)->finished_flag = 0;
	if (fade)
		assign_object_fader(car_en, 2, 2.0f, 1.0f, 0.0f, translucency, NULL, NULL);
	else
	{
		set_application_car_object_translucency_value(car_en, 0, 255.0f);
		set_application_car_object_translucency_value(car_en, 1, 255.0f);
		((CAR_ENTITY *)car_en->data)->translucency = 1.0f;
		instance->visible = 1;
	}
}

// FUNCTION: 0x4f0ca0
void gameplay_deactivate_car(ENTITY *car_en, float fade_duration)
{
	CAR_MODEL *model = (CAR_MODEL *)((CAR_ENTITY *)car_en->data)->car_model;
	OBJECT_3D_INSTANCE *instance;
	int control_type;

	set_rigid_body_active(model->cube, 0);
	stop_car_model(model);
	control_type = ((CAR_ENTITY *)car_en->data)->control_type;
	switch (control_type)
	{
		case 1:
		case 2:
			control_type = 2;
			break;
		case 5:
		case 6:
		{
			ENTITY *driver;
			int player_id;

			control_type = 6;
			driver = fn_get_entity_parent[car_en->type][LIST_TYPE_CAR](car_en, LIST_TYPE_CAR);
			player_id = ((DRIVER_ENTITY *)driver->data)->player_index;
			if (player_id >= 0 && player_id < maximum_local_players)
				set_controller_vibration(player_id, 0);
			break;
		}
		default:
#line 394 "\fr3\source\entity\gameplay\gp_misc.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown car control type");
			break;
	}
	((CAR_ENTITY *)car_en->data)->control_type = control_type;
	((CAR_ENTITY *)car_en->data)->finished_flag = -2;
	instance = ((CAR_ENTITY *)car_en->data)->instance;
	if (fade_duration > 0.1f)
		assign_object_fader(car_en, 4, fade_duration, 1.0f, 0.0f, 1.0f, gameplay_make_car_invisible, instance);
	else
		instance->visible = 0;
}

// FUNCTION: 0x4f0dc0
void gameplay_park_car(void *ptr)
{
	ENTITY *car_en = ptr;
	CAR_MODEL *model = (CAR_MODEL *)((CAR_ENTITY *)car_en->data)->car_model;
	int control_type;

	set_rigid_body_active(model->cube, 0);
	stop_car_model(model);
	control_type = ((CAR_ENTITY *)car_en->data)->control_type;
	switch (control_type)
	{
		case 1:
		case 2:
			control_type = 2;
			break;
		case 5:
		case 6:
		{
			ENTITY *driver;
			int player_id;

			control_type = 6;
			driver = fn_get_entity_parent[car_en->type][LIST_TYPE_CAR](car_en, LIST_TYPE_CAR);
			player_id = ((DRIVER_ENTITY *)driver->data)->player_index;
			if (player_id >= 0 && player_id < maximum_local_players)
				set_controller_vibration(player_id, 0);
			break;
		}
		default:
#line 496 "\fr3\source\entity\gameplay\gp_misc.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown car control type");
			break;
	}
	((CAR_ENTITY *)car_en->data)->control_type = control_type;
	((OBJECT_3D_INSTANCE *)((CAR_ENTITY *)car_en->data)->instance)->visible = 0;
}

// FUNCTION: 0x4f0e80
void gameplay_display_time_difference(float time, float target_time)
{
	wchar_t buffer[32];
	int minutes, seconds, target_minutes, target_seconds, target_hundredths, hundredths;
	int minutes_behind, seconds_behind;

	get_time_components_from_float_seconds(time, &minutes, &seconds, &hundredths);
	get_time_components_from_float_seconds(target_time, &target_minutes, &target_seconds, &target_hundredths);
	hundredths += seconds * 100 + minutes * 6000;
	target_hundredths += target_seconds * 100 + target_minutes * 6000;
	hundredths -= target_hundredths;
	minutes_behind = hundredths / 6000;
	hundredths -= minutes_behind * 6000;
	seconds_behind = hundredths / 100;
	hundredths -= seconds_behind * 100;
	safe_swprintf(buffer, 32, L"+%02d:%02d.%02d", minutes_behind, seconds_behind, hundredths);
	hud_show_two_messages(get_text(0x314), buffer);
}

// FUNCTION: 0x4f0fb0
void gameplay_display_range(wchar_t *text, int size, ENTITY *player, ENTITY *opponent, float track_length)
{
	int range_negative_flag;
	float opponent_interpolant;
	CAR_BODY_DATA *opponent_body_data;
	int range;
	float player_interpolant;
	float interpolant_range;
	CAR_BODY_DATA *player_body_data;
	float player_length;
	float range_in_feet;
	wchar_t buffer[32];

	opponent_interpolant = ((CAR_ENTITY *)opponent->data)->total_interpolant;
	player_interpolant = ((CAR_ENTITY *)player->data)->total_interpolant;
	interpolant_range = opponent_interpolant - player_interpolant;
	if (interpolant_range < 0.0f)
	{
		interpolant_range = (float)fabs(interpolant_range);
		range_negative_flag = 1;
	}
	else
		range_negative_flag = 0;
	player_body_data = ((CAR_ENTITY *)player->data)->car_data->body;
	opponent_body_data = ((CAR_ENTITY *)opponent->data)->car_data->body;
	player_length = player_body_data->length;
	interpolant_range *= track_length;
	interpolant_range -= (opponent_body_data->length + player_length) * 0.5f;
	if (interpolant_range < 0.0f)
		interpolant_range = 0.0f;
	range_in_feet = interpolant_range * FEET_PER_METRE;
	if (range_negative_flag)
	{
		if (get_driver_profile_speed_units() == 1)
		{
			float_to_int(interpolant_range, &range);
			safe_swprintf(buffer, 32, L"%s %d%s", get_text(0x316), range, get_text(0x308));
		}
		else
		{
			float_to_int(range_in_feet, &range);
			safe_swprintf(buffer, 32, L"%s %d%s", get_text(0x316), range, get_text(0x303));
		}
	}
	else
	{
		if (get_driver_profile_speed_units() == 1)
		{
			float_to_int(interpolant_range, &range);
			safe_swprintf(buffer, 32, L"%s %d%s", get_text(0x315), range, get_text(0x308));
		}
		else
		{
			float_to_int(range_in_feet, &range);
			safe_swprintf(buffer, 32, L"%s %d%s", get_text(0x315), range, get_text(0x303));
		}
	}
	safe_wcscpy(text, 32, buffer);
}

// FUNCTION: 0x4f1130
int gameplay_lap(ENTITY *car_en, int number_of_laps)
{
	int laps = ((CAR_ENTITY *)car_en->data)->number_of_laps;
	int result;

	laps++;
	((CAR_ENTITY *)car_en->data)->number_of_laps = laps;
	((CAR_ENTITY *)car_en->data)->last_lap_time = ((CAR_ENTITY *)car_en->data)->lap_time;
	((CAR_ENTITY *)car_en->data)->lap_time = 0.0f;
	result = ((CAR_ENTITY *)car_en->data)->finished_flag;
	if (laps > number_of_laps)
		result = 1;
	return result;
}

// FUNCTION: 0x4f1180
ENTITY *gameplay_course(ENTITY *car_en, int number_of_laps)
{
	CAR_ENTITY *car_raw = car_en->data;
	ENTITY *result = NULL;

	car_raw->number_of_laps++;
	if (car_raw->number_of_laps > number_of_laps)
		result = car_en;
	return result;
}

// FUNCTION: 0x4f11b0
void gameplay_reset_smashable_obstacles(void)
{
	ENTITY *track = get_track_entity();
	ENTITY *obstacle_en = fn_get_entity_first_child[track->type][LIST_TYPE_OBSTACLE_GAMEPLAY](track, LIST_TYPE_OBSTACLE_GAMEPLAY);

	while (obstacle_en)
	{
		VECTOR *start;
		VIEWPOINT *matrix;
		OBJECT_3D_INSTANCE *inst3d_ptr;

		((OBSTACLE_ENTITY *)obstacle_en->data)->collided = 0;
		matrix = &((OBSTACLE_ENTITY *)obstacle_en->data)->start_viewpoint;
		start = &((OBSTACLE_ENTITY *)obstacle_en->data)->start_position;
		copy_matrix(&((OBSTACLE_ENTITY *)obstacle_en->data)->viewpoint, matrix);
		((OBSTACLE_ENTITY *)obstacle_en->data)->viewpoint.position = *start;
		inst3d_ptr = (OBJECT_3D_INSTANCE *)((OBSTACLE_ENTITY *)obstacle_en->data)->object;
		copy_matrix(&inst3d_ptr->vp, &((OBSTACLE_ENTITY *)obstacle_en->data)->viewpoint);
		obstacle_en = fn_get_entity_child_succ[obstacle_en->type][LIST_TYPE_OBSTACLE](obstacle_en, LIST_TYPE_OBSTACLE);
	}
}

// FUNCTION: 0x4f1240
void gameplay_reset_bonuses(void)
{
	ENTITY *track = get_track_entity();
	ENTITY *bonus_en = fn_get_entity_first_child[track->type][LIST_TYPE_BONUS](track, LIST_TYPE_BONUS);

	while (bonus_en)
	{
		((BONUS_ENTITY *)bonus_en->data)->active = 1;
		((BONUS_ENTITY *)bonus_en->data)->collected = 0;
		((OBJECT_3D_INSTANCE *)((BONUS_ENTITY *)bonus_en->data)->object)->visible = 1;
		bonus_en = fn_get_entity_child_succ[bonus_en->type][LIST_TYPE_BONUS](bonus_en, LIST_TYPE_BONUS);
	}
}

// FUNCTION: 0x4f12a0
void gameplay_park_all_ai_cars(void)
{
	ENTITY *car_en = fn_get_entity_first_child[get_session_entity()->type][LIST_TYPE_SESSION_CAR](get_session_entity(), LIST_TYPE_SESSION_CAR);

	while (car_en)
	{
		int control_type = ((CAR_ENTITY *)car_en->data)->control_type;

		if (control_type == 1)
			gameplay_deactivate_car(car_en, 0.0f);
		car_en = fn_get_entity_child_succ[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR);
	}
}

// FUNCTION: 0x4f1310
ENTITY *gameplay_setup_next_car(ENTITY *player, int participant_id, float target_initial_lead, unsigned char fade)
{
	ENTITY *opponent = NULL;
	ENTITY *car_en = fn_get_entity_first_child[get_session_entity()->type][LIST_TYPE_SESSION_CAR](get_session_entity(), LIST_TYPE_SESSION_CAR);

	while (car_en)
	{
		CAR_MODEL *model = (CAR_MODEL *)((CAR_ENTITY *)car_en->data)->car_model;
		ENTITY *driver = fn_get_entity_parent[car_en->type][LIST_TYPE_CAR](car_en, LIST_TYPE_CAR);

		if (((DRIVER_ENTITY *)driver->data)->participant_index == participant_id)
		{
			float speed;
			float reset_interpolant;
			float reset_normalised_interpolant;
			float reset_offset;
			int laps;
			int gear;

			reset_normalised_interpolant = ((CAR_ENTITY *)player->data)->interpolant;
			reset_normalised_interpolant += target_initial_lead;
			reset_normalised_interpolant = normalise_interpolant(reset_normalised_interpolant);
			float_to_int(reset_normalised_interpolant, &laps);
			opponent = car_en;
			if (laps > 0)
				reset_normalised_interpolant -= laps;
			reset_normalised_interpolant = normalise_interpolant(reset_normalised_interpolant);
			reset_interpolant = ((CAR_ENTITY *)player->data)->total_interpolant;
			reset_interpolant += target_initial_lead;
			if (target_initial_lead >= -0.01 && target_initial_lead <= 0.01f)
			{
				float offset = get_car_offset_from_centre_line(player);

				if (offset < 0.0f)
					reset_offset = 2.0f;
				else
					reset_offset = -2.0f;
			}
			else
				reset_offset = 0.0f;
			speed = ((CAR_ENTITY *)player->data)->speed;
			gear = model->gear;
			gameplay_rolling_reset(player, car_en, reset_interpolant, reset_normalised_interpolant, reset_offset, speed);
			if (gear)
				start_car_model_super_start(model, gear);
			gameplay_activate_car(car_en, fade, 1.0f);
			break;
		}
		car_en = fn_get_entity_child_succ[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR);
	}
	return opponent;
}

// FUNCTION: 0x4f14a0
void gameplay_rolling_reset(ENTITY *target, ENTITY *car_en, float total_interpolant, float interpolant, float offset, float speed)
{
	VECTOR motion_vector;
	float next_interpolant;
	int vertex;
	VECTOR next_position;
	float this_speed;
	float distance;
	float next_speed;
	CAR_MODEL *model;
	float new_speed;
	VECTOR direction;
	float car_offset;
	VECTOR position;
	float look_ahead;
	float curvature;
	VECTOR tangent;

	model = (CAR_MODEL *)((CAR_ENTITY *)car_en->data)->car_model;
	distance = speed * 1.5f;
	next_interpolant = distance / do_not_use_externd_ai_track->vertex_spacing;
	next_interpolant += interpolant;
	next_interpolant = normalise_interpolant(next_interpolant);
	vertex = calc_current_vertex(next_interpolant, 0);
	get_tangent_on_centre_line_at_param(next_interpolant, vertex, &tangent);
	curvature = do_not_use_externd_ai_track->vertex_curvature[vertex];
	car_offset = get_ai_car_maximum_acceleration(target);
	((CAR_ENTITY *)car_en->data)->max_tyre_lateral_acc = car_offset;
	next_speed = get_maximum_corner_speed(car_en, curvature, vertex);
	vertex = calc_current_vertex(interpolant, 0);
	get_tangent_on_centre_line_at_param(interpolant, vertex, &tangent);
	curvature = do_not_use_externd_ai_track->vertex_curvature[vertex];
	car_offset = get_ai_car_maximum_acceleration(target);
	((CAR_ENTITY *)car_en->data)->max_tyre_lateral_acc = car_offset;
	this_speed = get_maximum_corner_speed(car_en, curvature, vertex);
	model->steering_position = 0;
	new_speed = this_speed < next_speed ? this_speed : next_speed;
	speed = new_speed < speed ? new_speed : speed;
	vertex = calc_current_vertex(interpolant, 0);
	get_position_on_centre_line_from_param(interpolant, vertex, &position);
	look_ahead = do_not_use_externd_ai_track->track_unit * 50.0f + interpolant;
	look_ahead = normalise_interpolant(look_ahead);
	vertex = calc_current_vertex(look_ahead, 0);
	get_position_on_centre_line_from_param(look_ahead, vertex, &next_position);
	direction.x = next_position.x;
	direction.x -= position.x;
	direction.y = next_position.y;
	direction.y -= position.y;
	direction.z = next_position.z;
	direction.z -= position.z;
	direction.w = next_position.w;
	direction.w -= position.w;
	vector_xyz_normalise_function(&direction, &direction);
	motion_vector.x = direction.x * speed;
	motion_vector.y = direction.y * speed;
	motion_vector.z = direction.z * speed;
	motion_vector.w = direction.w * speed;
	initialise_car_model(model, total_interpolant, offset, &direction, &motion_vector);
}

// FUNCTION: 0x4f16a0
void gameplay_set_results(ENTITY *winner, int number_of_players)
{
	int player_won = 0;

	if (winner)
	{
		int player_id;

		get_gameflow_gameplay_type();
		player_id = CAR_PLAYER_ID(winner);
		if (player_id >= 0 && player_id < maximum_local_players)
			player_won = 1;
	}
	set_gameflow_race_results_number_of_players(number_of_players);
	gameplay_set_winner(winner);
	set_gameflow_race_results_player_won_flag(player_won);
}

// FUNCTION: 0x4f1710
void gameplay_set_player_results(int player, int won, int position, float best_lap_time)
{
	set_gameflow_race_results_race_completed_flag(player, won);
	set_gameflow_race_results_positions(player, position);
	set_gameflow_race_results_players_best_lap_time(player, best_lap_time);
}

// FUNCTION: 0x4f1740
void gameplay_update_best_lap(ENTITY *car_en)
{
	int player_id = CAR_PLAYER_ID(car_en);

	if (player_id >= 0 && player_id < maximum_local_players)
	{
		float lap_time;
		float best_lap_time;

		best_lap_time = ((CAR_ENTITY *)car_en->data)->best_lap_time;
		lap_time = ((CAR_ENTITY *)car_en->data)->lap_time;
		if (best_lap_time == 0.0f || lap_time < best_lap_time)
			((CAR_ENTITY *)car_en->data)->best_lap_time = lap_time;
	}
}
