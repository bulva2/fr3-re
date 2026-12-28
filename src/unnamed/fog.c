/* Object 50 (original file name unknown): linear fog, set as Direct3D render states. Names are ours. */

#include <rgb.h>

#define D3DCOLOR_ARGB(a, r, g, b) ((unsigned long)((((a) & 0xff) << 24) | (((r) & 0xff) << 16) | (((g) & 0xff) << 8) | ((b) & 0xff)))

extern void set_d3d_render_state(int state, int value);
extern void set_d3d_float_render_state(int state, float value);

const float fog_table[] = { 0.0f, 1.0f, 255.0f };

float fog_value;					/* first: the edge of a symbol block (BSS order) */
double fog_end_squared;
double fog_start_squared;
double fog_range_squared_reciprocal;
double fog_range_square;
float fog_reciprocal_range;
float fog_slope;
int fog_enable;
float fog_length;
float fog_scale;
float fog_end;
RGB_COLOUR fog_colour;
RGB_COLOUR fog_specular_colour;
float fog_minimum;
float fog_intercept;

// FUNCTION: 0x414bc0
float func_414bc0(float z)
{
	float fog = fog_intercept - z;

	if (*(int *)&fog < *(int *)&fog_table[0])
		return 0;
	fog *= fog_scale;
	if (*(int *)&fog > *(int *)&fog_table[2])
		fog = 255.0f;
	return fog;
}

// FUNCTION: 0x414c30
void func_414c30(int enabled, RGB_COLOUR colour, float start, float end, float unused1, float unused2)
{
	float range;

	fog_length = end - start;
	fog_minimum = start;
	*(int *)&fog_end = *(int *)&end;
	fog_range_square = fog_length * fog_length;
	fog_range_squared_reciprocal = 1.0 / fog_range_square;
	fog_start_squared = start * start;
	fog_reciprocal_range = 1.0f / fog_length;
	fog_end_squared = end * end;
	fog_slope = 255.0f / fog_length;
	fog_scale = 255.0f / fog_length;
	fog_colour = colour;
	fog_enable = enabled;
	fog_specular_colour.r = 0;
	fog_specular_colour.g = 0;
	fog_specular_colour.b = 0;
	fog_specular_colour.a = 0xff;
	fog_intercept = fog_length - start;
}

// FUNCTION: 0x414cf0
void func_414cf0(void)
{
	if (fog_enable)
	{
		set_d3d_render_state(0x1c, 1);
		set_d3d_render_state(0x23, 0);
		set_d3d_render_state(0x8c, 3);
		set_d3d_float_render_state(0x24, fog_minimum);
		set_d3d_float_render_state(0x25, fog_end);
		set_d3d_render_state(0x22, D3DCOLOR_ARGB(0xff, fog_colour.r, fog_colour.g, fog_colour.b));
	}
	else
		set_d3d_render_state(0x1c, 0);
}

// FUNCTION: 0x414da0
void func_414da0(unsigned char alpha)
{
	fog_specular_colour.r = 0;
	fog_specular_colour.g = 0;
	fog_specular_colour.b = 0;
	fog_specular_colour.a = alpha;
}

// FUNCTION: 0x414dc0
void func_414dc0(void)
{
	set_d3d_render_state(0x1c, 0);
}

// FUNCTION: 0x414dd0
void func_414dd0(void)
{
	if (fog_enable)
	{
		set_d3d_render_state(0x1c, 1);
		set_d3d_render_state(0x23, 0);
		set_d3d_render_state(0x8c, 3);
		set_d3d_float_render_state(0x24, fog_minimum);
		set_d3d_float_render_state(0x25, fog_end);
		set_d3d_render_state(0x22, D3DCOLOR_ARGB(0xff, fog_colour.r, fog_colour.g, fog_colour.b));
	}
	else
		set_d3d_render_state(0x1c, 0);
}

// FUNCTION: 0x414e80
void func_414e80(float value)
{
	fog_value = value;
}
