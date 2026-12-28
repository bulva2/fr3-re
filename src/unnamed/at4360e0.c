/* Original names and file unknown (names are addresses). */

#include <3denvset.h>

void deinitialise_3d_system(void);

// FUNCTION: 0x4360e0
ENV_3D *get_3d_active_environment(void)
{
	return active_3d_environment;
}

// FUNCTION: 0x4360f0
float get_unknown_float_c0(void *p)
{
	return *(float *)((char *)p + 0xc0);
}

// FUNCTION: 0x436100
float get_unknown_float_c4(void *p)
{
	return *(float *)((char *)p + 0xc4);
}

// FUNCTION: 0x436110
int get_unknown_int_54(void *p)
{
	return *(int *)((char *)p + 0x54);
}
