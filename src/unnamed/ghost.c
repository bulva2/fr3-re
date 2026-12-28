/* ghost.c (our name, after FR2's file layout): creating the ghost of a car and moving the parts of its model. Function names are FR2's
   where noted; animate_hubs and animate_wheels are car.c's names too. */

#include <math.h>
#include <string.h>
#include <entity.h>
#include <ent_data.h>
#include <gameflow.h>
#include <gamepool.h>
#include <gametype.h>
#include <gf_funcs.h>
#include <gp_misc.h>
#include <matrix.h>
#include <obj3d.h>
#include <safestr.h>
#include <db_track.h>
#include "../fr3/source/database/db_car.h"

#define GAME_POOL_GHOST 0x26
#define NUMBER_OF_WHEELS 4
#define NUMBER_OF_EXHAUSTS 4
#define WHEEL_RADIUS 0.35f
#define PI 3.14159265359
#define TWO_PI ((float)(2.0 * PI))
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define CAR_DATA(en) ((CAR_ENTITY *)(en)->data)
#define GHOST_DATA(en) ((GHOST_ENTITY *)(en)->data)
#define WHEEL_OBJECTS(raw, loop) ((CAR_WHEEL_OBJECTS *)&(raw)->wheel_objects[loop])
#define TRACK_DATA() ((DATABASE_TRACK *)(get_gameflow_current_track_element() + 0x20))	/* the element of the track's list, its data follows */

/* a part of a model; known members only */
typedef struct
{
	void *parent;
	char *sub_objects;
	unsigned int visible : 1;
	unsigned int data_8_1 : 31;
	int data_c;
	float x;
	float y;
	float z;
	int data_1c;
	float heading;
	float pitch;
	float roll;
	float data_2c;
} OBJECT_3D_SUB_INSTANCE;

typedef struct
{
	int data_0;
	object_3d_id_number scene_id;
	char data_8[0x68];
	unsigned int visible : 1;
	unsigned int data_70_1 : 3;
	unsigned int data_70_4 : 1;
	unsigned int data_70_5 : 11;
	unsigned int alpha : 8;
	unsigned int data_70_24 : 8;
} INSTANCE_3D;

/* the parts of one corner of the car */
typedef struct
{
	unsigned char number_of_hubs;
	unsigned char number_of_wheels;
	unsigned char number_of_suspensions;
	unsigned char number_of_supports;
	OBJECT_3D_SUB_INSTANCE **hubs;
	OBJECT_3D_SUB_INSTANCE **wheels;
	OBJECT_3D_SUB_INSTANCE **suspensions;
	OBJECT_3D_SUB_INSTANCE **moving_wheels;
	OBJECT_3D_SUB_INSTANCE **static_wheels;
	OBJECT_3D_SUB_INSTANCE **supports;
} CAR_WHEEL_OBJECTS;

extern INSTANCE_3D *construct_game_3d_object(int pool, object_3d_id_number id);
extern int validate_object_3d_id_number(object_3d_id_number id);
extern void problem_log_printf(const char *format, ...);
extern object_3d_id_number get_object_3d_livery_id_from_name(object_3d_id_number id, char *name);
extern unsigned char get_object_3d_scene_references_livery_id(object_3d_id_number id, object_3d_id_number livery_id);
extern void set_object_3d_livery_id(INSTANCE_3D *instance, object_3d_id_number livery_id);
extern void set_object_3d_texture_cache_information(MEMORY_POOL pool, INSTANCE_3D *instance);
extern void set_sub_object_visibility(object_3d_id_number database_id, INSTANCE_3D *instance, char *name, int visible);
extern void init_wheel_and_hub_sub_objects(object_3d_id_number database_id, int wheel, INSTANCE_3D *instance, void *data);
extern void *init_sub_object(object_3d_id_number database_id, INSTANCE_3D *instance, char *name, unsigned char *number, int visible);
extern void vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *vector);

void create_ghost_parts_external(ENTITY *ghost_en, object_3d_id_number database_id);
void animate_ghost_hubs(ENTITY *en, int loop, float wheel_heading);
void animate_ghost_wheels(ENTITY *en, int wheel_moving_state, int loop, float delta_angle);

