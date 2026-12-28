/* \modules5\3d\3dsubobj.c: the parts of a 3d scene: the table that finds them by their name's number, the scene's bounding box and
   radius, and the part of an instance that belongs to a part of its scene. Names are FR2's. Original range 0x43b780-0x43cc01. */

#include <string.h>
#include <math.h>
#include <debug.h>
#include <obj3d.h>
#include <matrix.h>
#include <inst3d.h>
#include <3dobjdb.h>
#include <3deffect.h>

static int sub_object_search_minimum_depth;

#define MAXIMUM_SUB_OBJECT_INDICES 256
#define MAXIMUM_SUB_SCENE_DEPTH 32
#define DEFAULT_MAXIMUM_APPROXIMATION_DISTANCE 2000.0f

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

typedef struct
{
	float xmin;
	float xmax;
	float ymin;
	float ymax;
	float zmin;
	float zmax;
} OBJECT_3D_BOUNDS;

/* all parts of a scene with the same name */
typedef struct
{
	int index;
	int number_of_sub_objects;
	OBJECT_3D_DATABASE_ENTRY **sub_objects;
} SUB_OBJECT_TABLE_ENTRY;

/* a part of an instance; one without a name ends after the flags */
typedef struct
{
	void *parent;
	char *sub_objects;
	int unknown_8[2];
} OBJECT_3D_UNNAMED_SUB_INSTANCE;

typedef struct
{
	OBJECT_3D_INSTANCE *search_object;
	OBJECT_3D_SUB_INSTANCE *result_sub_object;
	int search_depth;
	object_3d_id_number sub_object_id;
	OBJECT_3D_DATABASE_ENTRY *object_scene;
	float relative_heading_initial;
	float relative_pitch_initial;
	float relative_roll_initial;
} OBJECT_3D_SUB_OBJECT_SEARCH_DATA;

typedef enum
{
	SUB_OBJECT_SEARCH_RESULT_INVALID,
	SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND,
	SUB_OBJECT_SEARCH_RESULT_OBJECT_NOT_FOUND,
	SUB_OBJECT_SEARCH_RESULT_OBJECT_NOT_PRESENT
} SUB_OBJECT_SEARCH_RESULT_TYPES;

extern OBJECT_3D_SCENE_DATABASE_ENTRY *get_object_3d_scene_ptr(object_3d_id_number id);
extern OBJECT_3D *get_object_3d_geometry_ptr(object_3d_id_number id);
extern void multiply_3d_matrix_matrix(VIEWPOINT *result, VIEWPOINT *a, VIEWPOINT *b);

char *initialise_scene_quick_sub_object_search(object_3d_id_number scene_id, char *memory_ptr, int *unique_indices_mem,
	int *total_indices_mem);
void initialise_scene_visible_sub_objects(object_3d_id_number scene_id);
int recurse_set_scene_sub_object_visibility(OBJECT_3D_DATABASE_ENTRY *sub_object);
void initialise_scene_bounding_sub_objects(object_3d_id_number scene_id);
void recurse_initialise_sub_scene_bounding_box(OBJECT_3D_DATABASE_ENTRY *sub_object);
void rotate_sub_scene_boundaries(OBJECT_3D_BOUNDS *results, object_3d_id_number geometry_id);
void count_named_sub_objects(OBJECT_3D_DATABASE_ENTRY *sub_scene);
void populate_table_with_named_sub_objects(OBJECT_3D_DATABASE_ENTRY *object);
void add_sub_object_index_to_table(int index, OBJECT_3D_DATABASE_ENTRY *object);
void reset_sub_object_search_statistics(void);
void report_sub_object_search_statistics(void);
SUB_OBJECT_SEARCH_RESULT_TYPES find_object_3d_sub_object(OBJECT_3D_SUB_OBJECT_SEARCH_DATA *search);
SUB_OBJECT_SEARCH_RESULT_TYPES find_object_3d_sub_object_from_sub_object(OBJECT_3D_SUB_OBJECT_SEARCH_DATA *parent_search,
	OBJECT_3D_SUB_OBJECT_SEARCH_DATA *search);
int sub_scene_has_parent_scene(OBJECT_3D_DATABASE_ENTRY *parent, OBJECT_3D_DATABASE_ENTRY *scene);
OBJECT_3D_SUB_INSTANCE *get_sub_object_from_sub_scene(object_3d_id_number scene_id, OBJECT_3D_DATABASE_ENTRY *sub_scene,
	OBJECT_3D_INSTANCE *object);

