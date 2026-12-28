/* Original names and file unknown (names are addresses). */

typedef struct { unsigned char b, g, r, a; } COLOUR;
float data_594b50 = 0.0f;
int data_594b54 = 0, data_594b58 = 0, data_594b5c = 0, data_594b60 = 0;
COLOUR data_8f70d0;

// FUNCTION: 0x51a820
void func_51a820(void)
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
void func_51a860(float v)
{
	data_594b50 = v;
}

// FUNCTION: 0x51a870
float func_51a870(void)
{
	return data_594b50;
}

// FUNCTION: 0x51a880
void func_51a880(int v)
{
	data_594b54 = v;
}

// FUNCTION: 0x51a890
int func_51a890(void)
{
	return data_594b54;
}

// FUNCTION: 0x51a8a0
void func_51a8a0(int v)
{
	data_594b58 = v;
}

// FUNCTION: 0x51a8b0
int func_51a8b0(void)
{
	return data_594b58;
}

// FUNCTION: 0x51a8c0
void func_51a8c0(int v)
{
	data_594b60 = v;
}

// FUNCTION: 0x51a8d0
int func_51a8d0(void)
{
	return data_594b60;
}

// FUNCTION: 0x51a8e0
void func_51a8e0(COLOUR c)
{
	data_8f70d0 = c;
}

// FUNCTION: 0x51a8f0
COLOUR func_51a8f0(void)
{
	return data_8f70d0;
}

// FUNCTION: 0x51a900
void func_51a900(int v)
{
	data_594b5c = v;
}

// FUNCTION: 0x51a910
int func_51a910(void)
{
	return data_594b5c;
}
