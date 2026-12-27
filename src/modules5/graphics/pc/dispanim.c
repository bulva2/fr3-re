/* \modules5\graphics\pc\dispanim.c: frame buffer animations. The captured picture of the screen fades, slides, shrinks or is
   wiped away, driven by the transition of transit.c. This build always draws the first of the 18 animations. File name from the
   error string; FR3-only, so the function names are ours. Original range 0x4290b0-0x4298cd. */

#include <stddef.h>
#include <colour.h>
#include <debug.h>
#include <frametime.h>
#include <winsize.h>

typedef struct
{
	int x1;
	int y1;
	int x2;
	int y2;
} SCREEN_RECTANGLE;

extern int data_5b3704;

extern int get_transition_state(void);
extern float get_transition_progress(void);
extern float get_transition_value(void);
extern void get_transition_screen_rectangle(int *x1, int *y1, int *x2, int *y2, int *clear);
extern void reset_transition(void);
extern void set_transition_rectangle(float x1, float y1, float x2, float y2, int clear);
extern void set_transition_speed(float speed);
extern void set_transition_value(float value);
extern int update_transition(int next_state);
extern void set_d3d_texture_stage_state(int a, int b, int c);
extern void draw_screen_copy(SCREEN_RECTANGLE *source, SCREEN_RECTANGLE *offset, SCREEN_RECTANGLE *destination, RGB_COLOUR colour);
extern void clear_screen_copy(RGB_COLOUR colour);

void draw_transition_value_fade(void);
void draw_transition_pulse(void);
void draw_transition_fade(int white);
void draw_transition_slide(float x_direction, float y_direction);
void draw_transition_wipe(int x_direction, int y_direction);
void draw_transition_zoom(void);
void draw_transition_open(void);
void draw_transition_close(void);
void draw_transition_source_rectangle(void);
void draw_transition_destination_rectangle(void);

int transition_drawn = 0;

// FUNCTION: 0x4290b0
void initialise_frame_buffer_animation(void)
{
	reset_transition();
	set_transition_rectangle(0.0f, 0.0f, 0.0f, 0.0f, 0);
	set_transition_value(0.0f);
	transition_drawn = 0;
	set_transition_speed(0.0f);
}

// FUNCTION: 0x429130
void draw_frame_buffer_animation(void)
{
	int animation = 0;
	float time = frame_time;

	set_transition_speed(time);
	get_transition_state();
	if (!data_5b3704)
		return;
	switch (animation)
	{
		case 0:
			draw_transition_value_fade();
			break;
		case 1:
			draw_transition_pulse();
			update_transition(1);
			break;
		case 2:
			draw_transition_fade(1);
			update_transition(1);
			break;
		case 3:
			draw_transition_fade(0);
			update_transition(1);
			break;
		case 4:
			draw_transition_fade(0);
			update_transition(3);
			break;
		case 5:
			draw_transition_slide(1.0f, 0.0f);
			update_transition(1);
			break;
		case 6:
			draw_transition_slide(-1.0f, 0.0f);
			update_transition(1);
			break;
		case 7:
			draw_transition_slide(0.0f, 1.0f);
			update_transition(1);
			break;
		case 8:
			draw_transition_slide(0.0f, -1.0f);
			update_transition(1);
			break;
		case 9:
			draw_transition_wipe(-1, 0);
			update_transition(1);
			break;
		case 10:
			draw_transition_wipe(1, 0);
			update_transition(1);
			break;
		case 11:
			draw_transition_wipe(0, -1);
			update_transition(1);
			break;
		case 12:
			draw_transition_wipe(0, 1);
			update_transition(1);
			break;
		case 13:
			draw_transition_zoom();
			update_transition(1);
			break;
		case 14:
			draw_transition_open();
			update_transition(1);
			break;
		case 15:
			draw_transition_close();
			update_transition(1);
			break;
		case 16:
			draw_transition_source_rectangle();
			break;
		case 17:
			draw_transition_destination_rectangle();
			break;
		default:
#line 141 "\modules5\graphics\pc\dispanim.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid Frame Buffer Animation %d", animation);
			break;
	}
	transition_drawn = 0;
}

// FUNCTION: 0x429340
void draw_transition_value_fade(void)
{
	unsigned char alpha = (1.0f - get_transition_value()) * 255.0f;
	RGB_COLOUR colour;

	colour.r = 255;
	colour.g = 255;
	colour.b = 255;
	colour.a = alpha;
	draw_screen_copy(NULL, NULL, NULL, colour);
}

// FUNCTION: 0x429390
void draw_transition_pulse(void)
{
	RGB_COLOUR colour;
	float t = get_transition_progress() * 2.0f + -1.0f;
	float level = (t * t * t * t * t * t * t * t * t + 1.0f) * 0.5f;
	float alpha;

	colour.r = 255;
	colour.g = 255;
	colour.b = 255;
	alpha = level * 255.0f;
	colour.a = alpha;
	draw_screen_copy(NULL, NULL, NULL, colour);
}

// FUNCTION: 0x429400
void draw_transition_fade(int white)
{
	RGB_COLOUR colour;
	float level = get_transition_progress();

	level *= 255.0f;
	if (white)
	{
		colour.r = level;
		colour.g = level;
		colour.b = level;
		colour.a = 255;
		draw_screen_copy(NULL, NULL, NULL, colour);
	}
	else
	{
		colour.r = 0;
		colour.g = 0;
		colour.b = 0;
		colour.a = level;
		draw_screen_copy(NULL, NULL, NULL, colour);
	}
}

