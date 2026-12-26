/* \modules5\3d\3dlight.c: the lights of the 3d scene. Names are FR2's. Original range 0x438310-0x4383e4. */

#include <stddef.h>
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

LIGHT_3D_SOURCE *current_3d_lights = NULL;
LIGHT_3D_SOURCE ambient_3d_light;

// FUNCTION: 0x438310
void initialise_3d_lights(void)
{
	ambient_3d_light.direction.x = 0.0f;
	ambient_3d_light.direction.y = 0.0f;
	ambient_3d_light.direction.z = 0.0f;
	ambient_3d_light.direction.w = 0.0f;
	ambient_3d_light.position.x = 0.0f;
	ambient_3d_light.position.y = 0.0f;
	ambient_3d_light.position.z = 0.0f;
	ambient_3d_light.position.w = 0.0f;
	ambient_3d_light.colour.r = 1.0f;
	ambient_3d_light.colour.g = 1.0f;
	ambient_3d_light.colour.b = 1.0f;
	ambient_3d_light.colour.a = 1.0f;
	ambient_3d_light.intensity = 1.0f;
	ambient_3d_light.radius = 1.0f;
	ambient_3d_light.type = LIGHT_3D_TYPE_INVALID;
	ambient_3d_light.succ = NULL;
	ambient_3d_light.pred = NULL;
}

// FUNCTION: 0x438390
void set_3d_ambient_light_level(float red, float green, float blue, float reflectivity_strength)
{
	ambient_3d_light.colour.r = red;
	ambient_3d_light.colour.g = green;
	ambient_3d_light.colour.b = blue;
	ambient_3d_light.colour.a = reflectivity_strength;
}

// FUNCTION: 0x4383c0
void reset_light_3d_sources_in_3d_scene(void)
{
	current_3d_lights = NULL;
}

// FUNCTION: 0x4383d0
void insert_main_3d_light_into_3d_scene(LIGHT_3D_SOURCE *sun)
{
	sun->succ = NULL;
	sun->pred = NULL;
	current_3d_lights = sun;
}
