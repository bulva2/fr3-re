/* Entity system, mo_init.c (our name, after FR2's file layout): setting up the mountings of cameras, and freeing what
   the set-up allocated. initialise_mounting_entity is FR2's name, the others are ours. */

#include <string.h>

#include <ent_data.h>
#include <entity.h>
#include <gamepool.h>
#include <safemem.h>
#include <mounting.h>

#define MOUNTING_MEMORY_POOL 0x27

typedef struct
{
	float data_0;
	float data_4;
	VECTOR position;
} MOUNTING_DATA_C4;

extern VECTOR get_director_subject_position(ENTITY *subject);

void create_mounting_data(ENTITY *en, int sub_type);
void free_mounting_data(ENTITY *en);
void initialise_mounting_position(ENTITY *en);
void create_mounting_subject_binding(ENTITY *en);
void create_mounting_follow(ENTITY *en);
void create_mounting_transition(ENTITY *en);
void create_mounting_track_move(ENTITY *en);
void create_mounting_swing(ENTITY *en);
void create_mounting_blend(ENTITY *en);
void free_mounting_subject_binding(ENTITY *en);
void free_mounting_follow(ENTITY *en);
void free_mounting_transition(ENTITY *en);
void free_mounting_track_move(ENTITY *en);
void free_mounting_blend(ENTITY *en);
void free_mounting_swing(ENTITY *en);
void initialise_mounting_follow(ENTITY *en);
void initialise_mounting_transition(ENTITY *en);
void initialise_mounting_track_move(ENTITY *en);
void initialise_mounting_blend(ENTITY *en);
void initialise_mounting_swing(ENTITY *en);

// FUNCTION: 0x4d6450
void initialise_mounting_entity(ENTITY *en, int sub_type)
{
	MOUNTING_ENTITY *raw;

	set_entity_list_no_parent_on_insert_flag(0);
	raw = en->data;
	memset(&raw->scale, 0, 0x3c);
	memset(&raw->sub_type, 0, 0x70);
	insert_entity_into_parents_child_list(en, LIST_TYPE_MOUNTING, get_track_entity(), NULL);
	insert_entity_into_parents_child_list(en, LIST_TYPE_CAMERA_MOUNTING, raw->camera_mounting_link.parent, NULL);
	insert_entity_into_parents_child_list(en, LIST_TYPE_UPDATE, update_entity[ENTITY_SUB_TYPE_UPDATE_MOUNTING], NULL);
	((MOUNTING_ENTITY *)en->data)->free_move = NULL;
	((MOUNTING_ENTITY *)en->data)->scale = 1.0f;
	((MOUNTING_ENTITY *)en->data)->subject_scales = NULL;
	create_mounting_data(en, sub_type);
	set_entity_list_no_parent_on_insert_flag(1);
}

// FUNCTION: 0x4d6520
void initialise_mounting_shake(ENTITY *en)
{
	CAMERA_SHAKE *shake = ((MOUNTING_ENTITY *)en->data)->shake;

	shake->speed = 0.0f;
	shake->amplitude = 0.0f;
	shake->speed_scale = 0.0f;
	shake->time = 0.0f;
	shake->period = 0.0f;
	shake->target.x = 0.0f;
	shake->target.y = 0.0f;
	shake->target.z = 0.0f;
	shake->target.w = 0.0f;
	shake->offset.x = 0.0f;
	shake->offset.y = 0.0f;
	shake->offset.z = 0.0f;
	shake->offset.w = 0.0f;
	shake->enabled = 0;
}

