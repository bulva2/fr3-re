/* Object 184: original names and file unknown (names are addresses). */

extern void (*data_8caca0[])(void);

// FUNCTION: 0x481f40
void func_481f40(void)
{
}

// FUNCTION: 0x481f50
void func_481f50(void)
{
	int i;

	for (i = 0; i < 8; i++)
		data_8caca0[i] = func_481f40;
}
