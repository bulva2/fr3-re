/* \fr3\source\entity\gameplay\gamemode\seconds.c: seconds out, a race against the clock among cones that cost or win time.
   Names are ours, after FR2's other game modes. Original range 0x4f53f0-0x4f5bac. */

#include <stddef.h>
#include <string.h>
#include <app3d.h>
#include <bonusicn.h>
#include <colour.h>
#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <fpu.h>
#include <gameflow.h>
#include <gametype.h>
#include <db_track.h>
#include <parser.h>
#include <soundeff.h>
#include <snd_init.h>
#include <translat.h>
#include <gp_misc.h>
#include "../../../database/db_car.h"

#define NUMBER_OF_BONUS_ICON_TYPES 2
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

typedef struct
{
	int data_0;
	int won;
	int number_left;
	int number_hit;
	int number_of_penalties;
	int number_of_players;
	int number_of_bonuses;
	int number_to_hit;
	float time_remaining;
	float target_time;
	float time_multiplier;
	float number_multiplier;
	int unknown_30[16];
	ENTITY *winner;
	ENTITY *player_one;
} SECONDS_OUT_DATA;

extern RGB_COLOUR hud_col_red;
extern RGB_COLOUR hud_col_green;

extern int get_gameflow_number_of_players(void);
extern void set_gameflow_race_results_race_completed_flag(int player, int won);
extern void set_gameflow_race_results_time_remaining(float time);
extern void set_gameflow_race_results_time_on_the_line(float time);
extern void set_gameflow_race_results_number_of_gates_missed(int number_to_hit);
extern void set_gameflow_race_results_number_of_gates_passed(int number_hit);
extern int get_game_skill_level(void);
extern int get_number_of_bonus_entities(int bonus_type);
extern float get_seconds_out_tuning_value(char *name, int car_group, int index);
extern void draw_texture_graphic_virtual(float x1, float y1, float x2, float y2, void *graphic, RGB_COLOUR colour);
extern void set_hud_gameplay_function_ptr(void (*function)(ENTITY *car, int unused));
extern OVERLAY_GRAPHIC *get_hud_bonus_graphic(int type);
extern void hud_draw_cars_left(int text, int number);
extern void hud_draw_time_remaining(int text, float time, int a);
extern void hud_show_message(wchar_t *text);
extern void set_gameplay_per_frame_function_ptr(void (*function)(void));
extern void set_gameplay_per_lap_function_ptr(void (*function)(ENTITY *car));
extern void set_gameplay_end_race_function_ptr(void (*function)(void));
extern void set_gameplay_ai_function_ptr(void (*function)(ENTITY *sender, ENTITY *target));
extern void set_all_gameplay_function_ptrs_to_null(void);

void seconds_out_per_frame(void);
void seconds_out_hit_bonus(ENTITY *sender, ENTITY *target);
void seconds_out_per_lap(ENTITY *sender);
void seconds_out_end_race(void);
float get_seconds_out_target_time(char *track_name, int car_group, int number_1, int number_2, int number_3, int number_4, int difficulty);
void seconds_out_generate_results(void);
void seconds_out_overlay(ENTITY *car_en, int unused);
void add_seconds_out_icon(int type, float start_x, float end_x);
void update_seconds_out_icons(float time);
void draw_seconds_out_icons(void);

float seconds_out_icon_delay = 0.0f;

SECONDS_OUT_DATA seconds_out_data;
BONUS_ICON seconds_out_bonus_icons[NUMBER_OF_BONUS_ICON_TYPES][NUMBER_OF_BONUS_ICONS];
BONUS_ICON_TYPE seconds_out_icon_data[NUMBER_OF_BONUS_ICON_TYPES];