static int sub_object_index_count[MAXIMUM_SUB_OBJECT_INDICES];
static int number_of_sub_object_table_entries;
static float maximum_sub_object_approximation_distance;
static SUB_OBJECT_TABLE_ENTRY *current_sub_object_table = NULL;
static VECTOR scene_position;
static OBJECT_3D_BOUNDS scene_bounds;
static OBJECT_3D_BOUNDS rotated_bounds;
static VIEWPOINT scene_rotation;
static int contributes_to_collision;

/* builds the scene's table of named parts at memory_ptr and returns the memory after it; without memory it returns the sizes */
// FUNCTION: 0x43b780
char *initialise_scene_quick_sub_object_search(object_3d_id_number scene_id, char *memory_ptr, int *unique_indices_mem,
	int *total_indices_mem)
{
	OBJECT_3D_SCENE_DATABASE_ENTRY *scene;
	OBJECT_3D_DATABASE_ENTRY **sub_object_table_entries;
	int total_sub_object_indices;
	int index;
	int count;
	SUB_OBJECT_TABLE_ENTRY *sub_object_entry_ptr;
	int number_of_unique_indices;
	int offset;

	if (!OBJECT_3D_ID_VALID(scene_id))
	{
#line 77 "\modules5\3d\3dsubobj.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Invalid scene id passed to initialise_scene_quick_sub_object_search");
	}
	if (unique_indices_mem && total_indices_mem)
	{
		*unique_indices_mem = 0;
		*total_indices_mem = 0;
	}
	scene = get_object_3d_scene_ptr(scene_id);
	if (scene->is_simple_object)
		return memory_ptr;
	for (count = 0; count < MAXIMUM_SUB_OBJECT_INDICES; count++)
		sub_object_index_count[count] = 0;
	for (index = 0; index < scene->number_of_sub_object_indices; index++)
		sub_object_index_count[scene->sub_object_indices[index].sub_object_index]++;
	for (count = 0; count < scene->number_of_sub_objects; count++)
		scene->hierarchy.sub_objects[count].is_static_sub_object = 0;
	for (index = 0; index < scene->number_of_sub_object_indices; index++)
		scene->hierarchy.sub_objects[index].is_static_sub_object = 1;
	for (count = 0; count < scene->number_of_sub_objects; count++)
		count_named_sub_objects(&scene->hierarchy.sub_objects[count]);
	total_sub_object_indices = 0;
	number_of_unique_indices = 0;
	for (index = 0; index < MAXIMUM_SUB_OBJECT_INDICES; index++)
	{
		total_sub_object_indices += sub_object_index_count[index];
		if (sub_object_index_count[index])
			number_of_unique_indices++;
	}
	if (number_of_unique_indices && memory_ptr)
	{
		number_of_sub_object_table_entries = number_of_unique_indices;
		current_sub_object_table = (SUB_OBJECT_TABLE_ENTRY *)memory_ptr;
		memory_ptr += number_of_unique_indices * sizeof(SUB_OBJECT_TABLE_ENTRY);
		offset = 0;
		sub_object_table_entries = (OBJECT_3D_DATABASE_ENTRY **)memory_ptr;
		scene->number_of_sub_object_table_entries = number_of_unique_indices;
		memory_ptr += total_sub_object_indices * sizeof(OBJECT_3D_DATABASE_ENTRY *);
		scene->sub_object_indices_table = current_sub_object_table;
		for (index = 0; index < MAXIMUM_SUB_OBJECT_INDICES; index++)
		{
			if (sub_object_index_count[index])
			{
				sub_object_entry_ptr = &current_sub_object_table[offset];
				sub_object_entry_ptr->index = index;
				sub_object_entry_ptr->number_of_sub_objects = 0;
				sub_object_entry_ptr->sub_objects = sub_object_table_entries;
				sub_object_table_entries += sub_object_index_count[index];
				offset++;
			}
		}
		for (index = 0; index < scene->number_of_sub_object_indices; index++)
		{
			int idx = scene->sub_object_indices[index].sub_object_index;

			add_sub_object_index_to_table(idx, &scene->hierarchy.sub_objects[scene->sub_object_indices[index].object_index]);
		}
		for (count = 0; count < scene->number_of_sub_objects; count++)
			populate_table_with_named_sub_objects(&scene->hierarchy.sub_objects[count]);
	}
	else
	{
		if (!memory_ptr)
		{
			*unique_indices_mem = number_of_unique_indices * sizeof(SUB_OBJECT_TABLE_ENTRY);
			*total_indices_mem = total_sub_object_indices * sizeof(OBJECT_3D_DATABASE_ENTRY *);
			return NULL;
		}
		return memory_ptr;
	}
	return memory_ptr;
}

