/* Entity system, ob_creat.c (our name, after FR2's file layout): creating obstacles. Function names after FR2's pattern. */

#include <string.h>
#include <math.h>
#include <entity.h>
#include <ent_data.h>
#include <safemem.h>
#include <gamepool.h>

/* The size of an object, as far as it is known. */
typedef struct
{
	char data_0[0x8];
	float bottom;
} OBJECT_BOUNDS;

extern OBJECT_BOUNDS *get_object_3d_collision_bounds(int object_shape);
extern float normalise_interpolant(float interpolant);
extern void get_3d_transformation_matrix_from_face_normal_and_heading_function(VIEWPOINT *result, VECTOR *normal, float heading);
extern void set_track_object_light(char *object);
extern void get_3d_ground_elevation(VECTOR position, int unused1, float *height, VECTOR *normal, int unused2);
extern void initialise_obstacle_entity(ENTITY *en);
extern void insert_obstacle_entity_into_update_list(ENTITY *en);

void place_obstacle_entity_on_ground(ENTITY *en);

// FUNCTION: 0x4d9710
ENTITY *create_obstacle_entity(int sub_type, float interpolant, VECTOR *position, char *object, int update, int on_ground)
{
	ENTITY *en = create_entity(ENTITY_TYPE_OBSTACLE, ENTITY_ATTR_END);

	((OBSTACLE_ENTITY *)en->data)->data_a8_0 = 1;
	((OBSTACLE_ENTITY *)en->data)->sub_type = sub_type;
	((OBSTACLE_ENTITY *)en->data)->data_10 = -1;
	((OBSTACLE_ENTITY *)en->data)->object_shape = *(int *)(object + 4);
	((OBSTACLE_ENTITY *)en->data)->object = object;
	copy_matrix(&((OBSTACLE_ENTITY *)en->data)->viewpoint, (VIEWPOINT *)(object + 0x10));
	((OBSTACLE_ENTITY *)en->data)->viewpoint.position = *position;
	((OBSTACLE_ENTITY *)en->data)->total_interpolant = interpolant;
	interpolant = normalise_interpolant(interpolant);
	((OBSTACLE_ENTITY *)en->data)->interpolant = interpolant;
	if (on_ground)
		place_obstacle_entity_on_ground(en);
	{
		OBSTACLE_ENTITY *raw = en->data;
		VIEWPOINT *viewpoint = &raw->viewpoint;
		VECTOR *start_position = &raw->viewpoint.position;

		raw->start_interpolant = interpolant;
		copy_matrix(&((OBSTACLE_ENTITY *)en->data)->start_viewpoint, viewpoint);
		((OBSTACLE_ENTITY *)en->data)->start_position = *start_position;
	}
	copy_matrix((VIEWPOINT *)(object + 0x10), &((OBSTACLE_ENTITY *)en->data)->viewpoint);
	set_track_object_light(object);
	if (update)
		insert_obstacle_entity_into_update_list(en);
	return en;
}

// FUNCTION: 0x4d9810
void place_obstacle_entity_on_ground(ENTITY *en)
{
	float height;
	VECTOR position;
	VIEWPOINT viewpoint;
	VECTOR new_position;
	VECTOR normal;
	OBJECT_BOUNDS *bounds = get_object_3d_collision_bounds(((OBSTACLE_ENTITY *)en->data)->object_shape);

	position = ((OBSTACLE_ENTITY *)en->data)->viewpoint.position;
	get_3d_ground_elevation(position, 0, &height, &normal, 0);
	copy_matrix(&viewpoint, &((OBSTACLE_ENTITY *)en->data)->viewpoint);
	get_3d_transformation_matrix_from_face_normal_and_heading_function(&viewpoint, &normal, (float)atan2(viewpoint.zv.x, viewpoint.zv.z));
	copy_matrix(&((OBSTACLE_ENTITY *)en->data)->viewpoint, &viewpoint);
	new_position.x = position.x;
	new_position.y = position.y;
	new_position.z = position.z;
	new_position.w = position.w;
	new_position.y = height - bounds->bottom;
	((OBSTACLE_ENTITY *)en->data)->viewpoint.position = new_position;
}

// FUNCTION: 0x4d98d0
ENTITY *create_obstacle_entity_fn(int type, void *data)
{
	ENTITY *en = get_free_entity(type);

	if (en)
	{
		en->type = type;
		en->data = safe_malloc_aligned_memory(get_game_memory_pool(0x28), sizeof(OBSTACLE_ENTITY), 0);
		memset(en->data, 0, sizeof(OBSTACLE_ENTITY));
		set_entity_attributes(en, data);
		initialise_obstacle_entity(en);
	}
	return en;
}

// FUNCTION: 0x4d9930
void overload_obstacle_create_functions(void)
{
	fn_create_entity[ENTITY_TYPE_OBSTACLE] = create_obstacle_entity_fn;
}
