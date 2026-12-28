/* \fr3\source\entity\gameplay\gamemode\drivskil.c (name ours, after the game type): the driving skills mode, a race against the
   clock through gates; every fifth gate in a row wins time. Names are ours. Original range 0x4f5bb0-0x4f658e. */

#include <stddef.h>
#include <math.h>
#include <string.h>
#include <as_spch.h>
#include <bonusicn.h>
#include <colour.h>
#include <entity.h>
#include <ent_data.h>
#include <gameflow.h>
#include <gametype.h>
#include <db_track.h>
#include <parser.h>
#include <soundeff.h>
#include <snd_init.h>
#include <translat.h>
#include <gp_misc.h>
#include "../../../database/db_car.h"

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

typedef struct
{
	int data_0;
	int won;
	int number_of_gates;
	int number_of_players;
	int number_in_a_row;
	int number_hit;
	int number_missed;
	int number_passed;
	int number_of_bonuses;
	float time_remaining;
	float target_time;
	int unknown_2c;
	float time_multiplier;
	float gate_multiplier;
	float fifth_gate_multiplier;
	int unknown_3c[16];
	ENTITY *winner;
	ENTITY *player_one;
} DRIVING_SKILLS_DATA;

extern RGB_COLOUR hud_col_green;

extern int get_gameflow_number_of_players(void);
extern int get_gameflow_number_of_gates(void);
extern void set_gameflow_race_results_race_completed_flag(int player, int won);
extern void set_gameflow_race_results_time_remaining(float time);
extern void set_gameflow_race_results_number_of_gates_hit(int number_hit);
extern void set_gameflow_race_results_number_of_gates_missed(int number_missed);
extern void set_gameflow_race_results_number_of_gates_passed(int number_passed);
extern void set_gameflow_race_results_number_of_bonuses(int number_of_bonuses);
extern int get_game_skill_level(void);
extern float get_car_offset_from_centre_line(ENTITY *car);
extern float get_driving_skills_tuning_value(char *name, int car_group, int index);
extern void draw_texture_graphic_virtual(float x1, float y1, float x2, float y2, void *graphic, RGB_COLOUR colour);
extern void set_hud_gameplay_function_ptr(void (*function)(ENTITY *car, int unused));
extern OVERLAY_GRAPHIC *get_hud_bonus_graphic(int type);
extern void hud_draw_position(int text, int position, int count, int a);
extern void hud_draw_time_remaining(int text, float time, int a);
extern void hud_show_bonus(wchar_t *text, void (*function)(void));
extern void hud_show_driving_skills_bonus_time(void);
extern void hud_show_message(wchar_t *text);
extern void set_gameplay_per_frame_function_ptr(void (*function)(void));
extern void set_gameplay_drafting_function_ptr(void (*function)(ENTITY *sender, ENTITY *target));
extern void set_gameplay_per_lap_function_ptr(void (*function)(ENTITY *car));
extern void set_gameplay_end_race_function_ptr(void (*function)(void));
extern void set_all_gameplay_function_ptrs_to_null(void);

void driving_skills_per_frame(void);
void driving_skills_pass_gate(ENTITY *sender, ENTITY *target);
void driving_skills_per_lap(ENTITY *sender);
void driving_skills_end_race(void);
float get_driving_skills_target_time(char *track_name, int car_group, int number_of_gates, int difficulty);
void add_driving_skills_bonus(void);
void driving_skills_generate_results(void);
void driving_skills_overlay(ENTITY *car_en, int unused);
void add_driving_skills_icon(float start_x, float end_x);
void update_driving_skills_icons(float time);
void draw_driving_skills_icons(void);

float driving_skills_icon_delay = 0.0f;

DRIVING_SKILLS_DATA driving_skills_data;
BONUS_ICON driving_skills_bonus_icons[NUMBER_OF_BONUS_ICONS];
BONUS_ICON_TYPE driving_skills_icon_data;