// FUNCTION: 0x43ba00
void initialise_scene_visible_sub_objects(object_3d_id_number scene_id)
{
	int count;
	OBJECT_3D_SCENE_DATABASE_ENTRY *scene;

	if (!OBJECT_3D_ID_VALID(scene_id))
	{
#line 283 "\modules5\3d\3dsubobj.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Invalid scene id passed to initialise_scene_visible_sub_objects");
	}
	maximum_sub_object_approximation_distance = 0.0f;
	scene = get_object_3d_scene_ptr(scene_id);
	if (scene->number_of_lod_thresholds)
	{
		for (count = 0; count < scene->number_of_lod_thresholds; count++)
			maximum_sub_object_approximation_distance = MAX(maximum_sub_object_approximation_distance, scene->lod_thresholds[count]);
	}
	if (!scene->is_simple_object)
	{
		for (count = 0; count < scene->number_of_sub_objects; count++)
			recurse_set_scene_sub_object_visibility(&scene->hierarchy.sub_objects[count]);
	}
	if (maximum_sub_object_approximation_distance > 0.01f)
		scene->last_approximation_distance = maximum_sub_object_approximation_distance;
	else
		scene->last_approximation_distance = DEFAULT_MAXIMUM_APPROXIMATION_DISTANCE;
}

/* a part is visible if it or a part of it has a geometry */
// FUNCTION: 0x43bb10
int recurse_set_scene_sub_object_visibility(OBJECT_3D_DATABASE_ENTRY *sub_object)
{
	int count;
	int visibility = 0;

	for (count = 0; count < sub_object->number_of_sub_objects; count++)
		visibility += recurse_set_scene_sub_object_visibility(&sub_object->sub_objects[count]);
	if (visibility || ((OBJECT_3D_ID_BITS *)&sub_object->geometry_id)->index)
		sub_object->default_visibility = 1;
	else
		sub_object->default_visibility = 0;
	return sub_object->default_visibility;
}

// FUNCTION: 0x43bb70
void initialise_scene_bounding_sub_objects(object_3d_id_number scene_id)
{
	int count;
	OBJECT_3D_SCENE_DATABASE_ENTRY *scene;

	if (!OBJECT_3D_ID_VALID(scene_id))
	{
#line 372 "\modules5\3d\3dsubobj.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Invalid scene id passed to initialise_scene_bounding_sub_objects");
	}
	scene = get_object_3d_scene_ptr(scene_id);
	memset(&scene_bounds, 0, sizeof(scene_bounds));
	scene_position.x = 0.0f;
	scene_position.y = 0.0f;
	scene_position.z = 0.0f;
	scene_position.w = 0.0f;
	get_3d_transformation_matrix(&scene_rotation, 0.0f, 0.0f, 0.0f);
	if (((OBJECT_3D_ID_BITS *)&scene->geometry_id)->index)
	{
		rotate_sub_scene_boundaries(&rotated_bounds, scene->geometry_id);
		scene_bounds.xmin = rotated_bounds.xmin;
		scene_bounds.ymin = rotated_bounds.ymin;
		scene_bounds.zmin = rotated_bounds.zmin;
		scene_bounds.xmax = rotated_bounds.xmax;
		scene_bounds.ymax = rotated_bounds.ymax;
		scene_bounds.zmax = rotated_bounds.zmax;
	}
	contributes_to_collision = 1;
	if (!scene->is_simple_object)
	{
		for (count = 0; count < scene->number_of_sub_objects; count++)
			recurse_initialise_sub_scene_bounding_box(&scene->hierarchy.sub_objects[count]);
	}
	else
	{
		for (count = 0; count < scene->number_of_sub_objects; count++)
		{
			rotate_sub_scene_boundaries(&rotated_bounds, scene->hierarchy.geometry_ids[count]);
			scene_bounds.xmin = MIN(rotated_bounds.xmin, scene_bounds.xmin);
			scene_bounds.ymin = MIN(rotated_bounds.ymin, scene_bounds.ymin);
			scene_bounds.zmin = MIN(rotated_bounds.zmin, scene_bounds.zmin);
			scene_bounds.xmax = MAX(rotated_bounds.xmax, scene_bounds.xmax);
			scene_bounds.ymax = MAX(rotated_bounds.ymax, scene_bounds.ymax);
			scene_bounds.zmax = MAX(rotated_bounds.zmax, scene_bounds.zmax);
		}
	}
	{
		double dxmin;
		double dxmax;
		double dymin;
		double dymax;
		double dzmin;
		double dzmax;
		double radius;

		dxmax = (double)scene_bounds.xmax * (double)scene_bounds.xmax;
		dxmin = (double)scene_bounds.xmin * (double)scene_bounds.xmin;
		dymax = (double)scene_bounds.ymax * (double)scene_bounds.ymax;
		dymin = (double)scene_bounds.ymin * (double)scene_bounds.ymin;
		dzmax = (double)scene_bounds.zmax * (double)scene_bounds.zmax;
		dzmin = (double)scene_bounds.zmin * (double)scene_bounds.zmin;
		radius = 0.0;
		radius = MAX(radius, dxmax + dymax + dzmax);
		radius = MAX(radius, dxmax + dymax + dzmin);
		radius = MAX(radius, dxmax + dymin + dzmax);
		radius = MAX(radius, dxmax + dymin + dzmin);
		radius = MAX(radius, dxmin + dymax + dzmax);
		radius = MAX(radius, dxmin + dymax + dzmin);
		radius = MAX(radius, dxmin + dymin + dzmax);
		radius = MAX(radius, dxmin + dymin + dzmin);
		radius = sqrt(radius);
		scene->radius = (float)radius;
	}
}

