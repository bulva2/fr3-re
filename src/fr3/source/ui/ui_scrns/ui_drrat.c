/* \fr3\source\ui\ui_scrns\ui_drrat.c: the driver rating screen after a race (UI\DRRAT.UI): the points for the difficulty or the
   position reached are added to the rating bar one after the other. File name from its error messages; names are ours, after
   FR2's screen files. Original range 0x4d0120-0x4d138f. */

#include <debug.h>
#include <safestr.h>
#include <rgb.h>
#include <linklist.h>
#include <gameflow.h>
#include <snd_init.h>
#include <as_spch.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <translat.h>
#include <ui_init.h>

#define MAX_DRIVER_RATING 5
#define DRRAT_EPSILON 0.0001f
#define DRRAT_SOUND_EFFECT 0xf

typedef struct
{
	int id;
} SERIES_DATA;

extern int get_gameflow_ford_racing_type(void);										/* type of the Ford challenge */
extern LINKED_LIST_ELEMENT *get_gameflow_current_car_element(int player);
extern int get_driver_profile_driver_rating(void);
extern int get_driver_rating_level_percentage(void);
extern int get_competition_position_points(int position);
extern int get_challenge_trophy_points(int difficulty);
extern int get_driver_rating_points_difference(int from_rating, int to_rating);
extern int get_competition_result(int id);
extern int get_challenge_result(int id);
extern void initialise_race_screen(UI_OBJECT *obj, int a, int b);
extern void start_screen_back_animation(UI_OBJECT *obj, int a);

void drrat_screen_notify_function(UI_OBJECT *obj, int arg);
void drrat_bottom_bar_function(UI_OBJECT *obj, int arg);
void drrat_next_stage_time_function(UI_OBJECT *obj, int arg);
void drrat_get_bars(void);
void drrat_empty_function(void);
void drrat_setup_screen(void);
void drrat_empty_function2(void);
void drrat_setup_difficulty_stages(void);
void drrat_setup_position_stages(void);
void drrat_increase_rating_bar(float percentage, RGB_COLOUR colour);
void drrat_set_rating_bar_size(void);
void drrat_increase_bar_time_function(UI_OBJECT *obj, int arg);
void drrat_new_rating_time_function(UI_OBJECT *obj, int arg);
void drrat_ranking_text_time_function(UI_OBJECT *obj, int arg);
void drrat_enable_points_bar(UI_OBJECT *obj, int enabled);
void drrat_calculate_points(void);
void drrat_convert_remaining_percentage(int from_rating, int to_rating);
float drrat_get_rating_bar_percentage(void);
void drrat_back_function(void);
void drrat_set_ranking_text(void);

UI_OBJECT *drrat_screen = 0;
int drrat_carry_over = 0;
float drrat_remaining_percentage = 0.0f;
float drrat_time = 0.0f;
int drrat_finished = 0;

/* The BSS order is the hash order of the names, in two blocks: these four, then the rest. next_bar is VERTICAL_BOTTOM_BAR,
   ranking_bar_frame DRIVER_RATING_BAR, rating DRIVER_RATING_BAR_VALUE, and num_state the stage at which the animation ends. */
float ui_drrat_min_points;
float ui_drrat_mid_points;
float ui_drrat_max_points;
UI_OBJECT *ui_drrat_rating;

int ui_drrat_best_previous_pos;
int ui_drrat_rank_type;
int ui_drrat_level_progress;
UI_OBJECT *ui_drrat_next_bar;
int ui_drrat_previous_trophy;
UI_OBJECT *ui_drrat_min_bar;
UI_OBJECT *ui_drrat_ranking_bar_frame;
RGB_COLOUR ui_drrat_carry_over_rgb;
UI_OBJECT *ui_drrat_increase;
UI_OBJECT *ui_drrat_text_min;
UI_OBJECT *ui_drrat_text_mid;
int ui_drrat_step_number;
UI_OBJECT *ui_drrat_max_bar;
UI_OBJECT *ui_drrat_text_max;
int ui_drrat_num_state;
UI_OBJECT *ui_drrat_rank_string;
UI_OBJECT *ui_drrat_mid_bar;

extern void store_challenge_result(void);
extern SERIES_DATA *get_current_competition(void);
extern void update_competition_results(void);

