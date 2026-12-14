/* A timed transition: a state, a progress value that update_transition advances by speed / duration until it
   reaches 1, and a rectangle (fractions of the screen) with a colour. The
   seven uninitialised values are kept in one struct to get the original BSS order. FR3-only; file and all names are ours.
   Original range 0x40dc60-0x40de85. */

extern int get_screen_width(int screen);
extern int get_screen_height(int screen);
extern int main_screen;

typedef struct
{
	unsigned int b : 8;
	unsigned int g : 8;
	unsigned int r : 8;
	unsigned int a : 8;
} RGB_COLOUR;

float transition_value = 0.0f;
float transition_rate = 1.0f;
float transition_speed = 0.0f;

struct
{
	int state;
	float progress;
	float x1;
	float y1;
	float x2;
	float y2;
	RGB_COLOUR colour;
} transition;

// FUNCTION: 0x40dc60
void set_transition_state(int state)
{
	if (state == transition.state)
		return;
	transition.state = state;
	transition.progress = 0.0f;
}

// FUNCTION: 0x40dc80
int get_transition_state(void)
{
	return transition.state;
}

// FUNCTION: 0x40dc90
void set_transition_duration(float seconds)
{
	transition_rate = 1.0f / seconds;
}

// FUNCTION: 0x40dcb0
float get_transition_rate(void)
{
	return transition_rate;
}

// FUNCTION: 0x40dcc0
float get_transition_progress(void)
{
	return transition.progress;
}

// FUNCTION: 0x40dcd0
void reset_transition(void)
{
	transition.state = 1;
	transition.progress = 0.0f;
}

// FUNCTION: 0x40dcf0
void set_transition_rectangle(float x1, float y1, float x2, float y2, RGB_COLOUR colour)
{
	transition.x1 = x1;
	transition.y1 = y1;
	transition.x2 = x2;
	transition.y2 = y2;
	transition.colour = colour;
}

// FUNCTION: 0x40dd20
void get_transition_rectangle(float *x1, float *y1, float *x2, float *y2, RGB_COLOUR *colour)
{
	*x1 = transition.x1;
	*y1 = transition.y1;
	*x2 = transition.x2;
	*y2 = transition.y2;
	*colour = transition.colour;
}

// FUNCTION: 0x40dd60
void get_transition_screen_rectangle(int *x1, int *y1, int *x2, int *y2, RGB_COLOUR *colour)
{
	int sx1;
	int sy1;
	int sx2;
	int sy2;

	sx1 = get_screen_width(main_screen) * transition.x1;
	sy1 = get_screen_height(main_screen) * transition.y1;
	*x1 = sx1;
	*y1 = sy1;
	sx2 = get_screen_width(main_screen) * transition.x2;
	sy2 = get_screen_height(main_screen) * transition.y2;
	*x2 = sx2;
	*y2 = sy2;
	*colour = transition.colour;
}

// FUNCTION: 0x40de10
void set_transition_value(float value)
{
	transition_value = value;
}

// FUNCTION: 0x40de20
float get_transition_value(void)
{
	return transition_value;
}

// FUNCTION: 0x40de30
void set_transition_speed(float speed)
{
	transition_speed = speed;
}

// FUNCTION: 0x40de40
int update_transition(int next_state)
{
	transition.progress += transition_speed * transition_rate;
	if (transition.progress >= 1.0f)
	{
		if (next_state == transition.state)
			transition.progress = 1.0f;
		else
			set_transition_state(next_state);
		return 1;
	}
	return 0;
}
