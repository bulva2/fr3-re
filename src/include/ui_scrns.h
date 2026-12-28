/* The screen initialisers \fr3\source\ui\ui_scrns\ui_scrns.c calls (names are addresses until their files are done). */

#ifndef UI_SCRNS_H
#define UI_SCRNS_H

#include <ui_object.h>

void initialise_select_bar(void);
void initialise_select_bar_2(void);
void initialise_ui_audio_options_screens(void);
void initialise_ui_pc_controls_screens(void);
void initialise_ui_calibration_screens(void);
void initialise_ui_car_screens(void);
void initialise_ui_challenge_screens(void);
void initialise_ui_cmode_screens(void);
void initialise_ui_state_screens(void);
void initialise_ui_competition_details_screens(void);
void initialise_ui_competition_select_screens(void);
void initialise_ui_controls_screens(void);
void initialise_ui_credits_screens(void);
void initialise_ui_display_options_screens(void);
void initialise_ui_driver_details_screens(void);
void initialise_ui_driver_profile_screens(void);
void initialise_ui_drrat_screens(void);
void initialise_ui_drsel_screens(void);
void initialise_ui_stats_screens(void);
UI_OBJECT *initialise_ui_error_screens(int player);
void initialise_ui_file_screens(void);
void initialise_ui_ford_screens(void);
void initialise_ui_gamef_screens(void);
void initialise_ui_multi_screens(void);
void initialise_ui_game_options_screens(void);
void initialise_ui_high_score_screens(void);
void initialise_ui_instructions_screens(void);
void initialise_ui_keyboard_screens(void);
void initialise_ui_language_screens(void);
void initialise_ui_loading_screens(void);
UI_OBJECT *initialise_ui_message_box(UI_OBJECT *parent);
void initialise_ui_options_screens(void);
void initialise_ui_pause_screens(void);
void initialise_ui_player_screens(void);
void initialise_ui_race_end_screens(void);
void initialise_ui_race_results_screens(void);
void initialise_ui_rewards_screens(void);
void initialise_ui_race_options_screens(void);
void initialise_ui_freq_screens(void);
void initialise_ui_start_screens(void);
void initialise_ui_wheel_screens(void);
void initialise_ui_track_select_screens(void);
void initialise_ui_trophy_collection_screens(void);
void initialise_ui_cmpin_screens(void);
void initialise_ui_rndin_screens(void);
void initialise_ui_net_create_screens(void);
void initialise_ui_net_lobby_screens(void);
void initialise_ui_net_games_screens(void);
void initialise_ui_net_menu_screens(void);
void initialise_ui_net_search_screens(void);
void initialise_ui_quick_match_screens(void);
void initialise_ui_net_game_settings_screens(void);
void initialise_ui_net_game_list_screens(void);
void initialise_ui_cmpr_screens(void);
void initialise_ui_ernd_screens(void);
void initialise_ui_endc_screens(void);
void initialise_ui_endfc_screens(void);
void initialise_ui_driver_highscores_screens(void);
void initialise_ui_info_strip_screens(void);
void initialise_ui_servr_screens(void);

