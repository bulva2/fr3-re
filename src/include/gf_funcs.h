/* The game flow's state (0xca4 bytes, allocated by gf_main.c) and its getters and setters (src/unnamed/gf_funcs.c).
   Names are FR2's (GAMEFLOW_STRUCT) where the use agrees; the header's name is ours. Not to be included with gameflow.h, which
   declares some of the same functions for other files. */
#ifndef GF_FUNCS_H
#define GF_FUNCS_H

#include <linklist.h>
#include <ui_outpt.h>

#define MAX_PREVIOUS_UI_MODULES 20
#define NUM_GAMEFLOW_PLAYERS 2
#define TRACK_NAME_LENGTH 16

typedef struct RACE_PARTICIPANT_STRUCT RACE_PARTICIPANT;

/* a race being set up */
typedef struct
{
	char track_name[TRACK_NAME_LENGTH];
	int number_of_laps;
	int number_of_obstacles;
	int number_of_gates;
	int number_of_bonuses;
	int number_of_players;
	int number_of_triggers;
	int number_of_participants;
	float data_2c;
	int gameplay_type;
	int data_34[4];
	RACE_PARTICIPANT *participants;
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

typedef struct
{
	RACE_SETUP race_setup;
	RACE_SETUP next_race_setup;
	UI_DATA_OUTPUT_STRUCT ui_data_output;
	char body_models[0x7d8];
	int gameflow_type;
	int previous_gameflow_type;
	int ford_racing_type;
	int controller_options_player_index;
	int current_stage;
	int last_ui_module_move_type;
	int current_ui_module;
	int previous_ui_modules[MAX_PREVIOUS_UI_MODULES];
	int number_of_previous_ui_modules;
	int new_render_set_type;
	int stored_render_set_type;
	int livery_id[NUM_GAMEFLOW_PLAYERS];
	int race_state;
	int current_theme_index;
	char data_c18[0xc];
	LINKED_LIST_ELEMENT *current_car_element[NUM_GAMEFLOW_PLAYERS];
	LINKED_LIST_ELEMENT *current_mode_element;
	LINKED_LIST_ELEMENT *current_track_element;
	int current_competition_id;
	int events[3];
	RACE_RESULTS race_results;
	void *rewards[2];
	unsigned char save_required : 1;
	unsigned char auto_save_required : 1;
	int pop_events_required;
	unsigned char disconnected_message_required;
} GAMEFLOW;

extern GAMEFLOW *gameflow;

extern RACE_SETUP *get_gameflow_next_race_setup(void);
extern void reset_gameflow_race_setups(void);
extern int get_gameflow_race_state(void);
extern int get_gameflow_selected_player_livery(int player_id);
extern void set_gameflow_current_theme_index(int index);
extern void set_gameflow_current_mode_element(LINKED_LIST_ELEMENT *list_element);
extern void set_gameflow_current_car_element(LINKED_LIST_ELEMENT *list_element, int player_index);
extern void set_gameflow_current_track_element(LINKED_LIST_ELEMENT *list_element);
extern void set_gameflow_current_competition_id(int competition_id);
extern int get_player_race_running(void);
extern int get_gameflow_controller_options_player_index(void);
extern void set_gameflow_controller_options_player_index(int player_index);
extern void set_gameflow_save_required(unsigned char x);
extern void set_gameflow_auto_save_required(unsigned char x);

extern void interpret_ui_output(int ui_module_id);

#endif
