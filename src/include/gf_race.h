/* gf_funcs.c: the results and rewards of the race, and what the game flow still has to do. The rest is in gf_funcs.h. Header name is
   ours. */
#ifndef GF_RACE_H
#define GF_RACE_H

extern void copy_gameflow_next_race_setup(void);
extern int get_gameflow_number_of_gates(void);
extern int get_gameflow_previous_gameflow_type(void);
extern int get_gameflow_number_of_previous_ui_modules(void);
extern void set_gameflow_first_reward(void *reward);
extern void *get_gameflow_first_reward(void);
extern void set_gameflow_second_reward(void *reward);
extern void *get_gameflow_second_reward(void);
extern void reset_gameflow_race_results(void);
extern int get_gameflow_race_results_race_completed_flag(int player_id);
extern void set_gameflow_race_results_number_of_gates_hit(int number_of_gates_hit);
extern void set_gameflow_race_results_number_of_bonuses(int number);
extern void set_gameflow_race_results_number_of_players(int number_of_players);
extern void set_gameflow_race_results_positions(int player_id, int position);
extern void set_gameflow_race_results_winning_car_name_text_enum(int car);
extern void set_gameflow_race_results_winner_player_type(int winner_player_type);
extern int get_gameflow_save_required(void);
extern int get_gameflow_auto_save_required(void);
extern int get_gameflow_pop_events_required(void);

#endif
