/* Entity system, dt_init.c (our name, after FR2's file layout): setting up a director, and its active camera. Function
   names are ours. */

#include <stddef.h>
#include <string.h>
#include <entity.h>
#include <ent_data.h>
#include <gameflow.h>
#include <director.h>
#include <gamepool.h>
#include <safemem.h>
#include <soundgrp.h>
#include <camera.h>
#include <trackdb.h>

#define CAMERA_POSITION_STEP 0.0025f
#define MAX_POSITION_SUB_OBJECTS 128

extern void load_director_viewports(ENTITY *director, char *filename);
extern void load_director_cameras(ENTITY *director, char *filename);
extern void create_director_object_cameras(ENTITY *director, int object, int a, int b);
extern ENTITY *get_director_default_subject(ENTITY *director);
extern int get_misc_3d_database_id(void);
extern int get_object_3d_id_from_name(int object, char *name);
extern int get_3d_scene_cameras_covering_point(int object, int a, VECTOR *position, int *sub_objects, int max_sub_objects);
extern int calc_current_vertex(float interpolant, int a);
extern void get_position_on_centre_line_from_param(float interpolant, int index, VECTOR *position);
extern int get_camera_covers_sub_objects(ENTITY *camera, int *sub_objects, int number_of_sub_objects);

void create_director_sound_listener(ENTITY *director);
void initialise_director_data(ENTITY *director);
void create_director_cameras(ENTITY *director, int type);
void initialise_director_cameras(ENTITY *director);
void initialise_track_camera_coverage(ENTITY *director);
void set_track_camera_coverage_at_interpolant(ENTITY *director, float interpolant, int *sub_objects, int number_of_sub_objects);
void initialise_director_camera_order(ENTITY *director);
void create_director_relay_timer(ENTITY *director);
void create_director_timer(ENTITY *director);
void destroy_director_relay_timer(ENTITY *director);
void destroy_director_timer(ENTITY *director);

// FUNCTION: 0x4e3d50
void initialise_director_entity(ENTITY *director, int player_index, int type)
{
	set_entity_list_no_parent_on_insert_flag(0);
	memset(((DIRECTOR_ENTITY *)director->data)->data_40, 0, 4);
	insert_entity_into_parents_child_list(director, LIST_TYPE_DIRECTOR, get_session_entity(), 0);
	insert_entity_into_parents_child_list(director, LIST_TYPE_UPDATE, update_entity[ENTITY_SUB_TYPE_UPDATE_DIRECTOR], 0);
	set_entity_list_no_parent_on_insert_flag(1);
	((DIRECTOR_ENTITY *)director->data)->player_index = player_index;
	((DIRECTOR_ENTITY *)director->data)->data_110 = 0;
	((DIRECTOR_ENTITY *)director->data)->depth_of_field = 0;
	((DIRECTOR_ENTITY *)director->data)->heat_haze = 0;
	((DIRECTOR_ENTITY *)director->data)->motion_blur = 1;
	set_director_function(director, NULL);
	((DIRECTOR_ENTITY *)director->data)->tv_choose_camera = 0;
	((DIRECTOR_ENTITY *)director->data)->tv_choose_subject = 0;
	((DIRECTOR_ENTITY *)director->data)->subject_time = 1.0f;
	((DIRECTOR_ENTITY *)director->data)->subject_time = 0.0f;
	((DIRECTOR_ENTITY *)director->data)->slow_motion_active = 0;
	((DIRECTOR_ENTITY *)director->data)->slow_motion_time = 0.0f;
	((DIRECTOR_ENTITY *)director->data)->slow_motion_time_length = 0.0f;
	if (type == 1)
		load_director_viewports(director, "cameras\\ca_vport");
	activate_director(director);
	create_director_sound_listener(director);
	initialise_director_data(director);
	create_director_cameras(director, type);
	initialise_director_cameras(director);
	create_director_relay_timer(director);
	update_director_shake(director, 1.0f);
}

// FUNCTION: 0x4e3ea0
void create_director_sound_listener(ENTITY *director)
{
	((DIRECTOR_ENTITY *)director->data)->listener = create_sound_listener(get_game_memory_pool(0x22));
	((DIRECTOR_ENTITY *)director->data)->reverb_active = 0;
}

