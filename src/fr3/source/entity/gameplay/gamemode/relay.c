/* \fr3\source\entity\gameplay\gamemode\relay.c: a relay race. A car hands over to its partner by drafting it for a few seconds; the
   partner sets off when the car has crossed the line. Names are ours, after FR2's other game modes. Original range
   0x4f44d0-0x4f53ed. */

#include <string.h>
#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <as_spch.h>
#include <drafting.h>
#include <flag582ab0.h>
#include <gameflow.h>
#include <safestr.h>
#include <translat.h>
#include <vector.h>
#include <gp_misc.h>

#define NUMBER_OF_TEAMS 2
#define HANDOVER_TIME 4.0f
#define OVERLAY_TEXT_LENGTH 32

#define CAR_PLAYER_ID(car_en) \
	(((DRIVER_ENTITY *)fn_get_entity_parent[(car_en)->type][LIST_TYPE_CAR](car_en, LIST_TYPE_CAR)->data)->player_index)

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

enum
{
	CONTROL_TYPE_AI_ACTIVE = 1,
	CONTROL_TYPE_AI_INACTIVE,
	CONTROL_TYPE_NONE = 4,
	CONTROL_TYPE_PLAYER_ACTIVE,
	CONTROL_TYPE_PLAYER_INACTIVE
};

typedef struct
{
	int player_finished[NUMBER_OF_TEAMS];
	int next_car_on_track[NUMBER_OF_TEAMS];
	int cars_touching[NUMBER_OF_TEAMS];
	int number_of_laps;
	int number_of_players;
	int number_of_cars;
	int unknown_24[2];
	float track_length;
	float handover_time_limit;
	float trigger_interpolant;
	float handover_time[NUMBER_OF_TEAMS];			/* the cars still have to stay together this long */
	float time_remaining[NUMBER_OF_TEAMS];
	float last_total_interpolant[NUMBER_OF_TEAMS];
	ENTITY *winner;
	ENTITY *current_car[NUMBER_OF_TEAMS];
	ENTITY *next_car[NUMBER_OF_TEAMS];
} RELAY_DATA;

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
	char *cube;
	char unknown_4[0x40];
	int steering_position;
	char unknown_48[0x2c];
	float boost_power;
} CAR_MODEL;

extern TRACK_DATA *do_not_use_externd_ai_track;

extern float normalise_interpolant(float interpolant);		/* normalise_interpolant */
extern void vector_xyz_normalise_function(VECTOR *result, VECTOR *vector);
extern char *get_gameflow_track_name(void);						/* the race's track name */
extern int get_gameflow_number_of_players(void);
extern int get_gameflow_number_of_cars(void);
extern int get_replay_player_data_b4(int player);
extern void set_replay_player_data_b4(int player, int value);
extern float get_ai_car_maximum_acceleration(ENTITY *car);
extern float get_maximum_corner_speed(ENTITY *car, float curvature, int vertex);
extern ENTITY *change_to_subject_transition_camera(ENTITY *director);
extern void set_director_subject(ENTITY *director, ENTITY *car);
extern ENTITY *get_director_entity(ENTITY *session, int player_index);
extern void give_car_to_player(ENTITY *car);
extern ENTITY *create_trigs_entity(int type, float interpolant, float offset, float radius, int update);
extern void *assign_object_fader(ENTITY *en, int type, float fader_duration, float fader_cycles, float fader_min, float fader_max,
	void (*function)(void *ptr), void *user_variable);
