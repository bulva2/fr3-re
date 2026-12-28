/* Getters and setters of the game flow's state. FR2 has the same file with most of these functions; its name is unknown there and in
   the exe, the name here is ours. Functions that other files still call by address keep their func_ names. */

#include <string.h>

#include <ent_data.h>
#include <entity.h>
#include <gf_funcs.h>

#define GAMEFLOW_TYPE_FORD_RACING 2

/* see race_state_type_names */
#define RACE_STATE_TYPE_RUNNING 3
#define RACE_STATE_TYPE_WAITING_TO_START 6

extern void reset_race_setup(RACE_SETUP *setup);

// FUNCTION: 0x49c4f0
RACE_SETUP *get_gameflow_race_setup(void)
{
	return &gameflow->race_setup;
}

// FUNCTION: 0x49c500
RACE_SETUP *get_gameflow_next_race_setup(void)
{
	return &gameflow->next_race_setup;
}

// FUNCTION: 0x49c510
void copy_gameflow_next_race_setup(void)
{
	memcpy(&gameflow->race_setup, &gameflow->next_race_setup, sizeof(RACE_SETUP));
	memset(&gameflow->next_race_setup, 0, sizeof(RACE_SETUP));
}

// FUNCTION: 0x49c550
void reset_gameflow_race_setups(void)
{
	reset_race_setup(&gameflow->race_setup);
	reset_race_setup(&gameflow->next_race_setup);
}

// FUNCTION: 0x49c570
float get_gameflow_race_setup_unknown_2c(void)
{
	return gameflow->race_setup.data_2c;
}

// FUNCTION: 0x49c580
char *get_gameflow_track_name(void)
{
	return gameflow->race_setup.track_name;
}

// FUNCTION: 0x49c590
char *get_gameflow_track_filename(void)
{
	return gameflow->race_setup.track_name;
}

// FUNCTION: 0x49c5a0
int get_gameflow_gameplay_type(void)
{
	return gameflow->race_setup.gameplay_type;
}

// FUNCTION: 0x49c5b0
int get_gameflow_number_of_laps(void)
{
	return gameflow->race_setup.number_of_laps;
}

// FUNCTION: 0x49c5c0
int get_gameflow_number_of_players(void)
{
	return gameflow->race_setup.number_of_players;
}

// FUNCTION: 0x49c5d0
int get_gameflow_number_of_triggers(void)
{
	return gameflow->race_setup.number_of_triggers;
}

// FUNCTION: 0x49c5e0
int get_gameflow_number_of_cars(void)
{
	return gameflow->race_setup.number_of_participants;
}

// FUNCTION: 0x49c5f0
int get_gameflow_number_of_bonuses(void)
{
	return gameflow->race_setup.number_of_bonuses;
}

// FUNCTION: 0x49c600
int get_gameflow_number_of_gates(void)
{
	return gameflow->race_setup.number_of_gates;
}

// FUNCTION: 0x49c610
int get_gameflow_gameflow_type(void)
{
	return gameflow->gameflow_type;
}

// FUNCTION: 0x49c620
int get_gameflow_previous_gameflow_type(void)
{
	return gameflow->previous_gameflow_type;
}

// FUNCTION: 0x49c630
int get_gameflow_ford_racing_type(void)
{
	if (gameflow->gameflow_type == GAMEFLOW_TYPE_FORD_RACING)
		return gameflow->ford_racing_type;
	return 0;
}

// FUNCTION: 0x49c650
int get_gameflow_current_stage(void)
{
	return gameflow->current_stage;
}

// FUNCTION: 0x49c660
int get_gameflow_race_state(void)
{
	return gameflow->race_state;
}

// FUNCTION: 0x49c670
void set_gameflow_race_state(int race_state)
{
	gameflow->race_state = race_state;
}

// FUNCTION: 0x49c680
int get_gameflow_current_ui_module_type(void)
{
	return gameflow->current_ui_module;
}

// FUNCTION: 0x49c690
int get_gameflow_number_of_previous_ui_modules(void)
{
	return gameflow->number_of_previous_ui_modules;
}

// FUNCTION: 0x49c6a0
int get_last_ui_module_move_type(void)
{
	return gameflow->last_ui_module_move_type;
}

