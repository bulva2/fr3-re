/* FPU helpers: float to int with the current rounding mode, and rounding/precision control. Original range
   0x40a070-0x40a16f; file name unknown. All names are ours. */

#include <float.h>

void fpu_store_int(double value, int *result);
#pragma aux fpu_store_int = "fistp dword ptr [edi]" parm [8087] [edi] modify exact [8087];

unsigned short _8087cw = 0x1e7f;      /* read by the runtime at start-up: chop, 53-bit precision */
char *enabled_names[2] = { "disabled", "enabled" };

// FUNCTION: 0x40a070
void __stdcall float_to_int(float value, int *result)
{
	fpu_store_int(value, result);
}

// FUNCTION: 0x40a090
void __stdcall double_to_int(double value, int *result)
{
	fpu_store_int(value, result);
}

// FUNCTION: 0x40a0b0
void deinitialise_floating_point(void)
{
}

// FUNCTION: 0x40a0c0
void initialise_floating_point(void)
{
}

// FUNCTION: 0x40a0d0
void set_fpu_round_nearest(void)
{
	_control87(_RC_NEAR, _MCW_RC);
}

// FUNCTION: 0x40a0e0
void set_fpu_round_up(void)
{
	_control87(_RC_UP, _MCW_RC);
}

// FUNCTION: 0x40a100
void set_fpu_round_down(void)
{
	_control87(_RC_DOWN, _MCW_RC);
}

// FUNCTION: 0x40a120
void set_fpu_control_word(void)
{
	_control87(_RC_CHOP, _MCW_RC);
}

// FUNCTION: 0x40a130
void set_fpu_precision_24(void)
{
	_control87(_PC_24, _MCW_PC);
}

// FUNCTION: 0x40a140
void set_fpu_precision_53(void)
{
	_control87(_PC_53, _MCW_PC);
}

// FUNCTION: 0x40a160
void set_fpu_precision_64(void)
{
	_control87(_PC_64, _MCW_PC);
}
