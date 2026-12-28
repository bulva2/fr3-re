/* \fr3\source\misc\timeaccl.c: time acceleration (slow motion, pause) and the fixed frame rates the game steps at.
   Original range 0x4f8eb0-0x4f9656. Names from FR2's timeaccl.c where it has the function; the rest are ours. */

#include <math.h>
#include <windows.h>
#include <debug.h>
#include <frametime.h>
#include <entity.h>

/* Declared before the rest, as in a header: this puts them in an earlier symbol block (BSS order). */
extern float one_over_game_delta_time;
extern float game_delta_time;

#define NUMBER_OF_FIXED_FRAME_RATES 35

typedef struct FIXED_FRAME_RATE
{
	int iterations;	// physics steps per frame: rigid_body_simulation_frequency (50) / frame_rate, rounded up
	float frame_rate;	// frames per second; recalculated from delta_time at start-up
	float delta_time;	// game time per frame in seconds, cut to whole 0.1 ms
	float iteration_delta_time;	// game time per physics step: delta_time / iterations
} FIXED_FRAME_RATE;

typedef struct REPLAY_STATE
{
	int unknown_0;
	unsigned char finished;
	unsigned char unknown_5[7];
	int mode;
} REPLAY_STATE;

extern int rigid_body_simulation_frequency;
extern float frame_time;
extern REPLAY_STATE *replay;
extern int get_display_refresh_rate(void);
extern int get_gameflow_number_of_players(void);
extern void gameflow_unpause_race(void);
extern void set_rigid_body_delta_time(float delta_time);
extern int get_replay_mode(void);
extern void set_replay_state(int mode);
extern int get_replay_state(void);
extern void add_replay_frame_rate_index(int index);
extern int get_next_replay_frame_rate_index(void);
extern void memory_stub_2(int a);
extern int add_joystick_force(int i, float force);

void set_time_acceleration(float time_accel);
void set_game_delta_time(float delta_time);
int get_fixed_frame_rate_index(void);
void set_fixed_frame_rate_index(int index);
void update_replay_delta_time(void);
int get_number_of_fixed_frame_rates(void);

int time_acceleration_unread_value = 0;
static int fixed_frame_rate_index = 6;
int replay_fixed_frame_rate_index = 0;

/* The frame rates the game can step at. Only frame_rate is written here, initialise_time_acceleration_system fills in the
   zeros. Each comment gives the entry's index and the values it ends up with: game time per frame, the time
   wait_for_fixed_frame_rate really waits (0.1 ms less, a rounding error) with the frame rate that gives, and physics steps. */
