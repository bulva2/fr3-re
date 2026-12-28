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

#endif
