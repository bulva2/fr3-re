/* \fr3\source\entity\mobile\camera\ca_init.c (FR2's path): setting up cameras, putting them back when their subject changes, and
   freeing what the set-up allocated. initialise_camera_entity is FR2's name, the others are ours. Original range 0x4d2cf0-0x4d3777. */

#include <string.h>

#include <camera.h>
#include <ent_data.h>
#include <entity.h>
#include <gamepool.h>
#include <safemem.h>

#define CAMERA_MEMORY_POOL 0x20

extern void set_driver_profile_default_camera(int player_index, int camera_group);
extern void set_camera_viewport(ENTITY *camera, CAMERA_VIEWPORT *viewport);
extern VECTOR get_camera_focus_position(ENTITY *camera);
extern void initialise_camera_blend(ENTITY *camera);
extern void reinitialise_mounting_entity(ENTITY *en);

void initialise_camera_times(ENTITY *en);
void initialise_camera_coverage(ENTITY *en);
void initialise_camera_viewport(ENTITY *en);
void initialise_camera_effect(ENTITY *en);
void create_camera_data(ENTITY *en);
void create_camera_transition(ENTITY *en);
void create_camera_focus_timer(ENTITY *en);
void create_camera_blend(ENTITY *en);
void create_camera_xyz_control(ENTITY *en);
void free_camera_data(ENTITY *en);
void free_camera_transition(ENTITY *en);
void free_camera_focus_timer(ENTITY *en);
void free_camera_blend(ENTITY *en);
void free_camera_xyz_control(ENTITY *en);
void initialise_camera_velocity(ENTITY *en);
void initialise_camera_blend_data(ENTITY *en);
void initialise_camera_xyz_control(ENTITY *en);
void initialise_camera_transition(ENTITY *en);
void initialise_camera_focus_timer(ENTITY *en);
void store_camera_group(ENTITY *en);
void reinitialise_camera_effect(ENTITY *en);

// FUNCTION: 0x4d2cf0
void initialise_camera_entity(ENTITY *en, int sub_type)
{
	CAMERA_ENTITY *raw;

	set_entity_list_no_parent_on_insert_flag(0);
	raw = en->data;
	memset(&raw->level, 0, 0xcc);
	memset(&raw->sub_type, 0, 0x70);
	insert_entity_into_parents_child_list(en, LIST_TYPE_DIRECTOR_CAMERA, raw->director_camera_link.parent, NULL);
	insert_entity_into_parents_child_list(en, LIST_TYPE_UPDATE, update_entity[ENTITY_SUB_TYPE_UPDATE_CAMERA], NULL);
	set_entity_list_no_parent_on_insert_flag(1);
	((CAMERA_ENTITY *)en->data)->sub_type = sub_type;
	((CAMERA_ENTITY *)en->data)->group = 0;
	((CAMERA_ENTITY *)en->data)->secondary_group = 0;
	((CAMERA_ENTITY *)en->data)->free_look = NULL;
	((CAMERA_ENTITY *)en->data)->camera_data = NULL;
	((CAMERA_ENTITY *)en->data)->field_of_view = 0.0f;
	((CAMERA_ENTITY *)en->data)->subject_visible = 1;
	((CAMERA_ENTITY *)en->data)->initialise_base_attributes = 1;
	((CAMERA_ENTITY *)en->data)->initialise_specific_attributes = 1;
	((CAMERA_ENTITY *)en->data)->data_c8 = 0;
	((CAMERA_ENTITY *)en->data)->data_bc = 2;
	initialise_camera_times(en);
	initialise_camera_coverage(en);
	initialise_camera_viewport(en);
	create_camera_data(en);
	initialise_camera_effect(en);
}

// FUNCTION: 0x4d2e10
void initialise_camera_times(ENTITY *en)
{
	((CAMERA_ENTITY *)en->data)->current_time = 0.0f;
	((CAMERA_ENTITY *)en->data)->time_length = 0.0f;
}

// FUNCTION: 0x4d2e30
void initialise_camera_coverage(ENTITY *en)
{
	((CAMERA_ENTITY *)en->data)->coverage_start_set = 0;
	((CAMERA_ENTITY *)en->data)->coverage_stop_set = 0;
	((CAMERA_ENTITY *)en->data)->coverage_start_moved = 0;
	((CAMERA_ENTITY *)en->data)->coverage_start = 0.0f;
	((CAMERA_ENTITY *)en->data)->coverage_stop = 0.0f;
}

