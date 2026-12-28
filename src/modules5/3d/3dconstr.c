/* \modules5\3d\3dconstr.c: builds the instances of 3d objects and looks up the lights, cameras and locators of a scene.
   Names are FR2's; the two functions that count a scene's triangles are FR3's (names ours). Original range 0x4361a0-0x436f5f. */

#include <stddef.h>
#include <string.h>
#include <debug.h>
#include <safemem.h>
#include <obj3d.h>
#include <matrix.h>

#define SURFACE_TWO_SIDED 0x8
#define SURFACE_ENVIRONMENT 0x10

/* known members only */
typedef struct
{
	unsigned short flags;
	unsigned short texture;
	unsigned short number_of_points;
	unsigned short unknown_6[4];
	unsigned short number_of_indices;
} OBJECT_3D_SURFACE;

typedef struct
{
	char unknown_0[0x28];
	unsigned short number_of_surfaces;
	unsigned short *indices;
	OBJECT_3D_SURFACE *surfaces;
	float *points;
	unsigned short number_of_translucent_surfaces;
	unsigned short *translucent_indices;
	OBJECT_3D_SURFACE *translucent_surfaces;
} OBJECT_3D_GEOMETRY;

typedef struct
{
	unsigned int unknown : 16;
	unsigned int number : 16;
} OBJECT_3D_ID_BITS;

typedef struct
{
	float x;
	float y;
	float z;
} VECTOR3;

/* a part of a scene, as loaded */
typedef struct SUB_OBJECT_DATA
{
	object_3d_id_number geometry_id;
	unsigned char number_of_sub_objects;
	unsigned char number_of_named_sub_objects : 6;
	unsigned char visible : 1;
	unsigned char unknown_5_7 : 1;
	unsigned char named : 1;
	unsigned char unknown_6_1 : 7;
	char unknown_7[5];
	VECTOR3 position;
	VECTOR3 scale;
	int unknown_24;
	struct SUB_OBJECT_DATA *sub_objects;
} SUB_OBJECT_DATA;

typedef struct
{
	float x1, z1;
	float x2, z2;
	float x3, z3;
} COVERAGE_TRIANGLE;

typedef struct
{
	int number_of_triangles;
	COVERAGE_TRIANGLE *triangles;
} COVERAGE_MESH;

typedef struct
{
	char unknown_0[0x20];
	VECTOR position;
	char unknown_30[0x20];
	float squared_range;
	unsigned int light_index;
	int coverage_mesh;
} SCENE_LIGHT_DATA;

typedef struct
{
	char unknown_0[0x54];
	unsigned int coverage_mesh_id;
	char unknown_58[0x10];
} SCENE_CAMERA;

typedef struct
{
	OBJECT_3D_ID_BITS id;
	int index;
} SCENE_CAMERA_INDEX;

typedef struct
{
	OBJECT_3D_ID_BITS id;
	int unknown_4[6];
} SCENE_LOCATOR;

typedef struct
{
	object_3d_id_number geometry_id;
	char unknown_4[6];
	short total_number_of_sub_objects;
	short number_of_texture_transforms;
	char unknown_e;
	unsigned char number_of_keyframes;
	unsigned char number_of_cameras;
	unsigned char number_of_approximations;
	unsigned char number_of_lod_thresholds;
	char unknown_13;
	unsigned char number_of_named_approximations;
	char unknown_15;
	unsigned char number_of_named_sub_objects;
	unsigned char number_of_lights : 6;
	unsigned char unknown_17_6 : 1;
	unsigned char no_hierarchy : 1;
	unsigned char number_of_locators;
	char unknown_19[0x13];
	SCENE_CAMERA_INDEX *cameras;
	char unknown_30[8];
	SCENE_LIGHT_DATA *lights;
	int unknown_3c;
	SCENE_LOCATOR *locators;
	int unknown_44;
	float radius;
	int unknown_4c;
	float *lod_thresholds;
	int unknown_54;
	SUB_OBJECT_DATA *sub_objects;
} OBJECT_3D_SCENE;

typedef struct
{
	char unknown_0[0x24];
	SCENE_CAMERA *cameras;
	COVERAGE_MESH *coverage_meshes;
	char unknown_2c[0x74];
	char **camera_names;
} OBJECT_3D_DATABASE;

