/* Object 50 (original file name unknown): linear fog, set as Direct3D render states. Names are ours. */

#include <rgb.h>

#define D3DCOLOR_ARGB(a, r, g, b) ((unsigned long)((((a) & 0xff) << 24) | (((r) & 0xff) << 16) | (((g) & 0xff) << 8) | ((b) & 0xff)))

extern void set_d3d_render_state(int state, int value);
extern void set_d3d_float_render_state(int state, float value);

extern float data_5828d4;
extern float data_5828dc;

extern double data_5b66b0;
extern double data_5b66b8;
extern double data_5b66c0;
extern double data_5b66c8;
extern float data_5b66d0;
extern float data_5b66d4;
extern int data_5b66d8;
extern float data_5b66dc;
extern float data_5b66e0;
extern float data_5b66e4;
extern RGB_COLOUR data_5b66e8;
extern RGB_COLOUR data_5b66ec;
extern float data_5b66f0;
extern float data_5b66f4;
extern float data_5b66f8;

// FUNCTION: 0x414bc0
float func_414bc0(float z)
{
	float fog = data_5b66f4 - z;

	if (*(int *)&fog < *(int *)&data_5828d4)
		return 0;
	fog *= data_5b66e0;
	if (*(int *)&fog > *(int *)&data_5828dc)
		fog = 255.0f;
	return fog;
}

// FUNCTION: 0x414c30
void func_414c30(int enabled, RGB_COLOUR colour, float start, float end, float unused1, float unused2)
{
	float range;

	data_5b66dc = end - start;
	data_5b66f0 = start;
	*(int *)&data_5b66e4 = *(int *)&end;
	data_5b66c8 = data_5b66dc * data_5b66dc;
	data_5b66c0 = 1.0 / data_5b66c8;
	data_5b66b8 = start * start;
	data_5b66d0 = 1.0f / data_5b66dc;
	data_5b66b0 = end * end;
	data_5b66d4 = 255.0f / data_5b66dc;
	data_5b66e0 = 255.0f / data_5b66dc;
	data_5b66e8 = colour;
	data_5b66d8 = enabled;
	data_5b66ec.r = 0;
	data_5b66ec.g = 0;
	data_5b66ec.b = 0;
	data_5b66ec.a = 0xff;
	data_5b66f4 = data_5b66dc - start;
}

// FUNCTION: 0x414cf0
void func_414cf0(void)
{
	if (data_5b66d8)
	{
		set_d3d_render_state(0x1c, 1);
		set_d3d_render_state(0x23, 0);
		set_d3d_render_state(0x8c, 3);
		set_d3d_float_render_state(0x24, data_5b66f0);
		set_d3d_float_render_state(0x25, data_5b66e4);
		set_d3d_render_state(0x22, D3DCOLOR_ARGB(0xff, data_5b66e8.r, data_5b66e8.g, data_5b66e8.b));
	}
	else
		set_d3d_render_state(0x1c, 0);
}

// FUNCTION: 0x414da0
void func_414da0(unsigned char alpha)
{
	data_5b66ec.r = 0;
	data_5b66ec.g = 0;
	data_5b66ec.b = 0;
	data_5b66ec.a = alpha;
}

// FUNCTION: 0x414dc0
void func_414dc0(void)
{
	set_d3d_render_state(0x1c, 0);
}

// FUNCTION: 0x414dd0
void func_414dd0(void)
{
	if (data_5b66d8)
	{
		set_d3d_render_state(0x1c, 1);
		set_d3d_render_state(0x23, 0);
		set_d3d_render_state(0x8c, 3);
		set_d3d_float_render_state(0x24, data_5b66f0);
		set_d3d_float_render_state(0x25, data_5b66e4);
		set_d3d_render_state(0x22, D3DCOLOR_ARGB(0xff, data_5b66e8.r, data_5b66e8.g, data_5b66e8.b));
	}
	else
		set_d3d_render_state(0x1c, 0);
}

// FUNCTION: 0x414e80
void func_414e80(float value)
{
	data_5b66f8 = value;
}
