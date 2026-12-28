/* \modules5\mpeg\pc\mpegsimp.c: movie streams, played by \modules5\graphics\pc\playmov.c (0x4262a0 on). Original
   range 0x42fc10-0x430046. Names from FR2's PS2 movie stream file; the movie_stream_callback is FR3's, its names are
   ours. */

#include <string.h>
#include <windows.h>
#include <control.h>
#include <debug.h>
#include <ev_push.h>
#include <frametime.h>
#include <inputsys.h>
#include <joystick.h>
#include <mpegsimp.h>
#include <safestr.h>
#include <winsize.h>

#define ERROR(msg) { set_error_location(__FILE__, __LINE__, 0); error_printf(msg); }

#define FADE_TIME 0.25f

typedef struct
{
	unsigned char b;
	unsigned char g;
	unsigned char r;
	unsigned char a;
} RGB_COLOUR;

extern int queued_files_activity;
extern float input_system_idle_time;
extern RGB_COLOUR sys_col_white;
extern RGB_COLOUR sys_col_black;

extern int flip_screen(void);
extern void clear_render_target(RGB_COLOUR colour);
extern int open_movie(char *filename, int loop);
extern void close_movie(void);
extern void destroy_movie(void);
extern void reopen_movie(void);
extern int update_movie(void);
extern int draw_movie(float x1, float y1, float x2, float y2, RGB_COLOUR colour);
extern void draw_movie_fade_out(float time, float length);
extern int begin_2d_rendering(void);
extern void end_2d_rendering(void);

void full_movie_events(void);

int movie_streaming_disabled = 0;
int movie_streaming_in_progress = 0;
int movie_stream_paused = 0;
int (*movie_stream_callback)(void) = 0;

int abort_full_movie;

// FUNCTION: 0x42fc10
void start_movie_stream(char *filename)
{
	char movie_filename[128];

	if (movie_streaming_disabled)
		return;
	if (queued_files_activity)
#line 75 "\modules5\mpeg\pc\mpegsimp.c"
		ERROR("Unable to start a movie stream when there are asynchronous files still loading");
	safe_strcpy(movie_filename, sizeof(movie_filename), filename);
	safe_strcpy(&movie_filename[strlen(movie_filename) - 3], 4, "wmv");
	if (open_movie(movie_filename, 1))
	{
		movie_streaming_in_progress = 1;
		movie_stream_paused = 0;
	}
}

// FUNCTION: 0x42fcd0
void stop_movie_stream(void)
{
	if (!movie_streaming_in_progress)
		return;
	movie_streaming_in_progress = 0;
	close_movie();
}

// FUNCTION: 0x42fcf0
int update_movie_stream(void)
{
	if (movie_streaming_in_progress)
	{
		if (queued_files_activity)
#line 140 "\modules5\mpeg\pc\mpegsimp.c"
			ERROR("Unable to update a movie stream when there are asynchronous files still loading");
		if (!update_movie())
			stop_movie_stream();
	}
	return 0;
}

// FUNCTION: 0x42fd40
void restart_movie_stream(void)
{
	if (!movie_streaming_in_progress)
	{
#line 168 "\modules5\mpeg\pc\mpegsimp.c"
		ERROR("Trying to restart a movie that is not playing");
		return;
	}
	if (queued_files_activity)
#line 174 "\modules5\mpeg\pc\mpegsimp.c"
		ERROR("Unable to restart a movie stream when there are asynchronous files still loading");
	movie_stream_paused = 0;
	reopen_movie();
}

// FUNCTION: 0x42fdb0
int draw_movie_stream(float x1, float y1, float x2, float y2, RGB_COLOUR colour, int additive)
{
	if (movie_streaming_in_progress)
	{
		if (queued_files_activity)
#line 197 "\modules5\mpeg\pc\mpegsimp.c"
			ERROR("Unable to draw a movie stream when there are asynchronous files still loading");
	}
	return 0;
}

// FUNCTION: 0x42fe00
int get_movie_stream_finished(void)
{
	return 0;
}

// FUNCTION: 0x42fe10
int get_movie_streaming_in_progress(void)
{
	return movie_streaming_in_progress;
}

// FUNCTION: 0x42fe20
void abort_full_movie_playback(EVENT *ev)
{
	close_movie();
	movie_streaming_in_progress = 0;
	abort_full_movie = 1;
}

// FUNCTION: 0x42fe40
void play_full_movie_stream(char *name, int allow_abort)
{
	char filename[256];

	safe_sprintf(filename, sizeof(filename), "%s.wmv", name);
	if (allow_abort)
		push_events(full_movie_events, "INTRO EVENTS");
	if (open_movie(filename, 0))
	{
		movie_streaming_in_progress = 1;
		movie_stream_paused = 0;
	}
	initialise_timer();
	abort_full_movie = 0;
	while (movie_streaming_in_progress)
	{
		update_input_system();
		update_frame_time();
		update_movie_stream();
		if (begin_2d_rendering())
		{
			draw_movie(0.0f, 0.0f, application_video_width, application_video_height, sys_col_white);
			end_2d_rendering();
		}
		if (movie_stream_callback)
			movie_stream_callback();
		flip_screen();
		Sleep(0);
	}
	if (abort_full_movie)
	{
		float time = 0.0f;

		while (time <= FADE_TIME)
		{
			draw_movie_fade_out(time, FADE_TIME);
			time += frame_time;
			update_frame_time();
		}
		clear_render_target(sys_col_black);
		flip_screen();
	}
	destroy_movie();
	input_system_idle_time = 0.0f;
	if (allow_abort)
		pop_events(full_movie_events);
}

// FUNCTION: 0x42ffa0
void full_movie_events(void)
{
	GUID guid;

	set_control_event(create_control_object(-1, CONTROL_TYPE_KEYBOARD, 0, DIK_ESCAPE, 0), EVENT_TYPE_PRESSED,
		abort_full_movie_playback, 0);
	set_control_event(create_control_object(-1, CONTROL_TYPE_KEYBOARD, 0, DIK_RETURN, 0), EVENT_TYPE_PRESSED,
		abort_full_movie_playback, 0);
	get_joystick_name(0, &guid, 0, 0);
	assign_joystick(0, &guid);
	set_control_event(create_control_object(-1, CONTROL_TYPE_JOYSTICK, JOYSTICK_BUTTONS, 0, 0), EVENT_TYPE_PRESSED,
		abort_full_movie_playback, 0);
}

// FUNCTION: 0x430040
void set_movie_stream_callback(int (*callback)(void))
{
	movie_stream_callback = callback;
}