FIXED_FRAME_RATE fixed_frame_rates[NUMBER_OF_FIXED_FRAME_RATES] =
{
	{0, 0.0f, 0.0f, 0.0f},	// 0: no frame rate, never picked; a replay sets it when it has no frames left
	{0, 120.0f, 0.0f, 0.0f},	// 1: 8.3 ms game time, waits 8.2 ms (121.95 fps), 1 physics step
	{0, 115.0f, 0.0f, 0.0f},	// 2: 8.6 ms game time, waits 8.5 ms (117.65 fps), 1 physics step
	{0, 110.0f, 0.0f, 0.0f},	// 3: 9.0 ms game time, waits 8.9 ms (112.36 fps), 1 physics step
	{0, 105.0f, 0.0f, 0.0f},	// 4: 9.5 ms game time, waits 9.4 ms (106.38 fps), 1 physics step
	{0, 100.0f, 0.0f, 0.0f},	// 5: 9.9 ms game time, waits 9.8 ms (102.04 fps), 1 physics step
	{0, 95.0f, 0.0f, 0.0f},	// 6: 10.5 ms game time, waits 10.4 ms (96.15 fps), 1 physics step
	{0, 90.0f, 0.0f, 0.0f},	// 7: 11.1 ms game time, waits 11.0 ms (90.91 fps), 1 physics step
	{0, 85.0f, 0.0f, 0.0f},	// 8: 11.7 ms game time, waits 11.6 ms (86.21 fps), 1 physics step
	{0, 80.0f, 0.0f, 0.0f},	// 9: 12.4 ms game time, waits 12.3 ms (81.30 fps), 1 physics step
	{0, 75.0f, 0.0f, 0.0f},	// 10: 13.3 ms game time, waits 13.2 ms (75.76 fps), 1 physics step
	{0, 70.0f, 0.0f, 0.0f},	// 11: 14.2 ms game time, waits 14.1 ms (70.92 fps), 1 physics step
	{0, 65.0f, 0.0f, 0.0f},	// 12: 15.3 ms game time, waits 15.2 ms (65.79 fps), 1 physics step
	{0, 60.0f, 0.0f, 0.0f},	// 13: 16.6 ms game time, waits 16.5 ms (60.61 fps), 1 physics step
	{0, 55.0f, 0.0f, 0.0f},	// 14: 18.1 ms game time, waits 18.0 ms (55.56 fps), 1 physics step
	{0, 50.0f, 0.0f, 0.0f},	// 15: 19.9 ms game time, waits 19.8 ms (50.51 fps), 1 physics step
	{0, 47.5f, 0.0f, 0.0f},	// 16: 21.0 ms game time, waits 20.9 ms (47.85 fps), 2 physics steps
	{0, 45.0f, 0.0f, 0.0f},	// 17: 22.2 ms game time, waits 22.1 ms (45.25 fps), 2 physics steps
	{0, 42.5f, 0.0f, 0.0f},	// 18: 23.5 ms game time, waits 23.4 ms (42.74 fps), 2 physics steps
	{0, 40.0f, 0.0f, 0.0f},	// 19: 24.9 ms game time, waits 24.8 ms (40.32 fps), 2 physics steps
	{0, 37.5f, 0.0f, 0.0f},	// 20: 26.6 ms game time, waits 26.5 ms (37.74 fps), 2 physics steps
	{0, 35.0f, 0.0f, 0.0f},	// 21: 28.5 ms game time, waits 28.4 ms (35.21 fps), 2 physics steps
	{0, 32.5f, 0.0f, 0.0f},	// 22: 30.7 ms game time, waits 30.6 ms (32.68 fps), 2 physics steps
	{0, 30.0f, 0.0f, 0.0f},	// 23: 33.3 ms game time, waits 33.2 ms (30.12 fps), 2 physics steps
	{0, 27.5f, 0.0f, 0.0f},	// 24: 36.3 ms game time, waits 36.2 ms (27.62 fps), 2 physics steps
	{0, 25.0f, 0.0f, 0.0f},	// 25: 39.9 ms game time, waits 39.8 ms (25.13 fps), 2 physics steps
	{0, 22.5f, 0.0f, 0.0f},	// 26: 44.4 ms game time, waits 44.3 ms (22.57 fps), 3 physics steps
	{0, 20.0f, 0.0f, 0.0f},	// 27: 49.9 ms game time, waits 49.8 ms (20.08 fps), 3 physics steps
	{0, 16.666f, 0.0f, 0.0f},	// 28: 60.0 ms game time, waits 59.9 ms (16.69 fps), 4 physics steps
	{0, 15.0f, 0.0f, 0.0f},	// 29: 66.6 ms game time, waits 66.5 ms (15.04 fps), 4 physics steps
	{0, 12.5f, 0.0f, 0.0f},	// 30: 79.9 ms game time, waits 79.8 ms (12.53 fps), 4 physics steps
	{0, 10.0f, 0.0f, 0.0f},	// 31: 99.9 ms game time, waits 99.8 ms (10.02 fps), 5 physics steps
	{0, 5.0f, 0.0f, 0.0f},	// 32: 199.9 ms game time, waits 199.8 ms (5.01 fps), 10 physics steps
	{0, 2.0f, 0.0f, 0.0f},	// 33: 500.0 ms game time, waits 499.9 ms (2.00 fps), 25 physics steps
	{0, 1.0f, 0.0f, 0.0f},	// 34: 1000.0 ms game time, waits 999.9 ms (1.00 fps), 50 physics steps
};

float one_over_time_acceleration;
float time_acceleration;
unsigned int last_high_precision_system_timer_value;
float one_over_game_delta_time;
float game_delta_time;

// FUNCTION: 0x4f8eb0
void initialise_time_acceleration_system(void)
{
	int loop;
	int count = get_number_of_fixed_frame_rates();

	for (loop = 0; loop < count; loop++)
	{
		if (fixed_frame_rates[loop].frame_rate != 0.0f)
		{
			int iterations = ceil(rigid_body_simulation_frequency / fixed_frame_rates[loop].frame_rate);
			float delta_time;
			int ticks;

			fixed_frame_rates[loop].iterations = iterations;
			ticks = 1.0f / fixed_frame_rates[loop].frame_rate * 10000.0f;
			delta_time = ticks * 0.0001f;
			fixed_frame_rates[loop].delta_time = delta_time;
			fixed_frame_rates[loop].frame_rate = 1.0f / delta_time;
			fixed_frame_rates[loop].iteration_delta_time = delta_time / fixed_frame_rates[loop].iterations;
		}
	}
}

