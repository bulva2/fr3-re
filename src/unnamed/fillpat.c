/* Object 45: a patterned rectangle fill on the current 2D surface. Original names and file unknown. */

#include <string.h>

extern void *active_screen;
extern char *get_screen_data(void *surface);
extern int get_screen_pitch(void *surface);
extern int get_screen_bytes_per_pixel(void *surface);
extern unsigned short get_screen_pixel_from_colour(int colour);

unsigned int fill_pattern[32] = {0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555, 0xaaaaaaaa, 0x55555555};

// FUNCTION: 0x40f3a0
void set_fill_pattern(unsigned int *pattern)
{
	memcpy(fill_pattern, pattern, sizeof(fill_pattern));
}

// FUNCTION: 0x40f3d0
void fill_pattern_rectangle(int x1, int y1, int x2, int y2, int colour)
{
	char *row = get_screen_data(active_screen);
	int pitch = get_screen_pitch(active_screen);

	row += pitch * y1;
	if (get_screen_bytes_per_pixel(active_screen) == 2)
	{
		unsigned short pixel = get_screen_pixel_from_colour(colour);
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
		int pixel = get_screen_pixel_from_colour(colour);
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
