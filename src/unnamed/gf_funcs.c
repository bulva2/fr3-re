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

extern void func_525da0(RACE_SETUP *setup);

// FUNCTION: 0x49c4f0
RACE_SETUP *func_49c4f0(void)
{
	return &gameflow->race_setup;
}

// FUNCTION: 0x49c500
RACE_SETUP *func_49c500(void)
{
	return &gameflow->next_race_setup;
}

// FUNCTION: 0x49c510
void func_49c510(void)
{
	memcpy(&gameflow->race_setup, &gameflow->next_race_setup, sizeof(RACE_SETUP));
	memset(&gameflow->next_race_setup, 0, sizeof(RACE_SETUP));
}

// FUNCTION: 0x49c550
void func_49c550(void)
{
	func_525da0(&gameflow->race_setup);
	func_525da0(&gameflow->next_race_setup);
}

// FUNCTION: 0x49c570
float func_49c570(void)
{
	return gameflow->race_setup.data_2c;
}

// FUNCTION: 0x49c580
char *func_49c580(void)
{
	return gameflow->race_setup.track_name;
}

// FUNCTION: 0x49c590
char *func_49c590(void)
{
	return gameflow->race_setup.track_name;
}

// FUNCTION: 0x49c5a0
int func_49c5a0(void)
{
	return gameflow->race_setup.gameplay_type;
}

// FUNCTION: 0x49c5b0
int func_49c5b0(void)
{
	return gameflow->race_setup.laps;
}

// FUNCTION: 0x49c5c0
int func_49c5c0(void)
{
	return gameflow->race_setup.number_of_players;
}

// FUNCTION: 0x49c5d0
int func_49c5d0(void)
{
	return gameflow->race_setup.data_24;
}

// FUNCTION: 0x49c5e0
int func_49c5e0(void)
{
	return gameflow->race_setup.number_of_cars;
}

// FUNCTION: 0x49c5f0
int func_49c5f0(void)
{
	return gameflow->race_setup.data_1c;
}

// FUNCTION: 0x49c600
int func_49c600(void)
{
	return gameflow->race_setup.data_18;
}

// FUNCTION: 0x49c610
int func_49c610(void)
{
	return gameflow->gameflow_type;
}

// FUNCTION: 0x49c620
int get_gameflow_previous_gameflow_type(void)
{
	return gameflow->previous_gameflow_type;
}

// FUNCTION: 0x49c630
int func_49c630(void)
{
	if (gameflow->gameflow_type == GAMEFLOW_TYPE_FORD_RACING)
		return gameflow->ford_racing_type;
	return 0;
}

// FUNCTION: 0x49c650
int func_49c650(void)
{
	return gameflow->current_stage;
}

// FUNCTION: 0x49c660
int func_49c660(void)
{
	return gameflow->race_state;
}

// FUNCTION: 0x49c670
void func_49c670(int race_state)
{
	gameflow->race_state = race_state;
}

// FUNCTION: 0x49c680
int get_gameflow_current_ui_module_type(void)
{
	return gameflow->current_ui_module;
}

// FUNCTION: 0x49c690
int func_49c690(void)
{
	return gameflow->number_of_previous_ui_modules;
}

// FUNCTION: 0x49c6a0
int func_49c6a0(void)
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
void func_49c6d0(void *reward)
{
	gameflow->rewards[0] = reward;
}

// FUNCTION: 0x49c6e0
void *func_49c6e0(void)
{
	return gameflow->rewards[0];
}

// FUNCTION: 0x49c6f0
void func_49c6f0(void *reward)
{
	gameflow->rewards[1] = reward;
}

// FUNCTION: 0x49c700
void *func_49c700(void)
{
	return gameflow->rewards[1];
}

// FUNCTION: 0x49c710
int FUN_0049c710(int player_id)
{
	return gameflow->livery_id[player_id];
}

// FUNCTION: 0x49c720
void func_49c720(int player_id, int car_livery_type)
{
	gameflow->livery_id[player_id] = car_livery_type;
}

// FUNCTION: 0x49c730
int get_gameflow_current_theme_index(void)
{
	return gameflow->current_theme_index;
}

// FUNCTION: 0x49c740
void FUN_0049c740(int index)
{
	gameflow->current_theme_index = index;
}

// FUNCTION: 0x49c750
LINKED_LIST_ELEMENT *func_49c750(void)
{
	return gameflow->current_mode_element;
}

// FUNCTION: 0x49c760
void FUN_0049c760(LINKED_LIST_ELEMENT *list_element)
{
	gameflow->current_mode_element = list_element;
}

// FUNCTION: 0x49c770
LINKED_LIST_ELEMENT *func_49c770(int player_index)
{
	return gameflow->current_car_element[player_index];
}

// FUNCTION: 0x49c780
void FUN_0049c780(LINKED_LIST_ELEMENT *list_element, int player_index)
{
	gameflow->current_car_element[player_index] = list_element;
}

// FUNCTION: 0x49c790
LINKED_LIST_ELEMENT *func_49c790(void)
{
	return gameflow->current_track_element;
}

