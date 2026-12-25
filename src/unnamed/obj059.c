/* Object 59: original names and file unknown (names are addresses). */

#include <fpu.h>

extern void func_414580(void);
extern void func_423fe0(void);
extern void flip_screen(void);

// FUNCTION: 0x41bd40
int func_41bd40(void)
{
	func_414580();
	func_423fe0();
	set_fpu_control_word();
	return 1;
}

// FUNCTION: 0x41bd60
void func_41bd60(void)
{
}

// FUNCTION: 0x41bd70
void func_41bd70(void)
{
}

// FUNCTION: 0x41bd80
void func_41bd80(void)
{
	flip_screen();
}
