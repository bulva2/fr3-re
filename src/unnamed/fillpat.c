/* Object 45: a patterned rectangle fill on the current 2D surface. Original names and file unknown. */

#include <string.h>

extern void *data_58cf68;
extern char *func_417fb0(void *surface);
extern int func_417fa0(void *surface);
extern int func_417d80(void *surface);
extern unsigned short func_41aaf0(int colour);

unsigned int fill_pattern[32] = {0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555};

// FUNCTION: 0x40f3a0
void set_fill_pattern(unsigned int *pattern)
{
	memcpy(fill_pattern, pattern, sizeof(fill_pattern));
}

// FUNCTION: 0x40f3d0
void fill_pattern_rectangle(int x1, int y1, int x2, int y2, int colour)
{
	char *row = func_417fb0(data_58cf68);
	int pitch = func_417fa0(data_58cf68);

	row += pitch * y1;
	if (func_417d80(data_58cf68) == 2)
	{
		unsigned short pixel = func_41aaf0(colour);
		int y;

		for (y = y1; y < y2; y++)
		{
			unsigned int bits = fill_pattern[y & 31];
			int x;

			for (x = x1; x < x2; x++)
				if ((1 << (31 - (x & 31))) & bits)
					((unsigned short *)row)[x] = pixel;
			row += pitch;
		}
	}
	else
	{
		int pixel = func_41aaf0(colour);
		int y;

		for (y = y1; y < y2; y++)
		{
			unsigned int bits = fill_pattern[y & 31];
			int x;

			for (x = x1; x < x2; x++)
				if ((1 << (31 - (x & 31))) & bits)
					((int *)row)[x] = pixel;
			row += pitch;
		}
	}
}