// FUNCTION: 0x4d65d0
void create_mounting_data(ENTITY *en, int sub_type)
{
	ENTITY *camera = fn_get_entity_parent[en->type][LIST_TYPE_CAMERA_MOUNTING](en, LIST_TYPE_CAMERA_MOUNTING);
	int camera_type = ((CAMERA_ENTITY *)camera->data)->sub_type;

	((MOUNTING_ENTITY *)en->data)->subject_binding = NULL;
	((MOUNTING_ENTITY *)en->data)->follow = NULL;
	((MOUNTING_ENTITY *)en->data)->track_move = NULL;
	((MOUNTING_ENTITY *)en->data)->swing = NULL;
	switch (camera_type)
	{
		case 1:
		case 3:
		case 4:
		case 12:
			create_mounting_subject_binding(en);
			break;
		case 5:
			create_mounting_follow(en);
			break;
		case 7:
			create_mounting_transition(en);
			break;
		case 8:
			create_mounting_track_move(en);
			break;
		case 11:
			create_mounting_blend(en);
			break;
		case 13:
			create_mounting_swing(en);
			break;
	}
}

// FUNCTION: 0x4d6680
void create_mounting_subject_binding(ENTITY *en)
{
	MOUNTING_SUBJECT_BINDING *data = safe_malloc_aligned_memory(get_game_memory_pool(MOUNTING_MEMORY_POOL), sizeof(MOUNTING_SUBJECT_BINDING), 0);

	((MOUNTING_ENTITY *)en->data)->subject_binding = data;
	data->type = 0;
	data->bind_x = 0;
	data->bind_y = 0;
	data->bind_z = 0;
}

// FUNCTION: 0x4d66d0
void create_mounting_follow(ENTITY *en)
{
	float *data = safe_malloc_aligned_memory(get_game_memory_pool(MOUNTING_MEMORY_POOL), 7 * sizeof(float), 0);

	((MOUNTING_ENTITY *)en->data)->follow = data;
	data[3] = 0.0f;
	data[0] = 0.0f;
	data[1] = 0.0f;
	data[2] = 0.0f;
	data[5] = 0.0f;
}

// FUNCTION: 0x4d6720
void create_mounting_transition(ENTITY *en)
{
	float *data = safe_malloc_aligned_memory(get_game_memory_pool(MOUNTING_MEMORY_POOL), 1 * sizeof(float), 0);

	data[0] = 0.0f;
	((MOUNTING_ENTITY *)en->data)->transition = data;
}

// FUNCTION: 0x4d6750
void create_mounting_track_move(ENTITY *en)
{
	float *data = safe_malloc_aligned_memory(get_game_memory_pool(MOUNTING_MEMORY_POOL), 5 * sizeof(float), 0);

	data[2] = 0.0f;
	data[4] = 0.0f;
	data[3] = 0.0f;
	data[0] = 0.0f;
	data[1] = 0.0f;
	((MOUNTING_ENTITY *)en->data)->track_move = data;
}

// FUNCTION: 0x4d67a0
void create_mounting_swing(ENTITY *en)
{
	float *data = safe_malloc_aligned_memory(get_game_memory_pool(MOUNTING_MEMORY_POOL), 6 * sizeof(float), 0);

	data[2] = 0.0f;
	data[3] = 0.0f;
	data[4] = 0.0f;
	data[5] = 0.0f;
	data[1] = 0.0f;
	data[0] = 0.0f;
	((MOUNTING_ENTITY *)en->data)->swing = data;
}

// FUNCTION: 0x4d6800
void create_mounting_blend(ENTITY *en)
{
	float *data = safe_malloc_aligned_memory(get_game_memory_pool(MOUNTING_MEMORY_POOL), 5 * sizeof(float), 0);

	data[1] = 0.0f;
	data[2] = 0.0f;
	data[3] = 0.0f;
	data[4] = 0.0f;
	data[0] = 1.0f;
	((MOUNTING_ENTITY *)en->data)->blend = data;
}

