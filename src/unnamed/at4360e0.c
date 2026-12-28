/* Original names and file unknown (names are addresses). */

#include <3denvset.h>

void deinitialise_3d_system(void);

// FUNCTION: 0x4360e0
ENV_3D *get_3d_active_environment(void)
{
	return active_3d_environment;
}

// FUNCTION: 0x4360f0
float get_3d_time_of_day(ENV_3D *env)
{
	return env->time_of_day;
}

// FUNCTION: 0x436100
float get_3d_delta_time(ENV_3D *env)
{
	return env->delta_time;
}

// FUNCTION: 0x436110
RGB_COLOUR get_3d_fog_colour(ENV_3D *env)
{
	return env->fog_colour;
}
