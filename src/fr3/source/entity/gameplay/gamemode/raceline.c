/* \fr3\source\entity\gameplay\gamemode\raceline.c: the racing line mode. Driving on the racing line fills the boost.
   Names from FR2 where it has the function (they are static there), the boost functions are ours. Original range 0x4f36d0-0x4f3e89. */

#include <stddef.h>
#include <math.h>
#include <string.h>
#include <colour.h>
#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <gameflow.h>
#include <db_track.h>
#include <maths.h>
#include <parser.h>
#include <soundeff.h>
#include <snd_init.h>
#include <translat.h>
#include <vector.h>
#include <gp_misc.h>
#include <tracklin.h>
#include <model.h>

#define MAXIMUM_BOOST_TIME 5.0f
#define LINE_COLOUR_TIME 0.25f
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

/* what the overlay shows of the boost */
#define BOOST_STATE_READY 1
#define BOOST_STATE_ACTIVE 2
#define BOOST_STATE_EMPTY 3
#define BOOST_STATE_CHARGING 4

/* The car's body; known members only. */
typedef struct
{
	char unknown_0[0x4c];
	float width;
	float unknown_50;
	float length;
} CAR_SIZE;

typedef struct
{
	int charging;
	int on_line;
	int won;
	int number_of_laps;
	int number_of_players;
	int number_of_cars;
	float car_width;
	float car_length;
	float boost_time;
	float target_time;
	float line_colour_time;
	int unknown_2c;
	int boost_state;
	ENTITY *winner;
	ENTITY *player_one;
} RACELINE_DATA;

extern RGB_COLOUR hud_col_red;
extern RGB_COLOUR hud_col_green;

extern void *start_any_sound(int type);
extern void *update_any_sound(void *sound, VECTOR *position, VECTOR *velocity, float volume);
extern void *stop_any_sound(void *sound);
extern void set_boost_start_function(void (*function)(ENTITY *car));
extern void set_boost_stop_function(void (*function)(ENTITY *car));
extern void set_boost_use_function(void (*function)(ENTITY *car));
extern int get_gameflow_number_of_laps(void);
extern int get_gameflow_number_of_players(void);
extern int get_gameflow_number_of_cars(void);
extern int get_game_skill_level(void);
extern void give_car_to_player(ENTITY *car);
extern int calc_current_vertex(float interpolant, int vertex);
extern void get_tangent_on_centre_line_at_param(float interpolant, int vertex, VECTOR *tangent);
extern void set_hud_gameplay_function_ptr(void (*function)(ENTITY *car, int unused));
extern void hud_draw_position(int text, int position, int count, int a);
extern void hud_draw_lap(int text, int lap, int number_of_laps);
extern void hud_draw_lap_times(float lap_time, float last_lap_time, float best_lap_time);
extern void hud_draw_boosting(float boost_time, float maximum_boost_time, float flash, int boost_state);
extern void set_gameplay_per_frame_function_ptr(void (*function)(void));
extern void set_gameplay_per_lap_function_ptr(void (*function)(ENTITY *car));
extern void set_gameplay_end_race_function_ptr(void (*function)(void));
extern void set_all_gameplay_function_ptrs_to_null(void);

void raceline_per_frame(void);
void raceline_per_lap(ENTITY *sender);
void raceline_end_race(void);
void raceline_start_boost(ENTITY *car);
void raceline_use_boost(ENTITY *car);
void raceline_stop_boost(ENTITY *car);
void raceline_update_boost(ENTITY *car);
void raceline_generate_results(void);
void raceline_overlay(ENTITY *car_en, int unused);

RACELINE_DATA raceline_data;