// FUNCTION: 0x4d6850
void deinitialise_mounting_entity(ENTITY *en)
{
	void *memory;

	free_mounting_data(en);
	memory = ((MOUNTING_ENTITY *)en->data)->free_move;
	if (memory)
	{
		safe_free(get_game_memory_pool(MOUNTING_MEMORY_POOL), memory);
		((MOUNTING_ENTITY *)en->data)->free_move = NULL;
	}
	memory = ((MOUNTING_ENTITY *)en->data)->shake;
	if (memory)
	{
		safe_free(get_game_memory_pool(MOUNTING_MEMORY_POOL), memory);
		((MOUNTING_ENTITY *)en->data)->shake = NULL;
	}
	memory = ((MOUNTING_ENTITY *)en->data)->subject_scales;
	if (memory)
	{
		safe_free(get_game_memory_pool(MOUNTING_MEMORY_POOL), memory);
		((MOUNTING_ENTITY *)en->data)->subject_scales = NULL;
	}
}

// FUNCTION: 0x4d68e0
void free_mounting_data(ENTITY *en)
{
	free_mounting_subject_binding(en);
	free_mounting_follow(en);
	free_mounting_transition(en);
	free_mounting_track_move(en);
	free_mounting_blend(en);
	free_mounting_swing(en);
}

// FUNCTION: 0x4d6910
void free_mounting_subject_binding(ENTITY *en)
{
	if (((MOUNTING_ENTITY *)en->data)->subject_binding)
		safe_free(get_game_memory_pool(MOUNTING_MEMORY_POOL), ((MOUNTING_ENTITY *)en->data)->subject_binding);
}

// FUNCTION: 0x4d6940
void free_mounting_follow(ENTITY *en)
{
	if (((MOUNTING_ENTITY *)en->data)->follow)
		safe_free(get_game_memory_pool(MOUNTING_MEMORY_POOL), ((MOUNTING_ENTITY *)en->data)->follow);
}

// FUNCTION: 0x4d6970
void free_mounting_transition(ENTITY *en)
{
	if (((MOUNTING_ENTITY *)en->data)->transition)
		safe_free(get_game_memory_pool(MOUNTING_MEMORY_POOL), ((MOUNTING_ENTITY *)en->data)->transition);
}

// FUNCTION: 0x4d69a0
void free_mounting_track_move(ENTITY *en)
{
	if (((MOUNTING_ENTITY *)en->data)->track_move)
		safe_free(get_game_memory_pool(MOUNTING_MEMORY_POOL), ((MOUNTING_ENTITY *)en->data)->track_move);
}

// FUNCTION: 0x4d69d0
void free_mounting_blend(ENTITY *en)
{
	if (((MOUNTING_ENTITY *)en->data)->blend)
		safe_free(get_game_memory_pool(MOUNTING_MEMORY_POOL), ((MOUNTING_ENTITY *)en->data)->blend);
}

// FUNCTION: 0x4d6a00
void free_mounting_swing(ENTITY *en)
{
	if (((MOUNTING_ENTITY *)en->data)->swing)
		safe_free(get_game_memory_pool(MOUNTING_MEMORY_POOL), ((MOUNTING_ENTITY *)en->data)->swing);
}

// FUNCTION: 0x4d6a30
void reinitialise_mounting_entity(ENTITY *en)
{
	ENTITY *camera = fn_get_entity_parent[en->type][LIST_TYPE_CAMERA_MOUNTING](en, LIST_TYPE_CAMERA_MOUNTING);
	ENTITY *director = fn_get_entity_parent[camera->type][LIST_TYPE_DIRECTOR_CAMERA](camera, LIST_TYPE_DIRECTOR_CAMERA);
	ENTITY *subject = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director,
		LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
	float scale;

	if (subject)
	{
		VECTOR position;
		VECTOR offset;

		scale = get_mounting_subject_scale(en, subject);
		offset = get_mounting_offset(en);
		position = get_director_subject_position(subject);
		position.x += offset.x;
		position.y += offset.y;
		position.z += offset.z;
		position.w += offset.w;
		((MOUNTING_ENTITY *)en->data)->viewpoint.position = position;
	}
	else
		scale = 1.0f;
	((MOUNTING_ENTITY *)en->data)->scale = scale;
	initialise_mounting_position(en);
}