extern void set_rigid_body_unread_flag(void *cube, int enabled);
extern void initialise_car_model(CAR_MODEL *model, float total_interpolant, float offset, VECTOR *direction, VECTOR *motion);
extern void clear_car_model_inputs(CAR_MODEL *model);
extern void start_car_model_super_start(CAR_MODEL *model, int type);
extern void set_car_model_performance_tuning_value(CAR_MODEL *model, int type, float value);
extern int calc_current_vertex(float interpolant, int vertex);
extern void get_position_on_centre_line_from_param(float interpolant, int vertex, VECTOR *position);
extern void get_tangent_on_centre_line_at_param(float interpolant, int vertex, VECTOR *tangent);
extern void set_current_hud_layout(int player);
extern void set_hud_gameplay_function_ptr(void (*function)(ENTITY *car, int player));
extern void get_formatted_time_from_float_seconds(float time, wchar_t *buffer);
extern void hud_draw_position(int text, int position, int count, int a);
extern void hud_draw_lap(int text, int lap, int number_of_laps);
extern void hud_draw_lap_times(float lap_time, float last_lap_time, float best_lap_time);
extern void hud_draw_position_text(wchar_t *text);
extern void hud_draw_drafting_power(float value, float maximum);
extern void hud_draw_player_finished(int player, int position);
extern void hud_show_message(wchar_t *text);
extern void update_player_drafting_effect(ENTITY *car);
extern void set_all_gameplay_function_ptrs_to_null(void);
extern void set_gameplay_per_frame_function_ptr(void (*function)(void));
extern void set_gameplay_per_lap_function_ptr(void (*function)(ENTITY *car));
extern void set_gameplay_per_obstacle_collision_function_ptr(void (*function)(ENTITY *sender, ENTITY *target, float force));
extern void set_gameplay_drafting_function_ptr(void (*function)(ENTITY *sender, ENTITY *target));
extern void set_gameplay_end_race_function_ptr(void (*function)(void));

void relay_per_frame(void);
void relay_partner_start(ENTITY *sender, ENTITY *target);
void relay_cars_touch(ENTITY *sender, ENTITY *target, float force);
void relay_per_lap(ENTITY *sender);
void relay_end_race(void);
void relay_deactivate_waiting_cars(void);
ENTITY *relay_setup_next_car(ENTITY *car_en);
void relay_rolling_reset(ENTITY *target, ENTITY *car_en, float total_interpolant, float interpolant, float offset, float speed);
void relay_hand_over(int team);
int relay_get_current_car_team(ENTITY *car_en);
int relay_get_next_car_team(ENTITY *car_en);
float relay_get_handover_offset(ENTITY *car_en);
void relay_generate_results(void);
void relay_overlay(ENTITY *car_en, int player);

RELAY_DATA relay_data;

/* initialise_relay_gameplay */
// FUNCTION: 0x4f44d0
void initialise_relay(void)
{
	ENTITY *session;
	ENTITY *car_en;
	int team;

	memset(&relay_data, 0, sizeof(relay_data));
	relay_data.track_length = do_not_use_externd_ai_track->vertex_spacing;
	relay_data.number_of_players = get_gameflow_number_of_players();
	relay_data.number_of_cars = get_gameflow_number_of_cars();
	relay_data.number_of_laps = relay_data.number_of_cars / 2;
	relay_data.handover_time[0] = HANDOVER_TIME;
	relay_data.handover_time[1] = HANDOVER_TIME;
	if (!strcmp(get_gameflow_track_name(), "OVAL1F"))
		relay_data.handover_time_limit = 10.0f;
	else
		relay_data.handover_time_limit = 30.0f;
	session = get_session_entity();
	team = 0;
	for (car_en = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR);
		car_en; car_en = fn_get_entity_child_succ[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR))
	{
		int control_type = ((CAR_ENTITY *)car_en->data)->control_type;

		if (control_type == CONTROL_TYPE_PLAYER_ACTIVE || control_type == CONTROL_TYPE_AI_ACTIVE)
			relay_data.current_car[team++] = car_en;
	}
	relay_deactivate_waiting_cars();
	relay_data.trigger_interpolant = 1.0f - do_not_use_externd_ai_track->track_unit * 75.0f;
	create_trigs_entity(3, relay_data.trigger_interpolant, 0.0f, 0.0f, 1);
	set_gameplay_per_frame_function_ptr(relay_per_frame);
	set_gameplay_drafting_function_ptr(relay_partner_start);
	set_gameplay_per_lap_function_ptr(relay_per_lap);
	set_gameplay_per_obstacle_collision_function_ptr(relay_cars_touch);
	set_gameplay_end_race_function_ptr(relay_end_race);
	set_hud_gameplay_function_ptr(relay_overlay);
}

// FUNCTION: 0x4f4630
void deinitialise_relay_gameplay(void)
{
	set_all_gameplay_function_ptrs_to_null();
}