// FUNCTION: 0x4d0120
void initialise_ui_drrat_screens(void)
{
	drrat_screen = get_screen_ui_object(L"UI\\DRRAT.UI");
	fn_set_ui_object_notify_on[drrat_screen->type](drrat_screen, 3);
	fn_set_ui_object_function[drrat_screen->type](drrat_screen, drrat_screen_notify_function);
	drrat_get_bars();
	drrat_empty_function();
	ui_drrat_next_bar = get_ui_object(drrat_screen, L"VERTICAL_BOTTOM_BAR");
	fn_set_ui_object_function[ui_drrat_next_bar->type](ui_drrat_next_bar, drrat_bottom_bar_function);
	ui_drrat_rank_string = get_ui_object(drrat_screen, L"RANKING_TEXT");
}

// FUNCTION: 0x4d01a0
UI_OBJECT *get_ui_drrat_screen(void)
{
	return drrat_screen;
}

// FUNCTION: 0x4d01b0
void drrat_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		float size;

		set_back_event_function_ptr(drrat_back_function);
		set_ui_selected_object(ui_drrat_next_bar);
		drrat_time = 0.0f;
		ui_drrat_step_number = -1;
		ui_drrat_num_state = -1;
		ui_drrat_rank_type = -1;
		drrat_carry_over = 0;
		drrat_remaining_percentage = 0.0f;
		drrat_setup_screen();
		drrat_set_ranking_text();
		set_ui_object_time_function(drrat_screen, drrat_next_stage_time_function);
		fn_set_ui_object_drawable[ui_drrat_increase->type](ui_drrat_increase, 0);
		drrat_set_rating_bar_size();
		drrat_finished = 0;
		size = fn_get_ui_object_virtual_x_size[ui_drrat_min_bar->type](ui_drrat_min_bar);
		fn_set_ui_object_x_size_end[ui_drrat_min_bar->type](ui_drrat_min_bar, size);
		size = fn_get_ui_object_virtual_x_size[ui_drrat_mid_bar->type](ui_drrat_mid_bar);
		fn_set_ui_object_x_size_end[ui_drrat_mid_bar->type](ui_drrat_mid_bar, size);
		size = fn_get_ui_object_virtual_x_size[ui_drrat_max_bar->type](ui_drrat_max_bar);
		fn_set_ui_object_x_size_end[ui_drrat_max_bar->type](ui_drrat_max_bar, size);
		set_ui_selected_object(ui_drrat_next_bar);
		initialise_race_screen(drrat_screen, 0, 0);
		set_back_event_function_ptr(drrat_back_function);
	}
	else
	{
		set_back_event_function_ptr(0);
		stop_application_2d_sound_effect(DRRAT_SOUND_EFFECT);
	}
}

// FUNCTION: 0x4d02f0
void drrat_bottom_bar_function(UI_OBJECT *obj, int arg)
{
	set_ui_object_time_function(ui_drrat_rating, 0);
	set_ui_object_time_function(ui_drrat_rank_string, 0);
	fn_set_ui_object_colour_start[ui_drrat_rating->type](ui_drrat_rating, 0x7d, 0x7d, 0x7d, 0xff);
	fn_set_ui_object_colour_end[ui_drrat_rating->type](ui_drrat_rating, 0x7d, 0x7d, 0x7d, 0xff);
	fn_set_ui_object_colour_t_value_increment_type[obj->type](obj, 0);
	fn_set_ui_object_x_size_start[ui_drrat_rating->type](ui_drrat_rating, 0.0f);
	fn_set_ui_object_x_size_end[ui_drrat_rating->type](ui_drrat_rating, 0.0f);
	fn_set_ui_object_font_colour[ui_drrat_rank_string->type](ui_drrat_rank_string, 0xcc, 0xcc, 0xcc, 0xff);
	stop_application_2d_sound_effect(DRRAT_SOUND_EFFECT);
	start_screen_back_animation(drrat_screen, 0);
}