/* a part of an instance; one without a name ends after the flags */
typedef struct
{
	void *parent;
	void *sub_objects;
	unsigned int visible : 1;
	unsigned int unknown_8_1 : 3;
	unsigned int unknown_8_4 : 1;
	unsigned int unknown_8_5 : 27;
	int unknown_c;
} OBJECT_3D_UNNAMED_SUB_INSTANCE;

typedef struct
{
	void *parent;
	void *sub_objects;
	unsigned int visible : 1;
	unsigned int unknown_8_1 : 3;
	unsigned int unknown_8_4 : 1;
	unsigned int unknown_8_5 : 27;
	int unknown_c;
	VECTOR position;
	VECTOR scale;
} OBJECT_3D_SUB_INSTANCE;

typedef struct
{
	char unknown_0[0x40];
} TEXTURE_TRANSFORM;

typedef struct
{
	void *parent;
	object_3d_id_number scene_id;
	object_3d_id_number livery_id;
	int unknown_c;
	VIEWPOINT vp;
	int unknown_50[4];
	VECTOR scale;
	unsigned int visible : 1;
	unsigned int unknown_70_1 : 1;
	unsigned int lit : 1;
	unsigned int unknown_70_3 : 1;
	unsigned int translucent : 1;
	unsigned int unknown_70_5 : 4;
	unsigned int shadowed : 1;
	unsigned int shadow_texture : 6;
	unsigned int translucency : 8;
	unsigned int number_of_keyframes : 8;
	void *light;
	void *sub_objects;
	int unknown_7c;
	int unknown_80;
	float *keyframes;
	TEXTURE_TRANSFORM *texture_transforms;
	int unknown_8c;
} OBJECT_3D_INSTANCE;

typedef struct
{
	int number_of_objects;
	int number_of_points;
	int number_of_triangles;
	int number_of_two_sided_triangles;
	int number_of_environment_triangles;
	int number_of_translucent_points;
	int number_of_translucent_triangles;
	int number_of_translucent_two_sided_triangles;
	int number_of_translucent_environment_triangles;
} OBJECT_3D_STATISTICS;

/* known members only */
typedef struct
{
	char unknown_0[0x20];
	float lod_scale;
} ENVIRONMENT_3D;

extern ENVIRONMENT_3D *active_3d_environment;
float reflection_blend_table[256] = { 0.042580001056194305f, 1.0f };
MEMORY_POOL lod_distances_memory_pool = NO_MEMORY_POOL;
extern OBJECT_3D_SURFACE *current_object_3d_surface;

extern OBJECT_3D_DATABASE *get_object_3d_database(object_3d_id_number id);
extern OBJECT_3D_SCENE *get_object_3d_scene_ptr(object_3d_id_number id);
extern OBJECT_3D_GEOMETRY *get_object_3d_geometry_ptr(object_3d_id_number id);
extern OBJECT_3D_SURFACE *get_object_3d_next_surface(OBJECT_3D_SURFACE *surface);
extern void destroy_object_3d_texture_cache_information(MEMORY_POOL pool, OBJECT_3D_INSTANCE *object);

OBJECT_3D_INSTANCE *construct_3d_object_using_memory(object_3d_id_number scene_id, char *memory, int *memory_size_used);
void construct_3d_sub_objects(void *parent, char *sub_objects_ptr, SUB_OBJECT_DATA *source_objects, int number_of_sub_objects);
int point_is_in_coverage_mesh(VECTOR *point, COVERAGE_MESH *mesh);
void add_sub_object_statistics(SUB_OBJECT_DATA *sub_object, float distance, OBJECT_3D_STATISTICS *statistics);

int object_3d_scene_minimum_approximation_number = 0;
int object_3d_scene_approximation_number_adjustment = 0;
char *object_3d_sub_instance_construction_ptr;

// FUNCTION: 0x4361a0
void set_minimum_scene_approximation_number(int number)
{
	object_3d_scene_minimum_approximation_number = number;
}

// FUNCTION: 0x4361b0
void set_scene_approximation_number_adjustment(int number)
{
	object_3d_scene_approximation_number_adjustment = number;
}