// FUNCTION: 0x4f53f0
void initialise_seconds_out_gameplay(void)
{
	char *track_name;
	int number_1;
	int number_2;
	int number_3;
	int number_4;
	float number_to_hit;
	int difficulty;
	int car_group;
	int type;

	memset(&seconds_out_data, 0, sizeof(seconds_out_data));
	seconds_out_data.number_of_players = get_gameflow_number_of_players();
	seconds_out_data.player_one = gameplay_get_player(0);
	car_group = ((CAR_ENTITY *)seconds_out_data.player_one->data)->car_data->time_car_group_type;
	track_name = get_gameflow_track_name();
	difficulty = get_game_skill_level();
	number_1 = get_number_of_bonus_entities(1);
	number_2 = get_number_of_bonus_entities(2);
	number_3 = get_number_of_bonus_entities(3);
	number_4 = get_number_of_bonus_entities(4);
	seconds_out_data.time_multiplier = get_difficulty_multiplier(GAME_TYPE_SECONDS_OUT, difficulty, 1);
	seconds_out_data.number_multiplier = get_difficulty_multiplier(GAME_TYPE_SECONDS_OUT, difficulty, 2);
	number_to_hit = number_1 * seconds_out_data.number_multiplier;
	float_to_int(number_to_hit, &seconds_out_data.number_to_hit);
	seconds_out_data.number_of_bonuses = number_1 + number_2 + number_3;
	seconds_out_data.target_time = get_seconds_out_target_time(track_name, car_group, number_1, number_2, number_3, number_4, difficulty);
	seconds_out_data.number_left = seconds_out_data.number_to_hit;
	seconds_out_data.time_remaining = seconds_out_data.target_time;
	set_gameplay_per_frame_function_ptr(seconds_out_per_frame);
	set_gameplay_per_lap_function_ptr(seconds_out_per_lap);
	set_gameplay_end_race_function_ptr(seconds_out_end_race);
	set_gameplay_ai_function_ptr(seconds_out_hit_bonus);
	set_hud_gameplay_function_ptr(seconds_out_overlay);
	for (type = 0; type < NUMBER_OF_BONUS_ICON_TYPES; type++)
	{
		int loop;

		seconds_out_icon_data[type].next_icon = 0;
		seconds_out_icon_data[type].colour.r = 255;
		seconds_out_icon_data[type].colour.g = 255;
		seconds_out_icon_data[type].colour.b = 255;
		seconds_out_icon_data[type].colour.a = 255;
		for (loop = 0; loop < NUMBER_OF_BONUS_ICONS; loop++)
		{
			seconds_out_bonus_icons[type][loop].active = 0;
			seconds_out_bonus_icons[type][loop].time = 0.0f;
			seconds_out_bonus_icons[type][loop].start_x = 0.0f;
			seconds_out_bonus_icons[type][loop].end_x = 0.0f;
		}
	}
	seconds_out_icon_data[0].colour = hud_col_green;
	seconds_out_icon_data[1].colour = hud_col_red;
	seconds_out_icon_delay = 0.0f;
}

// FUNCTION: 0x4f55c0
void deinitialise_seconds_out_gameplay(void)
{
	set_all_gameplay_function_ptrs_to_null();
}

// FUNCTION: 0x4f55d0
void seconds_out_per_frame(void)
{
	update_seconds_out_icons(game_delta_time);
	if (!((CAR_ENTITY *)seconds_out_data.player_one->data)->finished_flag)
	{
		seconds_out_data.time_remaining -= game_delta_time;
		seconds_out_data.time_remaining = MAX(0.0f, seconds_out_data.time_remaining);
	}
	if (seconds_out_data.time_remaining == 0.0f)
	{
		hud_show_message(get_text(0x22a));
		seconds_out_data.won = 1;
		notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
	}
}

// FUNCTION: 0x4f5690
void seconds_out_hit_bonus(ENTITY *sender, ENTITY *target)
{
	if (!((CAR_ENTITY *)seconds_out_data.player_one->data)->finished_flag)
	{
		int active = ((BONUS_ENTITY *)target->data)->active;
		int hit = ((BONUS_ENTITY *)target->data)->collected;

		if (active && !hit)
		{
			((BONUS_ENTITY *)target->data)->active = 0;
			((BONUS_ENTITY *)target->data)->collected = 1;
			((OBJECT_3D_INSTANCE *)((BONUS_ENTITY *)target->data)->object)->visible = 0;
			switch (((BONUS_ENTITY *)target->data)->bonus_type)
			{
				case 1:
				case 2:
				case 3:
					seconds_out_data.number_left--;
					seconds_out_data.number_left = MAX(0, seconds_out_data.number_left);
					seconds_out_data.number_hit++;
					play_application_ingame_2d_sound_effect(11);
					add_seconds_out_icon(0, 0.5f, 0.0f);
					break;
				case 4:
					play_application_ingame_2d_sound_effect(10);
					seconds_out_data.number_left++;
					seconds_out_data.number_left = MIN(seconds_out_data.number_left, seconds_out_data.number_to_hit);
					seconds_out_data.number_of_penalties++;
					add_seconds_out_icon(1, 0.5f, 0.0f);
					break;
				default:
#line 371 "\fr3\source\entity\gameplay\gamemode\seconds.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Unknown entity sub type");
					break;
			}
		}
	}
}

// FUNCTION: 0x4f57b0
void seconds_out_per_lap(ENTITY *sender)
{
	if (seconds_out_data.number_left == 0)
		seconds_out_data.winner = sender;
	seconds_out_data.won = 1;
	notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
}

