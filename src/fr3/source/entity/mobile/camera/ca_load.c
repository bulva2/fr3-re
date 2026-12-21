/* \fr3\source\entity\mobile\camera\ca_load.c: reading a camera from the camera script. The names are ours, after the file tags,
   like mo_load.c's. Original range 0x4d3780-0x4d3b52. */

#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <file_tag.h>
#include <mounting.h>
#include <safestr.h>

#define NUM_ENTITY_SUB_TYPE_CAMERA 15
#define NUM_DIRECTOR_CAMERA_GROUP_TYPES 16
#define NUM_CAMERA_LEVEL_TYPES 3

/* Where the picture sits in the director's viewport; the first two are filled in from the other four. */
typedef struct
{
	float height;
	float width;
	float x1;
	float y1;
	float x2;
	float y2;
} CAMERA_VIEWPORT;

extern char *entity_sub_type_camera_names[];
extern char *director_camera_group_type_names[];
extern char *camera_level_type_names[];
extern ENTITY *create_camera_entity(ENTITY *director, int sub_type);
extern CAMERA_SHAKE *create_camera_shake(ENTITY *en);
extern void func_4d4f40(ENTITY *camera, CAMERA_VIEWPORT *viewport);

void load_camera_group(ENTITY *camera, TAG_MEMORY_FILE *file_ptr);
void load_camera_attributes(ENTITY *camera, TAG_MEMORY_FILE *file_ptr);
void load_camera_initialise_base_attributes(ENTITY *camera, TAG_MEMORY_FILE *file_ptr);
void load_camera_initialise_specific_attributes(ENTITY *camera, TAG_MEMORY_FILE *file_ptr);
void load_camera_subject_visible(ENTITY *camera, TAG_MEMORY_FILE *file_ptr);
void load_camera_secondary(ENTITY *camera, TAG_MEMORY_FILE *file_ptr);
void load_camera_shake(ENTITY *camera, TAG_MEMORY_FILE *file_ptr);
void load_camera_viewport_offsets(ENTITY *camera, TAG_MEMORY_FILE *file_ptr);
void load_camera_fov(ENTITY *camera, TAG_MEMORY_FILE *file_ptr);
void load_camera_offset(ENTITY *camera, TAG_MEMORY_FILE *file_ptr);
void load_camera_type_specific(ENTITY *camera, TAG_MEMORY_FILE *file_ptr);

// FUNCTION: 0x4d3780
ENTITY *load_camera(TAG_MEMORY_FILE *file_ptr, ENTITY *director)
{
	ENTITY *camera = create_camera_entity(director, get_next_file_enum(file_ptr, entity_sub_type_camera_names,
		NUM_ENTITY_SUB_TYPE_CAMERA));

	load_camera_group(camera, file_ptr);
	load_camera_attributes(camera, file_ptr);
	load_mounting(camera, file_ptr);
	return camera;
}

// FUNCTION: 0x4d37c0
void load_camera_group(ENTITY *camera, TAG_MEMORY_FILE *file_ptr)
{
	char name[32];
	char *camera_name;

	((CAMERA_ENTITY *)camera->data)->data_ac = get_next_file_enum(file_ptr, director_camera_group_type_names,
		NUM_DIRECTOR_CAMERA_GROUP_TYPES);
	get_next_file_string(file_ptr, name, sizeof(name));
	camera_name = ((CAMERA_ENTITY *)camera->data)->name;
	safe_sprintf(camera_name, 32, "%s", name);
	((CAMERA_ENTITY *)camera->data)->data_a8 = get_next_file_enum(file_ptr, camera_level_type_names, NUM_CAMERA_LEVEL_TYPES);
}

// FUNCTION: 0x4d3870
void load_camera_attributes(ENTITY *camera, TAG_MEMORY_FILE *file_ptr)
{
	while (1)
	{
		int tag = get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);

		switch (tag)
		{
			case FILE_TAG_CAMERA_SYSTEM_CAMERA_CREATE:
				return;
			case FILE_TAG_CAMERA_SYSTEM_CAMERA_FOV:
				load_camera_fov(camera, file_ptr);
				break;
			case FILE_TAG_CAMERA_SYSTEM_CAMERA_INITIALISE_BASE_ATTRIBS_ON_SUBJECT_CHANGE:
				load_camera_initialise_base_attributes(camera, file_ptr);
				break;
			case FILE_TAG_CAMERA_SYSTEM_CAMERA_INITIALISE_SPECIFIC_ATTRIBS_ON_SUBJECT_CHANGE:
				load_camera_initialise_specific_attributes(camera, file_ptr);
				break;
			case FILE_TAG_CAMERA_SYSTEM_CAMERA_OFFSET:
				load_camera_offset(camera, file_ptr);
				break;
			case FILE_TAG_CAMERA_SYSTEM_CAMERA_SECONDARY:
				load_camera_secondary(camera, file_ptr);
				break;
			case FILE_TAG_CAMERA_SYSTEM_CAMERA_SHAKE:
				load_camera_shake(camera, file_ptr);
				break;
			case FILE_TAG_CAMERA_SYSTEM_CAMERA_SUBJECT_VISIBLE:
				load_camera_subject_visible(camera, file_ptr);
				break;
			case FILE_TAG_CAMERA_SYSTEM_CAMERA_TIME:
			{
				float time = get_next_file_float(file_ptr);

				((CAMERA_ENTITY *)camera->data)->data_d0 = time;
				break;
			}
			case FILE_TAG_CAMERA_SYSTEM_CAMERA_TYPE_SPECIFIC:
				load_camera_type_specific(camera, file_ptr);
				break;
			case FILE_TAG_CAMERA_SYSTEM_CAMERA_VIEWPORT_OFFSETS:
				load_camera_viewport_offsets(camera, file_ptr);
				break;
			default:
#line 234 "\fr3\source\entity\mobile\camera\ca_load.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("DIRECTOR: Invalid Camera Tag");
				break;
		}
	}
}

