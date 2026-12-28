/* Original names and file unknown (names are addresses). */

typedef struct { unsigned char b, g, r, a; } COLOUR;
float unused_draw_setting_a = 0.0f;
int unused_draw_setting_b = 0, unused_draw_setting_c = 0, unused_draw_setting_d = 0, unused_draw_setting_e = 0;
COLOUR unused_draw_colour;

// FUNCTION: 0x51a820
void reset_unused_draw_settings(void)
{
	unused_draw_setting_a = 0.0f;
	unused_draw_setting_b = 0;
	unused_draw_setting_c = 0;
	unused_draw_setting_d = 0;
	unused_draw_setting_e = 0;
	unused_draw_colour.r = 0;
	unused_draw_colour.g = 0;
	unused_draw_colour.b = 0;
	unused_draw_colour.a = 0;
}

// FUNCTION: 0x51a860
void set_unused_draw_setting_a(float v)
{
	unused_draw_setting_a = v;
}

// FUNCTION: 0x51a870
float get_unused_draw_setting_a(void)
{
	return unused_draw_setting_a;
}

// FUNCTION: 0x51a880
void set_unused_draw_setting_b(int v)
{
	unused_draw_setting_b = v;
}

// FUNCTION: 0x51a890
int get_unused_draw_setting_b(void)
{
	return unused_draw_setting_b;
}

// FUNCTION: 0x51a8a0
void set_unused_draw_setting_c(int v)
{
	unused_draw_setting_c = v;
}

// FUNCTION: 0x51a8b0
int get_unused_draw_setting_c(void)
{
	return unused_draw_setting_c;
}

// FUNCTION: 0x51a8c0
void set_unused_draw_setting_e(int v)
{
	unused_draw_setting_e = v;
}

// FUNCTION: 0x51a8d0
int get_unused_draw_setting_e(void)
{
	return unused_draw_setting_e;
}

// FUNCTION: 0x51a8e0
void set_unused_draw_colour(COLOUR c)
{
	unused_draw_colour = c;
}

// FUNCTION: 0x51a8f0
COLOUR get_unused_draw_colour(void)
{
	return unused_draw_colour;
}

// FUNCTION: 0x51a900
void set_unused_draw_setting_d(int v)
{
	unused_draw_setting_d = v;
}

// FUNCTION: 0x51a910
int get_unused_draw_setting_d(void)
{
	return unused_draw_setting_d;
}
