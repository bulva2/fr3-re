/* \fr3\source\game\gf_manag.c: the game flow manager. Each frame it acts on the current stage (load a race, end one, look for goals
   that were reached and show their rewards, run a menu) and says which stage or menu follows. gameflow_manager, gameflow_stage_ui and
   update_gameflow_current_stage are FR2's names, the rest is ours. */

#include <stddef.h>
#include <db_game.h>
#include <debug.h>
#include <ev_push.h>
#include <game.h>
#include <gd_funcs.h>
#include <gf_extrn.h>
#include <gf_funcs.h>
#include <linklist.h>
#include <mus.h>
#include <netgame.h>
#include <network.h>
#include <snd_init.h>
#include <soundgrp.h>
#include <soundtrk.h>
#include <ui_inter.h>

#include "../database/db_car.h"

#define GAMEFLOW_STAGE_START 1
#define GAMEFLOW_STAGE_CHALLENGE_GOALS 2
#define GAMEFLOW_STAGE_COMPETITION_GOALS 3
#define GAMEFLOW_STAGE_ROUND_GOALS 4
#define GAMEFLOW_STAGE_GOALS_END 5
#define GAMEFLOW_STAGE_RACE_EXIT 6
#define GAMEFLOW_STAGE_RACE_ABORT 7
#define GAMEFLOW_STAGE_RACE_LOAD 10
#define GAMEFLOW_STAGE_NEXT_ROUND 11
#define GAMEFLOW_STAGE_NET_LOBBY 12
#define GAMEFLOW_STAGE_RACE_SETUP 13
#define GAMEFLOW_STAGE_QUICKRACE 14
#define GAMEFLOW_STAGE_RACE 15
#define GAMEFLOW_STAGE_RACE_END 16
#define GAMEFLOW_STAGE_TITLE 18
#define GAMEFLOW_STAGE_RACE_RESTART 20
#define GAMEFLOW_STAGE_REWARD 21
#define GAMEFLOW_STAGE_COLLECTION_GOALS 23
#define GAMEFLOW_STAGE_UI 24
#define GAMEFLOW_STAGE_RACE_REPLAY 25

#define MODULE_MOVE_TYPE_BACKWARDS 1
#define MODULE_MOVE_TYPE_FORWARDS 2
#define MODULE_MOVE_TYPE_FORWARDS_WITHOUT_STORING 3

#define GAMEFLOW_TYPE_FORD_RACING 2
#define GAMEFLOW_TYPE_MULTIPLAYER 3
#define GAMEFLOW_TYPE_NETWORK 6

#define FORD_RACING_TYPE_COMPETITION 1
#define FORD_RACING_TYPE_CHALLENGE 2
#define FORD_RACING_TYPE_COLLECTION 3

/* see goal_type_names and reward_type_names in reward.c */
#define GOAL_TYPE_CHALLENGE_COUNT 1
#define GOAL_TYPE_CHALLENGE_POSITION 2
#define GOAL_TYPE_CHALLENGE_THEME 3
#define GOAL_TYPE_COMPETITION_POSITION 4
#define GOAL_TYPE_COMPETITION_ROUND_POSITION 5
#define GOAL_TYPE_CUP_AND_TOKEN_COUNT 6
#define GOAL_TYPE_SHIELD_COUNT 8
#define GOAL_TYPE_TOKEN_COUNT 9
#define REWARD_TYPE_CUP 4
#define REWARD_TYPE_LIVERY 6
#define REWARD_TYPE_SHIELD 9
#define REWARD_TYPE_TOKEN 10

extern int ui_allow_back_event_flag;

/* reward.c */
extern void check_current_goals(int type, int a, int b, int c, int level);
extern void *find_next_goal(LINKED_LIST_ELEMENT **objective_out, void *after, int type, int a, int b, int c);
extern int get_goal_number_of_levels(void *goal);
extern void *get_next_goal_reward(LINKED_LIST_ELEMENT *objective_element, void *after, void *goal, int level);
extern void get_reward(void *reward, int *index, int *type);
extern void restore_completed_goals(int driver_profile_index);

/* unlock.c */
extern int get_reward_unlocked(int type, int index);
extern int get_number_of_unlocked_rewards(int type);
extern int get_number_of_rewards(int type);

/* gf_main.c */
extern void initialise_next_race_setup(void);
extern void initialise_race_components(int restart);
extern void deinitialise_race_components(int restart);
extern void deinitialise_game_events(void);
extern void prepare_race_setup_for_next_race(void);
extern void set_gameflow_render_set_type_invalid(void);
extern void set_gameflow_new_render_set_type(int type);
extern void update_gameflow_render_set_type(void);
extern void set_gameflow_current_stage(int stage);
extern void set_gameflow_gameflow_type(int gameflow_type);
extern void set_gameflow_previous_gameflow_type(int gameflow_type);
extern void initialise_gameflow_previous_ui_modules(void);
extern void set_gameflow_current_ui_module(int module_type);
extern void set_gameflow_current_ui_module_to_previous(void);
extern int get_ui_module_already_in_previous_ui_modules(int ui_module);
extern void set_gameflow_current_ui_module_to_previous_instance(int ui_module);
extern void add_gameflow_previous_ui_module(int module_type);

/* gf_funcs.c */
extern int get_gameflow_gameplay_type(void);
extern int get_gameflow_number_of_players(void);
extern int get_gameflow_gameflow_type(void);
extern int get_gameflow_previous_gameflow_type(void);
extern int get_gameflow_ford_racing_type(void);
extern int get_gameflow_current_stage(void);
extern int get_gameflow_current_ui_module_type(void);
extern void set_gameflow_first_reward(void *reward);
extern void set_gameflow_second_reward(void *reward);
extern LINKED_LIST_ELEMENT *get_gameflow_current_car_element(int player_index);
extern int get_gameflow_current_competition_id(void);
extern RACE_RESULTS *get_gameflow_race_results_ptr(void);
extern unsigned char get_gameflow_save_required(void);
extern unsigned char get_gameflow_auto_save_required(void);
extern int get_gameflow_pop_events_required(void);
extern void set_gameflow_pop_events_required(int x);

