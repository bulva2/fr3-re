/* Original names and file unknown (names are addresses): a pool of 3D object instances. */

#include <vector.h>
#include <matrix.h>
#include <inst3d.h>

#define MAX_OBJECT_INSTANCES 2000

extern int get_object_3d_scene_ptr(int object);

OBJECT_3D_INSTANCE object_instances[MAX_OBJECT_INSTANCES];
int number_of_object_instances;

// FUNCTION: 0x43f410
void initialise_3d_object_instance_pool(void)
{
	number_of_object_instances = 0;
}

// FUNCTION: 0x43f420
void reset_3d_object_instance_pool(void)
{
	number_of_object_instances = 0;
}

// FUNCTION: 0x43f430
OBJECT_3D_INSTANCE *create_temporary_3d_object_instance(int object)
{
	OBJECT_3D_INSTANCE *instance = 0;

	if (number_of_object_instances < MAX_OBJECT_INSTANCES)
	{
		instance = &object_instances[number_of_object_instances];
		number_of_object_instances++;
		get_object_3d_scene_ptr(object);
		get_4d_transformation_matrix(&instance->vp, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
		instance->parent = 0;
		instance->sub_objects = 0;
		instance->scale.x = 1.0f;
		instance->scale.y = 1.0f;
		instance->scale.z = 1.0f;
		instance->scale.w = 0;
		instance->opaque_textures = 0;
		instance->translucent_textures = 0;
		instance->scene_id = object;
		instance->inside_out = 0;
		instance->lit = 0;
		instance->has_shadow = 0;
	}
	return instance;
}
