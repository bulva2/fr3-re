/* \fr3\source\entity\gameplay\gamemode\timeatta.c (FR2's name): the time attack, a lap time to beat within a number of laps.
   Names from FR2 (its functions are static); get_timeattack_required_time is ours. Original range 0x4f6590-0x4f69b9. */

#include <stddef.h>
#include <string.h>
#include <entity.h>
#include <ent_data.h>
#include <gameflow.h>
#include <db_track.h>
#include <soundeff.h>
#include <snd_init.h>
#include <as_spch.h>
#include <translat.h>
#include <parser.h>
#include <gp_misc.h>
#include "../../../database/db_car.h"

typedef struct
{
	int won;
	int continue_until_end_flag;
	int number_of_laps;
	int number_of_players;
	float required_time;
	float lap_time_to_beat;
	float best_lap_time;
	ENTITY *winner;
	ENTITY *player_one;
} TIMEATTACK_DATA;

extern int get_gameflow_number_of_laps(void);
extern int get_gameflow_number_of_players(void);
extern int get_gameflow_ford_racing_type(void);
extern void set_gameflow_race_results_race_completed_flag(int player, int won);
extern void set_gameflow_race_results_players_best_lap_time(int player, float time);
extern void set_gameflow_race_results_time_on_the_line(float time);
extern void set_gameflow_race_results_winning_car_name_text_enum(int car);
extern int get_game_skill_level(void);
extern void insert_session_lap_times_into_highscores(ENTITY *session);
extern void set_hud_gameplay_function_ptr(void (*function)(ENTITY *car, int unused));
extern void get_formatted_time_from_float_seconds(float time, wchar_t *buffer);
extern void hud_draw_lap_times(float lap_time, float last_lap_time, float best_lap_time);
extern void hud_draw_time_remaining(int text, float time, int a);
extern void hud_draw_laps_left(int lap, int number_of_laps);
extern void hud_draw_target_time(float time);
extern void hud_show_two_messages(wchar_t *text, wchar_t *buffer);
extern void set_gameplay_per_lap_function_ptr(void (*function)(ENTITY *car));
extern void set_gameplay_end_race_function_ptr(void (*function)(void));
extern void set_all_gameplay_function_ptrs_to_null(void);

void timeattack_per_lap(ENTITY *sender);
void timeattack_end_race(void);
float get_timeattack_required_time(int car_group, char *track_name, int difficulty);
void timeattack_generate_results(void);
void timeattack_overlay(ENTITY *car_en, int unused);

TIMEATTACK_DATA timeattack_data;

// FUNCTION: 0x4f6590
void initialise_timeattack_gameplay(void)
{
	DATABASE_CAR *car_data;
	char *track_name;

	memset(&timeattack_data, 0, sizeof(timeattack_data));
	timeattack_data.number_of_laps = get_gameflow_number_of_laps();
	timeattack_data.number_of_players = get_gameflow_number_of_players();
	timeattack_data.player_one = gameplay_get_player(0);
	car_data = ((CAR_ENTITY *)timeattack_data.player_one->data)->car_data;
	track_name = get_gameflow_track_name();
	timeattack_data.required_time = get_timeattack_required_time(car_data->time_car_group_type, track_name, get_game_skill_level());
	timeattack_data.lap_time_to_beat = timeattack_data.required_time;
	if (get_gameflow_gameflow_type() == 2 && get_gameflow_ford_racing_type() == 3)
		timeattack_data.continue_until_end_flag = 1;
	set_gameplay_per_lap_function_ptr(timeattack_per_lap);
	set_gameplay_end_race_function_ptr(timeattack_end_race);
	set_hud_gameplay_function_ptr(timeattack_overlay);
}

// FUNCTION: 0x4f6640
void deinitialise_timeattack_gameplay(void)
{
	set_all_gameplay_function_ptrs_to_null();
}

