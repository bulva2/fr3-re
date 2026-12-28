/* \fr3\source\entity\gameplay\gamemode\drafting.c: the drafting challenge. The player stays in the slipstream of one car after
   another against the clock; each car drafted long enough drops out and adds time. gameplay_setup_next_car is FR2's name, the
   others ours. Original range 0x4f1a10-0x4f230c. */

#include <stddef.h>
#include <math.h>
#include <string.h>
#include <as_spch.h>
#include <colour.h>
#include <debug.h>
#include <drafting.h>
#include <entity.h>
#include <ent_data.h>
#include <fpu.h>
#include <gameflow.h>
#include <safestr.h>
#include <soundeff.h>
#include <snd_init.h>
#include <translat.h>
#include <gp_misc.h>

#define DRAFTING_TIME 4.0f
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

/* The track being raced on; known members only. */
typedef struct
{
	char unknown_0[0x48];
	float length;
} TRACK_LENGTH_DATA;

typedef struct
{
	int won;
	int ready;
	int number_of_players;
	int number_of_ai_cars;
	int number_of_cars_drafted;
	int number_of_cars;
	int next_car;
	float bonus_time;
	float time_remaining;
	float position_time;
	float track_length;
	float time_since_last_car;
	float drafting_time;
	float collision_time;
	float delay;
	wchar_t position_text[32];
	ENTITY *winner;
	ENTITY *target;
	ENTITY *player_one;
} DRAFTING_DATA;

extern TRACK_LENGTH_DATA *do_not_use_externd_ai_track;

extern int get_gameflow_number_of_players(void);
extern int get_gameflow_number_of_cars(void);
extern void set_gameflow_race_results_race_completed_flag(int player, int won);
extern void set_gameflow_race_results_number_required(int number_of_cars);
extern void set_gameflow_race_results_number_achieved(int number_of_cars_drafted);
extern void set_gameflow_race_results_time_remaining(float time);
extern int get_game_skill_level(void);
extern int get_replay_mode(void);
extern float get_drafting_time_limits_tuning_value(char *name, int car_group, int index);
extern void set_hud_gameplay_function_ptr(void (*function)(ENTITY *car, int unused));
extern void hud_draw_cars_left(int text, int number);
extern void hud_draw_position_text(wchar_t *text);
extern void hud_draw_drafting_power(float value, float maximum);
extern void hud_draw_time_remaining(int text, float time, int a);
extern void hud_draw_target_car(int a);
extern void hud_show_message(wchar_t *text);
extern void hud_show_two_messages(wchar_t *text, wchar_t *buffer);
extern void set_gameplay_per_frame_function_ptr(void (*function)(void));
extern void set_gameplay_per_car_collision_function_ptr(void (*function)(ENTITY *sender, ENTITY *target));
extern void set_gameplay_per_obstacle_collision_function_ptr(void (*function)(ENTITY *sender, ENTITY *target, float force));
extern void set_gameplay_end_race_function_ptr(void (*function)(void));
extern void set_all_gameplay_function_ptrs_to_null(void);

void drafting_per_frame(void);
void drafting_car_collision(ENTITY *sender, ENTITY *target);
void drafting_draft_car(ENTITY *sender, ENTITY *target, float strength);
void drafting_end_race(void);
void drafting_car_drafted(void);
void update_player_drafting_effect(ENTITY *car);
void drafting_generate_results(void);
void drafting_overlay(ENTITY *car_en, int unused);

DRAFTING_DATA drafting_data;