// FUNCTION: 0x4f8f70
void deinitialise_time_acceleration_system(void)
{
}

// FUNCTION: 0x4f8f80
void set_initial_time_acceleration(float initial_time_acceleration)
{
	replay_fixed_frame_rate_index = 0;
	fixed_frame_rate_index = 6;
	time_acceleration = initial_time_acceleration;
	time_acceleration_unread_value = 0;
}

// FUNCTION: 0x4f8fb0
void stop_time_acceleration_forces(void)
{
	int i;
	int count = get_gameflow_number_of_players();

	for (i = 0; i < count; i++)
	{
		memory_stub_2(i);
		add_joystick_force(i, 0.0f);
	}
}

// FUNCTION: 0x4f8fe0
void time_acceleration_events(void)
{
}

// FUNCTION: 0x4f8ff0
void zero_time_acceleration(void *ev)
{
	set_time_acceleration(0.0f);
}

// FUNCTION: 0x4f9000
void unzero_time_acceleration(void)
{
	set_time_acceleration(1.0f);
	initialise_timer();
	last_high_precision_system_timer_value = get_time_in_tenths_of_milliseconds();
}

// FUNCTION: 0x4f9020
void toggle_time_acceleration(void *ev)
{
	if (time_acceleration == 0.0f)
		unzero_time_acceleration();
	else
		zero_time_acceleration(ev);
}

// FUNCTION: 0x4f9040
void fast_forward_time_acceleration(void *ev)
{
	if (time_acceleration == 0.0f)
	{
		set_time_acceleration(0.03125f);
		initialise_timer();
	}
	else if (time_acceleration <= 1.0f)
		set_time_acceleration(time_acceleration * 2.0f);
	else
		set_time_acceleration(time_acceleration + 1.0f);
}

// FUNCTION: 0x4f90a0
void slow_mo_time_acceleration(void *ev)
{
	if (time_acceleration <= 1.0f)
		set_time_acceleration(time_acceleration * 0.5f);
	else
		set_time_acceleration(time_acceleration + -1.0f);
}

// FUNCTION: 0x4f90e0
void toggle_quarter_time_acceleration(void *ev)
{
	if (time_acceleration == 0.25f)
		set_time_acceleration(1.0f);
	else
		set_time_acceleration(0.25f);
}

// FUNCTION: 0x4f9110
void toggle_double_time_acceleration(void *ev)
{
	if (time_acceleration == 2.0f)
		set_time_acceleration(1.0f);
	else
		set_time_acceleration(2.0f);
}

// FUNCTION: 0x4f9140
void set_time_acceleration(float time_accel)
{
	float t = time_accel < 0.0f ? 0.0f : time_accel > 100.0f ? 100.0f : time_accel;

	time_acceleration = t;
	if (t == 0.0f)
	{
		one_over_time_acceleration = 0.0f;
		set_game_delta_time(0.0f);
		stop_time_acceleration_forces();
		set_rigid_body_delta_time(0.0f);
	}
	else
	{
		one_over_time_acceleration = 1.0f / t;
		set_game_delta_time(frame_time);
		set_rigid_body_delta_time(1.0f / rigid_body_simulation_frequency);
		time_acceleration_events();
	}
}

// FUNCTION: 0x4f91f0
int calculate_fixed_frame_rate_index(float delta_time)
{
	float frame_rate = 1.0f;
	float nearest_frame_rate_difference;
	int loop;
	int nearest_frame_rate_index;
	int found;

	if (delta_time != 0.0f)
		frame_rate = 1.0f / delta_time;
	nearest_frame_rate_index = -1;
	nearest_frame_rate_difference = 64000.0f;
	found = 0;
	for (loop = 1; loop < NUMBER_OF_FIXED_FRAME_RATES; loop++)
	{
		int allowable_frame_rate = 1;
		float frame_rate_difference = (float)fabs(fixed_frame_rates[loop].frame_rate - frame_rate);

		if (get_display_refresh_rate())
		{
			if (get_display_refresh_rate() < fixed_frame_rates[loop].frame_rate)
			{
				if ((float)fabs(get_display_refresh_rate() - fixed_frame_rates[loop].frame_rate) / get_display_refresh_rate() > 0.01f)
					allowable_frame_rate = 0;
			}
		}
		if (frame_rate < fixed_frame_rates[loop].frame_rate && loop < NUMBER_OF_FIXED_FRAME_RATES - 1
			&& (float)fabs(fixed_frame_rates[loop].frame_rate - fixed_frame_rates[loop + 1].frame_rate) * 0.05f < frame_rate_difference)
			continue;
		if (allowable_frame_rate)
		{
			if (nearest_frame_rate_index == -1 || frame_rate_difference < nearest_frame_rate_difference)
			{
				nearest_frame_rate_difference = frame_rate_difference;
				nearest_frame_rate_index = loop;
				found = 1;
			}
		}
	}
	if (found)
		return nearest_frame_rate_index;
#line 598 "\fr3\source\misc\timeaccl.c"
	set_error_location(__FILE__, __LINE__, 0); error_printf("TIMEACCL: Error matching frame rate %f", frame_rate);
	return 0;
}

