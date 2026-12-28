/* bonus.c (our name; the bonuses' main file, before bo_creat.c): placing the bonuses on the track, counting and destroying them.
   All names are ours. Original range 0x4ecd50-0x4ed145. */

#include <stddef.h>
#include <gamepool.h>
#include <entity.h>
#include <ent_data.h>
#include <app3d.h>
#include <misc3d.h>
#include <obj3d.h>
#include <matrix.h>

#define GAME_POOL_BONUS 0x1f
#define PI 3.14159265358979323846
#define RAD(angle) ((angle) * PI / 180.0)
#define VECTOR_ADD_SCALED(result, a, b, scale) \
	(result).x = (a).x + (b).x * (scale); \
	(result).y = (a).y + (b).y * (scale); \
	(result).z = (a).z + (b).z * (scale); \
	(result).w = (a).w + (b).w * (scale)

extern OBJECT_3D_INSTANCE *construct_3d_object(MEMORY_POOL pool, object_3d_id_number id);
extern float *get_object_3d_collision_bounds(object_3d_id_number id);
extern void get_3d_ground_elevation(VECTOR position, float *a, float *height, VECTOR *normal, void *terrain_cache);
extern void destruct_game_3d_object(int pool, OBJECT_3D_INSTANCE *instance);
extern struct DATABASE_BODY *get_closest_database_body(float *bounding_box, float *x_scale, float *y_scale, float *z_scale,
	float *average_scale, object_3d_id_number sub_object_id);
extern int calc_current_vertex(float interpolant, int vertex);
extern void get_position_with_offset_on_centre_line(float interpolant, int index, float offset, VECTOR *position);
extern void insert_bonus_entity_into_update_list(ENTITY *en);

SCENE_LIGHT red_bonus_light;
SCENE_LIGHT green_bonus_light;

// FUNCTION: 0x4ecd50
ENTITY *create_bonus_entity(int bonus_type, VECTOR *position, OBJECT_3D_INSTANCE *object, int update)
{
	ENTITY *en = create_entity(ENTITY_TYPE_BONUS, ENTITY_ATTR_END);
	VIEWPOINT viewpoint;

	set_4d_identity_matrix(&viewpoint);
	((BONUS_ENTITY *)en->data)->active = 1;
	((BONUS_ENTITY *)en->data)->bonus_type = bonus_type;
	((BONUS_ENTITY *)en->data)->collected = 0;
	((BONUS_ENTITY *)en->data)->object = object;
	copy_matrix(&((BONUS_ENTITY *)en->data)->viewpoint, &viewpoint);
	((BONUS_ENTITY *)en->data)->viewpoint.position = *position;
	if (update)
		insert_bonus_entity_into_update_list(en);
	return en;
}