// FUNCTION: 0x4d3950
void load_camera_initialise_base_attributes(ENTITY *camera, TAG_MEMORY_FILE *file_ptr)
{
	((CAMERA_ENTITY *)camera->data)->data_c0 = get_next_file_int(file_ptr);
}

// FUNCTION: 0x4d3970
void load_camera_initialise_specific_attributes(ENTITY *camera, TAG_MEMORY_FILE *file_ptr)
{
	((CAMERA_ENTITY *)camera->data)->data_c4 = get_next_file_int(file_ptr);
}

// FUNCTION: 0x4d3990
void load_camera_subject_visible(ENTITY *camera, TAG_MEMORY_FILE *file_ptr)
{
	((CAMERA_ENTITY *)camera->data)->subject_visible = get_next_file_int(file_ptr);
}

// FUNCTION: 0x4d39b0
void load_camera_secondary(ENTITY *camera, TAG_MEMORY_FILE *file_ptr)
{
	((CAMERA_ENTITY *)camera->data)->data_b0 = get_next_file_enum(file_ptr, director_camera_group_type_names,
		NUM_DIRECTOR_CAMERA_GROUP_TYPES);
}

// FUNCTION: 0x4d39e0
void load_camera_shake(ENTITY *camera, TAG_MEMORY_FILE *file_ptr)
{
	CAMERA_SHAKE *shake = create_camera_shake(camera);

	shake->enabled = get_next_file_int(file_ptr);
	shake->data_c = get_next_file_float(file_ptr);
	shake->data_0 = get_next_file_float(file_ptr);
	shake->data_8 = get_next_file_float(file_ptr);
	shake->data_10 = get_next_file_float(file_ptr);
}

// FUNCTION: 0x4d3a30
void load_camera_viewport_offsets(ENTITY *camera, TAG_MEMORY_FILE *file_ptr)
{
	CAMERA_VIEWPORT viewport;

	viewport.x1 = get_next_file_float(file_ptr);
	viewport.y1 = get_next_file_float(file_ptr);
	viewport.x2 = get_next_file_float(file_ptr);
	viewport.y2 = get_next_file_float(file_ptr);
	func_4d4f40(camera, &viewport);
}

// FUNCTION: 0x4d3a80
void load_camera_fov(ENTITY *camera, TAG_MEMORY_FILE *file_ptr)
{
	float field_of_view = get_next_file_float(file_ptr);

	((CAMERA_ENTITY *)camera->data)->field_of_view = field_of_view;
}

// FUNCTION: 0x4d3ab0
void load_camera_offset(ENTITY *camera, TAG_MEMORY_FILE *file_ptr)
{
	VECTOR offset;
	float x = get_next_file_float(file_ptr);
	float y = get_next_file_float(file_ptr);
	float z = get_next_file_float(file_ptr);

	offset.x = x;
	offset.y = y;
	offset.z = z;
	offset.w = 0.0f;
	((CAMERA_ENTITY *)camera->data)->offset = offset;
}

// FUNCTION: 0x4d3b10
void load_camera_type_specific(ENTITY *camera, TAG_MEMORY_FILE *file_ptr)
{
	int sub_type = ((CAMERA_ENTITY *)camera->data)->sub_type;

	switch (sub_type)
	{
		case 7:
		{
			float *data = ((CAMERA_ENTITY *)camera->data)->data_e4;

			data[0] = get_next_file_float(file_ptr);
			break;
		}
		case 8:
		{
			float *data = (float *)((CAMERA_ENTITY *)camera->data)->data_e8;

			data[1] = get_next_file_float(file_ptr);
			data[3] = get_next_file_float(file_ptr);
			break;
		}
	}
}
