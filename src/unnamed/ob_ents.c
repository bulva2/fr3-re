/* Entity system, ob_ents.c (our name, after FR2's file layout): the obstacles that stand along a track, those placed by its
   database and those a script adds. initialise_obstacle_entities, reset_obstacle_entities, create_script_positioned_obstacle and
   destroy_script_positioned_obstacle_entities are FR2's names. Original range 0x4da440-0x4da9f6. */

#include <gameflow.h>
#include <debug.h>
#include <safestr.h>
#include <gamepool.h>
#include <entity.h>
#include <ent_data.h>
#include <app3d.h>
#include <misc3d.h>
#include <obj3d.h>

#define GAME_POOL_OBSTACLE_OBJECTS 0x1f

/* The id of a part of an object, see db_mat.c. */
typedef struct
{
	unsigned int database : 8;
	unsigned int type : 4;
	unsigned int scene : 4;
	unsigned int number : 16;
} OBJECT_3D_ID;

/* An object the track's database places; known members only. */
typedef struct TRACK_OBJECT_STRUCT
{
	INSTANCE_3D *instance;
	int data_4;
	unsigned int moveable : 1;
	unsigned int data_8_1 : 7;
	unsigned int fragment : 8;					/* it belongs to the last one that isn't a fragment */
	unsigned int data_8_16 : 16;
	OBJECT_3D_ID sub_object_id;
	int data_10[3];
} TRACK_OBJECT;

/* A material, see db_mat.c. */
typedef struct DATABASE_MATERIAL_STRUCT
{
	char name[20];
	char sparkable;
	char moveable;
	float mass_scaling_factor;
	OBJECT_3D_ID sub_object_id;
	OBJECT_3D_ID resettable_sub_object_id;
} DATABASE_MATERIAL;

/* The racing line; known members only. */
typedef struct
{
	char data_0[0x94];
	int number_of_vertices;
} TRACK_VERTICES;

extern TRACK_VERTICES *do_not_use_externd_ai_track;

extern int get_track_number_of_moveable_objects(void);
extern TRACK_OBJECT *get_track_moveable_objects(void);
extern void reset_track_moveable_objects(void);
extern INSTANCE_3D *construct_3d_object(MEMORY_POOL pool, object_3d_id_number id);
extern float *get_object_3d_collision_bounds(object_3d_id_number id);
extern void destruct_game_3d_object(int pool, INSTANCE_3D *instance);
extern void set_4d_identity_matrix(VIEWPOINT *viewpoint);
extern ENTITY *get_sector_from_interpolant(float interpolant, int a);
extern ENTITY *get_first_sector(void);
extern ENTITY *get_next_sector(ENTITY *track);
extern void balance_obstacles_between_sectors(void);
extern int calc_current_vertex(float interpolant, int vertex);
extern void get_position_with_offset_on_centre_line(float interpolant, int index, float offset, VECTOR *position);
extern float find_interpolant_on_track_for_point(VECTOR *position, int first, int last);
extern ENTITY *get_track_entity(void);
extern ENTITY *create_obstacle_entity(int sub_type, float interpolant, VECTOR *position, INSTANCE_3D *object, int update, int on_ground);
extern DATABASE_MATERIAL *get_database_material_data(char *name);
extern DATABASE_MATERIAL *get_database_material_data_from_sub_object_id(OBJECT_3D_ID sub_object_id);
extern struct DATABASE_BODY *get_closest_database_body(float *bounding_box, float *x_scale, float *y_scale, float *z_scale,
	float *average_scale, object_3d_id_number sub_object_id);

