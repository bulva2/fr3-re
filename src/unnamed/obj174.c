/* Object 174: grows a screen rectangle to include another one, clamped to the screen. Original range
   0x47c860-0x47c993; file name and names are ours. */

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(x, max) ((x) < 0 ? 0 : (x) > (max) ? (max) : (x))

int dirty_rectangle_empty = 1;

int dirty_xmin;
int dirty_ymin;
int dirty_xmax;
int dirty_ymax;

extern int main_screen;
extern int get_screen_width(int screen);
extern int get_screen_height(int screen);

// FUNCTION: 0x47c860
void add_to_dirty_rectangle(int x1, int y1, int x2, int y2)
{
	int width;
	int height;

	if (dirty_rectangle_empty)
	{
		dirty_xmin = x1;
		dirty_ymin = y1;
		dirty_xmax = x2;
		dirty_ymax = y2;
		dirty_rectangle_empty = 0;
	}
	else
	{
		dirty_xmin = MIN(dirty_xmin, x1);
		dirty_ymin = MIN(dirty_ymin, y1);
		dirty_xmax = MAX(dirty_xmax, x2);
		dirty_ymax = MAX(dirty_ymax, y2);
	}
	width = get_screen_width(main_screen);
	height = get_screen_height(main_screen);
	dirty_xmin = CLAMP(dirty_xmin, width);
	dirty_ymin = CLAMP(dirty_ymin, height);
	dirty_xmax = CLAMP(dirty_xmax, width);
	dirty_ymax = CLAMP(dirty_ymax, height);
}
