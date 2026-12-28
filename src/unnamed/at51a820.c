/* Original names and file unknown (names are addresses). */

typedef struct { unsigned char b, g, r, a; } COLOUR;
float data_594b50 = 0.0f;
int data_594b54 = 0, data_594b58 = 0, data_594b5c = 0, data_594b60 = 0;
COLOUR data_8f70d0;

// FUNCTION: 0x51a820
void reset_unused_draw_settings(void)
{
	data_594b50 = 0.0f;
	data_594b54 = 0;
	data_594b58 = 0;
	data_594b5c = 0;
	data_594b60 = 0;
	data_8f70d0.r = 0;
	data_8f70d0.g = 0;
	data_8f70d0.b = 0;
	data_8f70d0.a = 0;
}

// FUNCTION: 0x51a860
void set_unused_draw_setting_a(float v)
{
	data_594b50 = v;
}

// FUNCTION: 0x51a870
float get_unused_draw_setting_a(void)
{
	return data_594b50;
}

// FUNCTION: 0x51a880
void set_unused_draw_setting_b(int v)
{
	data_594b54 = v;
}

// FUNCTION: 0x51a890
int get_unused_draw_setting_b(void)
{
	return data_594b54;
}

// FUNCTION: 0x51a8a0
void set_unused_draw_setting_c(int v)
{
	data_594b58 = v;
}

// FUNCTION: 0x51a8b0
int get_unused_draw_setting_c(void)
{
	return data_594b58;
}

// FUNCTION: 0x51a8c0
void set_unused_draw_setting_e(int v)
{
	data_594b60 = v;
}

// FUNCTION: 0x51a8d0
int get_unused_draw_setting_e(void)
{
	return data_594b60;
}

// FUNCTION: 0x51a8e0
void set_unused_draw_colour(COLOUR c)
{
	data_8f70d0 = c;
}

// FUNCTION: 0x51a8f0
COLOUR get_unused_draw_colour(void)
{
	return data_8f70d0;
}

// FUNCTION: 0x51a900
void set_unused_draw_setting_d(int v)
{
	data_594b5c = v;
}

// FUNCTION: 0x51a910
int get_unused_draw_setting_d(void)
{
	return data_594b5c;
}