// FUNCTION: 0x4d03c0
void drrat_next_stage_time_function(UI_OBJECT *obj, int arg)
{
	RGB_COLOUR colour;
	float max_size;
	float start;
	float percentage;
	float min_size;
	float med_size;

	stop_application_2d_sound_effect(DRRAT_SOUND_EFFECT);
	drrat_time = game_delta_time + drrat_time;
	if (drrat_time < 1.5f)
		return;
	drrat_time = 0.0f;
	set_ui_object_time_function(obj, 0);
	ui_drrat_step_number++;
	if (ui_drrat_step_number == ui_drrat_num_state)
	{
		fn_set_ui_object_drawable[ui_drrat_next_bar->type](ui_drrat_next_bar, 1);
		drrat_finished = 1;
		return;
	}
	switch (ui_drrat_step_number)
	{
		case 1:
			min_size = fn_get_ui_object_virtual_x_size[ui_drrat_min_bar->type](ui_drrat_min_bar);
			fn_set_ui_object_x_size_start[ui_drrat_min_bar->type](ui_drrat_min_bar, min_size);
			fn_set_ui_object_x_size_end[ui_drrat_min_bar->type](ui_drrat_min_bar, 0.0f);
			reset_time_values(ui_drrat_min_bar);
			colour.r = 0xff;
			colour.g = 0xf9;
			colour.b = 0x87;
			colour.a = 0xff;
			start = drrat_get_rating_bar_percentage();
			percentage = start + ui_drrat_min_points;
			drrat_increase_rating_bar(percentage, colour);
			play_application_looping_2d_sound_effect(DRRAT_SOUND_EFFECT);
			break;
		case 2:
			med_size = fn_get_ui_object_virtual_x_size[ui_drrat_mid_bar->type](ui_drrat_mid_bar);
			fn_set_ui_object_x_size_start[ui_drrat_mid_bar->type](ui_drrat_mid_bar, med_size);
			fn_set_ui_object_x_size_end[ui_drrat_mid_bar->type](ui_drrat_mid_bar, 0.0f);
			reset_time_values(ui_drrat_mid_bar);
			colour.r = 0x71;
			colour.g = 0xc2;
			colour.b = 0;
			colour.a = 0xff;
			start = drrat_get_rating_bar_percentage();
			percentage = start + ui_drrat_mid_points;
			drrat_increase_rating_bar(percentage, colour);
			play_application_looping_2d_sound_effect(DRRAT_SOUND_EFFECT);
			break;
		case 3:
			max_size = fn_get_ui_object_virtual_x_size[ui_drrat_max_bar->type](ui_drrat_max_bar);
			fn_set_ui_object_x_size_start[ui_drrat_max_bar->type](ui_drrat_max_bar, max_size);
			fn_set_ui_object_x_size_end[ui_drrat_max_bar->type](ui_drrat_max_bar, 0.0f);
			reset_time_values(ui_drrat_max_bar);
			colour.r = 0xad;
			colour.g = 0x2c;
			colour.b = 0x4b;
			colour.a = 0xff;
			start = drrat_get_rating_bar_percentage();
			percentage = start + ui_drrat_max_points;
			drrat_increase_rating_bar(percentage, colour);
			play_application_looping_2d_sound_effect(DRRAT_SOUND_EFFECT);
			break;
		case 4:
			break;
		default:
#line 389 "\fr3\source\ui\ui_scrns\ui_drrat.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("ui_drrat.c : not valid screen stage");
			break;
	}
}

// FUNCTION: 0x4d0600
void drrat_get_bars(void)
{
	ui_drrat_max_bar = get_ui_object(drrat_screen, L"MAX_POINTS_BAR");
	ui_drrat_mid_bar = get_ui_object(drrat_screen, L"MED_POINTS_BAR");
	ui_drrat_min_bar = get_ui_object(drrat_screen, L"MIN_POINTS_BAR");
	ui_drrat_ranking_bar_frame = get_ui_object(drrat_screen, L"DRIVER_RATING_BAR");
	ui_drrat_increase = get_ui_object(drrat_screen, L"DRIVER_RATING_BAR_INCREASE");
	ui_drrat_rating = get_ui_object(drrat_screen, L"DRIVER_RATING_BAR_VALUE");
}

// FUNCTION: 0x4d0680
void drrat_empty_function(void)
{
}