/* competit.c */
extern int get_competition_current_stage(void);
extern int competition_has_more_stages(void);
extern void update_competition_results(void);
extern int get_competition_number_of_cars(void);
extern int get_competition_position(int index);
extern int get_competition_table_position(int driver);
extern void advance_competition_stage(void);
extern void update_competition_stage_positions(void);
extern void update_competition_table(void);
extern void set_up_competition_race(void);

extern void reset_gameloop(void);
extern LINKED_LIST *get_car_database(void);
extern void set_linked_list_system_allowed_to_traverse_flag(int flag);
extern void set_asynchronous_file_mode(void (*function)(float time));
extern void load_frontend_sounds(void);
extern void unload_frontend_sounds(void);
extern int get_ui_error_screen_drawable(void);
extern int get_replay_mode(void);
extern int get_replay_state(void);
extern void set_replay_state(int state);
extern void stop_replay_recording(void);
extern int stop_replay_playback(void);
extern void set_local_network_race_machine_state(int state);
extern void store_challenge_result(void);
extern void set_texture_graphic_time_function(void (*function)(float time));
extern void set_texture_graphic_update_function(void (*function)(void));
extern void set_texture_graphic_current_usage(int x);
extern void update_network_system(float time);
extern NETWORK_SESSION *get_network_session_search_first_session(NETWORK_SESSION_SEARCH *search);
extern void start_network_race(void);
extern void update_network_race_system(void);
extern void set_network_race_session(NETWORK_SESSION *session);
extern NETWORK_SESSION *get_network_race_session(void);
extern NETWORK_SESSION_SEARCH *get_network_race_search(void);
extern void update_network_race_settings(void);
extern void join_network_race_session(int a);
extern void consume_events(void);
extern void enable_all_physics(void);
extern void pre_iterate_physics(void);

int freq_test_finished = 0;
int race_restart = 0;
int next_ui_module = 0;

int goal_skill;
int file_stage;
int challenge_step;
void *goal;
int autosave_return_ui_module;
void *reward;
LINKED_LIST_ELEMENT *current_objective_element;
int current_goal_position;
int collection_count;
int goal_next_stage;
void *reward_2;
int goal_selection;
int goal_event_id;

void gameflow_stage_ui(int ui_module_type);
void update_gameflow_current_stage(int stage, int ui_module, int ui_module_move_type);
void start_challenge_goals(void);
void start_competition_goals(void);
void start_round_goals(void);
void reset_goals(void);
void exit_race_to_frontend(void);
void start_autosave(void);
void start_save(void);
void get_theme_challenge_results(int theme, int *number_of_challenges, int *number_won);
int game_type_has_high_scores(void);