// FUNCTION: 0x4f4640
void relay_per_frame(void)
{
	int team;

	for (team = 0; team < NUMBER_OF_TEAMS; team++)
	{
		if (relay_data.next_car_on_track[team])
		{
			relay_data.time_remaining[team] -= game_delta_time;
			relay_data.time_remaining[team] = MAX(0.0f, relay_data.time_remaining[team]);
			if (relay_data.time_remaining[team] == 0.0f)
			{
				int control_type = ((CAR_ENTITY *)relay_data.current_car[team]->data)->control_type;

				if (control_type == CONTROL_TYPE_PLAYER_ACTIVE)
				{
					set_current_hud_layout(CAR_PLAYER_ID(relay_data.current_car[team]));
					hud_show_message(get_text(0x317));
					play_application_ingame_speech(0x6b, 0);
				}
				relay_hand_over(team);
			}
		}
		if (relay_data.cars_touching[team])
		{
			update_player_drafting_effect(relay_data.current_car[team]);
			relay_data.handover_time[team] -= game_delta_time;
			if (relay_data.handover_time[team] <= 0.0f)
			{
				int control_type = ((CAR_ENTITY *)relay_data.current_car[team]->data)->control_type;

				if (control_type == CONTROL_TYPE_PLAYER_ACTIVE)
					play_application_ingame_speech(0x6d, 0);
				relay_hand_over(team);
			}
		}
		else
		{
			int player_index = CAR_PLAYER_ID(relay_data.current_car[team]);

			if (player_index >= 0 && player_index < maximum_local_players)
				set_application_drafting_effect_enabled(player_index, 0);
		}
		relay_data.cars_touching[team] = 0;
	}
}

// FUNCTION: 0x4f47b0
void relay_partner_start(ENTITY *sender, ENTITY *target)
{
	CAR_MODEL *model;
	int team;
	int control_type;
	ENTITY *next_car;
	int lap;
	float total_interpolant;

	team = relay_get_current_car_team(sender);
	total_interpolant = ((CAR_ENTITY *)sender->data)->total_interpolant;
	if (relay_data.last_total_interpolant[team] + 0.5f > total_interpolant)
		return;
	relay_data.next_car[team] = relay_setup_next_car(sender);
	if (relay_data.next_car[team])
	{
		next_car = relay_data.next_car[team];
		model = (CAR_MODEL *)((CAR_ENTITY *)next_car->data)->car_model;
		model->boost_power = -0.5f;
		relay_data.next_car_on_track[team] = 1;
		relay_data.time_remaining[team] = relay_data.handover_time_limit;
		control_type = ((CAR_ENTITY *)sender->data)->control_type;
		if (control_type == CONTROL_TYPE_PLAYER_ACTIVE)
		{
			lap = ((CAR_ENTITY *)sender->data)->number_of_laps;
			if (lap != 3)
			{
				set_current_hud_layout(CAR_PLAYER_ID(sender));
				hud_show_message(get_text(0x318));
				play_application_ingame_speech(0x6c, 0);
			}
		}
	}
	relay_data.last_total_interpolant[team] = total_interpolant;
}

// FUNCTION: 0x4f48b0
void relay_cars_touch(ENTITY *sender, ENTITY *target, float force)
{
	int team;

	for (team = 0; team < NUMBER_OF_TEAMS; team++)
		if (sender == relay_data.current_car[team] && target == relay_data.next_car[team] && relay_data.next_car_on_track[team])
		{
			relay_data.cars_touching[team] = 1;
			return;
		}
}