// FUNCTION: 0x4f1a10
void initialise_drafting_gameplay(void)
{
	ENTITY *session;
	ENTITY *car;
	int difficulty;
	char *track_name;
	float track_length;
	float distance;

	memset(&drafting_data, 0, sizeof(drafting_data));
	session = get_session_entity();
	difficulty = get_game_skill_level();
	track_name = get_gameflow_track_name();
	car = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR);
	drafting_data.time_remaining = get_drafting_time_limits_tuning_value(track_name, ((CAR_ENTITY *)car->data)->car_data->car_group_type, difficulty);
	if (drafting_data.time_remaining <= 0.0f)
		drafting_data.time_remaining = 90.0f;
	drafting_data.track_length = do_not_use_externd_ai_track->length;
	drafting_data.number_of_players = get_gameflow_number_of_players();
	drafting_data.number_of_cars = get_gameflow_number_of_cars();
	drafting_data.number_of_ai_cars = drafting_data.number_of_cars - drafting_data.number_of_players;
	drafting_data.player_one = gameplay_get_player(0);
	track_length = do_not_use_externd_ai_track->length;
	distance = 150.0f / track_length;
	gameplay_park_all_ai_cars();
	drafting_data.next_car++;
	drafting_data.target = gameplay_setup_next_car(drafting_data.player_one, drafting_data.next_car, distance, 0);
	drafting_data.drafting_time = DRAFTING_TIME;
	switch (difficulty)
	{
		case 1:
			drafting_data.bonus_time = 35.0f;
			break;
		case 2:
			drafting_data.bonus_time = 30.0f;
			break;
		case 3:
			drafting_data.bonus_time = 25.0f;
			break;
		default:
#line 203 "\fr3\source\entity\gameplay\gamemode\drafting.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("Difficulty level not found");
			break;
	}
	set_gameplay_per_frame_function_ptr(drafting_per_frame);
	set_gameplay_per_car_collision_function_ptr(drafting_car_collision);
	set_gameplay_per_obstacle_collision_function_ptr(drafting_draft_car);
	set_gameplay_end_race_function_ptr(drafting_end_race);
	set_hud_gameplay_function_ptr(drafting_overlay);
}

// FUNCTION: 0x4f1bb0
void deinitialise_drafting_gameplay(void)
{
	set_all_gameplay_function_ptrs_to_null();
	set_application_drafting_effect_enabled(0, 0);
}

// FUNCTION: 0x4f1bd0
void drafting_per_frame(void)
{
	drafting_data.time_since_last_car += game_delta_time;
	drafting_data.delay -= game_delta_time;
	drafting_data.delay = CLAMP(drafting_data.delay, 0.0f, 1.0f);
	if (drafting_data.collision_time)
	{
		drafting_data.collision_time -= game_delta_time;
		drafting_data.collision_time = CLAMP(drafting_data.collision_time, 0.0f, 1.0f);
	}
	drafting_data.time_remaining -= game_delta_time;
	drafting_data.time_remaining = CLAMP(drafting_data.time_remaining, 0.0f, 100000.0f);
	if (drafting_data.time_remaining <= 0.0f)
	{
		hud_show_message(get_text(0x22a));
		drafting_data.time_remaining = 0.0f;
		drafting_data.won = 1;
		notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
	}
	update_player_drafting_effect(drafting_data.player_one);
}

// FUNCTION: 0x4f1d90
void drafting_car_collision(ENTITY *sender, ENTITY *target)
{
	if (!drafting_data.collision_time)
	{
		if ((sender == drafting_data.player_one && target == drafting_data.target)
			|| (target == drafting_data.player_one && sender == drafting_data.target))
		{
			drafting_data.collision_time = 1.0f;
			drafting_data.drafting_time += 1.0;
			drafting_data.drafting_time = CLAMP(drafting_data.drafting_time, 0.0f, DRAFTING_TIME);
			play_application_ingame_2d_sound_effect(10);
		}
	}
}

// FUNCTION: 0x4f1e40
void drafting_draft_car(ENTITY *sender, ENTITY *target, float strength)
{
	if (!drafting_data.won)
	{
		if (!drafting_data.delay)
		{
			if (sender == drafting_data.player_one && target == drafting_data.target)
			{
				if ((float)fabs(((CAR_ENTITY *)sender->data)->total_interpolant - ((CAR_ENTITY *)drafting_data.target->data)->total_interpolant) < 0.1f
					&& drafting_data.ready && strength >= 0.25f)
				{
					drafting_data.drafting_time -= game_delta_time;
					if (drafting_data.drafting_time <= 0.0f)
					{
						float distance;
						float track_length;

						gameplay_deactivate_car(target, 0.25f);
						track_length = do_not_use_externd_ai_track->length;
						distance = 150.0f / track_length;
						drafting_data.target = NULL;
						drafting_data.number_of_cars_drafted++;
						drafting_data.time_since_last_car = 0.0f;
						drafting_data.next_car++;
						drafting_data.target = gameplay_setup_next_car(drafting_data.player_one, drafting_data.next_car, distance, 1);
						drafting_car_drafted();
						if (drafting_data.number_of_cars_drafted > 0 && drafting_data.number_of_cars_drafted <= 4)
							play_application_ingame_speech(0x5d, 0);
						play_application_ingame_2d_sound_effect(11);
					}
				}
				drafting_data.ready = 1;
			}
		}
		else
			drafting_data.ready = 0;
	}
}