// FUNCTION: 0x4d0690
void drrat_setup_screen(void)
{
	int ford_type;
	int race_type;

	ui_drrat_text_max = get_ui_object(drrat_screen, L"MAX_TEXT");
	ui_drrat_text_mid = get_ui_object(drrat_screen, L"MED_TEXT");
	ui_drrat_text_min = get_ui_object(drrat_screen, L"MIN_TEXT");
	race_type = get_gameflow_gameflow_type();
	ford_type = get_gameflow_ford_racing_type();
	if (race_type == 2 && ford_type == 2)
	{
		int rating;

		fn_set_ui_object_text[ui_drrat_text_max->type](ui_drrat_text_max, get_text(0x10e));
		fn_set_ui_object_text[ui_drrat_text_mid->type](ui_drrat_text_mid, get_text(0x10f));
		fn_set_ui_object_text[ui_drrat_text_min->type](ui_drrat_text_min, get_text(0x10d));
		ui_drrat_previous_trophy = get_challenge_result(get_gameflow_current_car_element(0)->element_id);
		ui_drrat_best_previous_pos = -1;
		rating = get_driver_profile_driver_rating();
		if (!rating)
			rating = 1;
		ui_drrat_rank_type = rating - 1;
		ui_drrat_level_progress = get_driver_rating_level_percentage();
		store_challenge_result();
		drrat_setup_difficulty_stages();
	}
	else if (race_type == 2 && ford_type == 1)
	{
		SERIES_DATA *competition;
		int rating;

		fn_set_ui_object_text[ui_drrat_text_max->type](ui_drrat_text_max, get_text(0x48f));
		fn_set_ui_object_text[ui_drrat_text_mid->type](ui_drrat_text_mid, get_text(0x490));
		fn_set_ui_object_text[ui_drrat_text_min->type](ui_drrat_text_min, get_text(0x491));
		competition = get_current_competition();
		ui_drrat_previous_trophy = 0;
		ui_drrat_best_previous_pos = get_competition_result(competition->id);
		rating = get_driver_profile_driver_rating();
		if (!rating)
			rating = 1;
		ui_drrat_rank_type = rating - 1;
		ui_drrat_level_progress = get_driver_rating_level_percentage();
		update_competition_results();
		drrat_setup_position_stages();
	}
	else
	{
#line 602 "\fr3\source\ui\ui_scrns\ui_drrat.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("ui_drrat.c : Invalid FORD RACING TYPE for entering the screen");
	}
	drrat_empty_function2();
	if (ui_drrat_rank_type < MAX_DRIVER_RATING)
		drrat_calculate_points();
}

// FUNCTION: 0x4d08b0
void drrat_empty_function2(void)
{
}

// FUNCTION: 0x4d08c0
void drrat_setup_difficulty_stages(void)
{
	int difficulty = get_challenge_result(get_gameflow_current_car_element(0)->element_id);

	drrat_enable_points_bar(ui_drrat_max_bar, 0);
	drrat_enable_points_bar(ui_drrat_mid_bar, 0);
	drrat_enable_points_bar(ui_drrat_min_bar, 0);
	switch (difficulty)
	{
		case 1:
			ui_drrat_step_number = 0;
			ui_drrat_num_state = 2;
			drrat_enable_points_bar(ui_drrat_min_bar, 1);
			break;
		case 2:
			ui_drrat_step_number = 1;
			ui_drrat_num_state = 3;
			drrat_enable_points_bar(ui_drrat_mid_bar, 1);
			if (ui_drrat_previous_trophy == 0)
			{
				drrat_enable_points_bar(ui_drrat_min_bar, 1);
				ui_drrat_step_number -= 1;
			}
			break;
		case 3:
			ui_drrat_step_number = 2;
			ui_drrat_num_state = 4;
			drrat_enable_points_bar(ui_drrat_max_bar, 1);
			if (ui_drrat_previous_trophy == 0)
			{
				drrat_enable_points_bar(ui_drrat_mid_bar, 1);
				drrat_enable_points_bar(ui_drrat_min_bar, 1);
				ui_drrat_step_number -= 2;
			}
			else if (ui_drrat_previous_trophy == 1)
			{
				drrat_enable_points_bar(ui_drrat_mid_bar, 1);
				ui_drrat_step_number -= 1;
			}
			break;
	}
}