// FUNCTION: 0x4f6650
void timeattack_per_lap(ENTITY *sender)
{
	int car_finished = gameplay_lap(sender, timeattack_data.number_of_laps);
	float previous_lap_time;
	int new_record;

	((CAR_ENTITY *)sender->data)->finished_flag = car_finished;
	previous_lap_time = ((CAR_ENTITY *)sender->data)->last_lap_time;
	gameplay_set_best_lap(&previous_lap_time, &timeattack_data.best_lap_time);
	new_record = 0;
	if (previous_lap_time < timeattack_data.required_time)
	{
		timeattack_data.winner = sender;
		if (timeattack_data.continue_until_end_flag)
		{
			wchar_t buffer[32];

			get_formatted_time_from_float_seconds(previous_lap_time, buffer);
			hud_show_two_messages(get_text(0x313), buffer);
			timeattack_data.required_time = previous_lap_time;
			new_record = 1;
		}
		else
		{
			timeattack_data.won = 1;
			notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
		}
	}
	else if (!car_finished)
		gameplay_display_time_difference(previous_lap_time, timeattack_data.required_time);
	if (!new_record && !timeattack_data.won)
	{
		int laps_left = timeattack_data.number_of_laps - ((CAR_ENTITY *)sender->data)->number_of_laps;

		if (laps_left == 0)
			play_application_ingame_speech(SPEECH_EVENT_TYPE_TIME_ATTACK_1_LAP_LEFT, 0);
		else if (laps_left == 1)
			play_application_ingame_speech(SPEECH_EVENT_TYPE_TIME_ATTACK_2_LAP_LEFT, 0);
		else if (laps_left == 2)
			play_application_ingame_speech(SPEECH_EVENT_TYPE_TIME_ATTACK_3_LAP_LEFT, 0);
		else if (laps_left == 3)
			play_application_ingame_speech(SPEECH_EVENT_TYPE_TIME_ATTACK_4_LAP_LEFT, 0);
		else if (laps_left == 4)
			play_application_ingame_speech(SPEECH_EVENT_TYPE_TIME_ATTACK_5_LAP_LEFT, 0);
		else if (laps_left == 5)
			play_application_ingame_speech(SPEECH_EVENT_TYPE_TIME_ATTACK_6_LAP_LEFT, 0);
		else if (laps_left == 6)
			play_application_ingame_speech(SPEECH_EVENT_TYPE_TIME_ATTACK_7_LAP_LEFT, 0);
		else if (laps_left == 7)
			play_application_ingame_speech(SPEECH_EVENT_TYPE_TIME_ATTACK_8_LAP_LEFT, 0);
	}
	play_application_ingame_2d_sound_effect(SOUND_EFFECT_2D_TYPE_UI_CLOCK);
	if (car_finished == 1)
	{
		timeattack_data.won = 1;
		notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
	}
}

// FUNCTION: 0x4f6800
void timeattack_end_race(void)
{
	if (timeattack_data.continue_until_end_flag && timeattack_data.best_lap_time < timeattack_data.required_time
		&& timeattack_data.best_lap_time > 0.1f)
	{
		timeattack_data.winner = timeattack_data.player_one;
		timeattack_data.won = 1;
	}
	timeattack_generate_results();
	deinitialise_timeattack_gameplay();
}

// FUNCTION: 0x4f6850
float get_timeattack_required_time(int car_group, char *track_name, int difficulty)
{
	DATABASE_TRACK *track_data = get_database_track_data(track_name);
	float best_lap_time = track_data->highscores[car_group].items[0].score * 0.001f;
	float required_time = get_target_lap_time(track_data, car_group, difficulty);

	if (get_gameflow_gameflow_type() == 2 && get_gameflow_ford_racing_type() == 3 && track_data->highscores[car_group].items[0].latest && best_lap_time > 0.0f
		&& best_lap_time < required_time)
		required_time = best_lap_time;
	return required_time;
}

// FUNCTION: 0x4f68e0
void timeattack_generate_results(void)
{
	DATABASE_CAR *car_data = ((CAR_ENTITY *)timeattack_data.player_one->data)->car_data;

	gameplay_set_results(timeattack_data.winner, timeattack_data.number_of_players);
	set_gameflow_race_results_race_completed_flag(0, timeattack_data.won);
	set_gameflow_race_results_time_on_the_line(timeattack_data.lap_time_to_beat);
	set_gameflow_race_results_players_best_lap_time(0, timeattack_data.best_lap_time);
	set_gameflow_race_results_winning_car_name_text_enum(car_data->car_group_type);
	((CAR_ENTITY *)timeattack_data.player_one->data)->best_lap_time = timeattack_data.best_lap_time;
	insert_session_lap_times_into_highscores(get_session_entity());
}

// FUNCTION: 0x4f6960
void timeattack_overlay(ENTITY *car_en, int unused)
{
	int lap;
	float lap_time;
	float last_lap_time;

	hud_draw_target_time(timeattack_data.required_time);
	lap = ((CAR_ENTITY *)car_en->data)->number_of_laps;
	hud_draw_laps_left(lap, timeattack_data.number_of_laps);
	lap_time = ((CAR_ENTITY *)car_en->data)->lap_time;
	hud_draw_time_remaining(0x311, lap_time, 0);
	last_lap_time = ((CAR_ENTITY *)car_en->data)->last_lap_time;
	hud_draw_lap_times(-1.0f, last_lap_time, timeattack_data.best_lap_time);
}