// FUNCTION: 0x49a8e0
void gameflow_manager(void)
{
	int current_module_type;
	int current_stage;
	int second_unlocked;

	if (get_gameflow_pop_events_required())
	{
		pop_events(consume_events);
		set_gameflow_pop_events_required(0);
	}
	update_attract_mode(get_gameflow_current_ui_module_type());
	current_module_type = get_gameflow_current_ui_module_type();
	current_stage = 0;
	if (!get_attract_mode_running())
		current_stage = gameflow->current_stage;
	switch (current_stage)
	{
		case 0:
		case GAMEFLOW_STAGE_RACE:
			break;
		case GAMEFLOW_STAGE_START:
			set_volume_balancing_mode(3);
			set_gameflow_new_render_set_type(8);
			update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_START, MODULE_MOVE_TYPE_FORWARDS);
			set_gameflow_gameflow_type(1);
			set_gameflow_previous_gameflow_type(1);
			break;
		case GAMEFLOW_STAGE_NET_LOBBY:
			if (get_local_network_race_machine())
				update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_NET_LOBBY, MODULE_MOVE_TYPE_FORWARDS);
			break;
		case GAMEFLOW_STAGE_QUICKRACE:
			prepare_race_setup_for_next_race();
			update_gameflow_current_stage(GAMEFLOW_STAGE_RACE_SETUP, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
			reset_gameloop();
			break;
		case GAMEFLOW_STAGE_RACE_SETUP:
			set_gameflow_render_set_type_invalid();
			unload_frontend_sounds();
			initialise_next_race_setup();
			update_gameflow_current_stage(GAMEFLOW_STAGE_RACE_LOAD, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
			race_restart = 0;
			break;
		case GAMEFLOW_STAGE_RACE_LOAD:
			start_ui_module(UI_MODULE_LOADING_RACE, 0);
			if (get_network_race_session())
				set_texture_graphic_time_function(update_network_system);
			set_texture_graphic_current_usage(8);
			set_texture_graphic_time_function(0);
			if (get_network_race_session())
				set_asynchronous_file_mode(update_network_system);
			initialise_race_components(race_restart);
			set_asynchronous_file_mode(0);
			set_linked_list_system_allowed_to_traverse_flag(0);
			stop_ui_module(UI_MODULE_LOADING_RACE);
			pre_iterate_physics();
			set_volume_balancing_mode(2);
			start_ingame_music();
			start_race_intro();
			if (get_gameflow_number_of_players() > 0 && get_network_connection_type())
				set_local_network_race_machine_state(2);
			set_gameflow_new_render_set_type(6);
			reset_gameloop();
			update_gameflow_current_stage(GAMEFLOW_STAGE_RACE, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
			break;
		case GAMEFLOW_STAGE_RACE_ABORT:
			if (!get_ui_error_screen_drawable())
			{
				UI_OBJECT *screen;

				set_gameflow_new_render_set_type(2);
				enable_all_physics();
				exit_race_to_frontend();
				screen = get_ui_screen_stack_head();
				while (screen)
				{
					pop_ui_screen(1);
					screen = get_ui_screen_stack_head();
				}
				update_gameflow_current_stage(GAMEFLOW_STAGE_RACE_EXIT, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
			}
			break;
		case GAMEFLOW_STAGE_RACE_END:
			set_gameflow_new_render_set_type(2);
			set_linked_list_system_allowed_to_traverse_flag(1);
			if (get_replay_mode() == 3 || get_replay_state() == 2)
			{
				int gameflow_type = get_gameflow_gameflow_type();
				int ford_racing_type = get_gameflow_ford_racing_type();

				if (gameflow_type == GAMEFLOW_TYPE_FORD_RACING && ford_racing_type == FORD_RACING_TYPE_COMPETITION)
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_END_OF_ROUND, MODULE_MOVE_TYPE_FORWARDS);
				else
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_RACE_END, MODULE_MOVE_TYPE_FORWARDS);
			}
			else
				update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_RACE_RESULTS, MODULE_MOVE_TYPE_FORWARDS);
			if (get_replay_mode() == 2)
				stop_replay_recording();
			else
				stop_replay_playback();
			reset_gameloop();
			break;
		case GAMEFLOW_STAGE_CHALLENGE_GOALS:
			{
				int number_won;
				int number_of_challenges;
				int theme = ((DATABASE_CAR *)(get_gameflow_current_car_element(0) + 1))->challenge_theme_type;
				int total_won = get_number_of_challenges_won(1);

				get_theme_challenge_results(theme, &number_of_challenges, &number_won);
				if (!goal)
				{
					if (challenge_step == 0)
						goal = find_next_goal(&current_objective_element, goal, GOAL_TYPE_CHALLENGE_POSITION, goal_event_id, current_goal_position, goal_skill);
					else if (challenge_step == 1)
						goal = find_next_goal(&current_objective_element, goal, GOAL_TYPE_CHALLENGE_COUNT, total_won, 0, 0);
					else if (challenge_step == 2)
						goal = find_next_goal(&current_objective_element, goal, GOAL_TYPE_CHALLENGE_THEME, theme, number_of_challenges, number_won);
				}
				if (goal)
				{
					reward = get_next_goal_reward(current_objective_element, reward, goal, 0);
					if (!reward)
					{
						if (challenge_step == 0)
							goal = find_next_goal(&current_objective_element, goal, GOAL_TYPE_CHALLENGE_POSITION, goal_event_id, current_goal_position, goal_skill);
						else if (challenge_step == 1)
							goal = find_next_goal(&current_objective_element, goal, GOAL_TYPE_CHALLENGE_COUNT, total_won, 0, 0);
						else if (challenge_step == 2)
							goal = find_next_goal(&current_objective_element, goal, GOAL_TYPE_CHALLENGE_THEME, theme, number_of_challenges, number_won);
						if (goal)
							reward = get_next_goal_reward(current_objective_element, reward, goal, 0);
					}
				}
				if (!goal)
				{
					if (challenge_step == 0)
					{
						check_current_goals(GOAL_TYPE_CHALLENGE_POSITION, goal_event_id, current_goal_position, goal_skill, goal_selection);
						update_gameflow_current_stage(GAMEFLOW_STAGE_CHALLENGE_GOALS, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
					}
					else if (challenge_step == 1)
					{
						check_current_goals(GOAL_TYPE_CHALLENGE_COUNT, total_won, 0, 0, goal_selection);
						update_gameflow_current_stage(GAMEFLOW_STAGE_CHALLENGE_GOALS, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
					}
					else if (challenge_step == 2)
					{
						check_current_goals(GOAL_TYPE_CHALLENGE_THEME, theme, number_of_challenges, number_won, goal_selection);
						update_gameflow_current_stage(GAMEFLOW_STAGE_COLLECTION_GOALS, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
					}
					challenge_step++;
				}
				else
				{
					if (reward)
						update_gameflow_current_stage(GAMEFLOW_STAGE_REWARD, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
					else
					{
						set_gameflow_first_reward(reward);
						set_gameflow_second_reward(reward_2);
						update_gameflow_current_stage(GAMEFLOW_STAGE_COLLECTION_GOALS, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
					}
				}
			}
			break;
		case GAMEFLOW_STAGE_ROUND_GOALS:
			if (!goal)
				goal = find_next_goal(&current_objective_element, goal, GOAL_TYPE_COMPETITION_ROUND_POSITION, goal_event_id, current_goal_position, 0);
			if (goal)
			{
				reward = get_next_goal_reward(current_objective_element, reward, goal, 0);
				if (!reward)
				{
					goal = find_next_goal(&current_objective_element, goal, GOAL_TYPE_COMPETITION_ROUND_POSITION, goal_event_id, current_goal_position, 0);
					if (goal)
						reward = get_next_goal_reward(current_objective_element, reward, goal, 0);
				}
			}
			if (!goal)
			{
				check_current_goals(GOAL_TYPE_COMPETITION_ROUND_POSITION, goal_event_id, current_goal_position, 0, goal_selection);
				advance_competition_stage();
				update_competition_table();
				set_gameflow_new_render_set_type(2);
				resume_all_sound_groups();
				update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_COMPETITION_STATUS, MODULE_MOVE_TYPE_FORWARDS);
			}
			else if (reward)
				update_gameflow_current_stage(GAMEFLOW_STAGE_REWARD, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
			else
			{
				set_gameflow_first_reward(reward);
				set_gameflow_second_reward(reward_2);
				advance_competition_stage();
				update_competition_table();
				set_gameflow_new_render_set_type(2);
				resume_all_sound_groups();
				update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_COMPETITION_STATUS, MODULE_MOVE_TYPE_FORWARDS);
			}
			break;
		case GAMEFLOW_STAGE_COMPETITION_GOALS:
			if (!goal)
				goal = find_next_goal(&current_objective_element, goal, GOAL_TYPE_COMPETITION_POSITION, goal_event_id, current_goal_position, 0);
			if (goal)
			{
				reward = get_next_goal_reward(current_objective_element, reward, goal, 0);
				if (!reward)
				{
					goal = find_next_goal(&current_objective_element, goal, GOAL_TYPE_COMPETITION_POSITION, goal_event_id, current_goal_position, 0);
					if (goal)
						reward = get_next_goal_reward(current_objective_element, reward, goal, 0);
				}
			}
			if (!goal)
			{
				check_current_goals(GOAL_TYPE_COMPETITION_POSITION, goal_event_id, current_goal_position, 0, goal_selection);
				update_gameflow_current_stage(GAMEFLOW_STAGE_COLLECTION_GOALS, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
			}
			else if (reward)
				update_gameflow_current_stage(GAMEFLOW_STAGE_REWARD, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
			else
			{
				set_gameflow_first_reward(reward);
				set_gameflow_second_reward(reward_2);
				update_gameflow_current_stage(GAMEFLOW_STAGE_COLLECTION_GOALS, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
			}
			break;
		case GAMEFLOW_STAGE_COLLECTION_GOALS:
			{
				int cups;
				int tokens;
				int shields;

				goal_next_stage = GAMEFLOW_STAGE_COLLECTION_GOALS;
				cups = get_number_of_unlocked_rewards(REWARD_TYPE_CUP);
				tokens = get_number_of_unlocked_rewards(REWARD_TYPE_TOKEN);
				shields = get_number_of_unlocked_rewards(REWARD_TYPE_SHIELD);
				if (!goal)
				{
					if (collection_count == 0)
						goal = find_next_goal(&current_objective_element, goal, GOAL_TYPE_TOKEN_COUNT, tokens, 0, 0);
					else if (collection_count == 1)
						goal = find_next_goal(&current_objective_element, goal, GOAL_TYPE_CUP_AND_TOKEN_COUNT, cups, tokens, 0);
					else if (collection_count == 2)
						goal = find_next_goal(&current_objective_element, goal, GOAL_TYPE_SHIELD_COUNT, shields, 0, 0);
				}
				if (goal)
				{
					reward = get_next_goal_reward(current_objective_element, reward, goal, 0);
					if (!reward)
					{
						if (collection_count == 0)
							goal = find_next_goal(&current_objective_element, goal, GOAL_TYPE_TOKEN_COUNT, tokens, 0, 0);
						else if (collection_count == 1)
							goal = find_next_goal(&current_objective_element, goal, GOAL_TYPE_CUP_AND_TOKEN_COUNT, cups, tokens, 0);
						else if (collection_count == 2)
							goal = find_next_goal(&current_objective_element, goal, GOAL_TYPE_SHIELD_COUNT, shields, 0, 0);
						if (goal)
							reward = get_next_goal_reward(current_objective_element, reward, goal, 0);
					}
				}
				if (!goal)
				{
					if (collection_count == 0)
					{
						check_current_goals(GOAL_TYPE_TOKEN_COUNT, tokens, 0, 0, goal_selection);
						update_gameflow_current_stage(GAMEFLOW_STAGE_COLLECTION_GOALS, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
					}
					else if (collection_count == 1)
					{
						check_current_goals(GOAL_TYPE_CUP_AND_TOKEN_COUNT, cups, tokens, 0, goal_selection);
						update_gameflow_current_stage(GAMEFLOW_STAGE_COLLECTION_GOALS, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
					}
					else if (collection_count == 2)
					{
						check_current_goals(GOAL_TYPE_SHIELD_COUNT, shields, 0, 0, goal_selection);
						update_gameflow_current_stage(GAMEFLOW_STAGE_GOALS_END, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
					}
					collection_count++;
				}
				else
				{
					if (reward)
						update_gameflow_current_stage(GAMEFLOW_STAGE_REWARD, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
					else
					{
						set_gameflow_first_reward(reward);
						set_gameflow_second_reward(reward_2);
						update_gameflow_current_stage(GAMEFLOW_STAGE_GOALS_END, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
					}
				}
			}
			break;
		case GAMEFLOW_STAGE_REWARD:
			{
				int index;
				int type;
				int number_of_levels = get_goal_number_of_levels(goal);
				int unlocked;

				get_reward(reward, &index, &type);
				second_unlocked = 1;
				unlocked = get_reward_unlocked(type, index);
				if (number_of_levels == 2)
				{
					reward_2 = get_next_goal_reward(current_objective_element, reward, goal, 1);
					get_reward(reward_2, &index, &type);
					second_unlocked = get_reward_unlocked(type, index);
				}
				if (type == REWARD_TYPE_LIVERY)
				{
					DATABASE_CAR *car = (DATABASE_CAR *)(get_linked_list_element_from_id(get_car_database(), index) + 1);

					if (car->number_of_liveries == 1)
						unlocked = 1;
				}
				if (!unlocked || !second_unlocked)
				{
					set_gameflow_first_reward(0);
					set_gameflow_second_reward(0);
					if (!unlocked)
						set_gameflow_first_reward(reward);
					if (!second_unlocked)
						set_gameflow_second_reward(reward_2);
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_REWARDS, MODULE_MOVE_TYPE_FORWARDS);
				}
				else
					update_gameflow_current_stage(goal_next_stage, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
			}
			break;
		case GAMEFLOW_STAGE_GOALS_END:
			if (get_gameflow_ford_racing_type() == FORD_RACING_TYPE_CHALLENGE)
				update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_RACE_END, MODULE_MOVE_TYPE_FORWARDS);
			else
			{
				exit_race_to_frontend();
				update_gameflow_current_stage(GAMEFLOW_STAGE_RACE_EXIT, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
			}
			start_autosave();
			set_gameflow_new_render_set_type(2);
			break;
		case GAMEFLOW_STAGE_RACE_REPLAY:
			update_gameflow_current_stage(GAMEFLOW_STAGE_RACE_RESTART, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
			set_replay_state(1);
			break;
		case GAMEFLOW_STAGE_RACE_RESTART:
			set_linked_list_system_allowed_to_traverse_flag(1);
			race_restart = 1;
			deinitialise_race_components(race_restart);
			deinitialise_game_events();
			enable_all_physics();
			set_gameflow_new_render_set_type(2);
			stop_music_track();
			update_gameflow_current_stage(GAMEFLOW_STAGE_RACE_LOAD, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
			break;
		case GAMEFLOW_STAGE_NEXT_ROUND:
			exit_race_to_frontend();
			if (competition_has_more_stages())
			{
				set_up_competition_race();
				update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_ROUND_INTRO, MODULE_MOVE_TYPE_FORWARDS);
				reset_gameloop();
			}
			else
			{
#line 1098 "\fr3\source\game\gf_manag.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("I don't believe it can ever get here! TG");
				update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_COMPETITION_SELECT, MODULE_MOVE_TYPE_FORWARDS);
			}
			break;
		case GAMEFLOW_STAGE_RACE_EXIT:
			switch (get_gameflow_gameflow_type())
			{
				case 1:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_GAME_FLOW, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case GAMEFLOW_TYPE_FORD_RACING:
					{
						int ford_racing_type = get_gameflow_ford_racing_type();

						switch (ford_racing_type)
						{
							case FORD_RACING_TYPE_COMPETITION:
								update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_COMPETITION_SELECT, MODULE_MOVE_TYPE_FORWARDS);
								break;
							case FORD_RACING_TYPE_COLLECTION:
								update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_COLLECTION_MODE, MODULE_MOVE_TYPE_FORWARDS);
								break;
							case FORD_RACING_TYPE_CHALLENGE:
								update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_CHALLENGE_SELECT, MODULE_MOVE_TYPE_FORWARDS);
								break;
							default:
#line 1180 "\fr3\source\game\gf_manag.c"
								set_error_location(__FILE__, __LINE__, 0);
								error_printf("Illegal ford_racing_type: %d", ford_racing_type);
								break;
						}
					}
					break;
				case GAMEFLOW_TYPE_MULTIPLAYER:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_MULTIPLAYER_MODE, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case GAMEFLOW_TYPE_NETWORK:
					if (get_network_race_session())
					{
						update_network_race_settings();
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_NET_LOBBY, MODULE_MOVE_TYPE_FORWARDS);
					}
					else
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_GAME_FLOW, MODULE_MOVE_TYPE_FORWARDS);
					break;
				default:
#line 1230 "\fr3\source\game\gf_manag.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Illegal gameflow_type at race end: %d", get_gameflow_gameflow_type());
					break;
			}
			break;
		case GAMEFLOW_STAGE_TITLE:
			update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_START, MODULE_MOVE_TYPE_FORWARDS);
			break;
		case GAMEFLOW_STAGE_UI:
			gameflow_stage_ui(current_module_type);
			break;
		default:
#line 1260 "\fr3\source\game\gf_manag.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("GF_MANAGER: Unknown stage type %d", get_gameflow_current_stage());
			break;
	}
	update_gameflow_render_set_type();
	if (freq_test_finished)
		freq_test_finished = 0;
}

// FUNCTION: 0x49b790
void gameflow_stage_ui(int ui_module_type)
{
	int game_flow_ui_state = get_game_flow_ui_module_state();
	int current_stage = get_gameflow_current_stage();

	if (game_flow_ui_state == 3)
	{
		start_ui_module(ui_module_type, &gameflow->ui_data_output);
		ui_allow_back_event_flag = 1;
		if (ui_module_type == UI_MODULE_LANGUAGE || ui_module_type == UI_MODULE_SCREEN_FREQUENCY || ui_module_type == UI_MODULE_START || ui_module_type == UI_MODULE_DRIVER_SELECT || ui_module_type == UI_MODULE_RACE_RESULTS || ui_module_type == UI_MODULE_REWARDS || ui_module_type == UI_MODULE_DRIVER_NAME_ENTRY || ui_module_type == UI_MODULE_HIGH_SCORE_NAME_ENTRY || ui_module_type == UI_MODULE_HIGH_SCORE_TABLE || ui_module_type == UI_MODULE_COMPETITION_INTRO || ui_module_type == UI_MODULE_ROUND_INTRO || ui_module_type == UI_MODULE_ROUND_RESULTS || ui_module_type == UI_MODULE_COMPETITION_STATUS || ui_module_type == UI_MODULE_COMPETITION_RESULTS || ui_module_type == UI_MODULE_END_OF_ROUND || ui_module_type == UI_MODULE_END_OF_COMPETITION_SEQUENCE || ui_module_type == UI_MODULE_END_OF_ALL_COMPETITIONS || ui_module_type == UI_MODULE_DRIVER_RATING || ui_module_type == UI_MODULE_RACE_END)
			ui_allow_back_event_flag = 0;
		switch (ui_module_type)
		{
			case UI_MODULE_NET_CAR_SELECT:
				set_local_network_race_machine_state(1);
				break;
			case UI_MODULE_NET_ALTER_SETTINGS:
				set_local_network_race_machine_state(4);
				break;
		}
	}
	else if (game_flow_ui_state == 2)
	{
		stop_ui_module(ui_module_type);
		if (next_ui_module)
		{
			update_gameflow_current_stage(GAMEFLOW_STAGE_UI, next_ui_module, MODULE_MOVE_TYPE_FORWARDS);
			next_ui_module = 0;
		}
		else
		{
			interpret_ui_output(ui_module_type);
			switch (ui_module_type)
			{
				case UI_MODULE_CAR_SELECT:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_TRACK_SELECT, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_LANGUAGE:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_START, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_SCREEN_FREQUENCY:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_START, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_START:
					initialise_gameflow_previous_ui_modules();
					if (get_current_driver_profile_index() >= 0)
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_GAME_FLOW, MODULE_MOVE_TYPE_FORWARDS);
					else
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_FILE_LOAD_AT_BOOTUP, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_NET_SEARCH:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_GAME_FLOW, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_FILE_LOAD:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_DRIVER_SELECT, MODULE_MOVE_TYPE_FORWARDS_WITHOUT_STORING);
					break;
				case UI_MODULE_FILE_LOAD_AT_BOOTUP:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_DRIVER_SELECT, MODULE_MOVE_TYPE_FORWARDS_WITHOUT_STORING);
					break;
				case UI_MODULE_FILE_AUTOSAVE:
					update_gameflow_current_stage(file_stage, autosave_return_ui_module, MODULE_MOVE_TYPE_BACKWARDS);
					break;
				case UI_MODULE_FILE_SAVE:
					update_gameflow_current_stage(file_stage, autosave_return_ui_module, MODULE_MOVE_TYPE_BACKWARDS);
					break;
				case UI_MODULE_DRIVER_NAME_ENTRY:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_DRIVER_SETTINGS, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_DRIVER_RATING:
					resume_all_sound_groups();
					switch (get_gameflow_ford_racing_type())
					{
						case FORD_RACING_TYPE_CHALLENGE:
							start_challenge_goals();
							update_gameflow_current_stage(GAMEFLOW_STAGE_CHALLENGE_GOALS, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
							break;
						case FORD_RACING_TYPE_COMPETITION:
							start_competition_goals();
							update_gameflow_current_stage(GAMEFLOW_STAGE_COMPETITION_GOALS, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
							break;
						default:
#line 1560 "\fr3\source\game\gf_manag.c"
							set_error_location(__FILE__, __LINE__, 0);
							error_printf("Unhandled ford racing type %d");
							break;
					}
					break;
				case UI_MODULE_DRIVER_SETTINGS:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_GAME_FLOW, MODULE_MOVE_TYPE_FORWARDS);
					start_autosave();
					break;
				case UI_MODULE_DRIVER_SELECT:
					if (get_current_driver_profile_valid())
						restore_completed_goals(get_current_driver_profile_index());
					break;
				case UI_MODULE_GAME_FLOW:
					if (get_gameflow_auto_save_required())
						start_autosave();
					break;
				case UI_MODULE_OPTIONS_AUDIO:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_OPTIONS, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_OPTIONS_CREDITS:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_OPTIONS, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_OPTIONS_GAME:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_OPTIONS, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_OPTIONS_CONTROLS_CALIBRATION:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_OPTIONS_CONTROLS_STEERING_WHEEL, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_OPTIONS_CONTROLS_PLAYER:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_OPTIONS_CONTROLS_TYPE, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_POSITION_SCREEN:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_OPTIONS_DISPLAY, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_COLLECTION_MODE:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_CAR_SELECT, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_MULTIPLAYER_MODE:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_CAR_SELECT, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_COLLECTION_STATUS:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_DRIVER_DETAILS, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_DRIVER_RECORDS:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_DRIVER_DETAILS, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_DRIVER_STATS:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_DRIVER_DETAILS, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_TROPHY_COLLECTION:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_DRIVER_DETAILS, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_COMPETITION_CAR_SELECT:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_COMPETITION_INTRO, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_COMPETITION_SELECT:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_COMPETITION_DESCRIPTION, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_COMPETITION_DESCRIPTION:
					if (get_competition_current_stage() > 0)
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_ROUND_INTRO, MODULE_MOVE_TYPE_FORWARDS);
					else
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_COMPETITION_CAR_SELECT, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_COMPETITION_INTRO:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_ROUND_INTRO, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_CHALLENGE_SELECT:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_INSTRUCTIONS, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_INSTRUCTIONS:
					update_gameflow_current_stage(GAMEFLOW_STAGE_RACE_SETUP, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
					reset_gameloop();
					break;
				case UI_MODULE_RACE_OPTIONS:
					update_gameflow_current_stage(GAMEFLOW_STAGE_RACE_SETUP, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
					reset_gameloop();
					break;
				case UI_MODULE_ROUND_INTRO:
					update_gameflow_current_stage(GAMEFLOW_STAGE_RACE_SETUP, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
					reset_gameloop();
					break;
				case UI_MODULE_TRACK_SELECT:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_RACE_OPTIONS, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_RACE_RESULTS:
					{
						int gameflow_type = get_gameflow_gameflow_type();
						int ford_racing_type = get_gameflow_ford_racing_type();

						switch (gameflow_type)
						{
							case 1:
							case GAMEFLOW_TYPE_MULTIPLAYER:
								update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_RACE_END, MODULE_MOVE_TYPE_FORWARDS);
								start_autosave();
								set_driver_profile_item_used_before(4, 1);
								break;
							case GAMEFLOW_TYPE_NETWORK:
								calculate_online_result();
								exit_race_to_frontend();
								update_gameflow_current_stage(GAMEFLOW_STAGE_RACE_EXIT, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
								break;
							case GAMEFLOW_TYPE_FORD_RACING:
								switch (ford_racing_type)
								{
									case FORD_RACING_TYPE_COMPETITION:
										update_competition_stage_positions();
										update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_ROUND_RESULTS, MODULE_MOVE_TYPE_FORWARDS);
										set_driver_profile_item_used_before(3, 1);
										break;
									case FORD_RACING_TYPE_COLLECTION:
										if (game_type_has_high_scores())
											update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_HIGH_SCORE_TABLE, MODULE_MOVE_TYPE_FORWARDS);
										else
										{
											update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_RACE_END, MODULE_MOVE_TYPE_FORWARDS);
											start_autosave();
										}
										set_driver_profile_item_used_before(2, 1);
										break;
									case FORD_RACING_TYPE_CHALLENGE:
										if (game_type_has_high_scores())
											update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_HIGH_SCORE_TABLE, MODULE_MOVE_TYPE_FORWARDS);
										else if (check_result_improved())
										{
											resume_all_sound_groups();
											update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_DRIVER_RATING, MODULE_MOVE_TYPE_FORWARDS);
										}
										else
										{
											store_challenge_result();
											start_challenge_goals();
											update_gameflow_current_stage(GAMEFLOW_STAGE_CHALLENGE_GOALS, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
										}
										set_driver_profile_item_used_before(1, 1);
										break;
									default:
#line 2035 "\fr3\source\game\gf_manag.c"
										set_error_location(__FILE__, __LINE__, 0);
										error_printf("Unhandled ford racing type");
										break;
								}
								break;
						}
					}
					break;
				case UI_MODULE_HIGH_SCORE_TABLE:
					{
						int ford_racing_type = get_gameflow_ford_racing_type();

						switch (ford_racing_type)
						{
							case FORD_RACING_TYPE_COMPETITION:
								update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_END_OF_ROUND, MODULE_MOVE_TYPE_FORWARDS);
								start_autosave();
								break;
							case FORD_RACING_TYPE_COLLECTION:
								update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_RACE_END, MODULE_MOVE_TYPE_FORWARDS);
								start_autosave();
								break;
							case FORD_RACING_TYPE_CHALLENGE:
								if (check_result_improved())
								{
									resume_all_sound_groups();
									update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_DRIVER_RATING, MODULE_MOVE_TYPE_FORWARDS);
								}
								else
								{
									store_challenge_result();
									start_challenge_goals();
									update_gameflow_current_stage(GAMEFLOW_STAGE_CHALLENGE_GOALS, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
								}
								break;
							default:
#line 2124 "\fr3\source\game\gf_manag.c"
								set_error_location(__FILE__, __LINE__, 0);
								error_printf("Unhandled ford racing type %d", ford_racing_type);
								break;
						}
					}
					break;
				case UI_MODULE_HIGH_SCORE_NAME_ENTRY:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_HIGH_SCORE_TABLE, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_REWARDS:
					update_gameflow_current_stage(goal_next_stage, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_NET_ALTER_SETTINGS:
					set_local_network_race_machine_state(5);
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_NET_LOBBY, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_NET_CAR_SELECT:
					set_local_network_race_machine_state(5);
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_NET_LOBBY, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_NET_CREATE:
					update_gameflow_current_stage(GAMEFLOW_STAGE_NET_LOBBY, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_NET_GAMES:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_NET_LOBBY, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_NET_POSITIONS:
					exit_race_to_frontend();
					update_gameflow_current_stage(GAMEFLOW_STAGE_RACE_EXIT, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_NET_QUICK_SEARCH:
					{
						int failed = 0;
						NETWORK_SESSION_SEARCH *search = get_network_race_search();

						if (search)
						{
							if (get_network_session_search_number_of_sessions(search))
							{
								set_network_race_session(get_network_session_search_first_session(search));
								join_network_race_session(0);
								start_network_race();
								update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_NET_CONNECTING_TO_SERVER, MODULE_MOVE_TYPE_FORWARDS);
							}
							else
								failed = 1;
						}
						else
							failed = 1;
						if (failed)
							update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_NET_MENU, MODULE_MOVE_TYPE_FORWARDS);
					}
					break;
				case UI_MODULE_NET_OPTI_SEARCH_SETTINGS:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_NET_OPTI_SEARCH, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_NET_OPTI_SEARCH:
					{
						int failed = 0;
						NETWORK_SESSION_SEARCH *search = get_network_race_search();

						if (search)
						{
							if (get_network_session_search_number_of_sessions(search))
							{
								update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_NET_OPTI_MATCH_LIST, MODULE_MOVE_TYPE_FORWARDS);
							}
							else
								failed = 1;
						}
						else
							failed = 1;
						if (failed)
							update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_NET_MENU, MODULE_MOVE_TYPE_FORWARDS);
					}
					break;
				case UI_MODULE_NET_OPTI_MATCH_LIST:
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_NET_CONNECTING_TO_SERVER, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_NET_CONNECTING_TO_SERVER:
					switch (get_network_state())
					{
						case 1:
						case 8:
							update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_NET_MENU, MODULE_MOVE_TYPE_FORWARDS);
							break;
						default:
#line 2508 "\fr3\source\game\gf_manag.c"
							set_error_location(__FILE__, __LINE__, 0);
							error_printf("gf_manag.c: not a handled net_session_state in UI_MODULE_NET_CONNECTING_TO_SERVER");
							break;
						case 5:
							set_gameflow_gameflow_type(GAMEFLOW_TYPE_NETWORK);
							update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_NET_LOBBY, MODULE_MOVE_TYPE_FORWARDS);
							break;
					}
					break;
				case UI_MODULE_ROUND_RESULTS:
					start_round_goals();
					update_gameflow_current_stage(GAMEFLOW_STAGE_ROUND_GOALS, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_COMPETITION_STATUS:
					if (game_type_has_high_scores())
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_HIGH_SCORE_TABLE, MODULE_MOVE_TYPE_FORWARDS);
					else
					{
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_END_OF_ROUND, MODULE_MOVE_TYPE_FORWARDS);
						start_autosave();
					}
					break;
				case UI_MODULE_COMPETITION_RESULTS:
					pause_all_sound_groups();
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_END_OF_COMPETITION_SEQUENCE, MODULE_MOVE_TYPE_FORWARDS);
					break;
				case UI_MODULE_END_OF_ROUND:
					if (get_gameflow_auto_save_required())
						start_autosave();
					if (get_gameflow_save_required())
						start_save();
					break;
				case UI_MODULE_END_OF_COMPETITION_SEQUENCE:
					if (get_number_of_unlocked_rewards(3) == get_number_of_rewards(3))
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_END_OF_ALL_COMPETITIONS, MODULE_MOVE_TYPE_FORWARDS);
					else if (check_result_improved())
					{
						resume_all_sound_groups();
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_DRIVER_RATING, MODULE_MOVE_TYPE_FORWARDS);
					}
					else
					{
						pause_all_sound_groups();
						update_competition_results();
						start_competition_goals();
						update_gameflow_current_stage(GAMEFLOW_STAGE_COMPETITION_GOALS, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
					}
					break;
				case UI_MODULE_END_OF_ALL_COMPETITIONS:
					if (check_result_improved())
					{
						pause_all_sound_groups();
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_DRIVER_RATING, MODULE_MOVE_TYPE_FORWARDS);
					}
					else
					{
						update_competition_results();
						start_competition_goals();
						update_gameflow_current_stage(GAMEFLOW_STAGE_COMPETITION_GOALS, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_FORWARDS);
					}
					break;
				case UI_MODULE_DRIVER_DETAILS:
				case UI_MODULE_GAME_FLOW_MULTIPLAYER:
				case UI_MODULE_NET_LOBBY:
				case UI_MODULE_NET_MENU:
				case UI_MODULE_NET_QUICK_MATCH:
				case UI_MODULE_OPTIONS:
				case UI_MODULE_OPTIONS_CONTROLS_BUTTON_CONFIG:
				case UI_MODULE_OPTIONS_CONTROLS_STEERING_WHEEL:
				case UI_MODULE_OPTIONS_CONTROLS_TYPE:
				case UI_MODULE_OPTIONS_DISPLAY:
				case UI_MODULE_PAUSE_INSTRUCTIONS:
				case UI_MODULE_PAUSE_OPTIONS_PLAYER_1:
				case UI_MODULE_PAUSE_OPTIONS_PLAYER_2:
				case UI_MODULE_RACE_END:
				case UI_MODULE_SINGLEPLAYER_MODE:
				case UI_MODULE_DRIVERP_HIGH_SCORES:
				case UI_MODULE_ENTER_GAME_SERVER:
					break;
				default:
#line 2692 "\fr3\source\game\gf_manag.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("GF_MANAGER: Unknown stage type %d", get_gameflow_current_stage());
					break;
			}
		}
	}
	else if (game_flow_ui_state == 1)
	{
		stop_ui_module(ui_module_type);
		switch (ui_module_type)
		{
			case UI_MODULE_GAME_FLOW:
				if (get_attract_mode_running())
					stop_music_track();
				update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_START, MODULE_MOVE_TYPE_FORWARDS);
				break;
			case UI_MODULE_OPTIONS:
				update_gameflow_current_stage(GAMEFLOW_STAGE_UI, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_BACKWARDS);
				if (get_gameflow_auto_save_required())
					start_autosave();
				set_gameflow_gameflow_type(get_gameflow_previous_gameflow_type());
				break;
			case UI_MODULE_NET_ALTER_SETTINGS:
			case UI_MODULE_NET_CAR_SELECT:
				set_local_network_race_machine_state(5);
				update_gameflow_current_stage(GAMEFLOW_STAGE_UI, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_BACKWARDS);
				break;
			default:
				update_gameflow_current_stage(GAMEFLOW_STAGE_UI, eUI_MODULE_INVALID, MODULE_MOVE_TYPE_BACKWARDS);
				break;
		}
	}
}