// FUNCTION: 0x4da440
void initialise_obstacle_entities(void)
{
	ENTITY *last_en = 0;
	int object_count = get_track_number_of_moveable_objects();

	if (object_count > 0)
	{
		TRACK_OBJECT *object_list = get_track_moveable_objects();
		float interpolant = 0.0f;
		int loop;

		for (loop = 0; loop < object_count; loop++)
		{
			VECTOR scale;
			VECTOR position;
			float x_scale;
			float y_scale;
			float average_scale;
			float z_scale;
			int vertex;
			ENTITY *en;
			ENTITY *parent;
			DATABASE_MATERIAL *material;
			float *bounding_box;
			struct DATABASE_BODY *body;

			position.x = object_list[loop].instance->vp.position.x;
			position.y = object_list[loop].instance->vp.position.y;
			position.z = object_list[loop].instance->vp.position.z;
			position.w = object_list[loop].instance->vp.position.w;
			en = create_obstacle_entity(3, interpolant, &position, object_list[loop].instance, 1, 0);
			material = get_database_material_data_from_sub_object_id(object_list[loop].sub_object_id);
			if (!material)
				material = get_database_material_data("WOOD");
			((OBSTACLE_ENTITY *)en->data)->material = material;
			((OBSTACLE_ENTITY *)en->data)->resettable = 0;
			if (object_list[loop].sub_object_id.database == material->resettable_sub_object_id.database
				&& object_list[loop].sub_object_id.type == material->resettable_sub_object_id.type
				&& object_list[loop].sub_object_id.scene == material->resettable_sub_object_id.scene
				&& object_list[loop].sub_object_id.number == material->resettable_sub_object_id.number)
				((OBSTACLE_ENTITY *)en->data)->resettable = 1;
			if (object_list[loop].moveable)
			{
				if (!object_list[loop].fragment)
					last_en = en;
				else
					insert_entity_into_parents_child_list(en, LIST_TYPE_FRAGMENT, last_en, 0);
			}
			interpolant = find_interpolant_on_track_for_point(&position, 0, do_not_use_externd_ai_track->number_of_vertices - 1);
			parent = get_sector_from_interpolant(0.0f, 0);
			insert_entity_into_parents_child_list(en, LIST_TYPE_OBSTACLE, parent, 0);
			bounding_box = get_object_3d_collision_bounds(object_list[loop].instance->id);
			body = get_closest_database_body(bounding_box, &x_scale, &y_scale, &z_scale, &average_scale,
				object_list[loop].instance->id);
			scale.x = x_scale;
			scale.y = y_scale;
			scale.z = z_scale;
			scale.w = average_scale;
			((OBSTACLE_ENTITY *)en->data)->scale = scale;
			((OBSTACLE_ENTITY *)en->data)->body = body;
			((OBSTACLE_ENTITY *)en->data)->track_object = &object_list[loop];
			vertex = calc_current_vertex(interpolant, 0);
			((OBSTACLE_ENTITY *)en->data)->interpolant = interpolant;
			((OBSTACLE_ENTITY *)en->data)->current_vertex = vertex;
			((OBSTACLE_ENTITY *)en->data)->start_interpolant = interpolant;
			((OBSTACLE_ENTITY *)en->data)->offset = 0.0f;
			copy_matrix(&((OBSTACLE_ENTITY *)en->data)->viewpoint, &object_list[loop].instance->vp);
			copy_matrix(&((OBSTACLE_ENTITY *)en->data)->start_viewpoint, &object_list[loop].instance->vp);
			((OBSTACLE_ENTITY *)en->data)->viewpoint.position = object_list[loop].instance->vp.position;
			((OBSTACLE_ENTITY *)en->data)->start_position = object_list[loop].instance->vp.position;
		}
	}
	balance_obstacles_between_sectors();
}

// FUNCTION: 0x4da710
void reset_obstacle_entities(void)
{
	ENTITY *track;

	reset_track_moveable_objects();
	for (track = get_first_sector(); track; track = get_next_sector(track))
	{
		ENTITY *en;

		for (en = fn_get_entity_first_child[track->type][LIST_TYPE_OBSTACLE](track, LIST_TYPE_OBSTACLE); en;
			en = fn_get_entity_child_succ[en->type][LIST_TYPE_OBSTACLE](en, LIST_TYPE_OBSTACLE))
		{
			TRACK_OBJECT *object = ((OBSTACLE_ENTITY *)en->data)->track_object;

			if (object)
				copy_matrix(&((OBSTACLE_ENTITY *)en->data)->viewpoint, &object->instance->vp);
			else
			{
				VIEWPOINT viewpoint;
				VECTOR *position;

				set_4d_identity_matrix(&viewpoint);
				position = &((OBSTACLE_ENTITY *)en->data)->start_position;
				viewpoint.position.x = position->x;
				viewpoint.position.y = position->y;
				viewpoint.position.z = position->z;
				viewpoint.position.w = position->w;
				copy_matrix(&((OBSTACLE_ENTITY *)en->data)->viewpoint, &viewpoint);
			}
			((INSTANCE_3D *)((OBSTACLE_ENTITY *)en->data)->object)->visible = 1;
			((OBSTACLE_ENTITY *)en->data)->collided = 0;
		}
	}
}