// FUNCTION: 0x4e19d0
ENTITY *create_ghost_entity(ENTITY *car_en, object_3d_id_number database_id)
{
	ENTITY *ghost_en = create_entity(ENTITY_TYPE_GHOST, ENTITY_ATTR_PARENT, LIST_TYPE_GHOST, car_en, ENTITY_ATTR_END);
	GHOST_ENTITY *ghost_raw = ghost_en->data;
	INSTANCE_3D *inst3d_ghost = construct_game_3d_object(GAME_POOL_GHOST, CAR_DATA(car_en)->object_id);
	DATABASE_BODY *body_data = ((DATABASE_CAR *)CAR_DATA(car_en)->car_data)->body;
	object_3d_id_number livery_id;
	int livery;

	ghost_raw->lap_interpolant = -1.0f;
	livery = get_gameflow_selected_player_livery(gameplay_get_car_player_id(car_en));
	livery_id = get_object_3d_livery_id_from_name(*(int *)&body_data->database_id, car_livery_type_names[livery]);
	if (validate_object_3d_id_number(livery_id))
	{
		object_3d_id_number id = get_object_3d_id_from_name(*(int *)&body_data->database_id, body_data->object_3d_shape_name);

		if (get_object_3d_scene_references_livery_id(id, livery_id))
			set_object_3d_livery_id(inst3d_ghost, livery_id);
		else
			problem_log_printf("No livery %s while creating ghost", car_livery_type_names[livery]);
	}
	set_object_3d_texture_cache_information(get_game_memory_pool(GAME_POOL_GHOST), inst3d_ghost);
	inst3d_ghost->data_70_4 = 1;
	inst3d_ghost->alpha = 200;
	inst3d_ghost->visible = 0;
	GHOST_DATA(ghost_en)->object = (char *)inst3d_ghost;
	create_ghost_parts_external(ghost_en, database_id);
	return ghost_en;
}

// FUNCTION: 0x4e1af0
void create_ghost_parts_external(ENTITY *ghost_en, object_3d_id_number database_id)
{
	int i;
	GHOST_ENTITY *ghost_raw = ghost_en->data;
	INSTANCE_3D *inst3d_ghost = (INSTANCE_3D *)ghost_raw->object;
	DATABASE_TRACK *track_data = TRACK_DATA();
	int loop;

	set_sub_object_visibility(database_id, inst3d_ghost, "HEADLIGHTS_ON", track_data->car_headlights_required);
	set_sub_object_visibility(database_id, inst3d_ghost, "HEADLIGHTS_OFF", !track_data->car_headlights_required);
	for (loop = 0; loop < NUMBER_OF_WHEELS; loop++)
		init_wheel_and_hub_sub_objects(database_id, loop, inst3d_ghost, &ghost_raw->wheel_objects[loop]);
	ghost_raw->brake_lights_on_list = init_sub_object(database_id, inst3d_ghost, "BRAKE_LIGHTS_ON", &ghost_raw->brake_lights_on_depth, 0);
	ghost_raw->brake_lights_off_list = init_sub_object(database_id, inst3d_ghost, "BRAKE_LIGHTS_OFF", &ghost_raw->brake_lights_off_depth, 1);
	ghost_raw->reverse_lights_on_list = init_sub_object(database_id, inst3d_ghost, "REVERSE_LIGHTS_ON", &ghost_raw->reverse_lights_on_depth, 0);
	ghost_raw->reverse_lights_off_list = init_sub_object(database_id, inst3d_ghost, "REVERSE_LIGHTS_OFF", &ghost_raw->reverse_lights_off_depth, 1);
	for (i = 0; i < NUMBER_OF_EXHAUSTS; i++)
	{
		char buffer[32];

		safe_sprintf(buffer, sizeof(buffer), "LEFT_EXHAUST_%d", i + 1);
		ghost_raw->left_exhaust_flash[i] = init_sub_object(database_id, inst3d_ghost, buffer, &ghost_raw->left_exhaust_flash_depth[i], 0);
		safe_sprintf(buffer, sizeof(buffer), "RIGHT_EXHAUST_%d", i + 1);
		ghost_raw->right_exhaust_flash[i] = init_sub_object(database_id, inst3d_ghost, buffer, &ghost_raw->right_exhaust_flash_depth[i], 0);
	}
}