// FUNCTION: 0x49c190
void update_gameflow_current_stage(int stage, int ui_module, int ui_module_move_type)
{
	int current_ui_module;

	gameflow->last_ui_module_move_type = ui_module_move_type;
	set_gameflow_current_stage(stage);
	current_ui_module = get_gameflow_current_ui_module_type();
	if (ui_module_move_type == MODULE_MOVE_TYPE_FORWARDS || ui_module_move_type == MODULE_MOVE_TYPE_FORWARDS_WITHOUT_STORING)
	{
		if (ui_module)
		{
			if (!get_ui_module_already_in_previous_ui_modules(ui_module))
			{
				if (ui_module_move_type != MODULE_MOVE_TYPE_FORWARDS_WITHOUT_STORING)
					add_gameflow_previous_ui_module(current_ui_module);
				set_gameflow_current_ui_module(ui_module);
			}
			else
				set_gameflow_current_ui_module_to_previous_instance(ui_module);
		}
	}
	else if (ui_module_move_type == MODULE_MOVE_TYPE_BACKWARDS)
	{
		if (current_ui_module == UI_MODULE_PAUSE_OPTIONS_PLAYER_1 || current_ui_module == UI_MODULE_PAUSE_OPTIONS_PLAYER_2)
			gameflow_unpause_race_for_exit();
		else
			set_gameflow_current_ui_module_to_previous();
	}
	else
	{
#line 2827 "\fr3\source\game\gf_manag.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Illegal ui_module_move_type %d", ui_module_move_type);
	}
}