// FUNCTION: 0x43c0e0
void recurse_initialise_sub_scene_bounding_box(OBJECT_3D_DATABASE_ENTRY *sub_object)
{
	VECTOR relative_position;
	VIEWPOINT mat;
	int old_contributes_to_collision;
	VIEWPOINT new_rotation;
	VECTOR position;
	VIEWPOINT old_scene_rotation;
	VECTOR old_scene_position;
	int count;

	old_contributes_to_collision = contributes_to_collision;
	old_scene_position = scene_position;
	copy_matrix(&old_scene_rotation, &scene_rotation);
	if (!sub_object->collision_contribution)
		contributes_to_collision = 0;
	relative_position.x = sub_object->x;
	relative_position.y = sub_object->y;
	relative_position.z = sub_object->z;
	relative_position.w = 1.0f;
	multiply_3d_matrix_vector(&position, &scene_rotation, &relative_position);
	position.w = 0.0f;
	scene_position.x += position.x;
	scene_position.y += position.y;
	scene_position.z += position.z;
	get_3d_transformation_matrix(&mat, sub_object->heading, -sub_object->pitch, -sub_object->roll);
	multiply_3d_matrix_matrix(&new_rotation, &mat, &scene_rotation);
	copy_matrix(&scene_rotation, &new_rotation);
	rotate_sub_scene_boundaries(&rotated_bounds, sub_object->geometry_id);
	rotated_bounds.xmin = scene_position.x + rotated_bounds.xmin;
	rotated_bounds.ymin = scene_position.y + rotated_bounds.ymin;
	rotated_bounds.zmin = scene_position.z + rotated_bounds.zmin;
	rotated_bounds.xmax = scene_position.x + rotated_bounds.xmax;
	rotated_bounds.ymax = scene_position.y + rotated_bounds.ymax;
	rotated_bounds.zmax = scene_position.z + rotated_bounds.zmax;
	scene_bounds.xmin = MIN(scene_bounds.xmin, rotated_bounds.xmin);
	scene_bounds.ymin = MIN(scene_bounds.ymin, rotated_bounds.ymin);
	scene_bounds.zmin = MIN(scene_bounds.zmin, rotated_bounds.zmin);
	scene_bounds.xmax = MAX(scene_bounds.xmax, rotated_bounds.xmax);
	scene_bounds.ymax = MAX(scene_bounds.ymax, rotated_bounds.ymax);
	scene_bounds.zmax = MAX(scene_bounds.zmax, rotated_bounds.zmax);
	for (count = 0; count < sub_object->number_of_sub_objects; count++)
		recurse_initialise_sub_scene_bounding_box(&sub_object->sub_objects[count]);
	scene_position = old_scene_position;
	memcpy(&scene_rotation, &old_scene_rotation, sizeof(VIEWPOINT));
	contributes_to_collision = old_contributes_to_collision;
}