// FUNCTION: 0x4f5bb0
void initialise_driving_skills_gameplay(float unused1, float unused2)
{
	char *track_name;
	int car_group;
	int difficulty;
	int loop;

	memset(&driving_skills_data, 0, sizeof(driving_skills_data));
	driving_skills_data.number_of_players = get_gameflow_number_of_players();
	driving_skills_data.number_of_gates = get_gameflow_number_of_gates();
	driving_skills_data.player_one = gameplay_get_player(0);
	track_name = get_gameflow_track_name();
	car_group = ((CAR_ENTITY *)driving_skills_data.player_one->data)->car_data->time_car_group_type;
	difficulty = get_game_skill_level();
	driving_skills_data.time_multiplier = get_difficulty_multiplier(GAME_TYPE_DRIVING_SKILLS, difficulty, 1);
	driving_skills_data.gate_multiplier = get_difficulty_multiplier(GAME_TYPE_DRIVING_SKILLS, difficulty, 2);
	driving_skills_data.fifth_gate_multiplier = get_difficulty_multiplier(GAME_TYPE_DRIVING_SKILLS, difficulty, 3);
	driving_skills_data.target_time = get_driving_skills_target_time(track_name, car_group, driving_skills_data.number_of_gates, difficulty);
	driving_skills_data.time_remaining = driving_skills_data.target_time;
	set_gameplay_per_frame_function_ptr(driving_skills_per_frame);
	set_gameplay_drafting_function_ptr(driving_skills_pass_gate);
	set_gameplay_per_lap_function_ptr(driving_skills_per_lap);
	set_gameplay_end_race_function_ptr(driving_skills_end_race);
	set_hud_gameplay_function_ptr(driving_skills_overlay);
	driving_skills_icon_data.next_icon = 0;
	driving_skills_icon_data.colour.r = 255;
	driving_skills_icon_data.colour.g = 255;
	driving_skills_icon_data.colour.b = 255;
	driving_skills_icon_data.colour.a = 255;
	for (loop = 0; loop < NUMBER_OF_BONUS_ICONS; loop++)
	{
		driving_skills_bonus_icons[loop].active = 0;
		driving_skills_bonus_icons[loop].time = 0.0f;
		driving_skills_bonus_icons[loop].start_x = 0.0f;
		driving_skills_bonus_icons[loop].end_x = 0.0f;
	}
	driving_skills_icon_data.colour = hud_col_green;
	driving_skills_icon_delay = 0.0f;
}

// FUNCTION: 0x4f5d10
void deinitialise_driving_skills_gameplay(void)
{
	set_all_gameplay_function_ptrs_to_null();
}

// FUNCTION: 0x4f5d20
void driving_skills_per_frame(void)
{
	update_driving_skills_icons(game_delta_time);
	if (!((CAR_ENTITY *)driving_skills_data.player_one->data)->finished_flag)
	{
		driving_skills_data.time_remaining -= game_delta_time;
		driving_skills_data.time_remaining = MAX(0.0f, driving_skills_data.time_remaining);
	}
	if (driving_skills_data.time_remaining == 0.0f)
	{
		hud_show_message(get_text(0x22a));
		driving_skills_data.won = 1;
		notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
	}
}

// FUNCTION: 0x4f5dd0
void driving_skills_pass_gate(ENTITY *sender, ENTITY *target)
{
	int left_hit;
	int right_hit;
	float radius;
	ENTITY *left_cone;
	ENTITY *right_cone;
	float offset;
	float gate_offset;

	if (((CAR_ENTITY *)driving_skills_data.player_one->data)->finished_flag)
		return;
	left_cone = ((TRIGS_ENTITY *)target->data)->left_cone;
	right_cone = ((TRIGS_ENTITY *)target->data)->right_cone;
	left_hit = ((OBSTACLE_ENTITY *)left_cone->data)->collided;
	right_hit = ((OBSTACLE_ENTITY *)right_cone->data)->collided;
	offset = get_car_offset_from_centre_line(sender);
	gate_offset = ((TRIGS_ENTITY *)target->data)->offset;
	radius = ((TRIGS_ENTITY *)target->data)->radius;
	if (left_hit || right_hit)
	{
		driving_skills_data.number_hit++;
		driving_skills_data.number_in_a_row = 0;
		play_application_ingame_2d_sound_effect(10);
	}
	else if ((float)fabs(offset - gate_offset) < radius)
	{
		driving_skills_data.number_in_a_row++;
		driving_skills_data.number_passed++;
		add_driving_skills_bonus();
		play_application_ingame_2d_sound_effect(11);
	}
	else
	{
		driving_skills_data.number_missed++;
		driving_skills_data.number_in_a_row = 0;
		play_application_ingame_2d_sound_effect(10);
	}
}

