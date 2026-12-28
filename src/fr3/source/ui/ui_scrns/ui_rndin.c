/* \fr3\source\ui\ui_scrns\ui_rndin.c (name after the others; original path unknown): the round intro of a competition
   (UI\RNDIN.UI): a movie with the round, track, laps and game type sliding in over it. Names are ours.
   Original range 0x4cbe70-0x4cc441. */

#include <linklist.h>
#include <db_comp.h>
#include <db_game.h>
#include <db_track.h>
#include <rgb.h>
#include <fontsys.h>
#include <frametime.h>
#include <gametype.h>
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

#define TEXT_RIGHT_EDGE 0.892647f
#define TEXT_TOP 0.754167f
#define ELEMENT_DATA(element) ((void *)((element) + 1))

extern int all_asynchronous_file_loading_finished(void);
extern void set_movie_playback_volume(float volume);
extern int begin_2d_rendering(void);
extern void end_2d_rendering(void);

void rndin_screen_notify_function(UI_OBJECT *obj, int arg);
int rndin_draw_texts(void);
void rndin_set_texts(void);
void rndin_screen_update(void);

wchar_t rndin_track_buffer[128];
wchar_t rndin_round_buffer[32];
wchar_t rndin_laps_buffer[64];
wchar_t rndin_game_type_buffer[64];
UI_OBJECT *rndin_screen = 0;
int rndin_first_frame = 0;
float rndin_round_current_x;
float rndin_game_type_current_x;
float rndin_timer;
float rndin_laps_current_x;
float rndin_track_name_current_x;

/* Below the globals: a declaration more above them moves the buffers to other addresses. */
extern int get_gameflow_current_competition_id(void);
extern int get_competition_current_stage(void);

// FUNCTION: 0x4cbe70
void initialise_ui_rndin_screens(void)
{
	rndin_screen = get_screen_ui_object(L"UI\\RNDIN.UI");
	fn_set_ui_object_function[rndin_screen->type](rndin_screen, rndin_screen_notify_function);
}

// FUNCTION: 0x4cbea0
UI_OBJECT *get_ui_rndin_screen(void)
{
	return rndin_screen;
}

// FUNCTION: 0x4cbeb0
void rndin_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		all_asynchronous_file_loading_finished();
		stop_music();
		set_back_event_function_ptr(rndin_screen_update);
		rndin_set_texts();
		rndin_round_current_x = 0.0f;
		rndin_track_name_current_x = 0.0f;
		rndin_laps_current_x = 0.0f;
		rndin_game_type_current_x = 0.0f;
		rndin_first_frame = 1;
		rndin_timer = 0.0f;
		set_movie_stream_callback(rndin_draw_texts);
		set_movie_playback_volume(get_driver_profile_volume(4));
		play_full_movie_stream("anims\\ui\\round", 1);
		set_game_flow_ui_module_state(2);
	}
	else
		set_back_event_function_ptr(0);
}