// FUNCTION: 0x4d2e70
void initialise_camera_viewport(ENTITY *en)
{
	CAMERA_VIEWPORT viewport;

	viewport.x1 = 0.0f;
	viewport.y1 = 0.0f;
	viewport.x2 = 1.0f;
	viewport.y2 = 1.0f;
	viewport.width = 0.0f;
	viewport.height = 0.0f;
	set_camera_viewport(en, &viewport);
}

// FUNCTION: 0x4d2ea0
void initialise_camera_shake(ENTITY *en)
{
	CAMERA_SHAKE *shake = ((CAMERA_ENTITY *)en->data)->shake;

	shake->time = 0.0f;
	shake->speed = 1.0f;
	shake->target.x = 0.0f;
	shake->target.y = 0.0f;
	shake->target.z = 0.0f;
	shake->target.w = 0.0f;
	shake->offset.x = 0.0f;
	shake->offset.y = 0.0f;
	shake->offset.z = 0.0f;
	shake->offset.w = 0.0f;
}

// FUNCTION: 0x4d2ef0
void set_camera_coverage_start(ENTITY *en, float interpolant)
{
	int start_set = ((CAMERA_ENTITY *)en->data)->coverage_start_set;
	int stop_set = ((CAMERA_ENTITY *)en->data)->coverage_stop_set;

	if (!start_set)
	{
		((CAMERA_ENTITY *)en->data)->coverage_start_set = 1;
		((CAMERA_ENTITY *)en->data)->coverage_start = interpolant;
	}
	else if (stop_set == 1)
	{
		int start_moved = ((CAMERA_ENTITY *)en->data)->coverage_start_moved;

		if (!start_moved)
		{
			((CAMERA_ENTITY *)en->data)->coverage_start_moved = 1;
			((CAMERA_ENTITY *)en->data)->coverage_start = interpolant;
		}
	}
}

// FUNCTION: 0x4d2f70
void set_camera_coverage_stop(ENTITY *en, float interpolant)
{
	int start_set = ((CAMERA_ENTITY *)en->data)->coverage_start_set;
	int stop_set = ((CAMERA_ENTITY *)en->data)->coverage_stop_set;

	if (start_set == 1 && !stop_set)
	{
		((CAMERA_ENTITY *)en->data)->coverage_stop_set = 1;
		((CAMERA_ENTITY *)en->data)->coverage_stop = interpolant;
	}
}

// FUNCTION: 0x4d2fd0
void initialise_camera_effect(ENTITY *en)
{
	CAMERA_ENTITY *raw = en->data;

	memset(raw->name, 0, sizeof(raw->name));
	raw->data_15c = 0.05f;
	raw->data_160 = 0.625f;
	raw->data_154 = 1.8f;
	raw->data_158 = 0.0f;
	raw->data_168.r = 0x14;
	raw->data_168.g = 0x46;
	raw->data_168.b = 0xff;
	raw->data_168.a = 0xc8;
	raw->data_16c.r = 0xa;
	raw->data_16c.g = 0x32;
	raw->data_16c.b = 0xff;
	raw->data_16c.a = 0;
	raw->data_170 = 0;
	raw->data_164 = raw->data_16c;
}

// FUNCTION: 0x4d3060
void deinitialise_camera_entity(ENTITY *en)
{
	void *memory;

	free_camera_data(en);
	memory = ((CAMERA_ENTITY *)en->data)->free_look;
	if (memory)
	{
		safe_free(get_game_memory_pool(CAMERA_MEMORY_POOL), memory);
		((CAMERA_ENTITY *)en->data)->free_look = NULL;
	}
	memory = ((CAMERA_ENTITY *)en->data)->shake;
	if (memory)
	{
		safe_free(get_game_memory_pool(CAMERA_MEMORY_POOL), memory);
		((CAMERA_ENTITY *)en->data)->shake = NULL;
	}
}

// FUNCTION: 0x4d3110
void create_camera_data(ENTITY *en)
{
	((CAMERA_ENTITY *)en->data)->focus_timer = NULL;
	switch (((CAMERA_ENTITY *)en->data)->sub_type)
	{
		case 2:
		case 14:
			create_camera_xyz_control(en);
			break;
		case 7:
			create_camera_transition(en);
			break;
		case 8:
			create_camera_focus_timer(en);
			break;
		case 11:
			create_camera_blend(en);
			break;
	}
}

// FUNCTION: 0x4d3150
void create_camera_transition(ENTITY *en)
{
	float *data = safe_malloc_aligned_memory(get_game_memory_pool(CAMERA_MEMORY_POOL), 1 * sizeof(float), 0);

	data[0] = 0.0f;
	((CAMERA_ENTITY *)en->data)->transition = data;
}