// FUNCTION: 0x4f5ed0
void driving_skills_per_lap(ENTITY *sender)
{
	driving_skills_data.winner = driving_skills_data.player_one;
	driving_skills_data.won = 1;
	notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
}

// FUNCTION: 0x4f5f00
void driving_skills_end_race(void)
{
	driving_skills_generate_results();
	deinitialise_driving_skills_gameplay();
}

// FUNCTION: 0x4f5f10
float get_driving_skills_target_time(char *track_name, int car_group, int number_of_gates, int difficulty)
{
	float tuning;
	float time;
	float gate_time;
	float lap_time = get_target_lap_time(get_database_track_data(track_name), car_group, difficulty);
	float fifth_gate_time;

	tuning = get_driving_skills_tuning_value(track_name, car_group, difficulty);
	time = lap_time * driving_skills_data.time_multiplier;
	gate_time = number_of_gates * driving_skills_data.gate_multiplier;
	fifth_gate_time = number_of_gates / 5 * driving_skills_data.fifth_gate_multiplier;
	return (time - gate_time - fifth_gate_time) * tuning;
}

// FUNCTION: 0x4f5f80
void add_driving_skills_bonus(void)
{
	float time;

	switch (driving_skills_data.number_in_a_row)
	{
		case 5:
			hud_show_bonus(get_text(0x325), hud_show_driving_skills_bonus_time);
			time = 3.0f;
			driving_skills_data.number_of_bonuses++;
			play_application_ingame_speech(0x49, 0);
			break;
		case 10:
			hud_show_bonus(get_text(0x31c), hud_show_driving_skills_bonus_time);
			time = 3.0f;
			driving_skills_data.number_of_bonuses++;
			play_application_ingame_speech(0x41, 0);
			break;
		case 15:
			hud_show_bonus(get_text(0x326), hud_show_driving_skills_bonus_time);
			time = 3.0f;
			driving_skills_data.number_of_bonuses++;
			play_application_ingame_speech(0x42, 0);
			break;
		case 20:
			hud_show_bonus(get_text(0x31d), hud_show_driving_skills_bonus_time);
			time = 3.0f;
			driving_skills_data.number_of_bonuses++;
			play_application_ingame_speech(0x43, 0);
			break;
		case 25:
			hud_show_bonus(get_text(0x327), hud_show_driving_skills_bonus_time);
			time = 3.0f;
			driving_skills_data.number_of_bonuses++;
			play_application_ingame_speech(0x44, 0);
			break;
		case 30:
			hud_show_bonus(get_text(0x31e), hud_show_driving_skills_bonus_time);
			time = 3.0f;
			driving_skills_data.number_of_bonuses++;
			play_application_ingame_speech(0x45, 0);
			break;
		case 35:
			hud_show_bonus(get_text(0x328), hud_show_driving_skills_bonus_time);
			time = 3.0f;
			driving_skills_data.number_of_bonuses++;
			play_application_ingame_speech(0x46, 0);
			break;
		case 40:
			hud_show_bonus(get_text(0x31f), hud_show_driving_skills_bonus_time);
			time = 3.0f;
			driving_skills_data.number_of_bonuses++;
			play_application_ingame_speech(0x47, 0);
			break;
		case 45:
			hud_show_bonus(get_text(0x329), hud_show_driving_skills_bonus_time);
			time = 3.0f;
			driving_skills_data.number_of_bonuses++;
			play_application_ingame_speech(0x48, 0);
			break;
		case 50:
			hud_show_bonus(get_text(0x320), hud_show_driving_skills_bonus_time);
			time = 3.0f;
			driving_skills_data.number_of_bonuses++;
			play_application_ingame_speech(0x4a, 0);
			break;
		case 55:
			hud_show_bonus(get_text(0x586), hud_show_driving_skills_bonus_time);
			time = 3.0f;
			driving_skills_data.number_of_bonuses++;
			play_application_ingame_speech(0x4b, 0);
			break;
		default:
			add_driving_skills_icon(0.5f, 0.0f);
			time = 1.0f;
			break;
	}
	driving_skills_data.time_remaining += time;
}

