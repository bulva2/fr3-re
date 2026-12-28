/* The game flow's state (0xca4 bytes, allocated by gf_main.c) and its getters and setters (src/unnamed/gf_funcs.c).
   Names are FR2's (GAMEFLOW_STRUCT) where the use agrees; the header's name is ours. Not to be included with gameflow.h, which
   declares some of the same functions for other files. */
#ifndef GF_FUNCS_H
#define GF_FUNCS_H

#include <linklist.h>
#include <race.h>
#include <ui_outpt.h>

#define MAX_PREVIOUS_UI_MODULES 20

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
#ifndef FR3_INT
	unsigned char disconnected_message_required;
#endif
} GAMEFLOW;

extern GAMEFLOW *gameflow;

extern RACE_SETUP *get_gameflow_race_setup(void);
extern RACE_SETUP *get_gameflow_next_race_setup(void);
extern RACE_RESULTS *get_gameflow_race_results_ptr(void);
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

extern int get_gameflow_number_of_laps(void);
extern int get_gameflow_number_of_players(void);
extern int get_gameflow_number_of_cars(void);
extern int get_gameflow_ford_racing_type(void);
extern int get_gameflow_current_stage(void);
extern int get_last_ui_module_move_type(void);
extern void set_gameflow_selected_player_livery(int player_id, int car_livery_type);
extern LINKED_LIST_ELEMENT *get_gameflow_current_mode_element(void);
extern LINKED_LIST_ELEMENT *get_gameflow_current_car_element(int player_index);
extern int get_gameflow_current_competition_id(void);
extern void set_gameflow_race_results_player_won_flag(int player_won);
extern void set_gameflow_race_results_race_completed_flag(int player_id, int completed);
extern void set_gameflow_race_results_number_required(int number_required);
extern void set_gameflow_race_results_number_achieved(int number_achieved);
extern void set_gameflow_race_results_time_remaining(float time_remaining);
extern void set_gameflow_race_results_players_best_lap_time(int player_id, float players_best_lap_time);
extern void set_gameflow_race_results_time_on_the_line(float time_on_the_line);
extern void set_gameflow_race_results_number_of_gates_missed(int number_of_gates_missed);
extern void set_gameflow_race_results_number_of_gates_passed(int number_of_gates_passed);
extern void set_gameflow_pop_events_required(int x);
extern int get_gameflow_disconnected_message_required(void);
extern void set_gameflow_disconnected_message_required(int x);

#endif