// FUNCTION: 0x4f57e0
void seconds_out_end_race(void)
{
	seconds_out_generate_results();
	deinitialise_seconds_out_gameplay();
}

// FUNCTION: 0x4f57f0
float get_seconds_out_target_time(char *track_name, int car_group, int number_1, int number_2, int number_3, int number_4, int difficulty)
{
	float lap_time = get_target_lap_time(get_database_track_data(track_name), car_group, 3);
	float tuning = get_seconds_out_tuning_value(track_name, car_group, difficulty);

	return lap_time * seconds_out_data.time_multiplier * tuning;
}

// FUNCTION: 0x4f5830
void seconds_out_generate_results(void)
{
	int number_hit;

	gameplay_set_results(seconds_out_data.winner, seconds_out_data.number_of_players);
	set_gameflow_race_results_time_on_the_line(seconds_out_data.target_time);
	set_gameflow_race_results_race_completed_flag(0, seconds_out_data.won);
	set_gameflow_race_results_time_remaining(seconds_out_data.time_remaining);
	number_hit = seconds_out_data.number_to_hit - seconds_out_data.number_left;
	set_gameflow_race_results_number_of_gates_passed(MAX(0, number_hit));
	set_gameflow_race_results_number_of_gates_missed(seconds_out_data.number_to_hit);
}

// FUNCTION: 0x4f58a0
void seconds_out_overlay(ENTITY *car_en, int unused)
{
	hud_draw_cars_left(0x485, seconds_out_data.number_left);
	hud_draw_time_remaining(0x32e, seconds_out_data.time_remaining, 1);
	draw_seconds_out_icons();
}

// FUNCTION: 0x4f58d0
void add_seconds_out_icon(int type, float start_x, float end_x)
{
	int icon = seconds_out_icon_data[type].next_icon;
	float delay = seconds_out_icon_delay;

	seconds_out_bonus_icons[type][icon].active = 1;
	seconds_out_bonus_icons[type][icon].time = -delay;
	seconds_out_bonus_icons[type][icon].start_x = start_x;
	seconds_out_bonus_icons[type][icon].end_x = end_x;
	seconds_out_icon_data[type].next_icon++;
	if (seconds_out_icon_data[type].next_icon >= NUMBER_OF_BONUS_ICONS)
		seconds_out_icon_data[type].next_icon = 0;
	seconds_out_icon_delay += BONUS_ICON_DELAY;
}

// FUNCTION: 0x4f5960
void update_seconds_out_icons(float time)
{
	int type;

	seconds_out_icon_delay -= time;
	seconds_out_icon_delay = MAX(seconds_out_icon_delay, 0.0f);
	for (type = 0; type < NUMBER_OF_BONUS_ICON_TYPES; type++)
	{
		int loop;

		for (loop = 0; loop < NUMBER_OF_BONUS_ICONS; loop++)
		{
			seconds_out_bonus_icons[type][loop].time += time;
			if (seconds_out_bonus_icons[type][loop].time >= BONUS_ICON_TIME)
				seconds_out_bonus_icons[type][loop].active = 0;
		}
	}
}

// FUNCTION: 0x4f59f0
void draw_seconds_out_icons(void)
{
	float x;
	float scale;
	float aspect_ratio;
	RGB_COLOUR colour;
	float fade;
	float alpha;
	float width;
	int type;
	float height;

	if (get_driver_profile_screen_mode() == 2)
		aspect_ratio = 16.0f / 9.0f;
	else
		aspect_ratio = 4.0f / 3.0f;
	for (type = 0; type < NUMBER_OF_BONUS_ICON_TYPES; type++)
	{
		OVERLAY_GRAPHIC *graphic = get_hud_bonus_graphic(type);
		int loop;

		for (loop = 0; loop < NUMBER_OF_BONUS_ICONS; loop++)
		{
			BONUS_ICON *icon = &seconds_out_bonus_icons[type][loop];

			if (icon->active && icon->time >= 0.0f)
			{
				float t = icon->time / BONUS_ICON_TIME;
				int colour_alpha;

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
				colour.r = seconds_out_icon_data[type].colour.r;
				colour.g = seconds_out_icon_data[type].colour.g;
				colour.b = seconds_out_icon_data[type].colour.b;
				colour.a = colour_alpha;
				draw_texture_graphic_virtual(x - width, BONUS_ICON_Y - height, x + width, BONUS_ICON_Y + height, graphic->graphic, colour);
			}
		}
	}
}
