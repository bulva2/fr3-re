/* \fr3\source\entity\gameplay\gamemode\overtake.c: the overtake challenge. The player passes one car after another against the
   clock; a car that has been passed is put back at the front of the queue until enough are out. Function names are ours.
   Original range 0x4f2db0-0x4f36c9. */

#include <stddef.h>
#include <string.h>
#include <as_spch.h>
#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <gameflow.h>
#include <safestr.h>
#include <snd_init.h>
#include <soundeff.h>
#include <translat.h>
#include <gp_misc.h>

#define MAXIMUM_CARS 10
#define MAXIMUM_TIME 180.0f
#define COMBO_TIME 2.0f
#define COMBO_BONUS_TIME 5.0f
#define TEXT_SIZE 64

#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

/* The track being raced on; known members only. */
typedef struct
{
	char unknown_0[0x4c];
	float track_unit;
} TRACK_LENGTH_DATA;

typedef struct
{
	int won;
	int number_of_cars_overtaken;
	int number_of_cars_to_overtake;
	int number_of_players;
	int number_of_cars_in_combo;
	int number_of_cars_fading;		/* passed, but not back in front yet */
	int number_of_cars;
	float time_remaining;
	float combo_time;
	float start_spacing;
	float inrace_spacing;
	ENTITY *winner;
	ENTITY *player_one;
	ENTITY *cars[MAXIMUM_CARS];		/* by race position */
} OVERTAKE_DATA;

extern TRACK_LENGTH_DATA *do_not_use_externd_ai_track;

extern int get_gameflow_number_of_players(void);
extern int get_gameflow_number_of_cars(void);
extern void set_gameflow_race_results_race_completed_flag(int player, int won);
extern void set_gameflow_race_results_number_required(int number_of_cars);
extern void set_gameflow_race_results_number_achieved(int number_of_cars_overtaken);
extern void set_gameflow_race_results_time_remaining(float time);
extern int get_game_skill_level(void);
extern void network_car_fade_in_finished(ENTITY *car);
extern float get_car_offset_from_centre_line(ENTITY *car);
extern void set_rigid_body_unread_flag(void *model, int enabled);
extern float normalise_interpolant(float interpolant);		/* normalise_interpolant */
extern void *assign_object_fader(ENTITY *en, int type, float fader_duration, float fader_cycles, float fader_min, float fader_max,
	void (*function)(ENTITY *en), void *user_variable);
extern float get_overtake_time_limits_tuning_value(char *name, int car_group, int index);
extern float get_overtake_start_spacing_tuning_value(char *name, int car_group, int index);
extern float get_overtake_inrace_spacing_tuning_value(char *name, int car_group, int index);
extern float get_overtake_opponents_limits_tuning_value(char *name, int car_group, int index);
extern void set_hud_gameplay_function_ptr(void (*function)(ENTITY *car, int unused));
extern void hud_draw_position(int text, int position, int count, int a);
extern void hud_draw_time_remaining(int text, float time, int a);
extern void hud_draw_combo(int number_of_cars);
extern void hud_show_bonus(wchar_t *text, void (*function)(void));
extern void hud_show_overtake_bonus_time(void);
extern void hud_show_message(wchar_t *text);
extern void set_gameplay_per_frame_function_ptr(void (*function)(void));
extern void set_gameplay_per_car_collision_function_ptr(void (*function)(ENTITY *sender, ENTITY *target));
extern void set_gameplay_end_race_function_ptr(void (*function)(void));
extern void set_all_gameplay_function_ptrs_to_null(void);

void overtake_per_frame(void);
void overtake_car_collision(ENTITY *sender, ENTITY *target);
void overtake_end_race(void);
void overtake_cars_passed(void);
void overtake_reposition_car(ENTITY *car);
void overtake_generate_results(void);
void overtake_overlay(ENTITY *car_en, int unused);

OVERTAKE_DATA overtake_data;

