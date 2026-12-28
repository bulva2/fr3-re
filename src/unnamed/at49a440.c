/* Original names and file unknown (names are addresses). */

#include <string.h>

extern void set_gameflow_selected_player_livery(int a, int b);
char *data_591764[] =
{
	"INVALID",
	"QRACE_1",
	"QRACE_2",
	"QRACE_3",
	"QRACE_4",
	"QRACE_5",
	"QRACE_6"
};
void func_49a4a0(int *p);
void func_49a4d0(int *p, int v);
int func_49a4e0(int *p);

// FUNCTION: 0x49a440
void func_49a440(int *p)
{
	memset(p, 0, 4);
	set_gameflow_selected_player_livery(0, 10);
	func_49a4d0(p, 1);
}

// FUNCTION: 0x49a470
void func_49a470(int *p)
{
	memset(p, 0, 4);
}

// FUNCTION: 0x49a490
void func_49a490(int *p)
{
	func_49a4a0(p);
}

// FUNCTION: 0x49a4a0
void func_49a4a0(int *p)
{
	int v = (func_49a4e0(p) + 1) % 7;

	if (v == 0)
		v = 1;
	func_49a4d0(p, v);
}

// FUNCTION: 0x49a4d0
void func_49a4d0(int *p, int v)
{
	*p = v;
}

// FUNCTION: 0x49a4e0
int func_49a4e0(int *p)
{
	return *p;
}

// FUNCTION: 0x49a4f0
char *func_49a4f0(int *p)
{
	return data_591764[func_49a4e0(p)];
}
