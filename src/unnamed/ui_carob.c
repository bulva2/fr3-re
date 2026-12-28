/* Object 274 (file name unknown): sets up the 3D car model a menu shows (\fr3\source\ui\ui_3d.c is its caller): the livery, and
   which of the model's parts are visible. The object names are FR2's, ours are the func_ ones. Original range 0x4a6f70-0x4a727d. */

#include <safestr.h>
#include <obj3d.h>

#define NUMBER_OF_EXHAUSTS 4
#define NUMBER_OF_WHEELS 4

/* A part of an object; known members only. */
typedef struct
{
	int unknown_0;
	int unknown_4;
	unsigned int visible : 1;
	unsigned int unknown_8_1 : 31;
	int unknown_c[8];
	float unknown_2c;
} OBJECT_3D_SUB_INSTANCE;

typedef struct
{
	OBJECT_3D_SUB_INSTANCE *parent;
	object_3d_id_number scene_id;
} OBJECT_3D_INSTANCE;

typedef struct
{
	OBJECT_3D_INSTANCE *search_object;
	OBJECT_3D_SUB_INSTANCE *result_sub_object;
	int search_depth;
	object_3d_id_number sub_object_id;
	void *object_scene;
	float relative_heading_initial;
	float relative_pitch_initial;
	float relative_roll_initial;
} OBJECT_3D_SUB_OBJECT_SEARCH_DATA;

typedef enum
{
	SUB_OBJECT_SEARCH_RESULT_INVALID,
	SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND,
	SUB_OBJECT_SEARCH_RESULT_OBJECT_NOT_FOUND,
	SUB_OBJECT_SEARCH_RESULT_OBJECT_NOT_PRESENT
} SUB_OBJECT_SEARCH_RESULT_TYPES;

/* known members only */
typedef struct
{
	unsigned char id;
	char unknown_1[0x193];
	char *name;
} UI_CAR_DATA;

extern char *car_livery_type_names[];
extern char *car_wheel_names[];
extern int get_driver_profile_selected_car_livery(int livery, int car_id);
extern object_3d_id_number get_object_3d_sub_object_id_from_name(object_3d_id_number id, char *name);
extern object_3d_id_number get_object_3d_livery_id_from_name(object_3d_id_number id, char *name);
extern unsigned char get_object_3d_scene_references_livery_id(object_3d_id_number id, object_3d_id_number livery_id);
extern void set_object_3d_livery_id(OBJECT_3D_INSTANCE *instance, object_3d_id_number livery_id);
extern SUB_OBJECT_SEARCH_RESULT_TYPES find_object_3d_sub_object(OBJECT_3D_SUB_OBJECT_SEARCH_DATA *search);
extern SUB_OBJECT_SEARCH_RESULT_TYPES find_object_3d_sub_object_from_sub_object(OBJECT_3D_SUB_OBJECT_SEARCH_DATA *parent_search,
	OBJECT_3D_SUB_OBJECT_SEARCH_DATA *search);
extern void problem_log_printf(const char *format, ...);

void set_ui_car_sub_object_visible(OBJECT_3D_INSTANCE *instance, object_3d_id_number id, int visible);

/* Gives the model the livery chosen for the car. */
// FUNCTION: 0x4a6f70
void set_ui_car_livery(int livery, UI_CAR_DATA *car, OBJECT_3D_INSTANCE *instance)
{
	char *name = car->name;
	int type = get_driver_profile_selected_car_livery(livery, car->id);
	object_3d_id_number id = instance->scene_id;
	object_3d_id_number livery_id = get_object_3d_livery_id_from_name(id, car_livery_type_names[type]);

	if (get_object_3d_scene_references_livery_id(id, livery_id))
		set_object_3d_livery_id(instance, livery_id);
	else
		problem_log_printf("No livery %s for %s", car_livery_type_names[type], name + 1);
}

/* Lights off, no exhausts, and the wheels standing still. */
// FUNCTION: 0x4a6ff0
void set_ui_car_sub_objects(OBJECT_3D_INSTANCE *instance, object_3d_id_number id)
{
	char name[32];
	int i;

	set_ui_car_sub_object_visible(instance, get_object_3d_sub_object_id_from_name(id, "HEADLIGHTS_ON"), 0);
	set_ui_car_sub_object_visible(instance, get_object_3d_sub_object_id_from_name(id, "HEADLIGHTS_OFF"), 1);
	set_ui_car_sub_object_visible(instance, get_object_3d_sub_object_id_from_name(id, "BRAKE_LIGHTS_ON"), 0);
	set_ui_car_sub_object_visible(instance, get_object_3d_sub_object_id_from_name(id, "BRAKE_LIGHTS_OFF"), 1);
	set_ui_car_sub_object_visible(instance, get_object_3d_sub_object_id_from_name(id, "REVERSE_LIGHTS_ON"), 0);
	set_ui_car_sub_object_visible(instance, get_object_3d_sub_object_id_from_name(id, "REVERSE_LIGHTS_OFF"), 1);
	for (i = 0; i < NUMBER_OF_EXHAUSTS; i++)
	{
		safe_sprintf(name, sizeof(name), "LEFT_EXHAUST_%d", i + 1);
		set_ui_car_sub_object_visible(instance, get_object_3d_sub_object_id_from_name(id, name), 0);
		safe_sprintf(name, sizeof(name), "RIGHT_EXHAUST_%d", i + 1);
		set_ui_car_sub_object_visible(instance, get_object_3d_sub_object_id_from_name(id, name), 0);
	}
	for (i = 0; i < NUMBER_OF_WHEELS; i++)
	{
		object_3d_id_number wheel_id = get_object_3d_sub_object_id_from_name(id, car_wheel_names[i]);
		int depth = 0;

		if (OBJECT_3D_ID_VALID(wheel_id))
		{
			OBJECT_3D_SUB_OBJECT_SEARCH_DATA wheel_search;
			OBJECT_3D_SUB_OBJECT_SEARCH_DATA search;

			wheel_search.search_object = instance;
			wheel_search.search_depth = depth;
			wheel_search.sub_object_id = wheel_id;
			while (find_object_3d_sub_object(&wheel_search) == SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND)
			{
				wheel_search.result_sub_object->unknown_2c = 0.0f;
				depth++;
				wheel_search.search_object = instance;
				wheel_search.search_depth = depth;
				wheel_search.sub_object_id = wheel_id;
				search.search_depth = 0;
				search.sub_object_id = get_object_3d_sub_object_id_from_name(id, "WHEEL_STATIC");
				if (find_object_3d_sub_object_from_sub_object(&wheel_search, &search) == SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND)
					search.result_sub_object->visible = 1;
				search.search_depth = 0;
				search.sub_object_id = get_object_3d_sub_object_id_from_name(id, "WHEEL_MOVING");
				if (find_object_3d_sub_object_from_sub_object(&wheel_search, &search) == SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND)
					search.result_sub_object->visible = 0;
			}
		}
	}
}

/* Shows or hides every copy of a part. */
// FUNCTION: 0x4a7200
void set_ui_car_sub_object_visible(OBJECT_3D_INSTANCE *instance, object_3d_id_number id, int visible)
{
	if (OBJECT_3D_ID_VALID(id))
	{
		OBJECT_3D_SUB_OBJECT_SEARCH_DATA search;
		int depth = 0;

		search.search_object = instance;
		search.search_depth = depth;
		search.sub_object_id = id;
		while (find_object_3d_sub_object(&search) == SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND)
		{
			search.result_sub_object->visible = visible;
			depth++;
			search.search_object = instance;
			search.search_depth = depth;
			search.sub_object_id = id;
		}
	}
}