// FUNCTION: 0x49c230
void set_next_ui_module(int ui_module)
{
	next_ui_module = ui_module;
	set_game_flow_ui_module_state(2);
}

// FUNCTION: 0x49c240
void start_challenge_goals(void)
{
	RACE_RESULTS *results;

	goal_event_id = -1;
	results = get_gameflow_race_results_ptr();
	current_goal_position = 6;
	if (results->player_won)
		current_goal_position = 1;
	goal_skill = get_game_skill_level();
	goal_next_stage = GAMEFLOW_STAGE_CHALLENGE_GOALS;
	reset_goals();
	set_gameflow_new_render_set_type(8);
	pause_all_sound_groups();
}

// FUNCTION: 0x49c2a0
void set_goal_selection(int level)
{
	goal_selection = level;
}

// FUNCTION: 0x49c2b0
void start_competition_goals(void)
{
	goal_event_id = get_gameflow_current_competition_id();
	current_goal_position = get_competition_table_position(get_competition_number_of_cars());
	goal_next_stage = GAMEFLOW_STAGE_COMPETITION_GOALS;
	reset_goals();
	set_gameflow_new_render_set_type(8);
	pause_all_sound_groups();
}

// FUNCTION: 0x49c2f0
void start_round_goals(void)
{
	goal_event_id = get_gameflow_current_competition_id();
	current_goal_position = get_competition_position(get_competition_number_of_cars());
	goal_next_stage = GAMEFLOW_STAGE_ROUND_GOALS;
	reset_goals();
	set_gameflow_new_render_set_type(8);
	pause_all_sound_groups();
}