// FUNCTION: 0x4e3ed0
void initialise_director_data(ENTITY *director)
{
	((DIRECTOR_ENTITY *)director->data)->data_10c = 0;
	((DIRECTOR_ENTITY *)director->data)->camera_sequence_length = 1;
	((DIRECTOR_ENTITY *)director->data)->camera_sequence_id = 7;
	((DIRECTOR_ENTITY *)director->data)->camera_sequence_index = 0;
}

// FUNCTION: 0x4e3f00
void create_director_cameras(ENTITY *director, int type)
{
	ENTITY *camera;

	if (type == 1)
	{
		load_director_cameras(director, "cameras\\cameras");
		create_director_object_cameras(director, get_track_objects_id(), 2, 15);
		create_director_object_cameras(director, get_object_3d_id_from_name(get_misc_3d_database_id(), "GENERIC_CAR"), 1, 14);
	}
	camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA](director, LIST_TYPE_DIRECTOR_CAMERA);
	set_active_camera_for_director(director, camera, 0, 0);
}

// FUNCTION: 0x4e3f90
void initialise_director_cameras(ENTITY *director)
{
	ENTITY *camera;
	int count;

	((DIRECTOR_ENTITY *)director->data)->tv_camera_chosen = 0;
	((DIRECTOR_ENTITY *)director->data)->motion_blur_value = 0.0f;
	((DIRECTOR_ENTITY *)director->data)->look_ahead_distance = 5.0f;
	((DIRECTOR_ENTITY *)director->data)->camera_stiffness = 100.0f;
	((DIRECTOR_ENTITY *)director->data)->camera_damping = 3.6f;
	initialise_track_camera_coverage(director);
	initialise_director_camera_order(director);
	count = 0;
	camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA](director, LIST_TYPE_DIRECTOR_CAMERA);
	while (camera)
	{
		int group = ((CAMERA_ENTITY *)camera->data)->group;

		if (group == 14)
			count++;
		camera = fn_get_entity_child_succ[camera->type][LIST_TYPE_DIRECTOR_CAMERA](camera, LIST_TYPE_DIRECTOR_CAMERA);
	}
	((DIRECTOR_ENTITY *)director->data)->number_of_tug_of_war_cameras = count;
}

/* Walks the track and gives every track camera the stretch where its sub-object is close. */
// FUNCTION: 0x4e4040
void initialise_track_camera_coverage(ENTITY *director)
{
	int object = get_track_objects_id();
	float interpolant = 0.0f;
	VECTOR position;
	int sub_objects[MAX_POSITION_SUB_OBJECTS];
	float next;

	while (1)
	{
		int index = calc_current_vertex(interpolant, 0);

		get_position_on_centre_line_from_param(interpolant, index, &position);
		set_track_camera_coverage_at_interpolant(director, interpolant, sub_objects,
			get_3d_scene_cameras_covering_point(object, -1, &position, sub_objects, MAX_POSITION_SUB_OBJECTS));
		next = interpolant + CAMERA_POSITION_STEP;
		if (interpolant == 1.0f)
			break;
		interpolant = next < 1.0f ? next : 1.0f;
	}
}

// FUNCTION: 0x4e40e0
void set_track_camera_coverage_at_interpolant(ENTITY *director, float interpolant, int *sub_objects, int number_of_sub_objects)
{
	ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA](director, LIST_TYPE_DIRECTOR_CAMERA);

	while (camera)
	{
		int group = ((CAMERA_ENTITY *)camera->data)->group;

		if (group == 15)
		{
			struct CAMERA_DATA_STRUCT *sub_object = ((CAMERA_ENTITY *)camera->data)->camera_data;

			if (sub_object)
			{
				if (get_camera_covers_sub_objects(camera, sub_objects, number_of_sub_objects) == 1)
					set_camera_coverage_start(camera, interpolant);
				else
					set_camera_coverage_stop(camera, interpolant);
			}
		}
		camera = fn_get_entity_child_succ[camera->type][LIST_TYPE_DIRECTOR_CAMERA](camera, LIST_TYPE_DIRECTOR_CAMERA);
	}
}