// FUNCTION: 0x4f36d0
void initialise_raceline_gameplay(void)
{
	CAR_DATA_208 *car_data;
	DATABASE_TRACK *track;
	CAR_SIZE *size;

	memset(&raceline_data, 0, sizeof(raceline_data));
	raceline_data.number_of_laps = get_gameflow_number_of_laps();
	raceline_data.number_of_players = get_gameflow_number_of_players();
	raceline_data.number_of_cars = get_gameflow_number_of_cars();
	set_track_racing_line_colour(hud_col_red);
	((SESSION_ENTITY *)get_session_entity()->data)->racing_line_visible_flag = 1;
	raceline_data.player_one = gameplay_get_player(0);
	car_data = ((CAR_ENTITY *)raceline_data.player_one->data)->car_data;
	track = get_database_track_data(get_gameflow_track_name());
	raceline_data.target_time = get_target_lap_time(track, car_data->time_car_group_type, 3);
	switch (get_game_skill_level())
	{
		case 1:
			raceline_data.target_time *= 1.5f;
			break;
		case 2:
			raceline_data.target_time *= 1.4f;
			break;
		case 3:
			raceline_data.target_time *= 1.2f;
			break;
		default:
#line 180 "\fr3\source\entity\gameplay\gamemode\raceline.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Difficulty level not valid");
			break;
	}
	size = ((CAR_ENTITY *)raceline_data.player_one->data)->car_data->body;
	raceline_data.car_width = size->width;
	raceline_data.car_length = size->length;
	set_gameplay_per_frame_function_ptr(raceline_per_frame);
	set_gameplay_per_lap_function_ptr(raceline_per_lap);
	set_gameplay_end_race_function_ptr(raceline_end_race);
	set_boost_start_function(raceline_start_boost);
	set_boost_use_function(raceline_use_boost);
	set_boost_stop_function(raceline_stop_boost);
	set_hud_gameplay_function_ptr(raceline_overlay);
}

// FUNCTION: 0x4f3840
void deinitialise_raceline_gameplay(void)
{
	((SESSION_ENTITY *)get_session_entity()->data)->racing_line_visible_flag = 0;
	set_all_gameplay_function_ptrs_to_null();
	set_boost_start_function(NULL);
	set_boost_stop_function(NULL);
	set_boost_use_function(NULL);
}

// FUNCTION: 0x4f3870
void raceline_per_frame(void)
{
	float previous_offset;
	float total_interpolant;
	float interpolant;
	CAR_ENTITY *raw;
	float offset;
	float t;
	int vertex;
	VECTOR tangent;
	float width;
	float direction;
	RGB_COLOUR colour;

	raceline_data.charging = 0;
	raw = raceline_data.player_one->data;
	total_interpolant = raw->total_interpolant;
	offset = raw->offset;
	previous_offset = raw->previous_offset;
	interpolant = raw->interpolant;
	vertex = raw->current_vertex;
	raceline_data.on_line = 0;
	vertex = calc_current_vertex(interpolant, vertex);
	get_tangent_on_centre_line_at_param(interpolant, vertex, &tangent);
	direction = vector_xyz_dot_product_function(&tangent, &((CAR_ENTITY *)raceline_data.player_one->data)->viewpoint.zv);
	width = raceline_data.car_width + (1.0f - (float)fabs(direction)) * (raceline_data.car_length - raceline_data.car_width);
	if ((float)fabs(offset) < width && (float)fabs(previous_offset) < width)
	{
		raceline_data.on_line = 1;
		if (total_interpolant > 0.0f)
		{
			float boost;

			raceline_data.boost_time += game_delta_time * 0.5f;
			boost = CLAMP(raceline_data.boost_time, 0.0f, MAXIMUM_BOOST_TIME);
			raceline_data.boost_time = boost;
			raceline_data.charging = 1;
		}
	}
	if (total_interpolant > 0.0f)
	{
		float line_time;

		if (raceline_data.on_line)
			raceline_data.line_colour_time += game_delta_time;
		else
			raceline_data.line_colour_time -= game_delta_time;
		line_time = CLAMP(raceline_data.line_colour_time, 0, LINE_COLOUR_TIME);
		raceline_data.line_colour_time = line_time;
		t = raceline_data.line_colour_time / LINE_COLOUR_TIME;
		colour.r = hud_col_red.r - (hud_col_red.r - hud_col_green.r) * t;
		colour.g = hud_col_red.g - (hud_col_red.g - hud_col_green.g) * t;
		colour.b = hud_col_red.b - (hud_col_red.b - hud_col_green.b) * t;
		colour.a = 255;
		set_track_racing_line_colour(colour);
	}
}

// FUNCTION: 0x4f3af0
void raceline_per_lap(ENTITY *sender)
{
	int finished;

	if (sender == raceline_data.player_one)
	{
		float best_lap_time = ((CAR_ENTITY *)raceline_data.player_one->data)->best_lap_time;
		float lap_time = ((CAR_ENTITY *)raceline_data.player_one->data)->lap_time;

		if (best_lap_time == 0.0f || lap_time < best_lap_time)
			((CAR_ENTITY *)sender->data)->best_lap_time = lap_time;
	}
	finished = ((CAR_ENTITY *)sender->data)->finished_flag;
	if (!finished)
	{
		finished = gameplay_lap(sender, raceline_data.number_of_laps);
		((CAR_ENTITY *)sender->data)->finished_flag = finished;
		if (finished == 1)
		{
			int position = ((CAR_ENTITY *)sender->data)->position;
			int control_type;

			if (!raceline_data.winner && position == 1)
				raceline_data.winner = sender;
			control_type = ((CAR_ENTITY *)sender->data)->control_type;
			if (control_type == 5)
			{
				raceline_data.won = 1;
				give_car_to_player(sender);
				notify_entity(MESSAGE_TYPE_GAMEPLAY_END_RACE, get_gameplay_entity(), get_gameplay_entity());
			}
		}
	}
}