/* the box around a geometry's box after the scene's rotation */
// FUNCTION: 0x43c3f0
void rotate_sub_scene_boundaries(OBJECT_3D_BOUNDS *results, object_3d_id_number geometry_id)
{
	VECTOR cube_points[8];
	int count;
	OBJECT_3D_BOUNDS *source;
	OBJECT_3D *geometry;

	geometry = get_object_3d_geometry_ptr(geometry_id);
	if (!geometry)
	{
		results->xmin = 0.0f;
		results->xmax = 0.0f;
		results->ymin = 0.0f;
		results->ymax = 0.0f;
		results->zmin = 0.0f;
		results->zmax = 0.0f;
		return;
	}
	source = (OBJECT_3D_BOUNDS *)geometry->bounding_box;
	if (source->xmin == 0.0f && source->xmax == 0.0f && source->ymin == 0.0f && source->ymax == 0.0f && source->zmin == 0.0f &&
		source->zmax == 0.0f)
	{
		results->xmin = 0.0f;
		results->xmax = 0.0f;
		results->ymin = 0.0f;
		results->ymax = 0.0f;
		results->zmin = 0.0f;
		results->zmax = 0.0f;
		return;
	}
	cube_points[0].x = source->xmin;
	cube_points[0].y = source->ymin;
	cube_points[0].z = source->zmin;
	cube_points[0].w = 1.0f;
	cube_points[1].x = source->xmin;
	cube_points[1].y = source->ymin;
	cube_points[1].z = source->zmax;
	cube_points[1].w = 1.0f;
	cube_points[2].x = source->xmin;
	cube_points[2].y = source->ymax;
	cube_points[2].z = source->zmin;
	cube_points[2].w = 1.0f;
	cube_points[3].x = source->xmin;
	cube_points[3].y = source->ymax;
	cube_points[3].z = source->zmax;
	cube_points[3].w = 1.0f;
	cube_points[4].x = source->xmax;
	cube_points[4].y = source->ymin;
	cube_points[4].z = source->zmin;
	cube_points[4].w = 1.0f;
	cube_points[5].x = source->xmax;
	cube_points[5].y = source->ymin;
	cube_points[5].z = source->zmax;
	cube_points[5].w = 1.0f;
	cube_points[6].x = source->xmax;
	cube_points[6].y = source->ymax;
	cube_points[6].z = source->zmin;
	cube_points[6].w = 1.0f;
	cube_points[7].x = source->xmax;
	cube_points[7].y = source->ymax;
	cube_points[7].z = source->zmax;
	cube_points[7].w = 1.0f;
	for (count = 0; count < 8; count++)
	{
		VECTOR point;

		multiply_3d_matrix_vector(&point, &scene_rotation, &cube_points[count]);
		cube_points[count].x = point.x;
		cube_points[count].y = point.y;
		cube_points[count].z = point.z;
		cube_points[count].w = point.w;
		cube_points[count].w = 1.0f;
	}
	results->xmin = cube_points[0].x;
	results->xmax = cube_points[0].x;
	results->ymin = cube_points[0].y;
	results->ymax = cube_points[0].y;
	results->zmin = cube_points[0].z;
	results->zmax = cube_points[0].z;
	for (count = 1; count < 8; count++)
	{
		results->xmin = MIN(results->xmin, cube_points[count].x);
		results->ymin = MIN(results->ymin, cube_points[count].y);
		results->zmin = MIN(results->zmin, cube_points[count].z);
		results->xmax = MAX(results->xmax, cube_points[count].x);
		results->ymax = MAX(results->ymax, cube_points[count].y);
		results->zmax = MAX(results->zmax, cube_points[count].z);
	}
}

// FUNCTION: 0x43c720
void count_named_sub_objects(OBJECT_3D_DATABASE_ENTRY *sub_scene)
{
	int count;

	for (count = 0; count < sub_scene->number_of_sub_objects; count++)
		sub_scene->sub_objects[count].is_static_sub_object = 0;
	for (count = 0; count < sub_scene->number_of_sub_object_indices; count++)
		sub_scene->sub_objects[count].is_static_sub_object = 1;
	for (count = 0; count < sub_scene->number_of_sub_object_indices; count++)
		sub_object_index_count[sub_scene->sub_object_indices[count].sub_object_index]++;
	for (count = 0; count < sub_scene->number_of_sub_objects; count++)
		count_named_sub_objects(&sub_scene->sub_objects[count]);
}

