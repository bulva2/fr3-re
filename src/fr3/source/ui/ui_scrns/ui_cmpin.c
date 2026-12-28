/* \fr3\source\ui\ui_scrns\ui_cmpin.c (name after the others; original path unknown): the competition intro (UI\CMPIN.UI): a movie
   with the competition's name and difficulty sliding in over it. Names are ours. Original range 0x4cbab0-0x4cbe61. */

#include <linklist.h>
#include <db_comp.h>
#include <rgb.h>
#include <fontsys.h>
#include <frametime.h>
#include <mpegsimp.h>
#include <safestr.h>
#include <screen.h>
#include <snd_init.h>
#include <soundtrk.h>
#include <translat.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_init.h>
#include <ui_funcs.h>

#define TEXT_RIGHT_EDGE 0.892647f
#define TEXT_TOP 0.754167f
#define ELEMENT_DATA(element) ((void *)((element) + 1))

extern int all_asynchronous_file_loading_finished(void);
extern void set_movie_playback_volume(float volume);
extern int begin_2d_rendering(void);
extern void end_2d_rendering(void);
extern int get_gameflow_current_competition_id(void);

void cmpin_screen_notify_function(UI_OBJECT *obj, int arg);
int cmpin_draw_texts(void);
void cmpin_set_texts(void);
void cmpin_screen_update(void);

UI_OBJECT *cmpin_screen = 0;
int cmpin_first_frame = 0;
wchar_t cmpin_difficulty_text[64];
float cmpin_title_x;
float cmpin_time;
float cmpin_difficulty_x;
wchar_t *cmpin_title;

// FUNCTION: 0x4cbab0
void initialise_ui_cmpin_screens(void)
{
	cmpin_screen = get_screen_ui_object(L"UI\\CMPIN.UI");
	fn_set_ui_object_function[cmpin_screen->type](cmpin_screen, cmpin_screen_notify_function);
}

// FUNCTION: 0x4cbae0
UI_OBJECT *get_ui_cmpin_screen(void)
{
	return cmpin_screen;
}

// FUNCTION: 0x4cbaf0
void cmpin_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		all_asynchronous_file_loading_finished();
		stop_music();
		set_back_event_function_ptr(cmpin_screen_update);
		cmpin_set_texts();
		cmpin_title_x = 0.0f;
		cmpin_difficulty_x = 0.0f;
		cmpin_time = 0.0f;
		cmpin_first_frame = 1;
		set_movie_stream_callback(cmpin_draw_texts);
		set_movie_playback_volume(get_driver_profile_volume(4));
		play_full_movie_stream("anims\\ui\\comp", 1);
		set_movie_stream_callback(0);
		set_game_flow_ui_module_state(2);
	}
	else
		set_back_event_function_ptr(0);
}

/* The movie's callback: draws the two texts and moves them in from the left. */
// FUNCTION: 0x4cbb80
int cmpin_draw_texts(void)
{
	if (begin_2d_rendering())
	{
		float difficulty_text_end_x;
		float title_text_height;
		float title_text_end_x;
		int width;
		float title_text_width;
		float difficulty_text_y;
		float top;
		float difficulty_text_width;
		float height;
		float time;
		RGB_COLOUR bar_colour;
		RGB_COLOUR text_colour;

		top = get_screen_height(main_screen) * 0.71875f;
		width = get_screen_width(main_screen);
		height = get_screen_height(main_screen) * 0.4167f;
		bar_colour.r = 0;
		bar_colour.g = 0;
		bar_colour.b = 0;
		bar_colour.a = 175;
		fill_rectangle(0, top, width, top + height, bar_colour);
		text_colour.r = 206;
		text_colour.g = 206;
		text_colour.b = 206;
		text_colour.a = 255;
		set_font_type(1);
		set_font_colour(text_colour);
		title_text_width = get_font_string_length(cmpin_title) / get_screen_width(main_screen);
		title_text_end_x = TEXT_RIGHT_EDGE - title_text_width;
		title_text_height = get_font_height() / get_screen_height(main_screen);
		set_font_type(2);
		difficulty_text_width = get_font_string_length(cmpin_difficulty_text) / get_screen_width(main_screen);
		difficulty_text_end_x = TEXT_RIGHT_EDGE;
		difficulty_text_end_x -= difficulty_text_width;
		difficulty_text_y = TEXT_TOP + title_text_height + 8 / get_screen_height(main_screen);
		if (cmpin_first_frame == 1)
		{
			cmpin_first_frame = 0;
			cmpin_title_x = -1.0f - title_text_end_x;
			cmpin_difficulty_x = -1.0f - difficulty_text_end_x;
		}
		set_font_type(1);
		draw_text_virtual(cmpin_title, cmpin_title_x, TEXT_TOP, 0);
		set_font_type(2);
		draw_text_virtual(cmpin_difficulty_text, cmpin_difficulty_x, difficulty_text_y, 0);
		time = frame_time;
		if (cmpin_title_x < title_text_end_x)
		{
			cmpin_title_x += title_text_end_x * time * 2.0f;
			if (cmpin_title_x > title_text_end_x)
				cmpin_title_x = title_text_end_x;
		}
		if (cmpin_time > 0.5f && cmpin_difficulty_x < difficulty_text_end_x)
		{
			cmpin_difficulty_x += difficulty_text_end_x * time * 2.0f;
			if (cmpin_difficulty_x > difficulty_text_end_x)
				cmpin_difficulty_x = difficulty_text_end_x;
		}
		cmpin_time += time;
		end_2d_rendering();
	}
	return 0;
}

// FUNCTION: 0x4cbe00
void cmpin_set_texts(void)
{
	DATABASE_COMPETITION *competition = ELEMENT_DATA(get_linked_list_element_from_id(get_competition_database(), get_gameflow_current_competition_id()));

	cmpin_title = get_text(competition->text);
	safe_swprintf(cmpin_difficulty_text, 64, L"%s: %s", get_text(0x1d9), get_text(get_difficulty_level_text(competition->difficulty_level)));
}

// FUNCTION: 0x4cbe60
void cmpin_screen_update(void)
{
}
