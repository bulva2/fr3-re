/* Entity system, ca_creat.c (our name, after FR2's file layout): creating cameras. Function names after FR2's pattern. */

#include <string.h>
#include <entity.h>
#include <ent_data.h>
#include <safemem.h>
#include <safestr.h>
#include <gamepool.h>
#include <mounting.h>
#include <camera.h>
#include <3dcamera.h>

#define DEGREES_PER_RADIAN 57.29578f

extern int get_camera_entity_group(ENTITY *en);

void enable_camera_shake(ENTITY *en);
CAMERA_SHAKE *create_camera_shake(ENTITY *en);

// FUNCTION: 0x4d2a00
ENTITY *create_camera_entity(ENTITY *director, int sub_type)
{
	ENTITY *en = create_entity(ENTITY_TYPE_CAMERA, ENTITY_ATTR_PARENT, LIST_TYPE_DIRECTOR_CAMERA, director, ENTITY_ATTR_END);

	initialise_camera_entity(en, sub_type);
	return en;
}

// FUNCTION: 0x4d2a20
ENTITY *create_director_camera_entity(ENTITY *director, struct CAMERA_DATA_STRUCT *camera_data, int sub_type, int data_ac,
	int data_c0, int data_c4, int data_bc)
{
	ENTITY *en = create_camera_entity(director, sub_type);
	float data_d0;
	float field_of_view;

	((CAMERA_ENTITY *)en->data)->camera_data = camera_data;
	((CAMERA_ENTITY *)en->data)->sub_type = sub_type;
	create_mounting_entity(en, sub_type);
	((CAMERA_ENTITY *)en->data)->group = data_ac;
	((CAMERA_ENTITY *)en->data)->group = get_camera_entity_group(en);
	((CAMERA_ENTITY *)en->data)->level = 1;
	((CAMERA_ENTITY *)en->data)->initialise_base_attributes = data_c0;
	((CAMERA_ENTITY *)en->data)->initialise_specific_attributes = data_c4;
	((CAMERA_ENTITY *)en->data)->data_bc = data_bc;
	data_d0 = get_object_3d_camera_animation_timelength(camera_data);
	((CAMERA_ENTITY *)en->data)->time_length = data_d0;
	field_of_view = get_object_3d_camera_max_field_of_view_in_radians(camera_data) * DEGREES_PER_RADIAN;
	((CAMERA_ENTITY *)en->data)->field_of_view = field_of_view;
	enable_camera_shake(en);
	if (camera_data)
	{
		CAMERA_ENTITY *raw = en->data;

		safe_sprintf(raw->name, sizeof(raw->name), get_object_3d_camera_text(camera_data));
	}
	return en;
}

// FUNCTION: 0x4d2b10
void enable_camera_shake(ENTITY *en)
{
	CAMERA_SHAKE *shake = create_camera_shake(en);

	shake->speed = 1.0f;
	shake->period = 0.1f;
	shake->amplitude = 0.8f;
	shake->speed_scale = 1.0f;
	shake->enabled = 1;
}

// FUNCTION: 0x4d2b40
ENTITY *create_camera_entity_fn(int type, void *data)
{
	ENTITY *en = get_free_entity(type);

	if (en)
	{
		en->type = type;
		en->data = safe_malloc_aligned_memory(get_game_memory_pool(0x20), sizeof(CAMERA_ENTITY), 0);
		memset(en->data, 0, sizeof(CAMERA_ENTITY));
		set_entity_attributes(en, data);
	}
	return en;
}

// FUNCTION: 0x4d2ba0
CAMERA_SHAKE *create_camera_shake(ENTITY *en)
{
	CAMERA_SHAKE *shake = safe_malloc_aligned_memory(get_game_memory_pool(0x20), sizeof(CAMERA_SHAKE), 0);

	((CAMERA_ENTITY *)en->data)->shake = shake;
	initialise_camera_shake(en);
	return shake;
}

// FUNCTION: 0x4d2be0
void overload_camera_create_functions(void)
{
	fn_create_entity[ENTITY_TYPE_CAMERA] = create_camera_entity_fn;
}