// FUNCTION: 0x4f48f0
void relay_per_lap(ENTITY *sender)
{
	int car_finished = ((CAR_ENTITY *)sender->data)->finished_flag;
	int loop;

	if (car_finished)
		return;
	gameplay_update_best_lap(sender);
	car_finished = gameplay_lap(sender, relay_data.number_of_laps);
	((CAR_ENTITY *)sender->data)->finished_flag = car_finished;
	if (car_finished == 1)
	{
		int player_index;

		give_car_to_player(sender);
		relay_get_current_car_team(sender);
		player_index = CAR_PLAYER_ID(sender);
		if (player_index >= 0 && player_index < maximum_local_players)
			relay_data.player_finished[player_index] = 1;
		if (!relay_data.winner)
			relay_data.winner = sender;
	}
	if (relay_data.number_of_players > 1)
	{
		for (loop = 0; loop < NUMBER_OF_TEAMS; loop++)
		{
			car_finished = ((CAR_ENTITY *)relay_data.current_car[loop]->data)->finished_flag;
			if (car_finished == -1 || car_finished == 0)
				return;
		}
	}
	else
	{
		for (loop = 0; loop < NUMBER_OF_TEAMS; loop++)
		{
			int control_type = ((CAR_ENTITY *)relay_data.current_car[loop]->data)->control_type;

			car_finished = ((CAR_ENTITY *)relay_data.current_car[loop]->data)->finished_flag;
			if (control_type == CONTROL_TYPE_PLAYER_ACTIVE && (car_finished == -1 || car_finished == 0))
				return;
		}
	}
	if (relay_data.winner)
		notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
}

// FUNCTION: 0x4f4a20
void relay_end_race(void)
{
	set_application_drafting_effect_enabled(0, 0);
	set_application_drafting_effect_enabled(1, 0);
	relay_generate_results();
	deinitialise_relay_gameplay();
}

// FUNCTION: 0x4f4a50
void relay_deactivate_waiting_cars(void)
{
	ENTITY *session = get_session_entity();
	ENTITY *car_en;

	for (car_en = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR); car_en;
		car_en = fn_get_entity_child_succ[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR))
	{
		int control_type = ((CAR_ENTITY *)car_en->data)->control_type;

		if (control_type == CONTROL_TYPE_PLAYER_INACTIVE || control_type == CONTROL_TYPE_AI_INACTIVE)
			gameplay_deactivate_car(car_en, 0.0f);
	}
}

// FUNCTION: 0x4f4ac0
ENTITY *relay_setup_next_car(ENTITY *car_en)
{
	int car_control_type;
	float offset;
	float total_interpolant;
	float interpolant;
	ENTITY *session;
	int team_index;
	int control_type;
	ENTITY *next_car;
	int team;
	int car_team_index;
	int lap;

	control_type = ((CAR_ENTITY *)car_en->data)->control_type;
	if (control_type == CONTROL_TYPE_PLAYER_ACTIVE)
		control_type = CONTROL_TYPE_PLAYER_INACTIVE;
	else if (control_type == CONTROL_TYPE_AI_ACTIVE)
		control_type = CONTROL_TYPE_AI_INACTIVE;
	else
	{
#line 685 "\fr3\source\entity\gameplay\gamemode\relay.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("car control type is not correct");
	}
	team_index = ((CAR_ENTITY *)car_en->data)->team_index;
	session = get_session_entity();
	for (next_car = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR);
		next_car; next_car = fn_get_entity_child_succ[next_car->type][LIST_TYPE_SESSION_CAR](next_car, LIST_TYPE_SESSION_CAR))
	{
		car_control_type = ((CAR_ENTITY *)next_car->data)->control_type;
		car_team_index = ((CAR_ENTITY *)next_car->data)->team_index;
		if (control_type == car_control_type && team_index == car_team_index)
		{
			lap = ((CAR_ENTITY *)car_en->data)->number_of_laps;
			((CAR_ENTITY *)next_car->data)->number_of_laps = lap + 1;
			total_interpolant = lap + 0.01f;
			interpolant = normalise_interpolant(total_interpolant);
			team = relay_get_current_car_team(car_en);
			offset = relay_get_handover_offset(car_en);
			relay_rolling_reset(car_en, next_car, total_interpolant, interpolant, offset, 0.0f);
			gameplay_activate_car(next_car, 1, 0.5f);
			relay_data.next_car[team] = next_car;
			((CAR_ENTITY *)next_car->data)->finished_flag = -2;
			return next_car;
		}
	}
	return next_car;
}

