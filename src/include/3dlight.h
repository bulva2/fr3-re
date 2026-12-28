/* \modules5\3d\3dlight.c: the lights of the 3d scene and the shadows' strength. Header name is ours, the other names are FR2's. */
#ifndef _3DLIGHT_H
#define _3DLIGHT_H

#include <vector.h>

typedef enum
{
	LIGHT_3D_TYPE_INVALID,
	LIGHT_3D_TYPE_DIRECTIONAL,
	LIGHT_3D_TYPE_POINT
} LIGHT_3D_TYPE;

typedef struct
{
	float r;
	float g;
	float b;
	float a;
} LIGHT_COLOUR;

typedef struct LIGHT_3D_SOURCE
{
	VECTOR direction;
	VECTOR position;
	LIGHT_COLOUR colour;
	float intensity;
	float radius;
	LIGHT_3D_TYPE type;
	struct LIGHT_3D_SOURCE *pred;
	struct LIGHT_3D_SOURCE *succ;
} LIGHT_3D_SOURCE;

extern int shadows_enabled;
extern float shadows_strength;

extern void initialise_3d_lights(void);
extern void set_3d_ambient_light_level(float red, float green, float blue, float reflectivity_strength);
extern void reset_light_3d_sources_in_3d_scene(void);
extern void insert_main_3d_light_into_3d_scene(LIGHT_3D_SOURCE *sun);

#endif
