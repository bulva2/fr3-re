/* Original names and file unknown (names are addresses). */

#include <random.h>

int data_5925e8 = 1;
int data_5925ec = 1;
void set_game_seed(int v);
void set_unread_game_seed_value(int v);

// FUNCTION: 0x4f7a40
void initialise_game_seed(void)
{
	set_game_seed(get_random_number_seed());
}

// FUNCTION: 0x4f7a50
void set_game_seed(int v)
{
	data_5925e8 = v;
}

// FUNCTION: 0x4f7a60
int get_game_seed(void)
{
	return data_5925e8;
}

// FUNCTION: 0x4f7a70
void initialise_unread_game_seed_value(void)
{
	set_unread_game_seed_value(1);
}

// FUNCTION: 0x4f7a80
void set_unread_game_seed_value(int v)
{
	data_5925ec = v;
}

// FUNCTION: 0x4f7a90
int get_game_seed_copy(void)
{
	return data_5925e8;
}