/* The movie's callback: draws the four texts and moves them in from the left, one after the other. */
// FUNCTION: 0x4cbf40
int rndin_draw_texts(void)
{
	float top;
	float game_type_text_y;
	float laps_text_end_x;
	float round_text_height;
	float time;
	float track_text_y;

	if (begin_2d_rendering())
	{
		float height;
		RGB_COLOUR bar_colour;
		float width;
		float laps_text_y;
		float round_text_end_x;
		float game_type_text_end_x;
		float track_text_end_x;
		RGB_COLOUR text_colour;
		float track_text_height;
		float track_text_width;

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
		round_text_end_x = TEXT_RIGHT_EDGE - get_font_string_length(rndin_round_buffer) / get_screen_width(main_screen);
		round_text_height = get_font_height() / get_screen_height(main_screen);
		set_font_type(2);
		track_text_width = get_font_string_length(rndin_track_buffer) / get_screen_width(main_screen);
		track_text_end_x = TEXT_RIGHT_EDGE;
		track_text_end_x -= track_text_width;
		track_text_y = TEXT_TOP + round_text_height + 8 / get_screen_height(main_screen);
		track_text_height = get_font_height() / get_screen_height(main_screen);
		laps_text_end_x = TEXT_RIGHT_EDGE - get_font_string_length(rndin_laps_buffer) / get_screen_width(main_screen);
		laps_text_y = track_text_y + track_text_height + 8 / get_screen_height(main_screen);
		game_type_text_end_x = TEXT_RIGHT_EDGE - get_font_string_length(rndin_game_type_buffer) / get_screen_width(main_screen);
		game_type_text_y = laps_text_y + track_text_height + 8 / get_screen_height(main_screen);
		if (rndin_first_frame == 1)
		{
			rndin_first_frame = 0;
			rndin_round_current_x = -1.0f - round_text_end_x;
			rndin_track_name_current_x = -1.0f - track_text_end_x;
			rndin_laps_current_x = -1.0f - laps_text_end_x;
			rndin_game_type_current_x = -1.0f - game_type_text_end_x;
		}
		set_font_type(1);
		draw_text_virtual(rndin_round_buffer, rndin_round_current_x, TEXT_TOP, 0);
		set_font_type(2);
		draw_text_virtual(rndin_track_buffer, rndin_track_name_current_x, track_text_y, 0);
		draw_text_virtual(rndin_laps_buffer, rndin_laps_current_x, laps_text_y, 0);
		draw_text_virtual(rndin_game_type_buffer, rndin_game_type_current_x, game_type_text_y, 0);
		time = frame_time;
		if (rndin_round_current_x < round_text_end_x)
		{
			rndin_round_current_x += round_text_end_x * time * 2.0f;
			if (rndin_round_current_x > round_text_end_x)
				rndin_round_current_x = round_text_end_x;
		}
		if (rndin_timer > 0.5f && rndin_track_name_current_x < track_text_end_x)
		{
			rndin_track_name_current_x += track_text_end_x * time * 2.0f;
			if (rndin_track_name_current_x > track_text_end_x)
				rndin_track_name_current_x = track_text_end_x;
		}
		if (rndin_timer > 1.0 && rndin_laps_current_x < laps_text_end_x)
		{
			rndin_laps_current_x += laps_text_end_x * time * 2.0f;
			if (rndin_laps_current_x > laps_text_end_x)
				rndin_laps_current_x = laps_text_end_x;
		}
		if (rndin_timer > 1.5 && rndin_game_type_current_x < game_type_text_end_x)
		{
			rndin_game_type_current_x += game_type_text_end_x * time * 2.0f;
			if (rndin_game_type_current_x > game_type_text_end_x)
				rndin_game_type_current_x = game_type_text_end_x;
		}
		rndin_timer += time;
		end_2d_rendering();
	}
	return 0;
}

// FUNCTION: 0x4cc360
void rndin_set_texts(void)
{
	DATABASE_COMPETITION *competition = ELEMENT_DATA(get_linked_list_element_from_id(get_competition_database(), get_gameflow_current_competition_id()));
	int stage = get_competition_current_stage();

	safe_swprintf(rndin_round_buffer, 32, L"%s: %d", get_text(0x51a), stage + 1);
	safe_swprintf(rndin_track_buffer, 128, L"%s: %s", get_text(0x382), get_text(((DATABASE_TRACK *)competition->tracks[stage])->text_enum));
	safe_swprintf(rndin_laps_buffer, 64, L"%s: %d", get_text(0x195), competition->track_laps[stage]);
	safe_swprintf(rndin_game_type_buffer, 64, L"%s: %s", get_text(0x2e5),
		get_text(get_database_gameplay_data(game_type_names[competition->track_game_types[stage]])->ingame_text));
}

// FUNCTION: 0x4cc440
void rndin_screen_update(void)
{
}
