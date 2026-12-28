/* \fr3\source\entity\mobile\mounting\mo_load.c: reading a camera's mounting from the camera script. The names are ours,
   after the file tags and FR2's mounting.c (load_director_mounting). */

#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <file_tag.h>
#include <gamepool.h>
#include <mounting.h>
#include <safemem.h>

#define NUMBER_OF_MOUNTING_SUBJECT_BINDING_TYPES 3

extern char *mounting_subject_binding_type_names[];

void load_mounting_offset(ENTITY *mounting, TAG_MEMORY_FILE *file_ptr);
void load_mounting_subject_scales(ENTITY *mounting, TAG_MEMORY_FILE *file_ptr);
void load_mounting_type_specific(ENTITY *mounting, TAG_MEMORY_FILE *file_ptr);
void load_mounting_subject_binding(ENTITY *mounting, TAG_MEMORY_FILE *file_ptr);
void load_mounting_follow_data(ENTITY *mounting, TAG_MEMORY_FILE *file_ptr);
void load_mounting_transition_data(ENTITY *mounting, TAG_MEMORY_FILE *file_ptr);
void load_mounting_track_data(ENTITY *mounting, TAG_MEMORY_FILE *file_ptr);
void load_mounting_swing_data(ENTITY *mounting, TAG_MEMORY_FILE *file_ptr);
void load_mounting_shake(ENTITY *mounting, TAG_MEMORY_FILE *file_ptr);
void load_mounting_side_data(ENTITY *mounting, TAG_MEMORY_FILE *file_ptr);

// FUNCTION: 0x4d70f0
ENTITY *load_mounting(ENTITY *camera, TAG_MEMORY_FILE *file_ptr)
{
	ENTITY *mounting = create_mounting_entity(camera, ((CAMERA_ENTITY *)camera->data)->sub_type);

	while (1)
	{
		int tag = get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);

		switch (tag)
		{
			case FILE_TAG_CAMERA_SYSTEM_MOUNTING_CREATE:
				return mounting;
			case FILE_TAG_CAMERA_SYSTEM_MOUNTING_OFFSET:
				load_mounting_offset(mounting, file_ptr);
				break;
			case FILE_TAG_CAMERA_SYSTEM_MOUNTING_SHAKE:
				load_mounting_shake(mounting, file_ptr);
				break;
			case FILE_TAG_CAMERA_SYSTEM_MOUNTING_TYPE_SPECIFIC:
				load_mounting_type_specific(mounting, file_ptr);
				break;
			case FILE_TAG_CAMERA_SYSTEM_MOUNTING_SUBJECT_SCALE_VALUE:
				load_mounting_subject_scales(mounting, file_ptr);
				break;
			default:
#line 117 "\fr3\source\entity\mobile\mounting\mo_load.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Invalid Mounting Tag %d", tag);
				break;
		}
	}
}

// FUNCTION: 0x4d7180
void load_mounting_offset(ENTITY *mounting, TAG_MEMORY_FILE *file_ptr)
{
	VECTOR offset;
	float x = get_next_file_float(file_ptr);
	float y = get_next_file_float(file_ptr);
	float z = get_next_file_float(file_ptr);

	offset.x = x;
	offset.y = y;
	offset.z = z;
	offset.w = 1.0f;
	((MOUNTING_ENTITY *)mounting->data)->offset = offset;
}

// FUNCTION: 0x4d71e0
void load_mounting_subject_scales(ENTITY *mounting, TAG_MEMORY_FILE *file_ptr)
{
	int count = get_next_file_int(file_ptr);
	MOUNTING_SUBJECT_SCALE *scales;
	int index;

	((MOUNTING_ENTITY *)mounting->data)->number_of_subject_scales = count;
	scales = safe_malloc_aligned_memory(get_game_memory_pool(0x27), count * sizeof(MOUNTING_SUBJECT_SCALE), 0);

	for (index = 0; index < count; index++)
	{
		get_next_file_string(file_ptr, scales[index].name, sizeof(scales[index].name));
		scales[index].scale = get_next_file_float(file_ptr);
	}

	((MOUNTING_ENTITY *)mounting->data)->subject_scales = scales;
}

