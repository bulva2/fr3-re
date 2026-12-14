/* Original names and file unknown (names are addresses). */

extern int func_42ac80(void);
extern int data_5925e8;
extern int data_5925ec;
void func_4f7a50(int v);
void func_4f7a80(int v);

// FUNCTION: 0x4f7a40
void func_4f7a40(void)
{
	func_4f7a50(func_42ac80());
}

// FUNCTION: 0x4f7a50
void func_4f7a50(int v)
{
	data_5925e8 = v;
}

// FUNCTION: 0x4f7a60
int func_4f7a60(void)
{
	return data_5925e8;
}

// FUNCTION: 0x4f7a70
void func_4f7a70(void)
{
	func_4f7a80(1);
}

// FUNCTION: 0x4f7a80
void func_4f7a80(int v)
{
	data_5925ec = v;
}

// FUNCTION: 0x4f7a90
int func_4f7a90(void)
{
	return data_5925e8;
}