// FUNCTION: 0x4d0a00
void drrat_setup_position_stages(void)
{
	int position = get_competition_result(get_current_competition()->id);

	drrat_enable_points_bar(ui_drrat_max_bar, 0);
	drrat_enable_points_bar(ui_drrat_min_bar, 0);
	drrat_enable_points_bar(ui_drrat_mid_bar, 0);
	switch (position)
	{
		case 1:
			ui_drrat_step_number = 2;
			ui_drrat_num_state = 4;
			drrat_enable_points_bar(ui_drrat_max_bar, 1);
			if (ui_drrat_best_previous_pos == 0 || ui_drrat_best_previous_pos > 3)
			{
				drrat_enable_points_bar(ui_drrat_mid_bar, 1);
				drrat_enable_points_bar(ui_drrat_min_bar, 1);
				ui_drrat_step_number -= 2;
			}
			else if (ui_drrat_best_previous_pos == 2)
			{
			}
			else if (ui_drrat_best_previous_pos == 3)
			{
				drrat_enable_points_bar(ui_drrat_mid_bar, 1);
				ui_drrat_step_number -= 1;
			}
			else
			{
#line 818 "\fr3\source\ui\ui_scrns\ui_drrat.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("ui_drrat.c : invlid previous position ");
			}
			break;
		case 2:
			ui_drrat_step_number = 1;
			ui_drrat_num_state = 3;
			drrat_enable_points_bar(ui_drrat_mid_bar, 1);
			if (ui_drrat_best_previous_pos == 0 || ui_drrat_best_previous_pos > 3)
			{
				drrat_enable_points_bar(ui_drrat_min_bar, 1);
				ui_drrat_step_number -= 1;
			}
			else if (ui_drrat_best_previous_pos == 3)
			{
			}
			else
			{
#line 858 "\fr3\source\ui\ui_scrns\ui_drrat.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("ui_drrat.c : invlid previous position ");
			}
			break;
		case 3:
			ui_drrat_step_number = 0;
			ui_drrat_num_state = 2;
			drrat_enable_points_bar(ui_drrat_min_bar, 1);
			break;
		default:
#line 884 "\fr3\source\ui\ui_scrns\ui_drrat.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("ui_drrat.c : invlid position ");
			break;
	}
}

// FUNCTION: 0x4d0bb0
void drrat_increase_rating_bar(float percentage, RGB_COLOUR colour)
{
	float width;
	float start;
	float x;
	float size;

	if (percentage > 1.0f)
	{
		ui_drrat_carry_over_rgb = colour;
		drrat_carry_over = 1;
		drrat_remaining_percentage = percentage - 1.0f;
		percentage = 1.0f;
	}
	if (1.0f >= percentage - DRRAT_EPSILON && 1.0f <= percentage + DRRAT_EPSILON)
		set_ui_object_time_function(ui_drrat_rating, drrat_new_rating_time_function);
	else
		set_ui_object_time_function(ui_drrat_rating, drrat_next_stage_time_function);
	width = fn_get_ui_object_virtual_x_size[ui_drrat_ranking_bar_frame->type](ui_drrat_ranking_bar_frame);
	start = fn_get_ui_object_x_size_end[ui_drrat_rating->type](ui_drrat_rating);
	fn_set_ui_object_x_size_start[ui_drrat_rating->type](ui_drrat_rating, start);
	fn_set_ui_object_x_size_end[ui_drrat_rating->type](ui_drrat_rating, percentage);
	reset_time_values(ui_drrat_rating);
	x = fn_get_ui_object_virtual_x_start[ui_drrat_rating->type](ui_drrat_rating) + start;
	fn_set_ui_object_virtual_x[ui_drrat_increase->type](ui_drrat_increase, x);
	fn_set_ui_object_x_size_start[ui_drrat_increase->type](ui_drrat_increase, 0.0f);
	size = percentage - start;
	fn_set_ui_object_x_size_end[ui_drrat_increase->type](ui_drrat_increase, size);
	fn_set_ui_object_colour[ui_drrat_increase->type](ui_drrat_increase, colour.r, colour.g, colour.b, colour.a);
	set_ui_object_time_function(ui_drrat_increase, drrat_increase_bar_time_function);
	fn_set_ui_object_drawable[ui_drrat_increase->type](ui_drrat_increase, 1);
	reset_time_values(ui_drrat_increase);
}

// FUNCTION: 0x4d0d40
void drrat_set_rating_bar_size(void)
{
	float size = ui_drrat_level_progress * 0.01f;

	fn_set_ui_object_virtual_x_size[ui_drrat_rating->type](ui_drrat_rating, size);
}

