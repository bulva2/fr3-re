/* \fr3\source\race\race.c: the setup of a race and its results. Types are FR2's (RACE_SETUP_STRUCT, RACE_RESULTS_STRUCT) with FR3's
   changes; function names and the header's name are ours. */
#ifndef RACE_H
#define RACE_H

#include <vector.h>

#define TRACK_NAME_LENGTH 16
#define PARTICIPANT_NAME_LENGTH 64
#define NUM_GAMEFLOW_PLAYERS 2

typedef struct RACE_BONUS_STRUCT
{
	int type;
	float offset;
	float interpolant;
	struct RACE_BONUS_STRUCT *next;
} RACE_BONUS;

typedef struct RACE_OBSTACLE_STRUCT
{
	float interpolant;
	VECTOR position;
	struct RACE_OBSTACLE_STRUCT *next;
} RACE_OBSTACLE;

typedef struct RACE_TRIGGER_STRUCT
{
	int type;
	float offset;
	float radius;
	float interpolant;
	struct RACE_TRIGGER_STRUCT *next;
} RACE_TRIGGER;

typedef struct PARTICIPANT_STRUCT
{
	char car_name[PARTICIPANT_NAME_LENGTH];
	int machine_id;
	int player_index;
	int car_control_type;
	int car_livery_type;
	int team_index;
	int competition_points;
	int participant_index;
	float interpolant;
	float offset;
	struct DATABASE_CAR_STRUCT *car_data;
	struct PARTICIPANT_STRUCT *next;
} RACE_PARTICIPANT;

typedef struct RACE_SETUP_STRUCT
{
	char track_name[TRACK_NAME_LENGTH];
	int number_of_laps;
	int number_of_obstacles;
	int number_of_gates;
	int number_of_bonuses;
	int number_of_players;
	int number_of_triggers;
	int number_of_participants;
	float time_to_beat;
	int gameplay_type;
	int difficulty_level;
	RACE_BONUS *bonus_list;
	RACE_OBSTACLE *obstacle_list;
	RACE_TRIGGER *trigger_list;
	RACE_PARTICIPANT *participant_list;
} RACE_SETUP;

/* the results of the last race */
typedef struct
{
	int player_won;
	int race_completed[NUM_GAMEFLOW_PLAYERS];
	int number_required;
	int number_achieved;
	int number_of_players;
	int number_of_gates_hit;
	int number_of_gates_missed;
	int number_of_gates_passed;
	int number_of_bonuses;
	int positions[NUM_GAMEFLOW_PLAYERS];
	float time_remaining;
	float time_on_the_line;
	float lap_time_to_beat;
	float players_best_lap_time[NUM_GAMEFLOW_PLAYERS];
	int winning_car_name_text_enum;
	int winner_player_type;
} RACE_RESULTS;

extern void set_race_setup_track_name(RACE_SETUP *setup, char *track_name);
extern void set_race_setup_gameplay_type(RACE_SETUP *setup, int gameplay_type);
extern void set_race_setup_difficulty_level(RACE_SETUP *setup, int difficulty_level);
extern void set_race_setup_number_of_laps(RACE_SETUP *setup, int number_of_laps);
extern void reset_race_setup(RACE_SETUP *setup);
extern RACE_PARTICIPANT *add_race_setup_participant(RACE_SETUP *setup, char *car_name, int car_control_type, int player_index, int team_index);
extern void set_race_participant_car_livery_type(RACE_PARTICIPANT *participant, int car_livery_type);
extern void set_race_participant_machine_id(RACE_PARTICIPANT *participant, int machine_id);
extern void add_race_setup_trigger(RACE_SETUP *setup, int type, float interpolant, float offset, float radius);
extern void add_race_setup_opponents(RACE_SETUP *setup, int number_of_opponents, int opponent_car_type);
extern void set_race_setup_participant_liveries(RACE_SETUP *setup);
extern void position_race_setup_participants(RACE_SETUP *setup);
extern void create_race_entities(RACE_SETUP *setup);
extern void destroy_race_entities(void);
extern void load_race_setup_script(RACE_SETUP *setup, char *script_name, int reset);
extern void set_gameflow_elements_from_race_setup(RACE_SETUP *setup);
extern void initialise_race_system(void);
extern void deinitialise_race_system(void);
extern void store_challenge_result(void);

#endif
