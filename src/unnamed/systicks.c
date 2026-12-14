/* System tick counter and multimedia timers. system_ticks counts hundredths of a second: a 100 ms WM_TIMER adds 10.
   create_system_timer/destroy_system_timer wrap timeSetEvent for periodic callbacks; nothing in the retail game
   calls them (nor update_system_ticks, the 10 ms tick callback or system_sleep). Original range 0x40b3f0-0x40b6ab;
   file name unknown, names are ours. Both slot searches leave the index one past the slot they found, and
   deinitialisation ends a timer period of 10 where initialisation began one of 1: original bugs, kept. */

#include <windows.h>

typedef struct
{
	UINT wPeriodMin;
	UINT wPeriodMax;
} TIMECAPS;

typedef void (CALLBACK *LPTIMECALLBACK)(UINT uTimerID, UINT uMsg, DWORD dwUser, DWORD dw1, DWORD dw2);

UINT WINAPI timeGetDevCaps(TIMECAPS *ptc, UINT cbtc);
UINT WINAPI timeBeginPeriod(UINT uPeriod);
UINT WINAPI timeEndPeriod(UINT uPeriod);
UINT WINAPI timeSetEvent(UINT uDelay, UINT uResolution, LPTIMECALLBACK fptc, DWORD dwUser, UINT fuEvent);
UINT WINAPI timeKillEvent(UINT uTimerID);
UINT WINAPI SetTimer(HWND hWnd, UINT nIDEvent, UINT uElapse, void *lpTimerFunc);
BOOL WINAPI KillTimer(HWND hWnd, UINT uIDEvent);

#define TIMERR_NOCANDO 97
#define TIME_PERIODIC 1
#define MAX_SYSTEM_TIMERS 16

typedef LRESULT (*MESSAGE_HANDLER)(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
typedef void (*SYSTEM_TIMER_FUNCTION)(void);

typedef struct SYSTEM_TIMER
{
	int used;
	UINT id;
} SYSTEM_TIMER;

extern HWND main_window;
extern int application_active;
extern int application_quitting;
extern void add_shutdown_function(void (*function)(void));
extern int add_message_handler(UINT msg, MESSAGE_HANDLER handler);

SYSTEM_TIMER system_timers[MAX_SYSTEM_TIMERS];
int number_of_system_timers;
UINT tick_timer;
int system_timer_unused;
volatile int system_ticks;

void deinitialise_system_ticks(void);
void CALLBACK system_timer_callback(UINT id, UINT msg, DWORD user, DWORD dw1, DWORD dw2);
LRESULT system_ticks_message_handler(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

// FUNCTION: 0x40b3f0
int initialise_system_ticks(void)
{
	TIMECAPS caps;
	int i;

	system_ticks = 0;
	number_of_system_timers = 0;
	for (i = 0; i < MAX_SYSTEM_TIMERS; i++)
	{
		system_timers[i].used = 0;
		system_timers[i].id = 0;
	}
	add_shutdown_function(deinitialise_system_ticks);
	add_message_handler(WM_TIMER, system_ticks_message_handler);
	timeGetDevCaps(&caps, sizeof(caps));
	if (timeBeginPeriod(1) == TIMERR_NOCANDO)
		return 0;
	tick_timer = 1;
	SetTimer(main_window, 1, 100, 0);
	return 1;
}

// FUNCTION: 0x40b490
void deinitialise_system_ticks(void)
{
	int i;

	for (i = 0; i < number_of_system_timers; i++)
	{
		if (system_timers[i].used)
		{
			timeKillEvent(system_timers[i].id);
			system_timers[i].used = 0;
			system_timers[i].id = 0;
		}
	}
	timeEndPeriod(10);
	if (tick_timer)
	{
		KillTimer(main_window, tick_timer);
		tick_timer = 0;
	}
}

// FUNCTION: 0x40b510
UINT create_system_timer(UINT delay, UINT resolution, SYSTEM_TIMER_FUNCTION function)
{
	int i, found;

	found = 0;
	for (i = 0; i < MAX_SYSTEM_TIMERS && !found; i++)
	{
		if (!system_timers[i].used)
			found = 1;
	}
	if (!found)
		return 0;
	system_timers[i].id = timeSetEvent(delay, resolution, system_timer_callback, (DWORD)function, TIME_PERIODIC);
	if (!system_timers[i].id)
		return 0;
	system_timers[i].used = 1;
	number_of_system_timers++;
	return system_timers[i].id;
}

// FUNCTION: 0x40b590
int destroy_system_timer(void)
{
	int i, found;

	found = 0;
	for (i = 0; i < number_of_system_timers && !found; i++)
	{
		if (system_timers[i].used && system_timers[i].id)
			found = 1;
	}
	if (!found)
		return 0;
	timeKillEvent(system_timers[i].id);
	system_timers[i].used = 0;
	return 1;
}

// FUNCTION: 0x40b600
void CALLBACK system_timer_callback(UINT id, UINT msg, DWORD user, DWORD dw1, DWORD dw2)
{
	SYSTEM_TIMER_FUNCTION function = (SYSTEM_TIMER_FUNCTION)user;

	if (!application_quitting && application_active && function)
		function();
}

// FUNCTION: 0x40b630
void update_system_ticks(void)
{
	if (!application_quitting && application_active)
		system_ticks += 10;
}

// FUNCTION: 0x40b650
LRESULT system_ticks_message_handler(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	if (!application_quitting && application_active)
		system_ticks += 10;
	return 0;
}

// FUNCTION: 0x40b670
void CALLBACK system_ticks_timer_callback(UINT id, UINT msg, DWORD user, DWORD dw1, DWORD dw2)
{
	if (!application_quitting && application_active)
		system_ticks++;
}

// FUNCTION: 0x40b6a0
void system_sleep(DWORD milliseconds)
{
	Sleep(milliseconds);
}
