/* Object 58 (original file name unknown): drawing a one-pixel line into a locked 16-bit surface. Names are ours. */

#include <fpu.h>

typedef struct LINE_POINT
{
	char pad_0[0x10];
	float x;
	float y;
	char pad_18[0x28 - 0x18];
	struct LINE_POINT *next;
} LINE_POINT;

extern void *active_screen;
extern char *get_screen_data(void *surface);
extern int get_screen_pitch(void *surface);

// FUNCTION: 0x41ba00
void put_line_pixel_16_bit(int x, int y, int colour)
{
	unsigned short *pixels = (unsigned short *)get_screen_data(active_screen);
	int pitch = get_screen_pitch(active_screen);

	pixels = (unsigned short *)((char *)pixels + pitch * y);
	pixels[x] = colour;
}

// FUNCTION: 0x41ba30
void draw_line_16_bit(LINE_POINT *point, unsigned short colour, float unused1, float unused2, float unused3)
{
	int x1;
	int y1;
	int x2;
	int y2;
	int dx;
	int dy;
	int error;
	unsigned short pixel = colour;
	int ady;
	int ndy;

	float_to_int(point->x, &x1);
	float_to_int(point->y, &y1);
	float_to_int(point->next->x, &x2);
	float_to_int(point->next->y, &y2);
	dx = x2 - x1;
	dy = y2 - y1;
	if (dx < 0)
	{
		ady = dy;
		dx = -dx;
		if (dy < 0)
		{
			ndy = -dy;
			if (dx > ndy)
			{
				error = (dx + 1) >> 1;
				for (; x1 > x2; x1--)
				{
					put_line_pixel_16_bit(x1, y1, pixel);
					error -= ndy;
					if (error < 0)
					{
						y1--;
						error += dx;
					}
				}
			}
			else
			{
				error = (ndy + 1) >> 1;
				for (; y1 > y2; y1--)
				{
					put_line_pixel_16_bit(x1, y1, pixel);
					error -= dx;
					if (error < 0)
					{
						error += ndy;
						x1--;
					}
				}
			}
		}
		else
		{
			if (dx > ady)
			{
				error = (dx + 1) >> 1;
				for (; x1 > x2; x1--)
				{
					put_line_pixel_16_bit(x1, y1, pixel);
					error -= ady;
					if (error < 0)
					{
						y1++;
						error += dx;
					}
				}
			}
			else
			{
				error = (ady + 1) >> 1;
				for (; y1 < y2; y1++)
				{
					put_line_pixel_16_bit(x1, y1, pixel);
					error -= dx;
					if (error < 0)
					{
						error += ady;
						x1--;
					}
				}
			}
		}
	}
	else
	{
		ady = dy;
		if (dy < 0)
		{
			ndy = -dy;
			if (dx > ndy)
			{
				error = (dx + 1) >> 1;
				for (; x1 < x2; x1++)
				{
					put_line_pixel_16_bit(x1, y1, pixel);
					error -= ndy;
					if (error < 0)
					{
						y1--;
						error += dx;
					}
				}
			}
			else
			{
				error = (ndy + 1) >> 1;
				for (; y1 > y2; y1--)
				{
					put_line_pixel_16_bit(x1, y1, pixel);
					error -= dx;
					if (error < 0)
					{
						error += ndy;
						x1++;
					}
				}
			}
		}
		else
		{
			if (dx > ady)
			{
				error = (dx + 1) >> 1;
				for (; x1 < x2; x1++)
				{
					put_line_pixel_16_bit(x1, y1, pixel);
					error -= ady;
					if (error < 0)
					{
						y1++;
						error += dx;
					}
				}
			}
			else
			{
				error = (ady + 1) >> 1;
				for (; y1 < y2; y1++)
				{
					put_line_pixel_16_bit(x1, y1, pixel);
					error -= dx;
					if (error < 0)
					{
						error += ady;
						x1++;
					}
				}
			}
		}
	}
}

// FUNCTION: 0x41bd30
void line16_stub_41bd30(LINE_POINT *point, unsigned short colour, float unused1, float unused2, float unused3)
{
}