// FUNCTION: 0x4e4180
void initialise_director_camera_order(ENTITY *director)
{
	((DIRECTOR_ENTITY *)director->data)->behaviour_interest[0] = 0;
	((DIRECTOR_ENTITY *)director->data)->behaviour_interest[6] = 1;
	((DIRECTOR_ENTITY *)director->data)->behaviour_interest[9] = 2;
	((DIRECTOR_ENTITY *)director->data)->behaviour_interest[13] = 3;
	((DIRECTOR_ENTITY *)director->data)->behaviour_interest[11] = 4;
	((DIRECTOR_ENTITY *)director->data)->behaviour_interest[3] = 5;
	((DIRECTOR_ENTITY *)director->data)->behaviour_interest[10] = 6;
	((DIRECTOR_ENTITY *)director->data)->behaviour_interest[7] = 7;
	((DIRECTOR_ENTITY *)director->data)->behaviour_interest[14] = 8;
	((DIRECTOR_ENTITY *)director->data)->behaviour_interest[8] = 9;
	((DIRECTOR_ENTITY *)director->data)->behaviour_interest[12] = 10;
	((DIRECTOR_ENTITY *)director->data)->behaviour_interest[4] = 11;
	((DIRECTOR_ENTITY *)director->data)->behaviour_interest[2] = 12;
	((DIRECTOR_ENTITY *)director->data)->behaviour_interest[1] = 13;
	((DIRECTOR_ENTITY *)director->data)->behaviour_interest[5] = 14;
}

// FUNCTION: 0x4e4250
void create_director_relay_timer(ENTITY *director)
{
	if (get_gameflow_gameplay_type() == 3)
		create_director_timer(director);
}

// FUNCTION: 0x4e4270
void create_director_timer(ENTITY *director)
{
	DIRECTOR_TIMER *timer = safe_malloc_aligned_memory(get_game_memory_pool(0x22), sizeof(DIRECTOR_TIMER), 0);

	timer->active = 1;
	timer->time_length = 3.0f;
	timer->time = 0.0f;
	((DIRECTOR_ENTITY *)director->data)->player_out_timer = timer;
}

// FUNCTION: 0x4e42b0
void deinitialise_director_entity(ENTITY *director)
{
	destroy_director_relay_timer(director);
}

// FUNCTION: 0x4e42c0
void destroy_director_relay_timer(ENTITY *director)
{
	if (get_gameflow_gameplay_type() == 3)
		destroy_director_timer(director);
}

// FUNCTION: 0x4e42e0
void destroy_director_timer(ENTITY *director)
{
	safe_free(get_game_memory_pool(0x22), ((DIRECTOR_ENTITY *)director->data)->player_out_timer);
	((DIRECTOR_ENTITY *)director->data)->player_out_timer = NULL;
}

// FUNCTION: 0x4e4310
void initialise_director_active_camera(ENTITY *director, ENTITY *camera, int data)
{
	ENTITY *active;
	int group;

	unlink_entity_children(director, LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	activate_director_secondary_camera(director, camera);
	insert_entity_into_parents_child_list(camera, LIST_TYPE_DIRECTOR_CAMERA_ACTIVE, director, 0);
	active = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
		LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	while (active)
	{
		reinitialise_camera_entity(active, data);
		active = fn_get_entity_child_succ[active->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](active,
			LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	}
	((DIRECTOR_ENTITY *)director->data)->motion_blur_value = 1.0f;
	group = ((CAMERA_ENTITY *)camera->data)->group;
	if (group == 6)
	{
		ENTITY *session = fn_get_entity_parent[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);

		set_active_director(session, ((DIRECTOR_ENTITY *)director->data)->player_index, 0);
	}
}

// FUNCTION: 0x4e43f0
void initialise_director_subject(ENTITY *director)
{
	int active = ((DIRECTOR_ENTITY *)director->data)->active;

	if (active == 1)
	{
		ENTITY *subject = get_director_player_car(director);

		if (!subject)
			subject = get_director_default_subject(director);
		if (subject)
			set_director_subject(director, subject);
	}
	else
		unlink_entity_children(director, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
}