// FUNCTION: 0x49c7a0
void FUN_0049c7a0(LINKED_LIST_ELEMENT *list_element)
{
	gameflow->current_track_element = list_element;
}

// FUNCTION: 0x49c7b0
int func_49c7b0(void)
{
	return gameflow->current_competition_id;
}

// FUNCTION: 0x49c7c0
void FUN_0049c7c0(int competition_id)
{
	gameflow->current_competition_id = competition_id;
}

// FUNCTION: 0x49c7d0
RACE_RESULTS *func_49c7d0(void)
{
	return &gameflow->race_results;
}

// FUNCTION: 0x49c7e0
void func_49c7e0(void)
{
	memset(&gameflow->race_results, 0, sizeof(RACE_RESULTS));
	gameflow->race_results.winner_player_type = -1;
}

// FUNCTION: 0x49c810
void func_49c810(int player_won)
{
	gameflow->race_results.player_won = player_won;
}

// FUNCTION: 0x49c820
void func_49c820(int player_id, int completed)
{
	gameflow->race_results.race_completed[player_id] = completed;
}

// FUNCTION: 0x49c830
int FUN_0049c830(int player_id)
{
	return gameflow->race_results.race_completed[player_id];
}

// FUNCTION: 0x49c840
void func_49c840(int number_required)
{
	gameflow->race_results.number_required = number_required;
}

// FUNCTION: 0x49c850
void func_49c850(int number_achieved)
{
	gameflow->race_results.number_achieved = number_achieved;
}

// FUNCTION: 0x49c860
void func_49c860(float time_remaining)
{
	gameflow->race_results.time_remaining = time_remaining;
}

// FUNCTION: 0x49c880
void func_49c880(float time)
{
	gameflow->race_results.data_38 = time;
}

// FUNCTION: 0x49c8a0
void func_49c8a0(int player_id, float players_best_lap_time)
{
	gameflow->race_results.players_best_lap_time[player_id] = players_best_lap_time;
}

// FUNCTION: 0x49c8c0
void func_49c8c0(float time_on_the_line)
{
	gameflow->race_results.time_on_the_line = time_on_the_line;
}

// FUNCTION: 0x49c8e0
void func_49c8e0(int number_of_gates_hit)
{
	gameflow->race_results.number_of_gates_hit = number_of_gates_hit;
}

// FUNCTION: 0x49c8f0
void func_49c8f0(int number_of_gates_missed)
{
	gameflow->race_results.number_of_gates_missed = number_of_gates_missed;
}

// FUNCTION: 0x49c900
void func_49c900(int number_of_gates_passed)
{
	gameflow->race_results.number_of_gates_passed = number_of_gates_passed;
}

// FUNCTION: 0x49c910
void func_49c910(int number)
{
	gameflow->race_results.data_24 = number;
}

// FUNCTION: 0x49c920
void func_49c920(int number_of_players)
{
	gameflow->race_results.number_of_players = number_of_players;
}

// FUNCTION: 0x49c930
void func_49c930(int player_id, int position)
{
	gameflow->race_results.positions[player_id] = position;
}

// FUNCTION: 0x49c940
void func_49c940(int car)
{
	gameflow->race_results.data_44 = car;
}

// FUNCTION: 0x49c950
void func_49c950(int winner_player_type)
{
	gameflow->race_results.winner_player_type = winner_player_type;
}

// FUNCTION: 0x49c960
int func_49c960(void)
{
	ENTITY *session;
	SESSION_ENTITY *raw;
	ENTITY *car;

	session = get_session_entity();
	if (session)
	{
		raw = session->data;
		if (raw->data_44)
		{
			car = raw->player_cars[0];
			if (car)
			{
				if (func_49c660() == RACE_STATE_TYPE_RUNNING || func_49c660() == RACE_STATE_TYPE_WAITING_TO_START)
					return 1;
				return 0;
			}
		}
	}
	return 0;
}

// FUNCTION: 0x49c9a0
int func_49c9a0(void)
{
	return gameflow->controller_options_player_index;
}

// FUNCTION: 0x49c9b0
void FUN_0049c9b0(int player_index)
{
	gameflow->controller_options_player_index = player_index;
}

// FUNCTION: 0x49c9c0
int func_49c9c0(void)
{
	return gameflow->data_c98_0;
}

// FUNCTION: 0x49c9e0
void func_49c9e0(unsigned char x)
{
	gameflow->data_c98_0 = x;
}

// FUNCTION: 0x49ca10
int func_49ca10(void)
{
	return gameflow->data_c98_1;
}

// FUNCTION: 0x49ca30
void func_49ca30(unsigned char x)
{
	gameflow->data_c98_1 = x;
}

// FUNCTION: 0x49ca60
int func_49ca60(void)
{
	return gameflow->data_c9c;
}

// FUNCTION: 0x49ca70
void func_49ca70(int x)
{
	gameflow->data_c9c = x;
}

// FUNCTION: 0x49ca80
int func_49ca80(void)
{
	return gameflow->data_ca0;
}

// FUNCTION: 0x49caa0
void func_49caa0(int x)
{
	gameflow->data_ca0 = x;
}
