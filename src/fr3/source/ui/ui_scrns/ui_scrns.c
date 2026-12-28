/* \fr3\source\ui\ui_scrns\ui_scrns.c: initialises every UI screen. Names are FR2's. */

#include <debug.h>
#include <safemem.h>
#include <gamepool.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_scrns.h>
#include <ui_init.h>

extern void debug_printf(const char *format, ...);

// FUNCTION: 0x4c3370
void initialise_ui_screens(void)
{
	int i;
	UI_OBJECT *default_obj;

	get_ui_default_object(3);
	for (i = 0; i < 8; i++)
	{
		default_obj = get_ui_default_object(i);
		if (default_obj)
			fn_set_ui_object_item_number2[default_obj->type](default_obj, 0);
	}
	read_common_ui_script_file();
	initialise_select_bar();
	initialise_select_bar_2();
#line 67 "\fr3\source\ui\ui_scrns\ui_scrns.c"
	set_error_location(__FILE__, __LINE__, 0);
	debug_printf("initialising screens");
	initialise_ui_audio_options_screens();
	initialise_ui_pc_controls_screens();
	initialise_ui_calibration_screens();
	initialise_ui_car_screens();
	initialise_ui_challenge_screens();
	initialise_ui_cmode_screens();
	initialise_ui_state_screens();
	initialise_ui_competition_details_screens();
	initialise_ui_competition_select_screens();
	initialise_ui_controls_screens();
	initialise_ui_credits_screens();
	initialise_ui_display_options_screens();
	initialise_ui_driver_details_screens();
	initialise_ui_driver_profile_screens();
	initialise_ui_drrat_screens();
	initialise_ui_drsel_screens();
	initialise_ui_stats_screens();
	initialise_ui_error_screens(0);
	initialise_ui_file_screens();
	initialise_ui_ford_screens();
	initialise_ui_gamef_screens();
	initialise_ui_multi_screens();
	initialise_ui_game_options_screens();
	initialise_ui_high_score_screens();
	initialise_ui_instructions_screens();
	initialise_ui_keyboard_screens();
	initialise_ui_language_screens();
	initialise_ui_loading_screens();
	initialise_ui_message_box(get_ui_loading_screen());
	initialise_ui_options_screens();
	initialise_ui_pause_screens();
	initialise_ui_player_screens();
	initialise_ui_race_end_screens();
	initialise_ui_race_results_screens();
	initialise_ui_rewards_screens();
	initialise_ui_race_options_screens();
	initialise_ui_freq_screens();
	initialise_ui_start_screens();
	initialise_ui_wheel_screens();
	initialise_ui_track_select_screens();
	initialise_ui_trophy_collection_screens();
	initialise_ui_cmpin_screens();
	initialise_ui_rndin_screens();
	initialise_ui_net_create_screens();
	initialise_ui_net_lobby_screens();
	initialise_ui_net_games_screens();
	initialise_ui_net_menu_screens();
	initialise_ui_net_search_screens();
	initialise_ui_quick_match_screens();
	initialise_ui_net_game_settings_screens();
	initialise_ui_net_game_list_screens();
	initialise_ui_cmpr_screens();
	initialise_ui_ernd_screens();
	initialise_ui_endc_screens();
	initialise_ui_endfc_screens();
	initialise_ui_driver_highscores_screens();
	initialise_ui_info_strip_screens();
	initialise_ui_servr_screens();
#line 230 "\fr3\source\ui\ui_scrns\ui_scrns.c"
	set_error_location(__FILE__, __LINE__, 0);
	debug_printf("finished initialising screens");
	set_ui_selected_object(0);
}

// FUNCTION: 0x4c3530
int check_all_enums_exist_in_array(int first_enum, int enum_count, int *array, int array_size)
{
	int enum_index;
	int array_index;
	int *found_flags;
	int return_value;

	if (enum_count != array_size)
	{
#line 253 "\fr3\source\ui\ui_scrns\ui_scrns.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("enum list size doesn't match array size %d %d", enum_count, array_size);
	}
	return_value = 1;
	found_flags = safe_malloc_aligned_memory(get_game_memory_pool(0x46), enum_count * sizeof(int), 0);
	for (enum_index = first_enum; enum_index < enum_count; enum_index++)
		found_flags[enum_index] = 0;
	for (enum_index = first_enum; enum_index < enum_count; enum_index++)
	{
		for (array_index = 0; array_index < array_size; array_index++)
		{
			if (array[array_index] == enum_index)
			{
				found_flags[enum_index] = 1;
				break;
			}
		}
	}
	for (enum_index = first_enum; enum_index < enum_count; enum_index++)
	{
		if (!found_flags[enum_index])
		{
			return_value = 0;
			break;
		}
	}
	safe_free(get_game_memory_pool(0x46), found_flags);
	if (!return_value)
	{
#line 297 "\fr3\source\ui\ui_scrns\ui_scrns.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("enum list doesn't include all enums %d", enum_index);
	}
	return return_value;
}

// FUNCTION: 0x4c3670
int get_index_into_array_for_enum(int enum_id, int *array, int array_size)
{
	int i;

	for (i = 0; i < array_size; i++)
	{
		if (array[i] == enum_id)
			return i;
	}
	return -1;
}