// FUNCTION: 0x4f2db0
void initialise_overtake_gameplay(void)
{
	ENTITY *session;
	ENTITY *car;
	char *track_name;
	int car_group;
	int difficulty;
	float distance;
	float track_unit;
	int loop;

	memset(&overtake_data, 0, sizeof(overtake_data));
	session = get_session_entity();
	track_name = get_gameflow_track_name();
	car = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR);
	car_group = ((CAR_ENTITY *)car->data)->car_data->car_group_type;
	difficulty = ((SESSION_ENTITY *)session->data)->difficulty_level;
	overtake_data.time_remaining = get_overtake_time_limits_tuning_value(track_name, car_group, difficulty);
	overtake_data.start_spacing = get_overtake_start_spacing_tuning_value(track_name, car_group, difficulty);
	overtake_data.inrace_spacing = get_overtake_inrace_spacing_tuning_value(track_name, car_group, difficulty);
	overtake_data.number_of_cars_to_overtake = get_overtake_opponents_limits_tuning_value(track_name, car_group, difficulty);
	overtake_data.number_of_players = get_gameflow_number_of_players();
	overtake_data.number_of_cars = get_gameflow_number_of_cars();
	distance = 0.0f;
	overtake_data.player_one = gameplay_get_player(0);
	gameplay_park_all_ai_cars();
	track_unit = do_not_use_externd_ai_track->track_unit;
	car = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR);
	loop = 0;
	while (car)
	{
		int control_type = ((CAR_ENTITY *)car->data)->control_type;

		if (control_type == 2)
		{
			ENTITY *driver;
			int id;

			((CAR_ENTITY *)car->data)->car_model->boost = -0.5f;
			driver = fn_get_entity_parent[car->type][LIST_TYPE_CAR](car, LIST_TYPE_CAR);
			id = ((DRIVER_ENTITY *)driver->data)->participant_index;
			distance += overtake_data.start_spacing * track_unit * (loop + 1);
			gameplay_setup_next_car(overtake_data.player_one, id, distance, 0);
		}
		overtake_data.cars[loop++] = car;
		car = fn_get_entity_child_succ[car->type][LIST_TYPE_SESSION_CAR](car, LIST_TYPE_SESSION_CAR);
	}
	set_gameplay_per_frame_function_ptr(overtake_per_frame);
	set_gameplay_per_car_collision_function_ptr(overtake_car_collision);
	set_gameplay_end_race_function_ptr(overtake_end_race);
	set_hud_gameplay_function_ptr(overtake_overlay);
}

// FUNCTION: 0x4f2f70
void deinitialise_overtake_gameplay(void)
{
	set_all_gameplay_function_ptrs_to_null();
}

// FUNCTION: 0x4f2f80
void overtake_per_frame(void)
{
	ENTITY *car;

	if (overtake_data.combo_time > 0.0f)
	{
		float delta = game_delta_time;

		overtake_data.combo_time -= delta;
		overtake_data.combo_time = CLAMP(overtake_data.combo_time, 0.0f, COMBO_TIME);
	}
	car = fn_get_entity_first_child[get_session_entity()->type][LIST_TYPE_SESSION_CAR](get_session_entity(), LIST_TYPE_SESSION_CAR);
	while (car)
	{
		overtake_data.cars[((CAR_ENTITY *)car->data)->position - 1] = car;
		car = fn_get_entity_child_succ[car->type][LIST_TYPE_SESSION_CAR](car, LIST_TYPE_SESSION_CAR);
	}
	if (((CAR_ENTITY *)overtake_data.player_one->data)->position <= overtake_data.number_of_cars - 1 - overtake_data.number_of_cars_fading)
	{
		overtake_cars_passed();
		if (overtake_data.number_of_cars_overtaken == overtake_data.number_of_cars_to_overtake)
		{
			overtake_data.winner = overtake_data.player_one;
			overtake_data.won = 1;
			notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
		}
	}
	{
		float delta = game_delta_time;

		overtake_data.time_remaining -= delta;
		overtake_data.time_remaining = CLAMP(overtake_data.time_remaining, 0.0f, MAXIMUM_TIME);
	}
	if (overtake_data.time_remaining == 0.0f)
	{
		overtake_data.won = 1;
		notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
	}
}

// FUNCTION: 0x4f3130
void overtake_car_collision(ENTITY *sender, ENTITY *target)
{
	wchar_t text[TEXT_SIZE];
	float penalty;
	int difficulty;

	overtake_data.number_of_cars_in_combo = 0;
	if (overtake_data.combo_time > 0.0f)
		return;
	difficulty = get_game_skill_level();
	penalty = 0.0f;
	if (difficulty == 1)
	{
		penalty = 1.0f;
		safe_swprintf(text, TEXT_SIZE, L"%s -%d ", get_text(0x31b), 1);
		safe_wcscat(text, TEXT_SIZE, get_text(0x30e));
	}
	else if (difficulty == 2)
	{
		penalty = 3.0f;
		safe_swprintf(text, TEXT_SIZE, L"%s -%d ", get_text(0x31b), 3);
		safe_wcscat(text, TEXT_SIZE, get_text(0x30f));
	}
	else if (difficulty == 3)
	{
		penalty = 5.0f;
		safe_swprintf(text, TEXT_SIZE, L"%s -%d ", get_text(0x31b), 5);
		safe_wcscat(text, TEXT_SIZE, get_text(0x30f));
	}
	else
	{
#line 410 "\fr3\source\entity\gameplay\gamemode\overtake.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Difficulty level type invalid");
	}
	overtake_data.time_remaining -= penalty;
	hud_show_message(text);
	overtake_data.combo_time = COMBO_TIME;
	play_application_ingame_2d_sound_effect(10);
}

// FUNCTION: 0x4f32b0
void overtake_end_race(void)
{
	overtake_generate_results();
	deinitialise_overtake_gameplay();
}

