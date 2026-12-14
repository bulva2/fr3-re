/* Object 177: original names and file unknown (names are addresses). */

extern void (*data_8c8780[])(void);

// FUNCTION: 0x480f40
void func_480f40(void)
{
}

// FUNCTION: 0x480f50
void func_480f50(void)
{
	int i;

	for (i = 0; i < 8; i++)
		data_8c8780[i] = func_480f40;
}