// FUNCTION: 0x4f9350
int get_time_acceleration_loop_iterations(void)
{
	int value;

	if (time_acceleration < 1.0f && time_acceleration > 0.0f)
		value = 1;
	else
		value = time_acceleration;
	return value;
}

// FUNCTION: 0x4f93a0
void set_game_delta_time(float delta_time)
{
	game_delta_time = delta_time;
	one_over_game_delta_time = 3.4028234e38f;
	if (delta_time != 0.0f)
		one_over_game_delta_time = 1.0f / delta_time;
}

// FUNCTION: 0x4f93e0
int get_fixed_frame_rate_index(void)
{
	return fixed_frame_rate_index;
}

// FUNCTION: 0x4f93f0
void set_fixed_frame_rate_index(int index)
{
	fixed_frame_rate_index = index;
}

// FUNCTION: 0x4f9400
void wait_for_fixed_frame_rate(int index)
{
	unsigned int ticks = fixed_frame_rates[index].delta_time * 10000.0f;
	unsigned int elapsed = get_time_in_tenths_of_milliseconds() - last_high_precision_system_timer_value;

	while (elapsed < ticks)
	{
		unsigned int wait = elapsed / 100;

		if (wait > 0)
			wait--;
		Sleep(wait);
		elapsed = get_time_in_tenths_of_milliseconds() - last_high_precision_system_timer_value;
	}
	last_high_precision_system_timer_value += ticks;
}

// FUNCTION: 0x4f9470
void reset_fixed_frame_rate_index(void)
{
	fixed_frame_rate_index = calculate_fixed_frame_rate_index(frame_time);
	replay_fixed_frame_rate_index = 0;
}

// FUNCTION: 0x4f9490
void game_delta_time_begin_frame(void)
{
	unsigned int elapsed = get_time_in_tenths_of_milliseconds() - last_high_precision_system_timer_value;
	int index = calculate_fixed_frame_rate_index(elapsed * 0.0001f);

	if (get_replay_mode() == 3)
		index = index > replay_fixed_frame_rate_index ? index : replay_fixed_frame_rate_index;
	wait_for_fixed_frame_rate(index);
	update_frame_time();
}

// FUNCTION: 0x4f9500
void game_delta_time_end_frame(void)
{
	update_replay_delta_time();
	if (time_acceleration < 1.0f)
	{
		set_game_delta_time(fixed_frame_rates[fixed_frame_rate_index].delta_time * time_acceleration);
		set_rigid_body_delta_time(fixed_frame_rates[fixed_frame_rate_index].iteration_delta_time * time_acceleration);
	}
	else
	{
		set_game_delta_time(fixed_frame_rates[fixed_frame_rate_index].delta_time);
		set_rigid_body_delta_time(fixed_frame_rates[fixed_frame_rate_index].iteration_delta_time);
	}
}

// FUNCTION: 0x4f9580
void time_acceleration_stub_4f9580(void)
{
}

// FUNCTION: 0x4f9590
void update_replay_delta_time(void)
{
	switch (get_replay_mode())
	{
		case 1:
		case 2:
			add_replay_frame_rate_index(get_fixed_frame_rate_index());
			break;
		case 3:
			if (get_replay_state() != 2)
			{
				int index = get_next_replay_frame_rate_index();

				if (index == -1 || index == 0)
				{
					set_fixed_frame_rate_index(0);
					replay->finished = 1;
					set_replay_state(2);
					gameflow_unpause_race();
					notify_entity(5, get_gameplay_entity(), get_gameplay_entity());
				}
				else
				{
					set_fixed_frame_rate_index(index);
					replay_fixed_frame_rate_index = index;
				}
			}
			break;
		default:
#line 939 "\fr3\source\misc\timeaccl.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("TIMEACCL: illegal replay mode %d", replay->mode);
			break;
	}
}

// FUNCTION: 0x4f9650
int get_number_of_fixed_frame_rates(void)
{
	return NUMBER_OF_FIXED_FRAME_RATES;
}