// FUNCTION: 0x4f4c20
void relay_rolling_reset(ENTITY *target, ENTITY *car_en, float total_interpolant, float interpolant, float offset, float speed)
{
	VECTOR motion_vector;
	VECTOR position;
	int vertex;
	VECTOR direction;
	VECTOR tangent;
	float next_interpolant;
	VECTOR next_position;
	float distance;
	float car_offset;
	float next_speed;
	float look_ahead;
	float new_speed;
	CAR_MODEL *model;
	float this_speed;
	float curvature;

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
	start_car_model_super_start(model, 4);
	set_rigid_body_unread_flag(model->cube, 0);
}

// FUNCTION: 0x4f4e30
void relay_hand_over(int team)
{
	float best_lap_time;
	int replay_data;
	ENTITY *session;
	ENTITY *driver;
	CAR_MODEL *model;
	int control_type;
	float lap_time;
	int player_index;
	float last_lap_time;
	int player;
	ENTITY *director;

	player_index = gameplay_get_car_player_id(relay_data.current_car[team]);
	control_type = ((CAR_ENTITY *)relay_data.current_car[team]->data)->control_type;
	model = (CAR_MODEL *)((CAR_ENTITY *)relay_data.current_car[team]->data)->car_model;
	player = *(signed char *)model->cube;
	relay_data.handover_time[team] = HANDOVER_TIME;
	replay_data = get_replay_player_data_b4(player);
	gameplay_deactivate_car(relay_data.current_car[team], 0.25f);
	((CAR_ENTITY *)relay_data.current_car[team]->data)->control_type = CONTROL_TYPE_NONE;
	CAR_PLAYER_ID(relay_data.current_car[team]) = -1;
	model = (CAR_MODEL *)((CAR_ENTITY *)relay_data.next_car[team]->data)->car_model;
	if (control_type == CONTROL_TYPE_PLAYER_ACTIVE)
	{
		((CAR_ENTITY *)relay_data.next_car[team]->data)->behaviour_type = 0;
		set_car_model_performance_tuning_value(model, 2, 1.0f);
		driver = fn_get_entity_parent[relay_data.next_car[team]->type][LIST_TYPE_CAR](relay_data.next_car[team], LIST_TYPE_CAR);
		((DRIVER_ENTITY *)driver->data)->player_index = player_index;
		session = get_session_entity();
		((SESSION_ENTITY *)session->data)->player_cars[player_index] = relay_data.next_car[team];
		director = get_director_entity(session, player_index);
		set_director_subject(director, relay_data.next_car[team]);
		if (relay_data.time_remaining[team] > 0.0f)
			change_to_subject_transition_camera(director);
		lap_time = ((CAR_ENTITY *)relay_data.current_car[team]->data)->lap_time;
		((CAR_ENTITY *)relay_data.next_car[team]->data)->lap_time = lap_time;
		best_lap_time = ((CAR_ENTITY *)relay_data.current_car[team]->data)->best_lap_time;
		((CAR_ENTITY *)relay_data.next_car[team]->data)->best_lap_time = best_lap_time;
		last_lap_time = ((CAR_ENTITY *)relay_data.current_car[team]->data)->last_lap_time;
		((CAR_ENTITY *)relay_data.next_car[team]->data)->last_lap_time = last_lap_time;
		relay_data.last_total_interpolant[team] = ((CAR_ENTITY *)relay_data.current_car[team]->data)->total_interpolant;
		set_replay_player_data_b4(*(signed char *)model->cube, replay_data);
	}
	((CAR_ENTITY *)relay_data.next_car[team]->data)->finished_flag = 0;
	((CAR_ENTITY *)relay_data.next_car[team]->data)->control_type = control_type;
	assign_object_fader(relay_data.next_car[team], 2, 2.0f, 1.0f, 0.5f, 1.0f, NULL, NULL);
	set_rigid_body_unread_flag(model->cube, 1);
	model->boost_power = 0.0f;
	clear_car_model_inputs(model);
	relay_data.next_car_on_track[team] = 0;
	relay_data.time_remaining[team] = 0.0f;
	relay_data.current_car[team] = relay_data.next_car[team];
	relay_data.next_car[team] = NULL;
}

// FUNCTION: 0x4f50d0
int relay_get_current_car_team(ENTITY *car_en)
{
	int team;

	for (team = 0; team < NUMBER_OF_TEAMS; team++)
		if (car_en == relay_data.current_car[team])
			return team;
	return -1;
}

