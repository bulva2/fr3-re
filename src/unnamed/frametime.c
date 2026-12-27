/* Frame and real-time timing: timeGetTime for milliseconds, cross-checked against QueryPerformanceCounter when the
   machine has one (the counter is used only while it agrees with timeGetTime to within 2 ms). Original range
   0x40b010-0x40b3e1; file name unknown, names are ours. */

#include <limits.h>
#include <stdlib.h>
#include <windows.h>
#include <mmsystem.h>

typedef union
{
	struct
	{
		DWORD LowPart;
		LONG HighPart;
	} u;
	__int64 QuadPart;
} LARGE_INTEGER;

BOOL WINAPI QueryPerformanceCounter(LARGE_INTEGER *lpPerformanceCount);
BOOL WINAPI QueryPerformanceFrequency(LARGE_INTEGER *lpFrequency);

#pragma pack(4)
typedef struct TIMER_BASE
{
	DWORD time;
	LARGE_INTEGER count;
} TIMER_BASE;
#pragma pack()

float frame_time = 0.1f;
float frame_rate = 10.0f;
int timer_base_set = 0;
DWORD last_frame_time = 0;

double counter_tick_period;
LARGE_INTEGER previous_frame_count;
LARGE_INTEGER counter_frequency;
TIMER_BASE timer_base;
int use_performance_counter;

void reset_timer_base(void);
DWORD time_difference(DWORD now, DWORD then);

// FUNCTION: 0x40b010
void initialise_timer(void)
{
	last_frame_time = timeGetTime();
	frame_time = 1.0f / 30.0f;
	frame_rate = 30.0f;
	if (QueryPerformanceFrequency(&counter_frequency))
	{
		counter_tick_period = 1.0 / counter_frequency.QuadPart;
		QueryPerformanceCounter(&previous_frame_count);
		use_performance_counter = 1;
	}
	else
		use_performance_counter = 0;
	reset_timer_base();
}

// FUNCTION: 0x40b080
void reset_timer_base(void)
{
	timer_base.time = last_frame_time;
	timer_base.count = previous_frame_count;
	timer_base_set = 1;
}

// FUNCTION: 0x40b0b0
void update_frame_time(void)
{
	LARGE_INTEGER count;
	DWORD now, elapsed;

	now = timeGetTime();
	elapsed = time_difference(now, last_frame_time);
	last_frame_time = now;
	if (QueryPerformanceCounter(&count))
	{
		double ms = (count.QuadPart - previous_frame_count.QuadPart) * counter_tick_period;

		ms *= 1000.0;
		previous_frame_count.QuadPart = count.QuadPart;
		if (abs(elapsed - (int)ms) > 2)
			goto use_time;
		frame_time = ms * 0.001;
	}
	else
	{
use_time:
		frame_time = elapsed * 0.001f;
	}
	if (frame_time == 0.0f)
	{
		frame_time = 0.001f;
		frame_rate = 1000.0f;
	}
	else
		frame_rate = 1.0f / frame_time;
}

// FUNCTION: 0x40b1b0
DWORD get_time_in_milliseconds(void)
{
	LARGE_INTEGER count;
	DWORD now, elapsed;
	double time; /* milliseconds from the counter, then seconds from timeGetTime */

	if (!timer_base_set)
		reset_timer_base();
	now = timeGetTime();
	elapsed = time_difference(now, timer_base.time);
	if (QueryPerformanceCounter(&count))
	{
		int check; /* never set: an original bug, the compiler keeps it in EDI (callers leave anything there) */

		time = count.QuadPart - timer_base.count.QuadPart;
		time *= counter_tick_period;
		time *= 1000.0;
		if (check && abs(elapsed - (int)time) > 2)
			check = 0;
		if (check)
			return time;
	}
	time = elapsed * 0.001;
	timer_base.count.QuadPart = count.QuadPart - time * counter_frequency.QuadPart;
	return elapsed;
}

// FUNCTION: 0x40b290
DWORD get_time_in_tenths_of_milliseconds(void)
{
	LARGE_INTEGER count;
	DWORD now, elapsed;
	double time; /* milliseconds from the counter, then seconds from timeGetTime */

	if (!timer_base_set)
		reset_timer_base();
	now = timeGetTime();
	elapsed = time_difference(now, timer_base.time);
	if (QueryPerformanceCounter(&count))
	{
		int check; /* never set: an original bug, the compiler keeps it in EDI (callers leave anything there) */

		time = count.QuadPart - timer_base.count.QuadPart;
		time *= counter_tick_period;
		time *= 1000.0;
		
		/* This check causes a bug: when timeGetTime is late, switching to it makes the time go back. If it lands before the last
		   frame, the frame limiter in timeaccl.c stops working and the game runs too fast (docs/known-bugs/frame-rate-unlock.md). */
		if (check && abs(elapsed - (int)time) > 2)	// do they differ by more than 2 ms?
			check = 0;
		if (check)
			return time * 10.0;	// no: use the precise clock
	}
	
	time = elapsed * 0.001;
	timer_base.count.QuadPart = count.QuadPart - time * counter_frequency.QuadPart;
	return elapsed * 10;	// yes: use timeGetTime instead
}

// FUNCTION: 0x40b380
void deinitialise_timer(void)
{
}

// FUNCTION: 0x40b390
DWORD time_difference(DWORD now, DWORD then)
{
	double a, b;

	if (now < then)
	{
		a = now;
		b = then;
		b -= UINT_MAX + 1.0;	// timeGetTime started again from 0 (every 49.7 days): add one full round
		a -= b;
		return a;
	}
	return now - then;
}
