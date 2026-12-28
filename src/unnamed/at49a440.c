/* Original names and file unknown (names are addresses). */

#include <string.h>

extern void set_gameflow_selected_player_livery(int a, int b);
char *quick_race_names[] =
{
	"INVALID",
	"QRACE_1",
	"QRACE_2",
	"QRACE_3",
	"QRACE_4",
	"QRACE_5",
	"QRACE_6"
};
void set_next_quick_race(int *p);
void set_quick_race_index(int *p, int v);
int get_quick_race_index(int *p);

// FUNCTION: 0x49a440
void initialise_quick_race(int *p)
{
	memset(p, 0, 4);
	set_gameflow_selected_player_livery(0, 10);
	set_quick_race_index(p, 1);
}

// FUNCTION: 0x49a470
void deinitialise_quick_race(int *p)
{
	memset(p, 0, 4);
}

// FUNCTION: 0x49a490
void advance_quick_race(int *p)
{
	set_next_quick_race(p);
}

// FUNCTION: 0x49a4a0
void set_next_quick_race(int *p)
{
	int v = (get_quick_race_index(p) + 1) % 7;

	if (v == 0)
		v = 1;
	set_quick_race_index(p, v);
}

// FUNCTION: 0x49a4d0
void set_quick_race_index(int *p, int v)
{
	*p = v;
}

// FUNCTION: 0x49a4e0
int get_quick_race_index(int *p)
{
	return *p;
}

// FUNCTION: 0x49a4f0
char *get_quick_race_name(int *p)
{
	return quick_race_names[get_quick_race_index(p)];
}