// FUNCTION: 0x4da7e0
void destroy_obstacle_entities(void)
{
	ENTITY *track;

	for (track = get_first_sector(); track; track = get_next_sector(track))
	{
		ENTITY *en = fn_get_entity_first_child[track->type][LIST_TYPE_OBSTACLE](track, LIST_TYPE_OBSTACLE);

		while (en)
		{
			destroy_entity(en);
			en = fn_get_entity_first_child[track->type][LIST_TYPE_OBSTACLE](track, LIST_TYPE_OBSTACLE);
		}
	}
}

// FUNCTION: 0x4da840
ENTITY *create_script_positioned_obstacle(char *object_name, char *unused, float interpolant, float offset, int update)
{
	ENTITY *track = get_track_entity();
	VECTOR position;
	VECTOR scale;
	float x_scale;
	float y_scale;
	float z_scale;
	float average_scale;
	int vertex;
	object_3d_id_number id;
	INSTANCE_3D *instance;
	float *bounding_box;
	ENTITY *en;
	struct DATABASE_BODY *body;

	vertex = calc_current_vertex(interpolant, 0);
	get_position_with_offset_on_centre_line(interpolant, vertex, offset, &position);
	id = get_object_3d_id_from_name(get_misc_3d_database_id(), object_name);
	instance = construct_3d_object(get_game_memory_pool(GAME_POOL_OBSTACLE_OBJECTS), id);
	bounding_box = get_object_3d_collision_bounds(id);
	en = create_obstacle_entity(8, interpolant, &position, instance, update, 1);
	((OBSTACLE_ENTITY *)en->data)->visible = 1;
	((OBSTACLE_ENTITY *)en->data)->offset = offset;
	body = get_closest_database_body(bounding_box, &x_scale, &y_scale, &z_scale, &average_scale, id);
	((OBSTACLE_ENTITY *)en->data)->body = body;
	((OBSTACLE_ENTITY *)en->data)->object_shape = id;
	scale.x = x_scale;
	scale.y = y_scale;
	scale.z = z_scale;
	scale.w = average_scale;
	((OBSTACLE_ENTITY *)en->data)->scale = scale;
	((OBSTACLE_ENTITY *)en->data)->material = get_database_material_data("RUBBER");
	((OBSTACLE_ENTITY *)en->data)->resettable = 1;
	insert_entity_into_parents_child_list(en, LIST_TYPE_OBSTACLE_GAMEPLAY, track, 0);
	insert_entity_into_parents_child_list(en, LIST_TYPE_OBSTACLE, get_sector_from_interpolant(0.0f, 0), 0);
	return en;
}

// FUNCTION: 0x4da990
void destroy_script_positioned_obstacle_entities(void)
{
	ENTITY *track = get_track_entity();
	ENTITY *en = fn_get_entity_first_child[track->type][LIST_TYPE_OBSTACLE_GAMEPLAY](track, LIST_TYPE_OBSTACLE_GAMEPLAY);

	while (en)
	{
		destruct_game_3d_object(GAME_POOL_OBSTACLE_OBJECTS, (INSTANCE_3D *)((OBSTACLE_ENTITY *)en->data)->object);
		destroy_entity(en);
		en = fn_get_entity_first_child[track->type][LIST_TYPE_OBSTACLE_GAMEPLAY](track, LIST_TYPE_OBSTACLE_GAMEPLAY);
	}
}
