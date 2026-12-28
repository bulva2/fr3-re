/* Speed streaks (our file and function names; the texture's name is SPEED_STREAK): streaks that run from the edges of the screen
   towards its centre while the player drafts another car. Original range 0x44d6e0-0x44dddf. */

#include <stddef.h>
#include <math.h>
#include <maths.h>
#include <random.h>
#include <rgb.h>
#include <vertex.h>
#include <obj3d.h>
#include <speedstr.h>

#define STREAKS_ACROSS 12
#define STREAKS_DOWN 9
#define NUMBER_OF_SPEED_STREAKS ((STREAKS_ACROSS + STREAKS_DOWN) * 2)

#define RANDOM_NUMBER() (random_number_seed = random_number_seed * 1103515245 + 12345, (random_number_seed >> 16) & 0x7fff)

extern void set_d3d_alpha_fog_zbuffer(int a, int b, int c, int d);
extern void set_d3d_gouraud_texture_shading(TEXTURE *texture);
extern void set_d3d_render_state(int state, int value);
extern void draw_shaded_textured_polygon(VERTEX *polygon);

void set_speed_streak_render_state(TEXTURE *texture);

TEXTURE *speed_streak_texture = NULL;
int speed_streak_fading_in[NUMBER_OF_SPEED_STREAKS];
float speed_streak_offsets[NUMBER_OF_SPEED_STREAKS];
float speed_streak_brightness[NUMBER_OF_SPEED_STREAKS];

// FUNCTION: 0x44d6e0
void initialise_speed_streaks(void)
{
	int i;

	for (i = 0; i < NUMBER_OF_SPEED_STREAKS; i++)
	{
		speed_streak_fading_in[i] = i & 1;
		if (i & 1)
		{
			speed_streak_brightness[i] = RANDOM_NUMBER() * (1.0f / 32767.0f) * 0.5f;
			speed_streak_offsets[i] = RANDOM_NUMBER() * (1.0f / 32767.0f) * 0.25f + 0.5f;
		}
		else
		{
			speed_streak_brightness[i] = RANDOM_NUMBER() * (1.0f / 32767.0f) * 0.5f + 0.5f;
			speed_streak_offsets[i] = RANDOM_NUMBER() * (1.0f / 32767.0f) * 0.25f;
		}
	}
}

// FUNCTION: 0x44d7d0
void set_speed_streak_texture(TEXTURE *texture)
{
	speed_streak_texture = texture;
}

// FUNCTION: 0x44d7e0
void speed_streaks_stub_44d7e0(void)
{
}

// FUNCTION: 0x44d7f0
void update_speed_streak(int i, float speed, float unused)
{
	float step;

	if (speed <= 0.0f)
		return;
	speed_streak_offsets[i] += speed * 1.5f;
	speed_streak_offsets[i] = frac(speed_streak_offsets[i]);
	step = speed * 3.0f;
	if (speed_streak_fading_in[i])
	{
		speed_streak_brightness[i] += step;
		if (speed_streak_brightness[i] >= 1.0f)
		{
			speed_streak_brightness[i] = 1.0f - frac(speed_streak_brightness[i]);
			speed_streak_fading_in[i] = 0;
		}
	}
	else
	{
		speed_streak_brightness[i] -= step;
		if (speed_streak_brightness[i] <= 0.0f)
		{
			speed_streak_brightness[i] = -frac(speed_streak_brightness[i]);
			speed_streak_fading_in[i] = 1;
		}
	}
}