// FUNCTION: 0x4f6250
void driving_skills_generate_results(void)
{
	gameplay_set_results(driving_skills_data.winner, driving_skills_data.number_of_players);
	set_gameflow_race_results_race_completed_flag(0, driving_skills_data.won);
	set_gameflow_race_results_time_remaining(driving_skills_data.time_remaining);
	set_gameflow_race_results_number_of_gates_hit(driving_skills_data.number_hit);
	set_gameflow_race_results_number_of_gates_missed(driving_skills_data.number_missed);
	set_gameflow_race_results_number_of_gates_passed(driving_skills_data.number_passed);
	set_gameflow_race_results_number_of_bonuses(driving_skills_data.number_of_bonuses);
}

// FUNCTION: 0x4f62b0
void driving_skills_overlay(ENTITY *car_en, int unused)
{
	hud_draw_position(0x304, driving_skills_data.number_passed,
		driving_skills_data.number_passed + driving_skills_data.number_missed + driving_skills_data.number_hit, 0);
	hud_draw_time_remaining(0x32e, driving_skills_data.time_remaining, 1);
	draw_driving_skills_icons();
}

// FUNCTION: 0x4f6300
void add_driving_skills_icon(float start_x, float end_x)
{
	int icon = driving_skills_icon_data.next_icon;
	float delay = driving_skills_icon_delay;

	driving_skills_bonus_icons[icon].active = 1;
	driving_skills_bonus_icons[icon].time = -delay;
	driving_skills_bonus_icons[icon].start_x = start_x;
	driving_skills_bonus_icons[icon].end_x = end_x;
	driving_skills_icon_data.next_icon++;
	if (driving_skills_icon_data.next_icon >= NUMBER_OF_BONUS_ICONS)
		driving_skills_icon_data.next_icon = 0;
	driving_skills_icon_delay += BONUS_ICON_DELAY;
}

// FUNCTION: 0x4f6380
void update_driving_skills_icons(float time)
{
	int loop;

	driving_skills_icon_delay -= time;
	driving_skills_icon_delay = MAX(driving_skills_icon_delay, 0.0f);
	for (loop = 0; loop < NUMBER_OF_BONUS_ICONS; loop++)
	{
		driving_skills_bonus_icons[loop].time += time;
		if (driving_skills_bonus_icons[loop].time >= BONUS_ICON_TIME)
			driving_skills_bonus_icons[loop].active = 0;
	}
}

// FUNCTION: 0x4f6400
void draw_driving_skills_icons(void)
{
	float t;
	float aspect_ratio;
	int loop;
	RGB_COLOUR colour;
	float fade;
	OVERLAY_GRAPHIC *graphic;
	float width;
	float alpha;
	float height;
	float scale;

	if (get_driver_profile_screen_mode() == 2)
		aspect_ratio = 16.0f / 9.0f;
	else
		aspect_ratio = 4.0f / 3.0f;
	graphic = get_hud_bonus_graphic(1);
	for (loop = 0; loop < NUMBER_OF_BONUS_ICONS; loop++)
	{
		BONUS_ICON *icon = &driving_skills_bonus_icons[loop];

		if (icon->active && icon->time >= 0.0f)
		{
			int colour_alpha;
			float x;

			t = icon->time / BONUS_ICON_TIME;
			if (t < BONUS_ICON_FADE_TIME)
			{
				fade = t / BONUS_ICON_FADE_TIME;
				x = icon->start_x;
				alpha = fade;
				scale = 1.0f;
			}
			else
			{
				float u = (t - BONUS_ICON_FADE_TIME) / (1.0f - BONUS_ICON_FADE_TIME);

				x = icon->start_x + (icon->end_x - icon->start_x) * (u * u);
				alpha = 1.0f - u;
				scale = 1.0f + u;
			}
			colour_alpha = (int)(alpha * 255.0f);
			colour_alpha = CLAMP(colour_alpha, 0, 255);
			width = scale * BONUS_ICON_SIZE;
			height = width * aspect_ratio;
			colour.r = driving_skills_icon_data.colour.r;
			colour.g = driving_skills_icon_data.colour.g;
			colour.b = driving_skills_icon_data.colour.b;
			colour.a = colour_alpha;
			draw_texture_graphic_virtual(x - width, BONUS_ICON_Y - height, x + width, BONUS_ICON_Y + height, graphic->graphic, colour);
		}
	}
}
