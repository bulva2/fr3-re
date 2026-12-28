/* The effect on a player's view while their car is in the slipstream of another. Original range 0x51a6c0-0x51a817; file name
   unknown. Names are FR2's where it has them. */

#include <drafting.h>
#include <colour.h>
#include <speedstr.h>

#define MAX_PLAYERS 2

typedef struct
{
	int enabled;
	RGB_COLOUR colour;
	float strength;
} DRAFTING_EFFECT_TYPE;

float boost_effect_time = 0.0f;

DRAFTING_EFFECT_TYPE application_drafting_effect[MAX_PLAYERS];

// FUNCTION: 0x51a6c0
void initialise_application_drafting_effect(void)
{
	int loop;

	for (loop = 0; loop < MAX_PLAYERS; loop++)
	{
		application_drafting_effect[loop].enabled = 0;
		application_drafting_effect[loop].colour = sys_col_black;
		application_drafting_effect[loop].strength = 0.0f;
	}
}

// FUNCTION: 0x51a6f0
void update_drafting_speed_streaks(float strength)
{
	update_speed_streaks(strength, 1.0f);
}

// FUNCTION: 0x51a710
void set_application_drafting_effect_enabled(int player_index, int enabled)
{
	application_drafting_effect[player_index].enabled = enabled;
}

// FUNCTION: 0x51a730
void set_application_drafting_effect_colour(int player_index, RGB_COLOUR col)
{
	application_drafting_effect[player_index].colour.r = col.r;
	application_drafting_effect[player_index].colour.g = col.g;
	application_drafting_effect[player_index].colour.b = col.b;
	application_drafting_effect[player_index].colour.a = col.a;
}

// FUNCTION: 0x51a770
void set_application_drafting_effect_strength(int player_index, float strength)
{
	application_drafting_effect[player_index].strength = strength;
}

// FUNCTION: 0x51a790
int get_application_drafting_effect_enabled(int player_index)
{
	return application_drafting_effect[player_index].enabled;
}

// FUNCTION: 0x51a7b0
RGB_COLOUR get_application_drafting_effect_colour(int player_index)
{
	return application_drafting_effect[player_index].colour;
}

// FUNCTION: 0x51a7d0
float get_application_drafting_effect_strength(int player_index)
{
	return application_drafting_effect[player_index].strength;
}

// FUNCTION: 0x51a7f0
void update_boost_effect_time(float delta_time)
{
	boost_effect_time += delta_time;
}

// FUNCTION: 0x51a810
float get_boost_effect_time(void)
{
	return boost_effect_time;
}