// FUNCTION: 0x4e1ca0
void animate_ghost_object(ENTITY *ghost_en, float progress)
{
	VECTOR next_position;
	float dot_product_x;
	VIEWPOINT vp;
	GHOST_ENTITY *ghost_raw;
	float distance;
	float dot_product_z;
	float wheel_heading[NUMBER_OF_WHEELS];
	VECTOR current_x;
	int wheel_moving_state = 0;
	VECTOR movement;
	int wheel_loop;
	float delta_angle;
	VECTOR *position;
	float final;
	VECTOR current_z;
	float direction;

	memset(wheel_heading, 0, sizeof(wheel_heading));
	ghost_raw = ghost_en->data;
	position = &ghost_raw->viewpoint.position;
	copy_matrix(&vp, &ghost_raw->viewpoint);
	next_position.x = ghost_raw->playback_viewpoint.position.x - position->x;
	next_position.y = ghost_raw->playback_viewpoint.position.y - position->y;
	next_position.z = ghost_raw->playback_viewpoint.position.z - position->z;
	next_position.w = ghost_raw->playback_viewpoint.position.w - position->w;
	vector_xyz_safe_normalise_function(&next_position, &next_position);
	current_x.x = vp.xv.x;
	current_x.y = vp.xv.y;
	current_x.z = vp.xv.z;
	current_x.w = vp.xv.w;
	current_z.x = vp.zv.x;
	current_z.y = vp.zv.y;
	current_z.z = vp.zv.z;
	current_z.w = vp.zv.w;
	dot_product_x = vector_xyz_dot_product_function(&current_x, &next_position);
	dot_product_z = vector_xyz_dot_product_function(&current_z, &next_position);
	movement.x = ghost_raw->playback_viewpoint.position.x - position->x;
	movement.y = ghost_raw->playback_viewpoint.position.y - position->y;
	movement.z = ghost_raw->playback_viewpoint.position.z - position->z;
	movement.w = ghost_raw->playback_viewpoint.position.w - position->w;
	distance = vector_xyz_magnitude(&movement) / (TWO_PI * WHEEL_RADIUS);
	direction = dot_product_z >= 0.0f ? 1.0f : -1.0f;
	delta_angle = direction * TWO_PI * distance;
	if (delta_angle > PI / 2.0)
		wheel_moving_state = 1;
	final = (float)atan(dot_product_x / dot_product_z);
	final = CLAMP(final, -0.8f, 0.8f);
	wheel_heading[0] = final;
	wheel_heading[1] = final;
	wheel_heading[2] = 0.0f;
	wheel_heading[3] = 0.0f;
	for (wheel_loop = 0; wheel_loop < NUMBER_OF_WHEELS; wheel_loop++)
	{
		animate_ghost_hubs(ghost_en, wheel_loop, wheel_heading[wheel_loop]);
		animate_ghost_wheels(ghost_en, wheel_moving_state, wheel_loop, delta_angle);
	}
}

/* FR2's animate_hubs */
// FUNCTION: 0x4e1ea0
void animate_ghost_hubs(ENTITY *en, int loop, float wheel_heading)
{
	int depth;
	GHOST_ENTITY *ghost_raw = en->data;

	for (depth = 0; depth < WHEEL_OBJECTS(ghost_raw, loop)->number_of_hubs; depth++)
		WHEEL_OBJECTS(ghost_raw, loop)->hubs[depth]->heading = wheel_heading;
}

/* FR2's animate_wheels */
// FUNCTION: 0x4e1ef0
void animate_ghost_wheels(ENTITY *en, int wheel_moving_state, int loop, float delta_angle)
{
	GHOST_ENTITY *ghost_raw = en->data;
	int depth;

	for (depth = 0; depth < WHEEL_OBJECTS(ghost_raw, loop)->number_of_wheels; depth++)
	{
		WHEEL_OBJECTS(ghost_raw, loop)->wheels[depth]->roll = 0.0f;
		WHEEL_OBJECTS(ghost_raw, loop)->wheels[depth]->pitch += delta_angle;
		while (WHEEL_OBJECTS(ghost_raw, loop)->wheels[depth]->pitch > (float)PI)
			WHEEL_OBJECTS(ghost_raw, loop)->wheels[depth]->pitch -= 2.0 * PI;
		while (WHEEL_OBJECTS(ghost_raw, loop)->wheels[depth]->pitch < -PI)
			WHEEL_OBJECTS(ghost_raw, loop)->wheels[depth]->pitch += 2.0 * PI;
		if (WHEEL_OBJECTS(ghost_raw, loop)->moving_wheels[depth])
			WHEEL_OBJECTS(ghost_raw, loop)->moving_wheels[depth]->visible = wheel_moving_state;
		if (WHEEL_OBJECTS(ghost_raw, loop)->static_wheels[depth])
			WHEEL_OBJECTS(ghost_raw, loop)->static_wheels[depth]->visible = ~wheel_moving_state;
	}
}

/* FR2's destroy_ghost_entities */
// FUNCTION: 0x4e2030
void destroy_session_car_ghosts(void)
{
	ENTITY *session_en = get_session_entity();
	ENTITY *car_en = fn_get_entity_first_child[session_en->type][LIST_TYPE_SESSION_CAR](session_en, LIST_TYPE_SESSION_CAR);

	while (car_en)
	{
		ENTITY *ghost_en = fn_get_entity_first_child[car_en->type][LIST_TYPE_GHOST](car_en, LIST_TYPE_GHOST);

		if (ghost_en)
			destroy_entity(ghost_en);
		car_en = fn_get_entity_child_succ[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR);
	}
}