// FUNCTION: 0x43c7e0
void populate_table_with_named_sub_objects(OBJECT_3D_DATABASE_ENTRY *object)
{
	int count;

	for (count = 0; count < object->number_of_sub_object_indices; count++)
	{
		int index = object->sub_object_indices[count].sub_object_index;

		add_sub_object_index_to_table(index, &object->sub_objects[object->sub_object_indices[count].object_index]);
	}
	for (count = 0; count < object->number_of_sub_objects; count++)
		populate_table_with_named_sub_objects(&object->sub_objects[count]);
}

// FUNCTION: 0x43c860
void add_sub_object_index_to_table(int index, OBJECT_3D_DATABASE_ENTRY *object)
{
	int count;

	for (count = 0; count < number_of_sub_object_table_entries; count++)
	{
		if (current_sub_object_table[count].index == index)
		{
			current_sub_object_table[count].sub_objects[current_sub_object_table[count].number_of_sub_objects] = object;
			current_sub_object_table[count].number_of_sub_objects++;
			return;
		}
	}
#line 765 "\modules5\3d\3dsubobj.c"
	set_error_location(__FILE__, __LINE__, 0);
	error_printf("Unable to find sub object index in table");
}

// FUNCTION: 0x43c8d0
void reset_sub_object_search_statistics(void)
{
}

// FUNCTION: 0x43c8e0
void report_sub_object_search_statistics(void)
{
}

/* finds the search_depth-th part with a name */
// FUNCTION: 0x43c8f0
SUB_OBJECT_SEARCH_RESULT_TYPES find_object_3d_sub_object(OBJECT_3D_SUB_OBJECT_SEARCH_DATA *search)
{
	OBJECT_3D_DATABASE_ENTRY *scene_result;
	int table_index;
	int search_index;
	SUB_OBJECT_TABLE_ENTRY *table;
	OBJECT_3D_SCENE_DATABASE_ENTRY *scene;

	sub_object_search_minimum_depth = search->search_depth;
	search_index = (unsigned int)search->sub_object_id >> 16;
	scene_result = NULL;
	scene = get_object_3d_scene_ptr(search->search_object->scene_id);
	table = scene->sub_object_indices_table;
	for (table_index = 0; table_index < scene->number_of_sub_object_table_entries; table_index++)
	{
		if (table[table_index].index == search_index)
		{
			if (sub_object_search_minimum_depth < table[table_index].number_of_sub_objects)
				scene_result = table[table_index].sub_objects[sub_object_search_minimum_depth];
			break;
		}
	}
	if (!scene_result)
	{
		search->object_scene = NULL;
		return SUB_OBJECT_SEARCH_RESULT_OBJECT_NOT_FOUND;
	}
	search->result_sub_object = get_sub_object_from_sub_scene(search->search_object->scene_id, scene_result, search->search_object);
	search->object_scene = scene_result;
	search->relative_heading_initial = scene_result->heading;
	search->relative_pitch_initial = scene_result->pitch;
	search->relative_roll_initial = scene_result->roll;
	return SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND;
}

