/* Object 80: original names and file unknown (names are addresses). */

#include <stdlib.h>

extern unsigned long get_time_in_milliseconds(void);
extern int data_58f3a8;
void func_42ac70(int seed);

// FUNCTION: 0x42ac50
void func_42ac50(void)
{
	int seed;

	seed = get_time_in_milliseconds();
	if (!seed)
		seed = 1;
	func_42ac70(seed);
}

// FUNCTION: 0x42ac70
void func_42ac70(int seed)
{
	data_58f3a8 = seed;
	srand(seed);
}

// FUNCTION: 0x42ac80
int func_42ac80(void)
{
	return data_58f3a8;
}