// FUNCTION: 0x49c330
void reset_goals(void)
{
	goal = 0;
	reward = 0;
	reward_2 = 0;
	goal_selection = 0;
	collection_count = 0;
	current_objective_element = 0;
	challenge_step = 0;
}

// FUNCTION: 0x49c360
void exit_race_to_frontend(void)
{
	stop_music_track();
	race_restart = 0;
	start_ui_module(UI_MODULE_LOADING_RACE, 0);
	deinitialise_race_components(race_restart);
	deinitialise_game_events();
	if (get_network_race_session())
	{
		set_texture_graphic_time_function(update_network_system);
		if (get_network_connection_type() == 1)
			set_texture_graphic_update_function(update_network_race_system);
	}
	set_texture_graphic_current_usage(1);
	set_texture_graphic_time_function(0);
	set_texture_graphic_update_function(0);
	stop_ui_module(UI_MODULE_LOADING_RACE);
	reset_gameflow_race_setups();
	load_frontend_sounds();
	start_frontend_music();
}

// FUNCTION: 0x49c3f0
void start_autosave(void)
{
	file_stage = get_gameflow_current_stage();
	autosave_return_ui_module = get_gameflow_current_ui_module_type();
	if (get_autosave_enabled())
		update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_FILE_AUTOSAVE, MODULE_MOVE_TYPE_FORWARDS);
}