// FUNCTION: 0x4f3bd0
void raceline_end_race(void)
{
	raceline_generate_results();
	deinitialise_raceline_gameplay();
}

// FUNCTION: 0x4f3be0
void raceline_start_boost(ENTITY *car)
{
	CAR_ENTITY *raw = car->data;

	raw->boost_time = raceline_data.boost_time;
	raw->update_function = raceline_update_boost;
	if (raceline_data.boost_time == 0.0f)
		play_application_ingame_2d_sound_effect(3);
}

// FUNCTION: 0x4f3c20
void raceline_use_boost(ENTITY *car)
{
	raceline_data.boost_time -= game_delta_time;
	raceline_data.boost_time = MAX(raceline_data.boost_time, 0.0f);
	((CAR_ENTITY *)car->data)->boost_time = raceline_data.boost_time;
	if (raceline_data.boost_time > 0.0f)
		raceline_data.boost_state = BOOST_STATE_ACTIVE;
}

// FUNCTION: 0x4f3c90
void raceline_stop_boost(ENTITY *car)
{
	((CAR_ENTITY *)car->data)->boost_time = 0.0f;
	if (raceline_data.charging)
		raceline_data.boost_state = BOOST_STATE_CHARGING;
	else if (raceline_data.boost_time > 0.0f)
		raceline_data.boost_state = BOOST_STATE_READY;
	else
		raceline_data.boost_state = BOOST_STATE_EMPTY;
}

// FUNCTION: 0x4f3ce0
void raceline_update_boost(ENTITY *car)
{
	CAR_ENTITY *raw = car->data;
	CAR_ENTITY *car_data = car->data;
	float boost_time = car_data->boost_time;
	CAR_MODEL *control = car_data->car_model;

	if (boost_time != 0.0f)
	{
		if (!raw->boost_sound)
		{
			raw->boost_sound = start_any_sound(6);
			raw->boost_sound = update_any_sound(raw->boost_sound, &raw->viewpoint.position, &raw->velocity, 1.0f);
		}
		else
			raw->boost_sound = update_any_sound(raw->boost_sound, &raw->viewpoint.position, &raw->velocity, 1.0f);
		control->nitro = 2.0f;
	}
	else
	{
		if (raw->boost_sound)
			raw->boost_sound = stop_any_sound(raw->boost_sound);
		control->nitro = 0.0f;
		car_data->update_function = NULL;
	}
}

// FUNCTION: 0x4f3d70
void raceline_generate_results(void)
{
	int position;
	float best_lap_time;

	gameplay_set_results(raceline_data.winner, raceline_data.number_of_players);
	position = ((CAR_ENTITY *)raceline_data.player_one->data)->position;
	best_lap_time = ((CAR_ENTITY *)raceline_data.player_one->data)->best_lap_time;
	gameplay_set_player_results(0, raceline_data.won, position, best_lap_time);
}

// FUNCTION: 0x4f3db0
void raceline_overlay(ENTITY *car_en, int unused)
{
	int position = ((CAR_ENTITY *)car_en->data)->position;
	int lap;
	float lap_time;
	float last_lap_time;
	float best_lap_time;
	float flash;

	hud_draw_position(0x30a, position, raceline_data.number_of_cars, 0);
	lap = ((CAR_ENTITY *)car_en->data)->number_of_laps;
	lap = CLAMP(lap, 1, raceline_data.number_of_laps);
	hud_draw_lap(0x306, lap, raceline_data.number_of_laps);
	lap_time = ((CAR_ENTITY *)car_en->data)->lap_time;
	last_lap_time = ((CAR_ENTITY *)car_en->data)->last_lap_time;
	best_lap_time = ((CAR_ENTITY *)car_en->data)->best_lap_time;
	hud_draw_lap_times(lap_time, last_lap_time, best_lap_time);
	flash = 0.0f;
	if (raceline_data.boost_state == BOOST_STATE_CHARGING)
	{
		flash = raceline_data.boost_time * 2.0f;
		flash = frac(flash);
	}
	hud_draw_boosting(raceline_data.boost_time, MAXIMUM_BOOST_TIME, flash, raceline_data.boost_state);
}