// FUNCTION: 0x49c6b0
void set_last_ui_module_move_type(int move_type)
{
	gameflow->last_ui_module_move_type = move_type;
}

// FUNCTION: 0x49c6c0
int get_gameflow_stored_render_set_type(void)
{
	return gameflow->stored_render_set_type;
}

// FUNCTION: 0x49c6d0
void set_gameflow_first_reward(void *reward)
{
	gameflow->rewards[0] = reward;
}

// FUNCTION: 0x49c6e0
void *get_gameflow_first_reward(void)
{
	return gameflow->rewards[0];
}

// FUNCTION: 0x49c6f0
void set_gameflow_second_reward(void *reward)
{
	gameflow->rewards[1] = reward;
}

// FUNCTION: 0x49c700
void *get_gameflow_second_reward(void)
{
	return gameflow->rewards[1];
}

// FUNCTION: 0x49c710
int get_gameflow_selected_player_livery(int player_id)
{
	return gameflow->livery_id[player_id];
}

// FUNCTION: 0x49c720
void set_gameflow_selected_player_livery(int player_id, int car_livery_type)
{
	gameflow->livery_id[player_id] = car_livery_type;
}

// FUNCTION: 0x49c730
int get_gameflow_current_theme_index(void)
{
	return gameflow->current_theme_index;
}

// FUNCTION: 0x49c740
void set_gameflow_current_theme_index(int index)
{
	gameflow->current_theme_index = index;
}

// FUNCTION: 0x49c750
LINKED_LIST_ELEMENT *get_gameflow_current_mode_element(void)
{
	return gameflow->current_mode_element;
}

// FUNCTION: 0x49c760
void set_gameflow_current_mode_element(LINKED_LIST_ELEMENT *list_element)
{
	gameflow->current_mode_element = list_element;
}

// FUNCTION: 0x49c770
LINKED_LIST_ELEMENT *get_gameflow_current_car_element(int player_index)
{
	return gameflow->current_car_element[player_index];
}

// FUNCTION: 0x49c780
void set_gameflow_current_car_element(LINKED_LIST_ELEMENT *list_element, int player_index)
{
	gameflow->current_car_element[player_index] = list_element;
}

// FUNCTION: 0x49c790
LINKED_LIST_ELEMENT *get_gameflow_current_track_element(void)
{
	return gameflow->current_track_element;
}

// FUNCTION: 0x49c7a0
void set_gameflow_current_track_element(LINKED_LIST_ELEMENT *list_element)
{
	gameflow->current_track_element = list_element;
}

// FUNCTION: 0x49c7b0
int get_gameflow_current_competition_id(void)
{
	return gameflow->current_competition_id;
}

// FUNCTION: 0x49c7c0
void set_gameflow_current_competition_id(int competition_id)
{
	gameflow->current_competition_id = competition_id;
}

// FUNCTION: 0x49c7d0
RACE_RESULTS *get_gameflow_race_results_ptr(void)
{
	return &gameflow->race_results;
}

// FUNCTION: 0x49c7e0
void reset_gameflow_race_results(void)
{
	memset(&gameflow->race_results, 0, sizeof(RACE_RESULTS));
	gameflow->race_results.winner_player_type = -1;
}

// FUNCTION: 0x49c810
void set_gameflow_race_results_player_won_flag(int player_won)
{
	gameflow->race_results.player_won = player_won;
}

// FUNCTION: 0x49c820
void set_gameflow_race_results_race_completed_flag(int player_id, int completed)
{
	gameflow->race_results.race_completed[player_id] = completed;
}

// FUNCTION: 0x49c830
int get_gameflow_race_results_race_completed_flag(int player_id)
{
	return gameflow->race_results.race_completed[player_id];
}

// FUNCTION: 0x49c840
void set_gameflow_race_results_number_required(int number_required)
{
	gameflow->race_results.number_required = number_required;
}

// FUNCTION: 0x49c850
void set_gameflow_race_results_number_achieved(int number_achieved)
{
	gameflow->race_results.number_achieved = number_achieved;
}

// FUNCTION: 0x49c860
void set_gameflow_race_results_time_remaining(float time_remaining)
{
	gameflow->race_results.time_remaining = time_remaining;
}

