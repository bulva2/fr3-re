#include <memalloc.h>
#include <safemem.h>
#include <string.h>
#include <rgb.h>
#include <3denvset.h>

extern void func_42a040(MATRIX4 *matrix, float heading, float pitch);
extern void func_435b30(ENV_3D *env);
extern void func_435b50(ENV_3D *env);
extern void func_435bb0(ENV_3D *env);
extern void func_435bd0(ENV_3D *env);

ENV_3D *active_3d_environment = 0;

// FUNCTION: 0x435e70
ENV_3D *create_3d_environment(MEMORY_POOL pool)
{
	ENV_3D *env = safe_malloc_aligned_memory(pool, sizeof(ENV_3D), 0);

	memset(env, 0, sizeof(ENV_3D));
	return env;
}

// FUNCTION: 0x435ea0
void destroy_3d_environment(MEMORY_POOL pool, ENV_3D *env)
{
	if (env == active_3d_environment)
		active_3d_environment = 0;
	safe_free(pool, env);
}

// FUNCTION: 0x435ec0
void set_3d_active_environment(ENV_3D *env)
{
	active_3d_environment = env;
	if (env)
	{
		func_435bd0(env);
		func_435b30(env);
		func_435b50(env);
		func_435bb0(env);
	}
}

// FUNCTION: 0x435ef0
void set_3d_time_of_day(ENV_3D *env, float time)
{
	env->time_of_day = time;
}

// FUNCTION: 0x435f10
void set_3d_ambient_light(ENV_3D *env, RGB_COLOUR light_colour, float light_intensity)
{
	light_intensity /= 255.0f;
	env->ambient_light.r = light_colour.r;
	env->ambient_light.g = light_colour.g;
	env->ambient_light.b = light_colour.b;
	env->ambient_light.a = light_colour.a;
	env->ambient_light.r *= light_intensity;
	env->ambient_light.g *= light_intensity;
	env->ambient_light.b *= light_intensity;
	env->ambient_light.a *= light_intensity;
}

// FUNCTION: 0x435f80
void set_3d_fog_colour(ENV_3D *env, RGB_COLOUR fog_colour)
{
	env->fog_colour = fog_colour;
}

// FUNCTION: 0x435f90
void set_3d_main_light_with_vector(ENV_3D *env, RGB_COLOUR light_colour, float light_intensity, VECTOR4 *direction)
{
	light_intensity /= 255.0f;
	env->main_light_colour.r = light_colour.r;
	env->main_light_colour.g = light_colour.g;
	env->main_light_colour.b = light_colour.b;
	env->main_light_colour.a = light_colour.a;
	env->main_light_colour.r *= light_intensity;
	env->main_light_colour.g *= light_intensity;
	env->main_light_colour.b *= light_intensity;
	env->main_light_colour.a *= light_intensity;
	env->main_light_direction.x = direction->x;
	env->main_light_direction.y = direction->y;
	env->main_light_direction.z = direction->z;
	env->main_light_direction.a = direction->a;
}

// FUNCTION: 0x436020
void set_3d_main_light_with_angles(ENV_3D *env, RGB_COLOUR light_colour, float light_intensity, float heading, float pitch)
{
	MATRIX4 matrix;
	FLOAT_COLOUR colour;

	light_intensity /= 255.0f;
	colour.r = light_colour.r;
	colour.g = light_colour.g;
	colour.b = light_colour.b;
	colour.a = light_colour.a;
	colour.r *= light_intensity;
	colour.g *= light_intensity;
	colour.b *= light_intensity;
	colour.a *= light_intensity;
	env->main_light_colour.r = colour.r;
	env->main_light_colour.g = colour.g;
	env->main_light_colour.b = colour.b;
	env->main_light_colour.a = colour.a;
	func_42a040(&matrix, heading, pitch);
	env->main_light_from_angles = 1;
	env->main_light_direction.x = matrix.m[2][0];
	env->main_light_direction.y = matrix.m[2][1];
	env->main_light_direction.z = matrix.m[2][2];
	env->main_light_direction.a = colour.a;
}