// FUNCTION: 0x4d3180
void create_camera_focus_timer(ENTITY *en)
{
	float *data = safe_malloc_aligned_memory(get_game_memory_pool(CAMERA_MEMORY_POOL), 4 * sizeof(float), 0);

	data[0] = 0.0f;
	data[1] = 0.0f;
	data[2] = 0.0f;
	data[3] = 0.0f;
	((CAMERA_ENTITY *)en->data)->focus_timer = (void *)data;
}

// FUNCTION: 0x4d31d0
void create_camera_blend(ENTITY *en)
{
	float *data = safe_malloc_aligned_memory(get_game_memory_pool(CAMERA_MEMORY_POOL), 5 * sizeof(float), 0);

	data[1] = 0.0f;
	data[2] = 0.0f;
	data[3] = 0.0f;
	data[4] = 0.0f;
	data[0] = 1.0f;
	((CAMERA_ENTITY *)en->data)->blend = data;
}

// FUNCTION: 0x4d3220
void create_camera_xyz_control(ENTITY *en)
{
	float *data = safe_malloc_aligned_memory(get_game_memory_pool(CAMERA_MEMORY_POOL), 1 * sizeof(float), 0);

	((CAMERA_ENTITY *)en->data)->xyz_control = data;
	data[0] = 0.0f;
}

// FUNCTION: 0x4d3290
void free_camera_data(ENTITY *en)
{
	switch (((CAMERA_ENTITY *)en->data)->sub_type)
	{
		case 2:
		case 14:
			free_camera_xyz_control(en);
			break;
		case 7:
			free_camera_transition(en);
			break;
		case 8:
			free_camera_focus_timer(en);
			break;
		case 11:
			free_camera_blend(en);
			break;
	}
}

// FUNCTION: 0x4d32d0
void free_camera_transition(ENTITY *en)
{
	safe_free(get_game_memory_pool(CAMERA_MEMORY_POOL), ((CAMERA_ENTITY *)en->data)->transition);
	((CAMERA_ENTITY *)en->data)->transition = NULL;
}

// FUNCTION: 0x4d3300
void free_camera_focus_timer(ENTITY *en)
{
	safe_free(get_game_memory_pool(CAMERA_MEMORY_POOL), ((CAMERA_ENTITY *)en->data)->focus_timer);
	((CAMERA_ENTITY *)en->data)->focus_timer = NULL;
}

// FUNCTION: 0x4d3330
void free_camera_blend(ENTITY *en)
{
	safe_free(get_game_memory_pool(CAMERA_MEMORY_POOL), ((CAMERA_ENTITY *)en->data)->blend);
	((CAMERA_ENTITY *)en->data)->blend = NULL;
}

// FUNCTION: 0x4d3360
void free_camera_xyz_control(ENTITY *en)
{
	safe_free(get_game_memory_pool(CAMERA_MEMORY_POOL), ((CAMERA_ENTITY *)en->data)->xyz_control);
	((CAMERA_ENTITY *)en->data)->xyz_control = NULL;
}

// FUNCTION: 0x4d3390
void reinitialise_camera_entity(ENTITY *en, int store_group)
{
	((CAMERA_ENTITY *)en->data)->current_time = 0.0f;
	reinitialise_mounting_entity(fn_get_entity_first_child[en->type][LIST_TYPE_CAMERA_MOUNTING](en, LIST_TYPE_CAMERA_MOUNTING));
	initialise_camera_position(en);
	if (store_group == 1)
		store_camera_group(en);
	initialise_camera_data(en);
	((CAMERA_ENTITY *)en->data)->data_c8 = 0;
	reinitialise_camera_effect(en);
}

// FUNCTION: 0x4d3400
void initialise_camera_position(ENTITY *en)
{
	ENTITY *mounting;
	CAMERA_SHAKE *shake;

	initialise_camera_velocity(en);
	mounting = fn_get_entity_first_child[en->type][LIST_TYPE_CAMERA_MOUNTING](en, LIST_TYPE_CAMERA_MOUNTING);
	{
		VECTOR position = ((MOUNTING_ENTITY *)mounting->data)->viewpoint.position;

		((CAMERA_ENTITY *)en->data)->viewpoint.position = position;
	}
	((CAMERA_ENTITY *)en->data)->focus = get_camera_focus_position(en);
	shake = ((CAMERA_ENTITY *)en->data)->shake;
	if (shake)
		initialise_camera_shake(en);
}