// FUNCTION: 0x429480
void draw_transition_slide(float x_direction, float y_direction)
{
	RGB_COLOUR colour;
	SCREEN_RECTANGLE rectangle;
	float t;
	float width = application_video_width;
	float height = application_video_height;
	int x;
	int y;

	t = get_transition_progress();
	colour.r = 255;
	colour.g = 255;
	colour.b = 255;
	colour.a = 255;
	x = (width - t * width) * x_direction;
	y = (height - t * height) * y_direction;
	rectangle.x1 = x;
	rectangle.y1 = y;
	rectangle.x2 = x + application_video_width;
	rectangle.y2 = y + application_video_height;
	draw_screen_copy(NULL, &rectangle, NULL, colour);
}

// FUNCTION: 0x429520
void draw_transition_wipe(int x_direction, int y_direction)
{
	RGB_COLOUR colour;
	float t;
	float width = application_video_width;
	float height = application_video_height;
	int x1 = 0;
	int y1 = 0;
	int x2 = application_video_width;
	int y2 = application_video_height;
	SCREEN_RECTANGLE rectangle;

	t = get_transition_progress();
	if (x_direction > 0)
		x2 = width * t;
	else if (x_direction < 0)
		x1 = (1.0f - t) * width;
	if (y_direction > 0)
		y2 = height * t;
	else if (y_direction < 0)
		y1 = (1.0f - t) * height;
	colour.r = 255;
	colour.g = 255;
	colour.b = 255;
	colour.a = 255;
	rectangle.x1 = x1;
	rectangle.y1 = y1;
	rectangle.x2 = x2;
	rectangle.y2 = y2;
	draw_screen_copy(NULL, NULL, &rectangle, colour);
}

// FUNCTION: 0x4295f0
void draw_transition_zoom(void)
{
	RGB_COLOUR colour;
	float width = application_video_width;
	float height = application_video_height;
	int x1;
	int y1;
	int x2;
	int y2;
	SCREEN_RECTANGLE rectangle;
	float t = get_transition_progress();

	x1 = (width * 0.5f) * (1.0f - t);
	x2 = (width * 0.5f) * (t + 1.0f);
	y1 = (height * 0.5f) * (1.0f - t);
	y2 = (height * 0.5f) * (t + 1.0f);
	colour.r = 255;
	colour.g = 255;
	colour.b = 255;
	colour.a = 255;
	rectangle.x1 = x1;
	rectangle.y1 = y1;
	rectangle.x2 = x2;
	rectangle.y2 = y2;
	draw_screen_copy(NULL, NULL, &rectangle, colour);
}

// FUNCTION: 0x4296b0
void draw_transition_open(void)
{
	RGB_COLOUR colour;
	float t;
	int y2;
	float width = application_video_width;
	int x1;
	int x2;
	SCREEN_RECTANGLE rectangle;
	int y1;

	t = get_transition_progress();
	x1 = (width * 0.5f) * (1.0f - t);
	x2 = (width * 0.5f) * (1.0f + t);
	y1 = 0;
	y2 = application_video_height;
	colour.r = 255;
	colour.g = 255;
	colour.b = 255;
	colour.a = 255;
	rectangle.x1 = x1;
	rectangle.y1 = y1;
	rectangle.x2 = x2;
	rectangle.y2 = y2;
	draw_screen_copy(NULL, NULL, &rectangle, colour);
}

// FUNCTION: 0x429740
void draw_transition_close(void)
{
	RGB_COLOUR colour;
	SCREEN_RECTANGLE rectangle;
	int x2;
	int y2;
	int y1;
	int x1;
	float width = application_video_width;
	float t = get_transition_progress();

	x2 = width * 0.5f * t;
	colour.r = 255;
	colour.g = 255;
	colour.b = 255;
	colour.a = 255;
	x1 = 0;
	y1 = 0;
	y2 = application_video_height;
	rectangle.x1 = x1;
	rectangle.y1 = y1;
	rectangle.x2 = x2;
	rectangle.y2 = y2;
	draw_screen_copy(NULL, NULL, &rectangle, colour);
	x1 = application_video_width - x2;
	x2 = application_video_width;
	rectangle.x1 = x1;
	rectangle.x2 = x2;
	draw_screen_copy(NULL, NULL, &rectangle, colour);
}

// FUNCTION: 0x4297d0
void draw_transition_source_rectangle(void)
{
	RGB_COLOUR colour;
	int x1;
	int y1;
	int x2;
	int y2;
	int clear;
	SCREEN_RECTANGLE rectangle;

	get_transition_screen_rectangle(&x1, &y1, &x2, &y2, &clear);
	if (clear)
		clear_screen_copy(sys_col_black);
	colour.r = 255;
	colour.g = 255;
	colour.b = 255;
	colour.a = 255;
	rectangle.x1 = x1;
	rectangle.y1 = y1;
	rectangle.x2 = x2;
	rectangle.y2 = y2;
	set_d3d_texture_stage_state(0, 5, 2);
	set_d3d_texture_stage_state(0, 6, 2);
	draw_screen_copy(&rectangle, NULL, NULL, colour);
}

// FUNCTION: 0x429860
void draw_transition_destination_rectangle(void)
{
	int x1;
	int y1;
	SCREEN_RECTANGLE rectangle;
	int y2;
	RGB_COLOUR colour;
	int clear;
	int x2;

	colour.r = 255;
	colour.g = 255;
	colour.b = 255;
	colour.a = 255;
	get_transition_screen_rectangle(&x1, &y1, &x2, &y2, &clear);
	if (clear)
		clear_screen_copy(sys_col_black);
	rectangle.x1 = x1;
	rectangle.y1 = y1;
	rectangle.x2 = x2;
	rectangle.y2 = y2;
	draw_screen_copy(NULL, NULL, &rectangle, colour);
}