// FUNCTION: 0x49c880
void set_gameflow_race_results_lap_time_to_beat(float time)
{
	gameflow->race_results.lap_time_to_beat = time;
}

// FUNCTION: 0x49c8a0
void set_gameflow_race_results_players_best_lap_time(int player_id, float players_best_lap_time)
{
	gameflow->race_results.players_best_lap_time[player_id] = players_best_lap_time;
}

// FUNCTION: 0x49c8c0
void set_gameflow_race_results_time_on_the_line(float time_on_the_line)
{
	gameflow->race_results.time_on_the_line = time_on_the_line;
}

// FUNCTION: 0x49c8e0
void set_gameflow_race_results_number_of_gates_hit(int number_of_gates_hit)
{
	gameflow->race_results.number_of_gates_hit = number_of_gates_hit;
}

// FUNCTION: 0x49c8f0
void set_gameflow_race_results_number_of_gates_missed(int number_of_gates_missed)
{
	gameflow->race_results.number_of_gates_missed = number_of_gates_missed;
}

// FUNCTION: 0x49c900
void set_gameflow_race_results_number_of_gates_passed(int number_of_gates_passed)
{
	gameflow->race_results.number_of_gates_passed = number_of_gates_passed;
}

// FUNCTION: 0x49c910
void set_gameflow_race_results_number_of_bonuses(int number)
{
	gameflow->race_results.number_of_bonuses = number;
}

// FUNCTION: 0x49c920
void set_gameflow_race_results_number_of_players(int number_of_players)
{
	gameflow->race_results.number_of_players = number_of_players;
}

// FUNCTION: 0x49c930
void set_gameflow_race_results_positions(int player_id, int position)
{
	gameflow->race_results.positions[player_id] = position;
}

// FUNCTION: 0x49c940
void set_gameflow_race_results_winning_car_name_text_enum(int car)
{
	gameflow->race_results.winning_car_name_text_enum = car;
}

// FUNCTION: 0x49c950
void set_gameflow_race_results_winner_player_type(int winner_player_type)
{
	gameflow->race_results.winner_player_type = winner_player_type;
}

// FUNCTION: 0x49c960
int get_player_race_running(void)
{
	ENTITY *session;
	SESSION_ENTITY *raw;
	ENTITY *car;

	session = get_session_entity();
	if (session)
	{
		raw = session->data;
		if (raw->data_valid_flag)
		{
			car = raw->player_cars[0];
			if (car)
			{
				if (get_gameflow_race_state() == RACE_STATE_TYPE_RUNNING || get_gameflow_race_state() == RACE_STATE_TYPE_WAITING_TO_START)
					return 1;
				return 0;
			}
		}
	}
	return 0;
}

// FUNCTION: 0x49c9a0
int get_gameflow_controller_options_player_index(void)
{
	return gameflow->controller_options_player_index;
}

// FUNCTION: 0x49c9b0
void set_gameflow_controller_options_player_index(int player_index)
{
	gameflow->controller_options_player_index = player_index;
}

// FUNCTION: 0x49c9c0
int get_gameflow_save_required(void)
{
	return gameflow->save_required;
}

// FUNCTION: 0x49c9e0
void set_gameflow_save_required(unsigned char x)
{
	gameflow->save_required = x;
}

// FUNCTION: 0x49ca10
int get_gameflow_auto_save_required(void)
{
	return gameflow->auto_save_required;
}

// FUNCTION: 0x49ca30
void set_gameflow_auto_save_required(unsigned char x)
{
	gameflow->auto_save_required = x;
}

// FUNCTION: 0x49ca60
int get_gameflow_pop_events_required(void)
{
	return gameflow->pop_events_required;
}

// FUNCTION: 0x49ca70
void set_gameflow_pop_events_required(int x)
{
	gameflow->pop_events_required = x;
}

// FUNCTION: 0x49ca80
int get_gameflow_disconnected_message_required(void)
{
	return gameflow->disconnected_message_required;
}

// FUNCTION: 0x49caa0
void set_gameflow_disconnected_message_required(int x)
{
	gameflow->disconnected_message_required = x;
}