// FUNCTION: 0x4d0d70
void drrat_increase_bar_time_function(UI_OBJECT *obj, int arg)
{
	set_ui_object_time_function(obj, 0);
	fn_set_ui_object_drawable[obj->type](obj, 0);
}

// FUNCTION: 0x4d0d90
void drrat_new_rating_time_function(UI_OBJECT *obj, int arg)
{
	set_ui_object_time_function(obj, 0);
	fn_set_ui_object_x_size_start[obj->type](obj, fn_get_ui_object_x_size_end[obj->type](obj));
	fn_set_ui_object_colour_start[obj->type](obj, 0xff, 0, 0, 0xff);
	fn_set_ui_object_colour_end[obj->type](obj, 0xff, 0xff, 0, 0xff);
	fn_set_ui_object_colour_t_value_increment_type[obj->type](obj, 2);
	reset_time_values(obj);
	play_application_speech_driver_rating();
	if (ui_drrat_rank_type >= MAX_DRIVER_RATING)
		return;
	ui_drrat_rank_type++;
	drrat_calculate_points();
	drrat_set_ranking_text();
	fn_set_ui_object_font_colour[ui_drrat_rank_string->type](ui_drrat_rank_string, 0xcc, 0xcc, 0xcc, 0xff);
	fn_set_ui_object_font_colour_start[ui_drrat_rank_string->type](ui_drrat_rank_string, 0xff, 0, 0, 0xff);
	set_ui_object_time_function(ui_drrat_rank_string, drrat_ranking_text_time_function);
	reset_time_values(ui_drrat_rank_string);
}

// FUNCTION: 0x4d0e90
void drrat_ranking_text_time_function(UI_OBJECT *obj, int arg)
{
	set_ui_object_time_function(obj, 0);
	fn_set_ui_object_colour_start[ui_drrat_rating->type](ui_drrat_rating, 0x7d, 0x7d, 0x7d, 0xff);
	fn_set_ui_object_colour_end[ui_drrat_rating->type](ui_drrat_rating, 0x7d, 0x7d, 0x7d, 0xff);
	fn_set_ui_object_colour_t_value_increment_type[obj->type](obj, 0);
	if (ui_drrat_rank_type < MAX_DRIVER_RATING)
	{
		fn_set_ui_object_x_size_start[ui_drrat_rating->type](ui_drrat_rating, 0.0f);
		fn_set_ui_object_x_size_end[ui_drrat_rating->type](ui_drrat_rating, 0.0f);
	}
	else
	{
		fn_set_ui_object_x_size_start[ui_drrat_rating->type](ui_drrat_rating, 1.0f);
		fn_set_ui_object_x_size_end[ui_drrat_rating->type](ui_drrat_rating, 1.0f);
	}
	fn_set_ui_object_font_colour[ui_drrat_rank_string->type](ui_drrat_rank_string, 0xcc, 0xcc, 0xcc, 0xff);
	reset_time_values(ui_drrat_rating);
	if (drrat_carry_over == 1)
	{
		if (ui_drrat_rank_type < MAX_DRIVER_RATING)
		{
			drrat_carry_over = 0;
			drrat_convert_remaining_percentage(ui_drrat_rank_type, ui_drrat_rank_type + 1);
			drrat_increase_rating_bar(drrat_remaining_percentage, ui_drrat_carry_over_rgb);
			drrat_remaining_percentage = 0.0f;
		}
	}
	else
		set_ui_object_time_function(ui_drrat_rating, drrat_next_stage_time_function);
}