// FUNCTION: 0x4361c0
int get_scene_approximation_number(OBJECT_3D_SCENE *scene, float distance)
{
	int count;

	if (active_3d_environment)
		distance *= active_3d_environment->lod_scale;
	for (count = 1; count < scene->number_of_lod_thresholds; count++)
	{
		if (distance <= scene->lod_thresholds[count])
		{
			int approximation_index = count - 1 + object_3d_scene_approximation_number_adjustment;

			if (approximation_index >= scene->number_of_approximations - 1)
			{
				if (scene->number_of_approximations > 2)
					return scene->number_of_approximations - 2;
				return scene->number_of_approximations - 1;
			}
			if (approximation_index < object_3d_scene_minimum_approximation_number)
				{ if (scene->number_of_approximations - 1 > object_3d_scene_minimum_approximation_number)
			return object_3d_scene_minimum_approximation_number;
			if (scene->number_of_approximations > 2)
				return scene->number_of_approximations - 2;
			return 0; }
			return approximation_index;
		}
	}
	return scene->number_of_approximations - 1;
}

// FUNCTION: 0x436280
OBJECT_3D_INSTANCE *construct_3d_object(MEMORY_POOL pool, object_3d_id_number scene_id)
{
	int construction_size;

	construct_3d_object_using_memory(scene_id, NULL, &construction_size);
	return construct_3d_object_using_memory(scene_id, safe_malloc_aligned_memory(pool, construction_size, 16), &construction_size);
}

