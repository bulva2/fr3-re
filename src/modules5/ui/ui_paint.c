/* Object 174: grows the area of the screen to repaint, clamped to the screen.
   \modules5\ui\ui_paint.c: file name from Total Immersion Racing by link order; names are FR2's. */

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(x, max) ((x) < 0 ? 0 : (x) > (max) ? (max) : (x))

static int no_area_defined = 1;

static int repaint_x_min;
static int repaint_y_min;
static int repaint_x_max;
static int repaint_y_max;

extern int main_screen;
extern int get_screen_width(int screen);
extern int get_screen_height(int screen);

// FUNCTION: 0x47c860
void set_ui_repaint_area(int x_min, int y_min, int x_max, int y_max)
{
	int screen_width;
	int screen_height;

	if (no_area_defined)
	{
		repaint_x_min = x_min;
		repaint_y_min = y_min;
		repaint_x_max = x_max;
		repaint_y_max = y_max;
		no_area_defined = 0;
	}
	else
	{
		repaint_x_min = MIN(repaint_x_min, x_min);
		repaint_y_min = MIN(repaint_y_min, y_min);
		repaint_x_max = MAX(repaint_x_max, x_max);
		repaint_y_max = MAX(repaint_y_max, y_max);
	}
	screen_width = get_screen_width(main_screen);
	screen_height = get_screen_height(main_screen);
	repaint_x_min = CLAMP(repaint_x_min, screen_width);
	repaint_y_min = CLAMP(repaint_y_min, screen_height);
	repaint_x_max = CLAMP(repaint_x_max, screen_width);
	repaint_y_max = CLAMP(repaint_y_max, screen_height);
}