// FUNCTION: 0x4d3490
void initialise_camera_velocity(ENTITY *en)
{
	VECTOR *velocity = &((CAMERA_ENTITY *)en->data)->velocity;
	int sub_type = ((CAMERA_ENTITY *)en->data)->sub_type;

	if (sub_type == 2 || sub_type == 14)
	{
		ENTITY *director = fn_get_entity_parent[en->type][LIST_TYPE_DIRECTOR_CAMERA](en, LIST_TYPE_DIRECTOR_CAMERA);
		ENTITY *subject = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director,
			LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);

		*velocity = ((CAR_ENTITY *)subject->data)->velocity;
	}
	else
	{
		velocity->x = 0.0f;
		velocity->y = 0.0f;
		velocity->z = 0.0f;
		velocity->w = 0.0f;
	}
}

// FUNCTION: 0x4d3550
void initialise_camera_data(ENTITY *en)
{
	switch (((CAMERA_ENTITY *)en->data)->sub_type)
	{
		case 2:
		case 14:
			initialise_camera_xyz_control(en);
			break;
		case 7:
			initialise_camera_transition(en);
			break;
		case 8:
			initialise_camera_focus_timer(en);
			break;
		case 11:
			initialise_camera_blend_data(en);
			break;
	}
}

// FUNCTION: 0x4d3590
void initialise_camera_blend_data(ENTITY *en)
{
	float *data = ((CAMERA_ENTITY *)en->data)->blend;

	data[1] = 0.0f;
	data[2] = 0.0f;
	data[3] = 0.0f;
	data[4] = 0.0f;
	data[0] = 1.0f;
	initialise_camera_blend(en);
}

// FUNCTION: 0x4d35d0
void initialise_camera_xyz_control(ENTITY *en)
{
	int camera_group = ((CAMERA_ENTITY *)en->data)->group;

	if (camera_group == 15)
	{
		ENTITY *director = fn_get_entity_parent[en->type][LIST_TYPE_DIRECTOR_CAMERA](en, LIST_TYPE_DIRECTOR_CAMERA);
		ENTITY *subject = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director,
			LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);

		if (subject)
		{
			VECTOR velocity = ((CAR_ENTITY *)subject->data)->velocity;

			((CAMERA_ENTITY *)en->data)->velocity = velocity;
			((CAMERA_ENTITY *)en->data)->focus = get_camera_focus_position(en);
		}
	}
}

// FUNCTION: 0x4d3680
void initialise_camera_transition(ENTITY *en)
{
}

// FUNCTION: 0x4d3690
void initialise_camera_focus_timer(ENTITY *en)
{
	int *data = ((CAMERA_ENTITY *)en->data)->focus_timer;

	data[2] = 0;
	data[0] = 3;
}

// FUNCTION: 0x4d36b0
void store_camera_group(ENTITY *en)
{
	ENTITY *director = fn_get_entity_parent[en->type][LIST_TYPE_DIRECTOR_CAMERA](en, LIST_TYPE_DIRECTOR_CAMERA);
	int camera_group = ((CAMERA_ENTITY *)en->data)->group;
	int player_index = ((DIRECTOR_ENTITY *)director->data)->player_index;

	if (camera_group == 2)
		set_driver_profile_default_camera(player_index, 2);
	else if (camera_group == 3)
		set_driver_profile_default_camera(player_index, 3);
	else if (camera_group == 1)
		set_driver_profile_default_camera(player_index, 1);
}

// FUNCTION: 0x4d3710
void reinitialise_camera_effect(ENTITY *en)
{
	unsigned char r;
	unsigned char g;
	unsigned char b;
	unsigned char a;

	((CAMERA_ENTITY *)en->data)->data_154 = 1.8f;
	((CAMERA_ENTITY *)en->data)->data_158 = 0.0f;
	((CAMERA_ENTITY *)en->data)->data_170 = 1;
	r = ((CAMERA_ENTITY *)en->data)->data_16c.r;
	g = ((CAMERA_ENTITY *)en->data)->data_16c.g;
	b = ((CAMERA_ENTITY *)en->data)->data_16c.b;
	a = ((CAMERA_ENTITY *)en->data)->data_16c.a;
	((CAMERA_ENTITY *)en->data)->data_164.r = r;
	((CAMERA_ENTITY *)en->data)->data_164.g = g;
	((CAMERA_ENTITY *)en->data)->data_164.b = b;
	((CAMERA_ENTITY *)en->data)->data_164.a = a;
}