/* the same among the parts of the part that parent_search found */
// FUNCTION: 0x43c9a0
SUB_OBJECT_SEARCH_RESULT_TYPES find_object_3d_sub_object_from_sub_object(OBJECT_3D_SUB_OBJECT_SEARCH_DATA *parent_search,
	OBJECT_3D_SUB_OBJECT_SEARCH_DATA *search)
{
	int search_object_depth;
	OBJECT_3D_INSTANCE *object;
	int search_depth;
	OBJECT_3D_SUB_INSTANCE *tmp_object;
	OBJECT_3D_DATABASE_ENTRY *scene_parent;
	SUB_OBJECT_TABLE_ENTRY *table;
	OBJECT_3D_SCENE_DATABASE_ENTRY *scene;
	int table_index;
	OBJECT_3D_DATABASE_ENTRY *scene_result;

	tmp_object = parent_search->result_sub_object;
	search_depth = search->search_depth;
	while (tmp_object->parent)
		tmp_object = tmp_object->parent;
	object = (OBJECT_3D_INSTANCE *)tmp_object;
	scene = get_object_3d_scene_ptr(object->scene_id);
	scene_parent = parent_search->object_scene;
	table = scene->sub_object_indices_table;
	scene_result = NULL;
	for (table_index = 0; table_index < scene->number_of_sub_object_table_entries && !scene_result; table_index++)
	{
		if ((unsigned int)search->sub_object_id >> 16 == table[table_index].index)
		{
			for (search_object_depth = 0; search_depth >= 0; search_object_depth++)
			{
				if (table[table_index].number_of_sub_objects <= search_object_depth)
					break;
				if (sub_scene_has_parent_scene(scene_parent, table[table_index].sub_objects[search_object_depth]))
				{
					scene_result = scene_parent;
					scene_result = table[table_index].sub_objects[search_object_depth];
					if (!search_depth)
						break;
					search_depth--;
				}
			}
			if (search_depth)
				scene_result = NULL;
		}
	}
	if (!scene_result)
	{
		search->object_scene = NULL;
		return SUB_OBJECT_SEARCH_RESULT_OBJECT_NOT_FOUND;
	}
	search->result_sub_object = get_sub_object_from_sub_scene(object->scene_id, scene_result,
		object);
	search->object_scene = scene_result;
	search->relative_heading_initial = scene_result->heading;
	search->relative_pitch_initial = scene_result->pitch;
	search->relative_roll_initial = scene_result->roll;
	return SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND;
}

// FUNCTION: 0x43caf0
int sub_scene_has_parent_scene(OBJECT_3D_DATABASE_ENTRY *parent, OBJECT_3D_DATABASE_ENTRY *scene)
{
	while (scene)
	{
		if (scene->parent == parent)
			return 1;
		scene = scene->parent;
	}
	return 0;
}

/* walks down an instance the same way as its scene */
// FUNCTION: 0x43cb10
OBJECT_3D_SUB_INSTANCE *get_sub_object_from_sub_scene(object_3d_id_number scene_id, OBJECT_3D_DATABASE_ENTRY *sub_scene,
	OBJECT_3D_INSTANCE *object)
{
	OBJECT_3D_DATABASE_ENTRY *this_scene;
	int count;
	int number_of_sub_scenes;
	int sub_count;
	int offset;
	OBJECT_3D_SUB_INSTANCE *sub_object;
	OBJECT_3D_SCENE_DATABASE_ENTRY *scene;
	char *sub_objects_ptr;
	OBJECT_3D_DATABASE_ENTRY *sub_scenes[MAXIMUM_SUB_SCENE_DEPTH];

	scene = get_object_3d_scene_ptr(scene_id);
	this_scene = sub_scene;
	number_of_sub_scenes = 0;
	while (this_scene)
	{
		sub_scenes[number_of_sub_scenes] = this_scene;
		this_scene = this_scene->parent;
		number_of_sub_scenes++;
	}
	offset = sub_scenes[number_of_sub_scenes - 1] - scene->hierarchy.sub_objects;
	sub_objects_ptr = object->sub_objects;
	for (count = 0; count < offset; count++)
	{
		if (scene->hierarchy.sub_objects[count].is_static_sub_object)
			sub_objects_ptr += sizeof(OBJECT_3D_SUB_INSTANCE);
		else
			sub_objects_ptr += sizeof(OBJECT_3D_UNNAMED_SUB_INSTANCE);
	}
	sub_object = (OBJECT_3D_SUB_INSTANCE *)sub_objects_ptr;
	this_scene = sub_scenes[number_of_sub_scenes - 1];
	for (sub_count = number_of_sub_scenes - 2; sub_count >= 0; sub_count--)
	{
		offset = sub_scenes[sub_count] - this_scene->sub_objects;
		sub_objects_ptr = sub_object->sub_objects;
		for (count = 0; count < offset; count++)
		{
			if (this_scene->sub_objects[count].is_static_sub_object)
				sub_objects_ptr += sizeof(OBJECT_3D_SUB_INSTANCE);
			else
				sub_objects_ptr += sizeof(OBJECT_3D_UNNAMED_SUB_INSTANCE);
		}
		sub_object = (OBJECT_3D_SUB_INSTANCE *)sub_objects_ptr;
		this_scene = sub_scenes[sub_count];
	}
	return (OBJECT_3D_SUB_INSTANCE *)sub_object;
}