// FUNCTION: 0x4f5110
int relay_get_next_car_team(ENTITY *car_en)
{
	int team;

	for (team = 0; team < NUMBER_OF_TEAMS; team++)
		if (car_en == relay_data.next_car[team])
			return team;
	return -1;
}

/* the partner a car hands over to */
// FUNCTION: 0x4f5150
ENTITY *relay_get_next_car(ENTITY *car_en)
{
	ENTITY *next_car = NULL;
	int team = relay_get_current_car_team(car_en);

	if (team >= 0)
		next_car = relay_data.next_car[team];
	return next_car;
}

// FUNCTION: 0x4f5170
int relay_is_next_car(ENTITY *car_en)
{
	return relay_get_next_car_team(car_en) >= 0;
}

/* the car a partner takes over from */
// FUNCTION: 0x4f5180
ENTITY *relay_get_current_car(ENTITY *car_en)
{
	ENTITY *current_car = NULL;
	int team = relay_get_next_car_team(car_en);

	if (team >= 0)
		current_car = relay_data.current_car[team];
	return current_car;
}

/* the side of the track a car's team hands over on */
// FUNCTION: 0x4f51a0
float relay_get_handover_offset(ENTITY *car_en)
{
	float offset;
	int index;
	int team_index;

	team_index = ((CAR_ENTITY *)car_en->data)->team_index;
	offset = 0.0f;
	index = team_index % 2;
	if (index == 0)
		offset = -2.0f;
	else if (index == 1)
		offset = 2.0f;
	else
	{
#line 1221 "\fr3\source\entity\gameplay\gamemode\relay.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Invalid index %d", index);
	}
	return offset;
}

// FUNCTION: 0x4f5220
void relay_generate_results(void)
{
	int team;

	gameplay_set_results(relay_data.winner, relay_data.number_of_players);
	for (team = 0; team < NUMBER_OF_TEAMS; team++)
	{
		ENTITY *car_en = relay_data.current_car[team];
		int player_index = gameplay_get_car_player_id(car_en);

		if (player_index >= 0 && player_index < maximum_local_players)
		{
			float best_lap_time = ((CAR_ENTITY *)car_en->data)->best_lap_time;
			int position = ((CAR_ENTITY *)car_en->data)->position;

			gameplay_set_player_results(player_index, relay_data.player_finished[player_index], position, best_lap_time);
		}
	}
}

// FUNCTION: 0x4f5290
void relay_overlay(ENTITY *car_en, int player)
{
	int team = relay_get_current_car_team(car_en);
	int position;
	float lap_time;
	float last_lap_time;
	float best_lap_time;
	int lap = ((CAR_ENTITY *)car_en->data)->number_of_laps;

	hud_draw_lap(0x306, lap, relay_data.number_of_laps);
	if (team != -1 && relay_data.next_car_on_track[team])
		hud_draw_drafting_power(relay_data.handover_time[team], HANDOVER_TIME);
	position = ((CAR_ENTITY *)car_en->data)->position;
	position = CLAMP(position, 1, NUMBER_OF_TEAMS);
	hud_draw_position(0x30a, position, NUMBER_OF_TEAMS, 0);
	lap_time = ((CAR_ENTITY *)car_en->data)->lap_time;
	last_lap_time = ((CAR_ENTITY *)car_en->data)->last_lap_time;
	best_lap_time = ((CAR_ENTITY *)car_en->data)->best_lap_time;
	hud_draw_lap_times(lap_time, last_lap_time, best_lap_time);
	if (relay_data.number_of_players > 1 && relay_data.player_finished[player])
		hud_draw_player_finished(player, position);
	if (relay_data.time_remaining[team] > 0.0f)
	{
		wchar_t time[OVERLAY_TEXT_LENGTH];
		wchar_t text[OVERLAY_TEXT_LENGTH];

		get_formatted_time_from_float_seconds(relay_data.time_remaining[team], time);
		safe_wcscpy(text, OVERLAY_TEXT_LENGTH, get_text(0x319));
		safe_wcscat(text, OVERLAY_TEXT_LENGTH, L" ");
		safe_wcscat(text, OVERLAY_TEXT_LENGTH, time);
		hud_draw_position_text(text);
	}
}