// FUNCTION: 0x4ecdd0
ENTITY *place_bonus_entity(int bonus_type, char *object_name, char *unused, float interpolant, float offset, int update)
{
	float *bounding_box;
	VIEWPOINT viewpoint;
	int index;
	VECTOR normal;
	struct DATABASE_BODY *body;
	VECTOR position;
	float x_scale;
	float y_scale;
	float z_scale;
	float average_scale;
	float height;
	ENTITY *en;
	VECTOR scale;
	object_3d_id_number id;
	OBJECT_3D_INSTANCE *object;
	float a;

	index = calc_current_vertex(interpolant, 0);
	get_position_with_offset_on_centre_line(interpolant, index, offset, &position);
	a = 10000.0f;
	get_3d_ground_elevation(position, &a, &height, &normal, NULL);
	position.y = height;
	id = get_object_3d_id_from_name(get_misc_3d_database_id(), object_name);
	object = construct_3d_object(get_game_memory_pool(GAME_POOL_BONUS), id);
	en = create_bonus_entity(bonus_type, &position, object, update);
	get_4d_transformation_matrix(&viewpoint, (float)RAD(30.0), (float)RAD(15.0), 0.0f, 0.0f, 0.0f, 0.0f);
	green_bonus_light.direction.x = viewpoint.zv.x;
	green_bonus_light.direction.y = viewpoint.zv.y;
	green_bonus_light.direction.z = viewpoint.zv.z;
	green_bonus_light.direction.w = viewpoint.zv.w;
	red_bonus_light.direction.x = viewpoint.zv.x;
	red_bonus_light.direction.y = viewpoint.zv.y;
	red_bonus_light.direction.z = viewpoint.zv.z;
	red_bonus_light.direction.w = viewpoint.zv.w;
	green_bonus_light.diffuse.r = 0.0f;
	green_bonus_light.diffuse.g = 1.0f;
	green_bonus_light.diffuse.b = 0.0f;
	green_bonus_light.diffuse.a = 0.0f;
	green_bonus_light.ambient.r = 0.0f;
	green_bonus_light.ambient.g = 0.5f;
	green_bonus_light.ambient.b = 0.0f;
	green_bonus_light.ambient.a = 1.0f;
	red_bonus_light.diffuse.r = 1.0f;
	red_bonus_light.diffuse.g = 0.0f;
	red_bonus_light.diffuse.b = 0.0f;
	red_bonus_light.diffuse.a = 0.0f;
	red_bonus_light.ambient.r = 0.5f;
	red_bonus_light.ambient.g = 0.0f;
	red_bonus_light.ambient.b = 0.0f;
	red_bonus_light.ambient.a = 1.0f;
	object->lit = 1;
	if (bonus_type == 4)
		object->light = &red_bonus_light;
	else
		object->light = &green_bonus_light;
	((BONUS_ENTITY *)en->data)->offset = offset;
	((BONUS_ENTITY *)en->data)->interpolant = interpolant;
	bounding_box = get_object_3d_collision_bounds(id);
	body = get_closest_database_body(bounding_box, &x_scale, &y_scale, &z_scale, &average_scale, id);
	position = ((BONUS_ENTITY *)en->data)->viewpoint.position;
	VECTOR_ADD_SCALED(position, position, normal, (bounding_box[3] - bounding_box[2]) * 0.5f + 0.25f);
	((BONUS_ENTITY *)en->data)->viewpoint.position = position;
	copy_matrix(&object->vp, &((BONUS_ENTITY *)en->data)->viewpoint);
	scale.x = x_scale;
	scale.y = y_scale;
	scale.z = z_scale;
	scale.w = average_scale;
	((BONUS_ENTITY *)en->data)->scale = scale;
	((BONUS_ENTITY *)en->data)->body = body;
	((BONUS_ENTITY *)en->data)->object_id = id;
	return en;
}

// FUNCTION: 0x4ed070
void destroy_bonus(ENTITY *en)
{
	destruct_game_3d_object(GAME_POOL_BONUS, ((BONUS_ENTITY *)en->data)->object);
	destroy_entity(en);
}

// FUNCTION: 0x4ed0a0
void destroy_bonus_entities(void)
{
	ENTITY *track = get_track_entity();
	ENTITY *en = fn_get_entity_first_child[track->type][LIST_TYPE_BONUS](track, LIST_TYPE_BONUS);

	while (en)
	{
		destroy_bonus(en);
		en = fn_get_entity_first_child[track->type][LIST_TYPE_BONUS](track, LIST_TYPE_BONUS);
	}
}

// FUNCTION: 0x4ed0f0
int get_number_of_bonus_entities(int bonus_type)
{
	ENTITY *track = get_track_entity();
	int count = 0;
	ENTITY *en = fn_get_entity_first_child[track->type][LIST_TYPE_BONUS](track, LIST_TYPE_BONUS);

	while (en)
	{
		int type = ((BONUS_ENTITY *)en->data)->bonus_type;

		if (type == bonus_type)
			count++;
		en = fn_get_entity_child_succ[en->type][LIST_TYPE_BONUS](en, LIST_TYPE_BONUS);
	}
	return count;
}
