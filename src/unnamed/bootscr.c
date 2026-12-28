/* The pictures shown while the game starts. Original range 0x51cc10-0x51ce16; file name unknown. Names are FR2's. */

#include <windows.h>
#include <frametime.h>
#include <screen.h>
#include <control.h>
#include <ev_push.h>
#include <inputsys.h>
#include <gamepool.h>
#include <ui_sys.h>
#include <colour.h>

#define BOOT_SCREEN_MEMORY_POOL 0x38
#define BOOT_SCREEN_FADE_TIME 0.25f
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

extern void *create_game_texture_graphic_from_collection(int pool, char *directory, char *name);
extern void begin_graphics_frame(void);
extern void end_graphics_frame(void);
extern void flip_graphics_frame(void);
extern int begin_2d_rendering(void);
extern void end_2d_rendering(void);

int boot_screen_skipped = 0;

void set_boot_screen_events(void);

// FUNCTION: 0x51cc10
void display_boot_screen(char *directory, char *name)
{
	float time;
	RGB_COLOUR colour;
	void *graphic;
	int finished;

	colour.r = 255;
	colour.g = 255;
	colour.b = 255;
	graphic = create_game_texture_graphic_from_collection(BOOT_SCREEN_MEMORY_POOL, directory, name);
	time = 0.0f;
	initialise_timer();
	finished = 0;
	do
	{
		time += frame_time;
		begin_graphics_frame();
		if (begin_2d_rendering())
		{
			fill_rectangle(0, 0, get_screen_width(main_screen), get_screen_height(main_screen), sys_col_black);
			if (time >= BOOT_SCREEN_FADE_TIME)
			{
				finished = 1;
				colour.a = 255;
			}
			else
			{
				float alpha = time * (1.0f / BOOT_SCREEN_FADE_TIME) * 255.0f;

				alpha = CLAMP(alpha, 0.0f, 255.0f);
				colour.a = (unsigned char)alpha;
			}
			draw_texture_graphic(0.0f, 0.0f, (float)get_screen_width(main_screen), (float)get_screen_height(main_screen), graphic, colour);
			end_2d_rendering();
		}
		end_graphics_frame();
		flip_graphics_frame();
		update_frame_time();
	}
	while (!finished);
	destroy_texture_graphic(graphic);
}

// FUNCTION: 0x51cd60
void wait_boot_screen(float minimum_time, float maximum_time)
{
	float time = 0.0f;

	boot_screen_skipped = 0;
	push_events(set_boot_screen_events, "BOOT EVENTS");
	initialise_timer();
	do
	{
		time += frame_time;
		update_input_system();
		Sleep(20);
		update_frame_time();
	}
	while (!(time > maximum_time || (boot_screen_skipped && time > minimum_time)));
	pop_events(set_boot_screen_events);
}

// FUNCTION: 0x51cde0
void boot_screen_skip_event(EVENT *event)
{
	boot_screen_skipped = 1;
}

// FUNCTION: 0x51cdf0
void set_boot_screen_events(void)
{
	int player_index;

	for (player_index = 0; player_index < 2; player_index++)
		set_global_input_event(player_index, EVENT_TYPE_PRESSED, boot_screen_skip_event, 0, 1);
}