// FUNCTION: 0x4f1f90
void drafting_end_race(void)
{
	set_application_drafting_effect_enabled(0, 0);
	set_application_drafting_effect_enabled(1, 0);
	drafting_generate_results();
	deinitialise_drafting_gameplay();
}

// FUNCTION: 0x4f1fc0
void drafting_car_drafted(void)
{
	wchar_t buffer[32];
	int time = 0;

	if (!drafting_data.target)
	{
		drafting_data.delay = 1.0f;
		drafting_data.winner = drafting_data.player_one;
		drafting_data.won = 1;
		notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
	}
	else
	{
		float_to_int(drafting_data.bonus_time, &time);
		safe_swprintf(buffer, 32, L"+%d %s", time, get_text(0x30f));
		hud_show_two_messages(get_text(0x312), buffer);
		play_application_ingame_speech(0x5d, 0);
		drafting_data.time_remaining += drafting_data.bonus_time;
		drafting_data.drafting_time = DRAFTING_TIME;
		drafting_data.delay = 1.0f;
	}
}

// FUNCTION: 0x4f20a0
void update_player_drafting_effect(ENTITY *car)
{
	CAR_CONTROL *control;
	ENTITY *driver;
	int player;
	int active;
	float drafting;
	float strength;
	float speed;

	if (get_replay_mode() == 3 || ((CAR_ENTITY *)car->data)->control_type != 5)
		return;
	control = ((CAR_ENTITY *)car->data)->car_model;
	driver = fn_get_entity_parent[car->type][LIST_TYPE_CAR](car, LIST_TYPE_CAR);
	player = ((DRIVER_ENTITY *)driver->data)->player_index;
	active = 0;
	set_application_drafting_effect_enabled(player, 1);
	set_application_drafting_effect_colour(player, sys_col_white);
	drafting = control->slip_streaming_effect - 0.25f;
	strength = drafting / 0.75f;
	speed = control->speed / 20.0f;
	strength *= CLAMP(speed, 0.0f, 1.0f);
	if (strength > 0.0f)
	{
		strength = CLAMP(strength, 0.1f, 1.0f);
		set_application_drafting_effect_strength(player, strength);
		active = 1;
	}
	if (!active)
		set_application_drafting_effect_enabled(player, 0);
}

// FUNCTION: 0x4f2200
void drafting_generate_results(void)
{
	gameplay_set_results(drafting_data.winner, drafting_data.number_of_players);
	set_gameflow_race_results_race_completed_flag(0, drafting_data.won);
	set_gameflow_race_results_time_remaining(drafting_data.time_remaining);
	set_gameflow_race_results_number_achieved(drafting_data.number_of_cars_drafted);
	set_gameflow_race_results_number_required(drafting_data.number_of_cars - 1);
}

// FUNCTION: 0x4f2240
ENTITY *get_drafting_target(void)
{
	return drafting_data.target;
}

// FUNCTION: 0x4f2250
void drafting_overlay(ENTITY *car_en, int unused)
{
	hud_draw_cars_left(0x2fe, drafting_data.number_of_ai_cars - drafting_data.number_of_cars_drafted);
	hud_draw_target_car(((CAR_ENTITY *)drafting_data.target->data)->car_data->token_text_enum);
	if (drafting_data.player_one && drafting_data.target && drafting_data.position_time <= 0.0f)
	{
		gameplay_display_range(drafting_data.position_text, 32, drafting_data.player_one, drafting_data.target, drafting_data.track_length);
		drafting_data.position_time = 1.0f;
	}
	hud_draw_position_text(drafting_data.position_text);
	drafting_data.position_time -= game_delta_time;
	hud_draw_drafting_power(drafting_data.drafting_time, DRAFTING_TIME);
	hud_draw_time_remaining(0x32e, drafting_data.time_remaining, 1);
}
