/* \modules5\maths\random.c: the random number generator. Names are from FR2. */

#include <stdlib.h>
#include <frametime.h>
#include <random.h>

int random_number_seed = 1;

// FUNCTION: 0x42ac50
void initialise_random_number_generator(void)
{
	int seed = get_time_in_milliseconds();

	if (!seed)
		seed = 1;
	set_random_number_seed(seed);
}

// FUNCTION: 0x42ac70
void set_random_number_seed(int seed)
{
	random_number_seed = seed;
	srand(seed);
}

// FUNCTION: 0x42ac80
int get_random_number_seed(void)
{
	return random_number_seed;
}
