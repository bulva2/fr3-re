/* Object 44: original names and file unknown (names are addresses). */

extern int data_58c7bc;
extern void func_412890(void);

// FUNCTION: 0x40f350
int func_40f350(void (*fn)(void))
{
	data_58c7bc = 1;
	fn();
	func_412890();
	fn();
	func_412890();
	return 1;
}

// FUNCTION: 0x40f380
int func_40f380(void)
{
	data_58c7bc = 0;
	return 1;
}

// FUNCTION: 0x40f390
int func_40f390(void)
{
	return data_58c7bc;
}