// FUNCTION: 0x4f32c0
void overtake_cars_passed(void)
{
	int position = ((CAR_ENTITY *)overtake_data.player_one->data)->position;

	while (position < overtake_data.number_of_cars - overtake_data.number_of_cars_fading)
	{
		ENTITY *car = overtake_data.cars[position];

		set_rigid_body_unread_flag(*(void **)((CAR_ENTITY *)car->data)->car_model, 0);
		if (overtake_data.number_of_cars_to_overtake - overtake_data.number_of_cars >= overtake_data.number_of_cars_overtaken)
			assign_object_fader(car, 4, 1.0f, 1.0f, 0.0f, 1.0f, overtake_reposition_car, car);
		else
		{
			((CAR_ENTITY *)car->data)->finished_flag = -2;
			assign_object_fader(car, 4, 1.0f, 1.0f, 0.0f, 1.0f, gameplay_park_car, car);
		}
		overtake_data.number_of_cars_fading++;
		overtake_data.number_of_cars_overtaken++;
		if (overtake_data.combo_time == 0.0f)
		{
			overtake_data.number_of_cars_in_combo++;
			if (overtake_data.number_of_cars_in_combo == 4)
			{
				hud_show_bonus(get_text(0x31c), hud_show_overtake_bonus_time);
				overtake_data.time_remaining += COMBO_BONUS_TIME;
				play_application_ingame_speech(0x41, 0);
			}
			else if (overtake_data.number_of_cars_in_combo == 8)
			{
				hud_show_bonus(get_text(0x31d), hud_show_overtake_bonus_time);
				overtake_data.time_remaining += COMBO_BONUS_TIME;
				play_application_ingame_speech(0x43, 0);
			}
			else if (overtake_data.number_of_cars_in_combo == 12)
			{
				hud_show_bonus(get_text(0x31e), hud_show_overtake_bonus_time);
				overtake_data.time_remaining += COMBO_BONUS_TIME;
				play_application_ingame_speech(0x45, 0);
			}
			else if (overtake_data.number_of_cars_in_combo == 16)
			{
				hud_show_bonus(get_text(0x31f), hud_show_overtake_bonus_time);
				overtake_data.time_remaining += COMBO_BONUS_TIME;
				play_application_ingame_speech(0x47, 0);
			}
			else if (overtake_data.number_of_cars_in_combo == 20)
			{
				hud_show_bonus(get_text(0x320), hud_show_overtake_bonus_time);
				overtake_data.time_remaining += COMBO_BONUS_TIME;
				play_application_ingame_speech(0x4a, 0);
			}
			else if (overtake_data.number_of_cars_in_combo == 24)
			{
				hud_show_bonus(get_text(0x586), hud_show_overtake_bonus_time);
				overtake_data.time_remaining += COMBO_BONUS_TIME;
				play_application_ingame_speech(0x4b, 0);
			}
		}
	}
	play_application_ingame_2d_sound_effect(11);
}

// FUNCTION: 0x4f3520
void overtake_reposition_car(ENTITY *car)
{
	ENTITY *leader = overtake_data.cars[0];
	float spacing = do_not_use_externd_ai_track->track_unit * overtake_data.inrace_spacing;
	float interpolant = ((CAR_ENTITY *)leader->data)->interpolant;
	float total_interpolant;
	float offset;
	int laps;
	float speed;
	void *model;

	interpolant += spacing;
	laps = interpolant;
	if (laps > 0)
		interpolant -= laps;
	interpolant = normalise_interpolant(interpolant);
	total_interpolant = ((CAR_ENTITY *)leader->data)->total_interpolant;
	total_interpolant += spacing;
	if (spacing >= -0.01 && spacing <= 0.01f)
	{
		if (get_car_offset_from_centre_line(leader) < 0.0f)
			offset = 2.0f;
		else
			offset = -2.0f;
	}
	else
		offset = 0.0f;
	speed = ((CAR_ENTITY *)leader->data)->speed;
	gameplay_rolling_reset(leader, car, total_interpolant, interpolant, offset, speed);
	assign_object_fader(car, 2, 1.0f, 1.0f, 0.0f, 1.0f, network_car_fade_in_finished, car);
	model = *(void **)((CAR_ENTITY *)car->data)->car_model;
	set_rigid_body_unread_flag(model, 1);
	overtake_data.number_of_cars_fading--;
}

// FUNCTION: 0x4f3650
void overtake_generate_results(void)
{
	gameplay_set_results(overtake_data.winner, overtake_data.number_of_players);
	set_gameflow_race_results_race_completed_flag(0, overtake_data.won);
	set_gameflow_race_results_number_required(overtake_data.number_of_cars_to_overtake);
	set_gameflow_race_results_number_achieved(overtake_data.number_of_cars_overtaken);
	set_gameflow_race_results_time_remaining(overtake_data.time_remaining);
}

// FUNCTION: 0x4f3690
void overtake_overlay(ENTITY *car_en, int unused)
{
	hud_draw_position(0x2ff, overtake_data.number_of_cars_overtaken, overtake_data.number_of_cars_to_overtake, 0);
	hud_draw_combo(overtake_data.number_of_cars_in_combo);
	hud_draw_time_remaining(0x32e, overtake_data.time_remaining, 1);
}