// FUNCTION: 0x4362c0
OBJECT_3D_INSTANCE *construct_3d_object_using_memory(object_3d_id_number scene_id, char *memory, int *memory_size_used)
{
	OBJECT_3D_SCENE *scene;
	OBJECT_3D_INSTANCE *object;
	char *memory_ptr;
	int number_of_named_sub_objects;
	int number_of_unnamed_sub_objects;
	int construction_size;
	int livery_id;

	if (!OBJECT_3D_ID_VALID(scene_id))
	{
#line 222 "\modules5\3d\3dconstr.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Invalid object id passed to construct_3d_object");
	}
	scene = get_object_3d_scene_ptr(scene_id);
	number_of_named_sub_objects = 0;
	number_of_unnamed_sub_objects = 0;
	if (!scene->no_hierarchy)
	{
		number_of_named_sub_objects = scene->number_of_named_sub_objects;
		number_of_unnamed_sub_objects = scene->total_number_of_sub_objects - number_of_named_sub_objects;
	}
	construction_size = sizeof(OBJECT_3D_INSTANCE);
	construction_size += number_of_named_sub_objects * sizeof(OBJECT_3D_SUB_INSTANCE);
	construction_size += number_of_unnamed_sub_objects * sizeof(OBJECT_3D_UNNAMED_SUB_INSTANCE);
	construction_size += scene->number_of_keyframes * sizeof(float);
	if (scene->number_of_texture_transforms)
		construction_size += scene->number_of_texture_transforms * sizeof(TEXTURE_TRANSFORM) + sizeof(TEXTURE_TRANSFORM);
	*memory_size_used = construction_size;
	if (!memory)
		return NULL;
	object = (OBJECT_3D_INSTANCE *)memory;
	memory_ptr = memory + sizeof(OBJECT_3D_INSTANCE);
	object->number_of_keyframes = scene->number_of_keyframes;
	if (scene->number_of_keyframes)
	{
		object->keyframes = (float *)memory_ptr;
		memory_ptr += scene->number_of_keyframes * sizeof(float);
		memset(object->keyframes, 0, scene->number_of_keyframes * sizeof(float));
	}
	if (scene->number_of_texture_transforms)
	{
		object->texture_transforms = (TEXTURE_TRANSFORM *)memory_ptr;
		memory_ptr += scene->number_of_texture_transforms * sizeof(TEXTURE_TRANSFORM) + sizeof(TEXTURE_TRANSFORM);
		memset(object->texture_transforms, 0, scene->number_of_texture_transforms * sizeof(TEXTURE_TRANSFORM) + sizeof(TEXTURE_TRANSFORM));
	}
	object_3d_sub_instance_construction_ptr = NULL;
	if (scene->total_number_of_sub_objects && !scene->no_hierarchy)
		object_3d_sub_instance_construction_ptr = memory_ptr;
	object->parent = NULL;
	object->scene_id = scene_id;
	if (scene->number_of_approximations && !scene->no_hierarchy)
	{
		object->sub_objects = object_3d_sub_instance_construction_ptr;
		number_of_named_sub_objects = scene->number_of_named_approximations;
		number_of_unnamed_sub_objects = scene->number_of_approximations - number_of_named_sub_objects;
		object_3d_sub_instance_construction_ptr += number_of_named_sub_objects * sizeof(OBJECT_3D_SUB_INSTANCE);
		object_3d_sub_instance_construction_ptr += number_of_unnamed_sub_objects * sizeof(OBJECT_3D_UNNAMED_SUB_INSTANCE);
		construct_3d_sub_objects(object, object->sub_objects, scene->sub_objects, scene->number_of_approximations);
	}
	else
		object->sub_objects = NULL;
	object_3d_sub_instance_construction_ptr = NULL;
	get_4d_transformation_matrix(&object->vp, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
	object->scale.x = 1.0f;
	object->scale.y = 1.0f;
	object->scale.z = 1.0f;
	object->scale.w = 0.0f;
	object->light = NULL;
	object->visible = 1;
	object->translucency = 255;
	object->unknown_7c = 0;
	object->unknown_80 = 0;
	object->unknown_70_1 = 0;
	object->lit = 0;
	object->unknown_70_3 = 0;
	object->translucent = 0;
	object->unknown_70_5 = 0;
	object->shadowed = 0;
	object->unknown_8c = 0;
	livery_id = scene_id & 0xffff;
	object->livery_id = livery_id;
	return object;
}

// FUNCTION: 0x436540
void construct_3d_sub_objects(void *parent, char *sub_objects_ptr, SUB_OBJECT_DATA *source_objects, int number_of_sub_objects)
{
	int temp;

	for (temp = 0; temp < number_of_sub_objects; temp++)
	{
		OBJECT_3D_SUB_INSTANCE *sub_object = (OBJECT_3D_SUB_INSTANCE *)sub_objects_ptr;

		sub_object->parent = parent;
		if (source_objects[temp].named)
		{
			sub_object->scale.x = source_objects[temp].scale.x;
			sub_object->scale.y = source_objects[temp].scale.y;
			sub_object->scale.z = source_objects[temp].scale.z;
			sub_object->position.x = source_objects[temp].position.x;
			sub_object->position.y = source_objects[temp].position.y;
			sub_object->position.z = source_objects[temp].position.z;
			sub_object->position.w = 1.0f;
			sub_object->scale.w = 1.0f;
			sub_object->visible = source_objects[temp].visible;
			sub_object->unknown_8_4 = 0;
			sub_objects_ptr += sizeof(OBJECT_3D_SUB_INSTANCE);
		}
		else
			sub_objects_ptr += sizeof(OBJECT_3D_UNNAMED_SUB_INSTANCE);
		if (source_objects[temp].number_of_sub_objects)
		{
			int number_of_named_sub_objects;
			int number_of_unnamed_sub_objects;
			sub_object->sub_objects = object_3d_sub_instance_construction_ptr;
			number_of_named_sub_objects = source_objects[temp].number_of_named_sub_objects;
			number_of_unnamed_sub_objects = source_objects[temp].number_of_sub_objects - source_objects[temp].number_of_named_sub_objects;
			object_3d_sub_instance_construction_ptr += number_of_named_sub_objects * sizeof(OBJECT_3D_SUB_INSTANCE);
			object_3d_sub_instance_construction_ptr += number_of_unnamed_sub_objects * sizeof(OBJECT_3D_UNNAMED_SUB_INSTANCE);
			construct_3d_sub_objects(sub_object, sub_object->sub_objects, source_objects[temp].sub_objects, source_objects[temp].number_of_sub_objects);
		}
		else
			sub_object->sub_objects = NULL;
	}
}

// FUNCTION: 0x436660
void destruct_3d_object(MEMORY_POOL pool, OBJECT_3D_INSTANCE *object)
{
	destroy_object_3d_texture_cache_information(pool, object);
	get_object_3d_scene_ptr(object->scene_id);
	safe_free(pool, object);
}

// FUNCTION: 0x436680
void *construct_3d_object_texture_transforms(OBJECT_3D_INSTANCE *instance, int number_of_texture_transforms)
{
	return NULL;
}

// FUNCTION: 0x436690
void set_object_3d_livery_id(OBJECT_3D_INSTANCE *object, object_3d_id_number livery_id)
{
	get_object_3d_database(livery_id);
	object->livery_id = livery_id;
}

// FUNCTION: 0x4366a0
SCENE_LIGHT_DATA *get_3d_scene_light(object_3d_id_number scene_id, unsigned int light_id, int light_depth)
{
	int depth = light_depth;
	unsigned int count;
	unsigned int light_index;
	OBJECT_3D_SCENE *scene;

	scene = get_object_3d_scene_ptr(scene_id);
	get_object_3d_database(scene_id);
	light_index = light_id >> 16;
	for (count = 0; count < scene->number_of_lights; count++)
	{
		if (scene->lights[count].light_index == light_index)
		{
			if (!depth)
				return &scene->lights[count];
			depth--;
		}
	}
	return NULL;
}

// FUNCTION: 0x436710
int get_number_of_3d_scene_cameras(object_3d_id_number scene_id, unsigned int camera_id)
{
	int total;
	int count;
	OBJECT_3D_SCENE *scene = get_object_3d_scene_ptr(scene_id);

	camera_id >>= 16;
	total = 0;
	for (count = 0; count < scene->number_of_cameras; count++)
	{
		if (scene->cameras[count].id.number == camera_id)
			total++;
	}
	return total;
}

// FUNCTION: 0x436750
SCENE_CAMERA *get_3d_scene_camera(object_3d_id_number scene_id, unsigned int camera_id, int camera_depth)
{
	int depth = camera_depth;
	int count;
	OBJECT_3D_DATABASE *db;
	unsigned int camera_index;
	OBJECT_3D_SCENE *scene;

	scene = get_object_3d_scene_ptr(scene_id);
	db = get_object_3d_database(scene_id);
	camera_index = camera_id >> 16;
	for (count = 0; count < scene->number_of_cameras; count++)
	{
		if (scene->cameras[count].id.number == camera_index)
		{
			if (!depth)
				return &db->cameras[scene->cameras[count].index];
			depth--;
		}
	}
	return NULL;
}

// FUNCTION: 0x4367d0
char *get_3d_scene_camera_name(SCENE_CAMERA *camera, object_3d_id_number scene_id)
{
	int count;
	OBJECT_3D_DATABASE *db = get_object_3d_database(scene_id);
	OBJECT_3D_SCENE *scene = get_object_3d_scene_ptr(scene_id);

	for (count = 0; count < scene->number_of_cameras; count++)
	{
		if (&db->cameras[scene->cameras[count].index] == camera)
			return db->camera_names[scene->cameras[count].id.number];
	}
	return NULL;
}

// FUNCTION: 0x436840
int get_3d_scene_cameras_covering_point(object_3d_id_number scene_id, unsigned int camera_id, VECTOR *point, SCENE_CAMERA **array, int array_size)
{
	int number_of_cameras;
	int count;
	OBJECT_3D_SCENE *scene = get_object_3d_scene_ptr(scene_id);
	OBJECT_3D_DATABASE *db = get_object_3d_database(scene_id);

	number_of_cameras = 0;
	for (count = 0; count < scene->number_of_cameras; count++)
	{
		if (!OBJECT_3D_ID_VALID(camera_id) || scene->cameras[count].id.number == camera_id >> 16)
		{
			if (OBJECT_3D_ID_VALID(db->cameras[scene->cameras[count].index].coverage_mesh_id))
			{
				if (point_is_in_coverage_mesh(point,
					&db->coverage_meshes[((OBJECT_3D_ID_BITS *)&db->cameras[scene->cameras[count].index].coverage_mesh_id)->number]))
				{
					if (number_of_cameras < array_size - 1)
					{
						array[number_of_cameras] = &db->cameras[scene->cameras[count].index];
						number_of_cameras++;
					}
				}
			}
		}
	}
	return number_of_cameras;
}

// FUNCTION: 0x4369b0
SCENE_LIGHT_DATA *get_3d_scene_light_covering_point(object_3d_id_number scene_id, VECTOR *point)
{
	unsigned int count;
	OBJECT_3D_SCENE *scene = get_object_3d_scene_ptr(scene_id);
	OBJECT_3D_DATABASE *db = get_object_3d_database(scene_id);

	for (count = 0; count < scene->number_of_lights; count++)
	{
		VECTOR difference;
		float magnitude;

		difference.x = point->x - scene->lights[count].position.x;
		difference.y = point->y - scene->lights[count].position.y;
		difference.z = point->z - scene->lights[count].position.z;
		difference.w = point->w - scene->lights[count].position.w;
		difference.y = 0.0f;
		magnitude = vector_xyz_sqr_magnitude(&difference);
		if (magnitude < scene->lights[count].squared_range)
		{
			if (point_is_in_coverage_mesh(point, &db->coverage_meshes[scene->lights[count].coverage_mesh]))
				return &scene->lights[count];
		}
	}
	return NULL;
}

// FUNCTION: 0x436a70
int point_is_in_coverage_mesh(VECTOR *point, COVERAGE_MESH *mesh)
{
	int triangle;

	for (triangle = 0; triangle < mesh->number_of_triangles; triangle++)
	{
		COVERAGE_TRIANGLE *t = &mesh->triangles[triangle];
		float dx1, dz1, dx2, dz2;
		float cyclic;

		dx2 = t->x1 - t->x2;
		dz1 = t->z2 - point->z;
		dz2 = t->z1 - t->z2;
		dx1 = t->x2 - point->x;
		cyclic = dx1 * dz2 - dz1 * dx2;
		if (cyclic >= 0.0f)
		{
			dx2 = t->x3 - t->x1;
			dz1 = t->z1 - point->z;
			dz2 = t->z3 - t->z1;
			dx1 = t->x1 - point->x;
			cyclic = dx1 * dz2 - dz1 * dx2;
			if (cyclic >= 0.0f)
			{
				dx2 = t->x2 - t->x3;
				dz1 = t->z3 - point->z;
				dz2 = t->z2 - t->z3;
				dx1 = t->x3 - point->x;
				cyclic = dx1 * dz2 - dz1 * dx2;
				if (cyclic >= 0.0f)
					return 1;
			}
		}
	}
	return 0;
}

// FUNCTION: 0x436b40
int get_object_3d_number_of_lod_distances(object_3d_id_number scene_id, float *array)
{
	int count;
	int number_of_lod_distances = 0;
	float *sorted_distances;
	OBJECT_3D_SCENE *scene = get_object_3d_scene_ptr(scene_id);

	if (scene->number_of_lod_thresholds)
	{
		if (array)
		{
			for (count = 0; count < scene->number_of_lod_thresholds; count++)
			{
				int found;
				int array_count;
				float distance;

				distance = scene->lod_thresholds[count];
				found = 0;
				for (array_count = 0; array_count < number_of_lod_distances; array_count++)
				{
					if (array[array_count] == distance)
					{
						found = 1;
						break;
					}
				}
				if (!found)
				{
					array[number_of_lod_distances] = distance;
					number_of_lod_distances++;
				}
			}
		}
		else
			number_of_lod_distances = scene->number_of_lod_thresholds;
	}
	if (number_of_lod_distances && array)
	{
		sorted_distances = safe_malloc_aligned_memory(lod_distances_memory_pool, number_of_lod_distances * sizeof(float), 0);
		for (count = 0; count < number_of_lod_distances; count++)
		{
			float minimum = 3.402823466e+38f;
			int minimum_index = -1;
			int comparison;

			for (comparison = 0; comparison < number_of_lod_distances; comparison++)
			{
				if (array[comparison] < minimum)
				{
					minimum = array[comparison];
					minimum_index = comparison;
				}
			}
			array[minimum_index] = 3.402823466e+38f;
			sorted_distances[count] = minimum;
		}
		memcpy(array, sorted_distances, number_of_lod_distances * sizeof(float));
		safe_free(lod_distances_memory_pool, sorted_distances);
	}
	return number_of_lod_distances;
}

// FUNCTION: 0x436ca0
float get_object_3d_maximum_lod_distance(object_3d_id_number scene_id)
{
	OBJECT_3D_SCENE *scene = get_object_3d_scene_ptr(scene_id);

	if (scene->number_of_lod_thresholds)
		return scene->lod_thresholds[scene->number_of_lod_thresholds - 1];
	return 0;
}

// FUNCTION: 0x436ce0
void get_object_3d_statistics(object_3d_id_number scene_id, float distance, OBJECT_3D_STATISTICS *statistics)
{
	OBJECT_3D_SCENE *scene = get_object_3d_scene_ptr(scene_id);

	memset(statistics, 0, sizeof(OBJECT_3D_STATISTICS));
	if (scene->number_of_lod_thresholds)
	{
		int approximation_index = get_scene_approximation_number(scene, distance);
		add_sub_object_statistics(&scene->sub_objects[approximation_index], distance, statistics);
	}
	else
	{
		int count;

		for (count = 0; count < scene->number_of_approximations; count++)
			add_sub_object_statistics(&scene->sub_objects[count], distance, statistics);
	}
}

// FUNCTION: 0x436d60
void add_sub_object_statistics(SUB_OBJECT_DATA *sub_object, float distance, OBJECT_3D_STATISTICS *statistics)
{
	int count;

	statistics->number_of_objects++;
	if (((OBJECT_3D_ID_BITS *)&sub_object->geometry_id)->number)
	{
		OBJECT_3D_GEOMETRY *geometry = get_object_3d_geometry_ptr(sub_object->geometry_id);

		if (geometry)
		{
			get_object_3d_database(sub_object->geometry_id);
			current_object_3d_surface = geometry->surfaces;
			for (count = geometry->number_of_surfaces; count > 0; count--)
			{
				statistics->number_of_points += current_object_3d_surface->number_of_points;
				statistics->number_of_triangles += current_object_3d_surface->number_of_indices / 3;
				if (current_object_3d_surface->flags & SURFACE_TWO_SIDED)
					statistics->number_of_two_sided_triangles += current_object_3d_surface->number_of_indices / 3;
				if (current_object_3d_surface->flags & SURFACE_ENVIRONMENT)
					statistics->number_of_environment_triangles += current_object_3d_surface->number_of_indices / 3;
				current_object_3d_surface = get_object_3d_next_surface(current_object_3d_surface);
			}
			current_object_3d_surface = geometry->translucent_surfaces;
			for (count = geometry->number_of_translucent_surfaces; count > 0; count--)
			{
				statistics->number_of_translucent_points += current_object_3d_surface->number_of_points;
				statistics->number_of_translucent_triangles += current_object_3d_surface->number_of_indices / 3;
				if (current_object_3d_surface->flags & SURFACE_TWO_SIDED)
					statistics->number_of_translucent_two_sided_triangles += current_object_3d_surface->number_of_indices / 3;
				if (current_object_3d_surface->flags & SURFACE_ENVIRONMENT)
					statistics->number_of_translucent_environment_triangles += current_object_3d_surface->number_of_indices / 3;
				current_object_3d_surface = get_object_3d_next_surface(current_object_3d_surface);
			}
		}
	}
	for (count = 0; count < sub_object->number_of_sub_objects; count++)
		add_sub_object_statistics(&sub_object->sub_objects[count], distance, statistics);
}

// FUNCTION: 0x436f00
int get_object_3d_locators_in_scene(SCENE_LOCATOR **locators, int maximum_number_of_locators, object_3d_id_number scene_id, unsigned int locator_id)
{
	int count;
	int total = 0;
	unsigned int locator_index;
	OBJECT_3D_SCENE *scene = get_object_3d_scene_ptr(scene_id);

	locator_index = locator_id >> 16;
	for (count = 0; count < scene->number_of_locators; count++)
	{
		if (scene->locators[count].id.number == locator_index)
		{
			if (total < maximum_number_of_locators)
			{
				locators[total] = &scene->locators[count];
				total++;
			}
		}
	}
	return total;
}