/* The screens' getters (FR2: get_ui_..._screen), called by get_ui_module_object_ptr. */
UI_OBJECT *get_ui_car_screen(void); /* modules 1, 5, 29: car select */
UI_OBJECT *get_ui_challenge_screen(void); /* module 2: race select (Ford Challenge: Thunderbirds, Mustangs, ...) */
UI_OBJECT *get_ui_cmode_screen(void);
UI_OBJECT *get_ui_state_screen(void); /* module 4: FR2 get_ui_collection_status_screen; fixed 2/2 values, FR3 uses module 14 instead (probably unused) */
UI_OBJECT *get_ui_competition_details_screen(void); /* module 6: crashes when pushed from the main menu (needs state) */
UI_OBJECT *get_ui_competition_select_screen(void); /* module 7: series select (Ford Competition) */
UI_OBJECT *get_ui_driver_details_screen(void); /* module 8: driver details menu (FR2 get_ui_driver_details_screen) */
UI_OBJECT *get_ui_stats_screen(void); /* module 14: driver summary (driver details "Souhrnne informace": % complete, player, rating, game stats cars/race types/tracks/trophies) */
UI_OBJECT *get_ui_keyboard_screen(void); /* modules 9, 21: "Initials" entry to choose a name for new profile */
UI_OBJECT *get_ui_drrat_screen(void); /* module 10: \fr3\source\ui\ui_scrns\ui_drrat.c (its error, line 602: "Invalid FORD RACING TYPE for entering the screen") */
UI_OBJECT *get_ui_high_score_screen(void); /* modules 11, 22: crashes when pushed from the main menu (needs state) */
UI_OBJECT *get_ui_drsel_screen(void);
UI_OBJECT *get_ui_game_options_screen(void); /* modules 13, 51: game settings, opened from the settings menu (module 42) */
UI_OBJECT *get_ui_file_screen(void); /* modules 15-18; checks get_gameflow_current_ui_module_type(), so it errors when pushed from another module */
UI_OBJECT *get_ui_ford_screen(void);
UI_OBJECT *get_ui_gamef_screen(void); /* module 19: the game mode menu, in practice the main menu */
UI_OBJECT *get_ui_multi_screen(void);
UI_OBJECT *get_ui_instructions_screen(void); /* modules 23, 52: crashes when pushed from the main menu (needs state) */
UI_OBJECT *get_ui_language_screen(void); /* module 24: language select (English/Francais/Deutsch/Italiano/Espanol), not reachable in normal play */
UI_OBJECT *get_ui_loading_screen(void); /* modules 25, 26: a plain white screen when pushed; start_ui_module treats 25/26 specially (start_loading_screen(0.0f, 1), no UI events) */
UI_OBJECT *get_ui_net_create_screen(void); /* modules 28, 30: crashes when pushed from the main menu (needs state) */
UI_OBJECT *get_ui_net_games_screen(void); /* module 31: the initial "press Enter" screen (module 62 is ui_start.c) */
UI_OBJECT *get_ui_net_lobby_screen(void); /* module 32: network game menu, before choosing to create or search for a game */
UI_OBJECT *get_ui_net_menu_screen(void); /* module 33: looks the same as module 32 when pushed */
UI_OBJECT *get_ui_quick_match_screen(void); /* module 34: the network game a quick match found; needs a session */
UI_OBJECT *get_ui_net_search_screen(void); /* modules 35, 37, 39, 41; crashes when pushed from the main menu */
UI_OBJECT *get_ui_cmpr_screen(void); /* modules 36, 68-70; crashes when pushed from the main menu */
UI_OBJECT *get_ui_net_game_settings_screen(void); /* module 38; crashes when pushed from the main menu */
UI_OBJECT *get_ui_net_game_list_screen(void); /* module 40: (balanced race?): a driver list with two player icons, mostly empty rows */
UI_OBJECT *get_ui_options_screen(void); /* module 42: the settings (options) menu (\fr3\source\ui\ui_scrns\ui_opts.c);
	its five entries post item numbers 1, 3, 4, 5 and 6 (audio, controls, credits, display, game options);
	interpret_ui_options_data knows 2 as well, but no button uses it */
UI_OBJECT *get_ui_audio_options_screen(void); /* module 43: audio settings (FR2 get_ui_audio_options_screen?) */
UI_OBJECT *get_ui_pc_controls_screen(void); /* module 44: controls settings (FR2 get_ui_controls_screen?) */
UI_OBJECT *get_ui_calibration_screen(void); /* module 45: crashes when pushed from the main menu (needs state) */
UI_OBJECT *get_ui_player_screen(void); /* module 46: chooses player 1 or 2 before the controls settings */
UI_OBJECT *get_ui_wheel_screen(void);
UI_OBJECT *get_ui_controls_screen(void);
UI_OBJECT *get_ui_credits_screen(void);
UI_OBJECT *get_ui_display_options_screen(void);
UI_OBJECT *get_ui_pause_screen(void);
UI_OBJECT *get_ui_race_end_screen(void);
UI_OBJECT *get_ui_race_options_screen(void);
UI_OBJECT *get_ui_race_results_screen(void);
UI_OBJECT *get_ui_rewards_screen(void);
UI_OBJECT *get_ui_freq_screen(void);
UI_OBJECT *get_ui_start_screen(void);
UI_OBJECT *get_ui_track_select_screen(void);
UI_OBJECT *get_ui_trophy_collection_screen(void);
UI_OBJECT *get_ui_rndin_screen(void);
UI_OBJECT *get_ui_cmpin_screen(void);
UI_OBJECT *get_ui_ernd_screen(void);
UI_OBJECT *get_ui_endc_screen(void);
UI_OBJECT *get_ui_driver_highscores_screen(void);
UI_OBJECT *get_ui_servr_screen(void);
UI_OBJECT *get_ui_endfc_screen(void);

void initialise_ui_screens(void);
int check_all_enums_exist_in_array(int first_enum, int enum_count, int *array, int array_size);
int get_index_into_array_for_enum(int enum_id, int *array, int array_size);

#endif