// FUNCTION: 0x4d0fb0
void drrat_enable_points_bar(UI_OBJECT *obj, int enabled)
{
	unsigned char g, r, b, a;
	UI_OBJECT *text;
	UI_OBJECT *background;
	unsigned char text_b, text_g, text_r, text_a;

	if (enabled)
	{
		if (obj == ui_drrat_max_bar)
		{
			r = 0xad;
			g = 0x2c;
			b = 0x4b;
			a = 0xff;
		}
		else if (obj == ui_drrat_mid_bar)
		{
			r = 0x71;
			g = 0xc2;
			b = 0;
			a = 0xff;
		}
		else
		{
			r = 0xff;
			g = 0xf9;
			b = 0x87;
			a = 0xff;
		}
		text_r = 0xcc;
		text_g = 0xcc;
		text_b = 0xcc;
		text_a = 0xff;
	}
	else
	{
		r = 0x7d;
		g = 0x7d;
		b = 0x7d;
		a = 0xff;
		text_r = 0xcc;
		text_g = 0xcc;
		text_b = 0xcc;
		text_a = 0xff;
	}
	fn_set_ui_object_disabled[obj->type](obj, !enabled);
	fn_set_ui_object_drawable[obj->type](obj, enabled);
	fn_set_ui_object_colour[obj->type](obj, r, g, b, a);
	if (obj == ui_drrat_max_bar)
	{
		text = ui_drrat_text_max;
		background = get_ui_object(drrat_screen, L"MAX_POINTS_BAR_BG");
	}
	else if (obj == ui_drrat_mid_bar)
	{
		text = ui_drrat_text_mid;
		background = get_ui_object(drrat_screen, L"MED_POINTS_BAR_BG");
	}
	else
	{
		text = ui_drrat_text_min;
		background = get_ui_object(drrat_screen, L"MIN_POINTS_BAR_BG");
	}
	fn_set_ui_object_disabled[text->type](text, !enabled);
	fn_set_ui_object_drawable[text->type](text, 1);
	fn_set_ui_object_font_colour[text->type](text, text_r, text_g, text_b, text_a);
	fn_set_ui_object_drawable[background->type](background, 0);
}

// FUNCTION: 0x4d1130
void drrat_calculate_points(void)
{
	int race_type;
	int ford_type;
	int from_rating;
	int to_rating;
	int range;
	float points;

	if (ui_drrat_rank_type == MAX_DRIVER_RATING)
		return;
	race_type = get_gameflow_gameflow_type();
	ford_type = get_gameflow_ford_racing_type();
	if (race_type == 2 && ford_type == 2)
	{
		ui_drrat_min_points = (float)get_challenge_trophy_points(1);
		ui_drrat_mid_points = (float)get_challenge_trophy_points(2) - ui_drrat_min_points;
		points = ui_drrat_mid_points + ui_drrat_min_points;
		ui_drrat_max_points = (float)get_challenge_trophy_points(3) - points;
	}
	else
	{
		ui_drrat_min_points = (float)get_competition_position_points(3);
		ui_drrat_mid_points = (float)get_competition_position_points(2) - ui_drrat_min_points;
		points = ui_drrat_mid_points + ui_drrat_min_points;
		ui_drrat_max_points = (float)get_competition_position_points(1) - points;
	}
	from_rating = ui_drrat_rank_type + 1;
	to_rating = ui_drrat_rank_type + 2;
	range = get_driver_rating_points_difference(from_rating, to_rating);
	ui_drrat_min_points /= range;
	ui_drrat_mid_points /= range;
	ui_drrat_max_points /= range;
}

// FUNCTION: 0x4d1260
void drrat_convert_remaining_percentage(int from_rating, int to_rating)
{
	float points = get_driver_rating_points_difference(from_rating, to_rating) * drrat_remaining_percentage;

	drrat_remaining_percentage = points / get_driver_rating_points_difference(to_rating, to_rating + 1);
}

// FUNCTION: 0x4d12a0
float drrat_get_rating_bar_percentage(void)
{
	return fn_get_ui_object_x_size_end[ui_drrat_rating->type](ui_drrat_rating);
}

// FUNCTION: 0x4d12c0
void drrat_back_function(void)
{
}

// FUNCTION: 0x4d12e0
void drrat_set_ranking_text(void)
{
	int name = 0x15c;
	wchar_t text[256];

	switch (ui_drrat_rank_type)
	{
		case 0:
			break;
		case 1:
			name = 0x158;
			break;
		case 2:
			name = 0x15d;
			break;
		case 3:
			name = 0x15b;
			break;
		case 4:
			name = 0x159;
			break;
		case 5:
			name = 0x15a;
			break;
		default:
#line 1384 "\fr3\source\ui\ui_scrns\ui_drrat.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Not a valid driver rating");
			break;
	}
	safe_swprintf(text, 256, L"%s: %s", get_text(0x48d), get_text(name));
	fn_set_ui_object_text[ui_drrat_rank_string->type](ui_drrat_rank_string, text);
}