// FUNCTION: 0x4d6b50
void initialise_mounting_position(ENTITY *en)
{
	ENTITY *camera = fn_get_entity_parent[en->type][LIST_TYPE_CAMERA_MOUNTING](en, LIST_TYPE_CAMERA_MOUNTING);

	switch (((CAMERA_ENTITY *)camera->data)->sub_type)
	{
		case 5:
			initialise_mounting_follow(en);
			break;
		case 7:
			initialise_mounting_transition(en);
			break;
		case 8:
			initialise_mounting_track_move(en);
			break;
		case 11:
			initialise_mounting_blend(en);
			break;
		case 13:
			initialise_mounting_swing(en);
			break;
	}
}

// FUNCTION: 0x4d6bc0
void initialise_mounting_follow(ENTITY *en)
{
	ENTITY *camera = fn_get_entity_parent[en->type][LIST_TYPE_CAMERA_MOUNTING](en, LIST_TYPE_CAMERA_MOUNTING);
	ENTITY *director = fn_get_entity_parent[camera->type][LIST_TYPE_DIRECTOR_CAMERA](camera, LIST_TYPE_DIRECTOR_CAMERA);
	VECTOR position;
	VECTOR offset = get_mounting_offset(en);
	VECTOR target;
	float *data;

	position = get_director_subject_position(fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director,
		LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT));
	position.x += offset.x;
	position.y += offset.y;
	position.z += offset.z;
	position.w += offset.w;
	target = get_mounting_locked_position(en);
	((MOUNTING_ENTITY *)en->data)->viewpoint.position = position;
	data = ((MOUNTING_ENTITY *)en->data)->follow;
	data[3] = position.y - target.y;
	data[0] = 0.0f;
}

// FUNCTION: 0x4d6cb0
void initialise_mounting_transition(ENTITY *en)
{
}

// FUNCTION: 0x4d6cc0
void initialise_mounting_track_move(ENTITY *en)
{
	float *data = ((MOUNTING_ENTITY *)en->data)->track_move;
	ENTITY *camera = fn_get_entity_parent[en->type][LIST_TYPE_CAMERA_MOUNTING](en, LIST_TYPE_CAMERA_MOUNTING);
	ENTITY *director = fn_get_entity_parent[camera->type][LIST_TYPE_DIRECTOR_CAMERA](camera, LIST_TYPE_DIRECTOR_CAMERA);
	ENTITY *subject = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director,
		LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
	float interpolant = ((CAR_ENTITY *)subject->data)->interpolant;

	data[0] = interpolant;
	data[1] = 0.0f;
	((MOUNTING_ENTITY *)en->data)->total_interpolant = interpolant;
}

// FUNCTION: 0x4d6d60
void initialise_mounting_swing(ENTITY *en)
{
	ENTITY *camera = fn_get_entity_parent[en->type][LIST_TYPE_CAMERA_MOUNTING](en, LIST_TYPE_CAMERA_MOUNTING);
	ENTITY *director = fn_get_entity_parent[camera->type][LIST_TYPE_DIRECTOR_CAMERA](camera, LIST_TYPE_DIRECTOR_CAMERA);
	MOUNTING_DATA_C4 *data = (MOUNTING_DATA_C4 *)((MOUNTING_ENTITY *)en->data)->swing;
	VECTOR offset;

	data->position = get_director_subject_position(fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director,
		LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT));
	offset = get_mounting_offset(en);
	data->position.x += offset.x;
	data->position.y += offset.y;
	data->position.z += offset.z;
	data->position.w += offset.w;
}

// FUNCTION: 0x4d6e30
void initialise_mounting_blend(ENTITY *en)
{
	float *data = ((MOUNTING_ENTITY *)en->data)->blend;

	data[1] = 0.0f;
	data[2] = 0.0f;
	data[3] = 0.0f;
	data[4] = 0.0f;
	data[0] = 1.0f;
}
