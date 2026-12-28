/* \fr3\source\entity\people\director\dt_creat.c (name ours, after FR2's per-type create files): creating directors and
   their viewports and cameras. Function names are ours. */

#include <string.h>
#include <safemem.h>
#include <gamepool.h>
#include <entity.h>
#include <ent_data.h>
#include <app3d.h>
#include <director.h>

typedef DIRECTOR_VIEWPORT DIRECTOR_VIEWPORT_SET[2][2];

/* a 3D object's cameras, and its database entry */
typedef struct
{
	int unknown;
	int index;
} OBJECT_CAMERA;

typedef struct
{
	char unknown[0x10];
	unsigned char number_of_cameras;
	char unknown_11[0x1b];
	OBJECT_CAMERA *cameras;
} OBJECT_CAMERAS;

typedef struct
{
	char unknown[0x24];
	char *camera_data;
} OBJECT_CAMERA_DATABASE;

extern OBJECT_CAMERAS *get_object_3d_scene_ptr(int object);
extern OBJECT_CAMERA_DATABASE *get_object_3d_database(int object);
extern void initialise_director_entity(ENTITY *director, int player_index, int type);
extern ENTITY *create_director_camera_entity(ENTITY *director, struct CAMERA_DATA_STRUCT *camera_data, int sub_type, int data_ac,
	int data_c0, int data_c4, int data_bc);

// FUNCTION: 0x4e3610
ENTITY *create_director_entity(int player_index)
{
	ENTITY *session = get_session_entity();
	ENTITY *en = create_entity(ENTITY_TYPE_DIRECTOR, ENTITY_ATTR_PARENT, LIST_TYPE_DIRECTOR, session, ENTITY_ATTR_END);

	initialise_director_entity(en, player_index, 1);
	create_application_render_target(player_index, 0);
	create_application_render_target(0, 1);
	{
		SESSION_ENTITY *data = session->data;
		int count = data->number_of_directors;

		count++;
		data->number_of_directors = count;
	}
	return en;
}

// FUNCTION: 0x4e3670
ENTITY *create_director_entity_fn(int type, void *data)
{
	ENTITY *en = get_free_entity(type);

	if (en)
	{
		en->type = type;
		en->data = safe_malloc_aligned_memory(get_game_memory_pool(0x22), sizeof(DIRECTOR_ENTITY), 0);
		memset(en->data, 0, sizeof(DIRECTOR_ENTITY));
		set_entity_attributes(en, data);
	}
	return en;
}

// FUNCTION: 0x4e36d0
DIRECTOR_VIEWPORT_SET *create_director_viewports(ENTITY *director, int config)
{
	DIRECTOR_VIEWPORT_SET **viewports = ((DIRECTOR_ENTITY *)director->data)->viewports;

	return viewports[config] = safe_malloc_aligned_memory(get_game_memory_pool(0x22), 3 * sizeof(DIRECTOR_VIEWPORT_SET), 0);
}

// FUNCTION: 0x4e3700
void create_director_object_cameras(ENTITY *director, int object, int sub_type, int data_ac)
{
	int i;
	OBJECT_CAMERA_DATABASE *db;
	OBJECT_CAMERAS *cameras;

	cameras = get_object_3d_scene_ptr(object);
	db = get_object_3d_database(object);
	for (i = 0; i < cameras->number_of_cameras; i++)
	{
		int index = cameras->cameras[i].index;

		create_director_camera_entity(director, (struct CAMERA_DATA_STRUCT *)(db->camera_data + index * 0x68), sub_type, data_ac, 0, 1, 2);
	}
}

// FUNCTION: 0x4e3770
void overload_director_create_functions(void)
{
	fn_create_entity[ENTITY_TYPE_DIRECTOR] = create_director_entity_fn;
}
