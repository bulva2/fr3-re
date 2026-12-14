/* Object 179: original names and file unknown (names are addresses). */

extern int (*data_8c87a0[])(void);
extern int (*data_8c87c0[])(void);
extern int (*data_8c87e0[])(void);
extern int (*data_8c8800[])(void);
extern int (*data_8c8820[])(void);
extern int (*data_8c8840[])(void);

// FUNCTION: 0x481000
int func_481000(void)
{
}

// FUNCTION: 0x481010
int func_481010(void)
{
	return 2;
}

// FUNCTION: 0x481020
void func_481020(void)
{
	int i;

	for (i = 0; i < 8; i++)
	{
		data_8c87c0[i] = func_481000;
		data_8c87a0[i] = func_481010;
		data_8c8820[i] = func_481000;
		data_8c87e0[i] = func_481010;
		data_8c8840[i] = func_481000;
		data_8c8800[i] = func_481010;
	}
}
