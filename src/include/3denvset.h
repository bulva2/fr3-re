#ifndef _3DENVSET_H
#define _3DENVSET_H

#include <memalloc.h>
#include <rgb.h>
#include <vector.h>

#ifndef FLOAT_COLOUR_DEFINED
#define FLOAT_COLOUR_DEFINED
typedef struct
{
	float r;
	float g;
	float b;
	float a;
} FLOAT_COLOUR;
#endif

typedef struct
{
	float x;
	float y;
	float z;
	float a;
} VECTOR4;

typedef struct
{
	float m[4][4];
} MATRIX4;

typedef struct
{
	float width_factor;
	float height_factor;
	float width_view_angle;
	float height_view_angle;
	float xorigin;
	float yorigin;
	float yonder;
	float hither;
	float approximation_factor;
	float zbuffer_zmin;
	float zbuffer_zmax;
	char unknown_2c[8];
	float xmin;
	float ymin;
	float xmax;
	float ymax;
	VIEWPOINT *vp;
	int fogmode;
	float fog_start;
	float fog_end;
	RGB_COLOUR fog_colour;
	int lightmode;
	FLOAT_COLOUR ambient_light;
	VECTOR4 main_light_direction;
	char unknown_7c[0x10];
	FLOAT_COLOUR main_light_colour;
	char unknown_9c[8];
	int main_light_from_angles;
	char unknown_a8[8];
	int shadows_enabled;
	float shadows_strength;
	char unknown_b8[8];
	float time_of_day;
	float delta_time;
} ENV_3D;

extern ENV_3D *active_3d_environment;

extern ENV_3D *create_3d_environment(MEMORY_POOL pool);
extern void destroy_3d_environment(MEMORY_POOL pool, ENV_3D *env);
extern void set_3d_active_environment(ENV_3D *env);
extern void set_3d_time_of_day(ENV_3D *env, float time);
extern void set_3d_ambient_light(ENV_3D *env, RGB_COLOUR light_colour, float light_intensity);
extern void set_3d_fog_colour(ENV_3D *env, RGB_COLOUR fog_colour);
extern void set_3d_main_light_with_vector(ENV_3D *env, RGB_COLOUR light_colour, float light_intensity, VECTOR4 *direction);
extern void set_3d_main_light_with_angles(ENV_3D *env, RGB_COLOUR light_colour, float light_intensity, float heading, float pitch);
extern ENV_3D *get_3d_active_environment(void);

#endif