// FUNCTION: 0x4d72a0
void load_mounting_type_specific(ENTITY *mounting, TAG_MEMORY_FILE *file_ptr)
{
	ENTITY *camera = fn_get_entity_parent[mounting->type][LIST_TYPE_CAMERA_MOUNTING](mounting, LIST_TYPE_CAMERA_MOUNTING);

	switch (((CAMERA_ENTITY *)camera->data)->sub_type)
	{
		case 3:
		case 4:
		case 12:
			load_mounting_subject_binding(mounting, file_ptr);
			break;
		case 5:
			load_mounting_follow_data(mounting, file_ptr);
			break;
		case 7:
			load_mounting_transition_data(mounting, file_ptr);
			break;
		case 8:
			load_mounting_track_data(mounting, file_ptr);
			break;
		case 11:
			load_mounting_side_data(mounting, file_ptr);
			break;
		case 13:
			load_mounting_swing_data(mounting, file_ptr);
			break;
	}
}

// FUNCTION: 0x4d7330
void load_mounting_subject_binding(ENTITY *mounting, TAG_MEMORY_FILE *file_ptr)
{
	MOUNTING_SUBJECT_BINDING *binding = ((MOUNTING_ENTITY *)mounting->data)->subject_binding;

	binding->type = get_next_file_enum(file_ptr, mounting_subject_binding_type_names, NUMBER_OF_MOUNTING_SUBJECT_BINDING_TYPES);
	binding->bind_x = get_next_file_int(file_ptr);
	binding->bind_y = get_next_file_int(file_ptr);
	binding->bind_z = get_next_file_int(file_ptr);
}

// FUNCTION: 0x4d7380
void load_mounting_follow_data(ENTITY *mounting, TAG_MEMORY_FILE *file_ptr)
{
	float *data = ((MOUNTING_ENTITY *)mounting->data)->follow;

	data[6] = get_next_file_float(file_ptr);
	data[4] = get_next_file_float(file_ptr);
	data[1] = get_next_file_float(file_ptr);
	data[2] = get_next_file_float(file_ptr);
	data[5] = get_next_file_float(file_ptr);
}

// FUNCTION: 0x4d73c0
void load_mounting_transition_data(ENTITY *mounting, TAG_MEMORY_FILE *file_ptr)
{
	float *data = ((MOUNTING_ENTITY *)mounting->data)->transition;

	*data = get_next_file_float(file_ptr);
}

// FUNCTION: 0x4d73e0
void load_mounting_track_data(ENTITY *mounting, TAG_MEMORY_FILE *file_ptr)
{
	float *data = ((MOUNTING_ENTITY *)mounting->data)->track_move;

	data[2] = get_next_file_float(file_ptr);
	data[4] = get_next_file_float(file_ptr);
	data[3] = get_next_file_float(file_ptr);
}

// FUNCTION: 0x4d7410
void load_mounting_swing_data(ENTITY *mounting, TAG_MEMORY_FILE *file_ptr)
{
	float *data = ((MOUNTING_ENTITY *)mounting->data)->swing;

	data[1] = get_next_file_float(file_ptr);
	data[0] = get_next_file_float(file_ptr);
}

// FUNCTION: 0x4d7430
void load_mounting_shake(ENTITY *mounting, TAG_MEMORY_FILE *file_ptr)
{
	CAMERA_SHAKE *shake = create_mounting_shake(mounting);

	shake->enabled = get_next_file_int(file_ptr);
	shake->speed = get_next_file_float(file_ptr);
	shake->period = get_next_file_float(file_ptr);
	shake->amplitude = get_next_file_float(file_ptr);
	shake->speed_scale = get_next_file_float(file_ptr);
}

// FUNCTION: 0x4d7480
void load_mounting_side_data(ENTITY *mounting, TAG_MEMORY_FILE *file_ptr)
{
}