// FUNCTION: 0x49c430
void start_save(void)
{
	file_stage = get_gameflow_current_stage();
	autosave_return_ui_module = get_gameflow_current_ui_module_type();
	update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_FILE_SAVE, MODULE_MOVE_TYPE_FORWARDS);
}

// FUNCTION: 0x49c460
void get_theme_challenge_results(int theme, int *number_of_challenges, int *number_won)
{
	LINKED_LIST_ELEMENT *element = get_car_database()->first_element;
	int won = 0;
	int number = 0;

	while (element)
	{
		DATABASE_CAR *car = (DATABASE_CAR *)((unsigned int)element + sizeof(LINKED_LIST_ELEMENT));

		if (theme == car->challenge_theme_type)
		{
			number++;
			if (get_challenge_result(element->element_id) > 0)
				won++;
		}
		element = element->next;
	}
	*number_of_challenges = number;
	*number_won = won;
}

// FUNCTION: 0x49c4c0
int game_type_has_high_scores(void)
{
	int game_type = get_gameflow_gameplay_type();

	if (game_type == GAME_TYPE_RACING || game_type == GAME_TYPE_ELIMINATION || game_type == GAME_TYPE_TIMEATTACK || game_type == GAME_TYPE_DUEL)
		return 1;
	return 0;
}
