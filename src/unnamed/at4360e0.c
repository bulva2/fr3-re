/* Original names and file unknown (names are addresses). */

#include <3denvset.h>

void func_436170(void);

// FUNCTION: 0x4360e0
ENV_3D *get_3d_active_environment(void)
{
	return active_3d_environment;
}

// FUNCTION: 0x4360f0
float func_4360f0(void *p)
{
	return *(float *)((char *)p + 0xc0);
}

// FUNCTION: 0x436100
float func_436100(void *p)
{
	return *(float *)((char *)p + 0xc4);
}

// FUNCTION: 0x436110
int func_436110(void *p)
{
	return *(int *)((char *)p + 0x54);
}
