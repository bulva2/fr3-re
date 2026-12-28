/* \fr3\source\misc\timeaccl.c: the fixed frame rates. Header name is ours. */
#ifndef _TIMEACCL_H
#define _TIMEACCL_H

typedef struct FIXED_FRAME_RATE
{
	int iterations;	// physics steps per frame: rigid_body_simulation_frequency (50) / frame_rate, rounded up
	float frame_rate;	// frames per second; recalculated from delta_time at start-up
	float delta_time;	// game time per frame in seconds, cut to whole 0.1 ms
	float iteration_delta_time;	// game time per physics step: delta_time / iterations
} FIXED_FRAME_RATE;

extern FIXED_FRAME_RATE fixed_frame_rates[];

extern int calculate_fixed_frame_rate_index(float delta_time);
extern int get_fixed_frame_rate_index(void);
extern void set_fixed_frame_rate_index(int index);
extern void reset_fixed_frame_rate_index(void);
extern int get_number_of_fixed_frame_rates(void);

extern void initialise_time_acceleration_system(void);
extern void deinitialise_time_acceleration_system(void);
extern void set_initial_time_acceleration(float initial_time_acceleration);
extern void set_time_acceleration(float time_accel);
extern int get_time_acceleration_loop_iterations(void);
extern void set_game_delta_time(float delta_time);
extern void game_delta_time_begin_frame(void);
extern void game_delta_time_end_frame(void);
extern void time_acceleration_stub_4f9580(void);

#endif