// FUNCTION: 0x44d8f0
void draw_speed_streak(int i, float x1, float y1, float x2, float y2, float centre_x, float centre_y, RGB_COLOUR centre_colour,
	RGB_COLOUR colour, float strength, float length)
{
	VERTEX vertices[4];
	float x;
	float offset;
	float y;
	unsigned char g;
	float dy;
	unsigned char r;
	float streak_strength = speed_streak_brightness[i];
	unsigned char b;
	float dx;
	float magnitude;
	float v2;
	float v1;

	if (streak_strength <= 0.0f)
		return;
	vertices[0].z = 10.0f;
	vertices[1].z = 10.0f;
	vertices[2].z = 10.0f;
	vertices[3].z = 10.0f;
	vertices[0].next_vertex = &vertices[1];
	vertices[1].next_vertex = &vertices[2];
	vertices[2].next_vertex = &vertices[3];
	vertices[3].next_vertex = NULL;
	vertices[0].i = x1;
	vertices[0].j = y1;
	vertices[1].i = x2;
	vertices[1].j = y2;
	dx = x1 - centre_x;
	dy = y1 - centre_y;
	magnitude = (float)sqrt(dx * dx + dy * dy);
	dx *= (1.0f / magnitude);
	dy *= (1.0f / magnitude);
	x = centre_x + dx * length;
	y = centre_y + dy * length;
	vertices[2].i = x;
	vertices[2].j = y;
	dx = x2 - centre_x;
	dy = y2 - centre_y;
	magnitude = (float)sqrt(dx * dx + dy * dy);
	dx *= (1.0f / magnitude);
	dy *= (1.0f / magnitude);
	x = centre_x + dx * length;
	y = centre_y + dy * length;
	vertices[3].i = x;
	vertices[3].j = y;
	offset = speed_streak_offsets[i];
	if (i & 1)
	{
		v1 = 0.0f;
		v2 = 1.0f;
	}
	else
	{
		v1 = 1.0f;
		v2 = 0.0f;
	}
	vertices[0].u = offset;
	vertices[0].v = v1;
	vertices[1].u = offset;
	vertices[1].v = v2;
	vertices[2].u = offset + 1.0f;
	vertices[2].v = v1;
	vertices[3].u = offset + 1.0f;
	vertices[3].v = v2;
	vertices[0].q = 1.0f;
	vertices[1].q = 1.0f;
	vertices[2].q = 0.25f;
	vertices[3].q = 0.25f;
	streak_strength *= strength;
	r = (unsigned char)(colour.r * streak_strength);
	g = (unsigned char)(colour.g * streak_strength);
	b = (unsigned char)(colour.b * streak_strength);
	vertices[0].colour1.r = r;
	vertices[0].colour1.g = g;
	vertices[0].colour1.b = b;
	vertices[0].colour1.a = 255;
	vertices[1].colour1.r = r;
	vertices[1].colour1.g = g;
	vertices[1].colour1.b = b;
	vertices[1].colour1.a = 255;
	r = (unsigned char)(centre_colour.r * streak_strength);
	g = (unsigned char)(centre_colour.g * streak_strength);
	b = (unsigned char)(centre_colour.b * streak_strength);
	vertices[2].colour1.r = r;
	vertices[2].colour1.g = g;
	vertices[2].colour1.b = b;
	vertices[2].colour1.a = 0;
	vertices[3].colour1.r = r;
	vertices[3].colour1.g = g;
	vertices[3].colour1.b = b;
	vertices[3].colour1.a = 0;
	draw_shaded_textured_polygon(vertices);
}

// FUNCTION: 0x44dbf0
void update_speed_streaks(float speed, float unused)
{
	int i;

	for (i = 0; i < NUMBER_OF_SPEED_STREAKS; i++)
		update_speed_streak(i, speed, unused);
}

// FUNCTION: 0x44dc10
void draw_speed_streaks(float x1, float y1, float x2, float y2, float centre_x, float centre_y, RGB_COLOUR centre_colour,
	RGB_COLOUR colour, float strength)
{
	float x;
	float y;
	float length;
	float x_end;
	int i;
	float y_end;
	float height;
	float width;
	int streak;
	float x_step;
	float y_step;

	if (strength < 0.01f)
		return;
	set_speed_streak_render_state(speed_streak_texture);
	width = x2 - x1;
	height = y2 - y1;
	x_step = width * (1.0f / STREAKS_ACROSS);
	y_step = height * (1.0f / STREAKS_DOWN);
	length = width * 0.125f;
	streak = 0;
	for (i = 0; i < STREAKS_ACROSS; i++)
	{
		x = i * x_step;
		x_end = x + x_step;
		draw_speed_streak(streak++, x, y1, x_end, y1, centre_x, centre_y, centre_colour, colour, strength, length);
	}
	for (i = 0; i < STREAKS_DOWN; i++)
	{
		y = i * y_step;
		y_end = y + y_step;
		draw_speed_streak(streak++, x2, y, x2, y_end, centre_x, centre_y, centre_colour, colour, strength, length);
	}
	for (i = 0; i < STREAKS_ACROSS; i++)
	{
		float middle = 6.0f;
		float fade = (float)fabs(i - middle) / middle;

		fade *= fade;
		x = i * x_step;
		x_end = x + x_step;
		draw_speed_streak(streak++, x, y2, x_end, y2, centre_x, centre_y, centre_colour, colour, strength * fade, length);
	}
	for (i = 0; i < STREAKS_DOWN; i++)
	{
		y = i * y_step;
		y_end = y + y_step;
		draw_speed_streak(streak++, x1, y, x1, y_end, centre_x, centre_y, centre_colour, colour, strength, length);
	}
}

// FUNCTION: 0x44dda0
void set_speed_streak_render_state(TEXTURE *texture)
{
	set_d3d_alpha_fog_zbuffer(1, 0, 0, 0);
	set_d3d_render_state(0x13, 2);
	set_d3d_render_state(0x14, 2);
	set_d3d_gouraud_texture_shading(texture);
}
