/* \fr3\source\ui\ui_3d.c: 3D models in the menus (cars, trophies). A widget's second item number holds its UI_3D_OBJECT; the
   model is loaded in the background and drawn with its reflection in the floor and its shadow. FR3 only: function names are ours. */

#include <string.h>
#include <safemem.h>
#include <gamepool.h>
#include <safestr.h>
#include <debug.h>
#include <colour.h>
#include <misc3d.h>
#include <3denvset.h>
#include <ui_3d.h>
#include <matrix.h>
#include <ui_funcs.h>

#define GAME_POOL_UI_3D_DATABASE 6
#define GAME_POOL_UI_3D 0x46

#define PI 3.14159265359
#define RAD(angle) ((angle) * (float)(PI / 180.0))

typedef struct
{
	float xmin;
	float xmax;
	float ymin;
	float ymax;
	float zmin;
	float zmax;
} OBJECT_3D_BOUNDS;

extern ENV_3D *main_3d_env;
extern SET_UI_OBJECT_FUNCTION_FUNCTION fn_set_ui_object_draw_function[];
extern SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_item_number2[];
extern GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_item_number2[];
extern object_3d_id_number start_object_3d_database_load(MEMORY_POOL pool, char *filename);	/* start loading a database in the background */
extern int get_object_3d_database_loaded(object_3d_id_number id);								/* has it been loaded? */
extern OBJECT_3D_INSTANCE *construct_game_3d_object(int pool, object_3d_id_number id);
extern void destruct_game_3d_object(int pool, OBJECT_3D_INSTANCE *instance);
extern void set_object_3d_texture_cache_information(MEMORY_POOL pool, OBJECT_3D_INSTANCE *instance);
extern OBJECT_3D_BOUNDS *get_object_3d_bounding_box(object_3d_id_number id);
extern void set_ui_car_livery(int livery, struct DATABASE_CAR_STRUCT *car, OBJECT_3D_INSTANCE *instance);
extern void set_ui_car_sub_objects(OBJECT_3D_INSTANCE *instance, object_3d_id_number id);
extern void end_2d_rendering(void);
extern int begin_2d_rendering(void);
extern void draw_application_3d_object_instance(OBJECT_3D_INSTANCE *instance);

void load_ui_3d_object(UI_3D_OBJECT *object);
void create_ui_3d_object_instances(UI_3D_OBJECT *object);
void draw_ui_3d_object(UI_3D_OBJECT *object);
void update_ui_3d_object(UI_3D_OBJECT *object);
void ui_3d_object_draw_function(UI_OBJECT *obj, int arg);

// FUNCTION: 0x4a6470
UI_3D_OBJECT *create_ui_3d_object(UI_OBJECT *obj)
{
	UI_3D_OBJECT *object = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_UI_3D), sizeof(UI_3D_OBJECT), 0);

	object->obj = obj;
	object->database_id.parts.database_id = 0xff;
	object->database_id.parts.database_index = 0xf;
	object->database_id.parts.type = 0xf;
	object->database_id.parts.index = 0xffff;
	object->loading = 0;
	object->loaded = 0;
	object->instance = 0;
	object->shadow_instance = 0;
	object->is_car = 0;
	object->loaded_function = 0;
	object->draw_function = 0;
	object->car = 0;
	object->livery = 0;
	object->x = 0.0f;
	object->y = 0.0f;
	object->z = 0.0f;
	object->heading = 0.0f;
	object->pitch = 0.0f;
	object->roll = 0.0f;
	object->camera_x = 0.0f;
	object->camera_y = 0.0f;
	object->camera_z = 0.0f;
	object->camera_heading = 0.0f;
	object->camera_pitch = 0.0f;
	object->camera_roll = 0.0f;
	object->ambient_colour.r = 0x80;
	object->ambient_colour.g = 0x80;
	object->ambient_colour.b = 0x8c;
	object->ambient_colour.a = 0xff;
	object->light_colour.r = 0xc0;
	object->light_colour.g = 0xc0;
	object->light_colour.b = 0xc0;
	object->light_colour.a = 0xff;
	object->translucent = 0;
	object->translucency = 0xff;
	object->reflection = 1;
	object->light_pitch = 85.0f;
	object->light_heading = 30.0f;
	fn_set_ui_object_draw_function[object->obj->type](object->obj, ui_3d_object_draw_function);
	object->centred = 1;
	fn_set_ui_object_item_number2[object->obj->type](object->obj, (int)object);
	return object;
}

// FUNCTION: 0x4a65e0
void destroy_ui_3d_object(UI_3D_OBJECT *object)
{
	safe_free(get_game_memory_pool(GAME_POOL_UI_3D), object);
}

// FUNCTION: 0x4a6600
void load_ui_3d_object(UI_3D_OBJECT *object)
{
	char filename[256];

	unload_ui_3d_object(object);
	safe_sprintf(filename, sizeof(filename), "%s%s", object->path, object->name);
	object->database_id.number = start_object_3d_database_load(get_game_memory_pool(GAME_POOL_UI_3D_DATABASE), filename);
	object->loading = 1;
	object->loaded = 0;
}

// FUNCTION: 0x4a6670
void create_ui_3d_object_instances(UI_3D_OBJECT *object)
{
	if (!object->use_misc_database)
	{
		char shadow_name[128];
		object_3d_id_number shadow_id;

		object->instance = construct_game_3d_object(GAME_POOL_UI_3D, get_object_3d_id_from_name(object->database_id.number, object->name));
		safe_sprintf(shadow_name, sizeof(shadow_name), "%s_SHADOW", object->name);
		shadow_id = get_object_3d_id_from_name(object->database_id.number, shadow_name);
		if (OBJECT_3D_ID_VALID(shadow_id))
			object->shadow_instance = construct_game_3d_object(GAME_POOL_UI_3D, shadow_id);
	}
	else
		object->instance = construct_game_3d_object(GAME_POOL_UI_3D, get_object_3d_id_from_name(get_misc_3d_database_id(), object->name));
	if (object->is_car)
	{
		struct DATABASE_CAR_STRUCT *car = object->car;

		set_ui_car_livery(object->livery, car, object->instance);
		set_ui_car_sub_objects(object->instance, object->database_id.number);
	}
	set_object_3d_texture_cache_information(get_game_memory_pool(GAME_POOL_UI_3D), object->instance);
	if (object->shadow_instance)
		set_object_3d_texture_cache_information(get_game_memory_pool(GAME_POOL_UI_3D), object->shadow_instance);
	if (object->loaded_function)
		object->loaded_function(object);
}

// FUNCTION: 0x4a67d0
void unload_ui_3d_object(UI_3D_OBJECT *object)
{
	if (object->instance)
	{
		destruct_game_3d_object(GAME_POOL_UI_3D, object->instance);
		object->instance = 0;
	}
	if (object->shadow_instance)
	{
		destruct_game_3d_object(GAME_POOL_UI_3D, object->shadow_instance);
		object->shadow_instance = 0;
	}
	if (!object->use_misc_database && object->loading)
	{
		MEMORY_POOL pool = get_game_memory_pool(GAME_POOL_UI_3D_DATABASE);

		unload_object_3d_database(pool, object->database_id.number, 1);
		object->database_id.parts.database_id = 0xff;
		object->database_id.parts.database_index = 0xf;
		object->database_id.parts.type = 0xf;
		object->database_id.parts.index = 0xffff;
		object->loading = 0;
		object->loaded = 0;
	}
}

// FUNCTION: 0x4a6860
int get_ui_3d_object_loaded(UI_3D_OBJECT *object)
{
	if (object->loading == 1 && !object->loaded)
	{
		if (get_object_3d_database_loaded(object->database_id.number) == 1)
			object->loaded = 1;
	}
	return object->loaded;
}

// FUNCTION: 0x4a6890
void draw_ui_3d_object(UI_3D_OBJECT *object)
{
	VIEWPOINT object_viewpoint;
	VIEWPOINT centre;
	float view_angle;
	float ambient_intensity;
	float light_heading;
	float light_pitch;
	RGB_COLOUR light_colour;
	RGB_COLOUR ambient_colour;
	int valid;

	end_2d_rendering();
	light_pitch = -RAD(object->light_pitch);
	light_heading = -RAD(object->light_heading);
	ambient_intensity = 0.7f;
	ambient_colour.r = object->ambient_colour.r;
	ambient_colour.g = object->ambient_colour.g;
	ambient_colour.b = object->ambient_colour.b;
	ambient_colour.a = object->ambient_colour.a;
	light_colour.r = object->light_colour.r;
	light_colour.g = object->light_colour.g;
	light_colour.b = object->light_colour.b;
	light_colour.a = object->light_colour.a;
	set_3d_ambient_light(main_3d_env, ambient_colour, ambient_intensity);
	set_3d_main_light_with_angles(main_3d_env, light_colour, 1.0f, light_heading, light_pitch);
	set_4d_identity_matrix(&centre);
	if (object->centred)
	{
		OBJECT_3D_BOUNDS *bounds = get_object_3d_bounding_box(object->instance->scene_id);

		centre.position.x = -(bounds->xmin + bounds->xmax) * 0.5f;
		centre.position.y = 0.0f;
		centre.position.z = -(bounds->zmin + bounds->zmax) * 0.5f;
		centre.position.w = 1.0f;
	}
	get_4d_transformation_matrix(&object_viewpoint, RAD(object->heading), RAD(object->pitch), RAD(object->roll), object->x, object->y, object->z);
	get_4d_transformation_matrix(&vis_vp, RAD(object->camera_heading), RAD(object->camera_pitch), RAD(object->camera_roll), object->camera_x,
		object->camera_y, object->camera_z);
	view_angle = RAD(65.0f);
	valid = get_application_render_target_valid(0, RENDER_TARGET_MAIN);
	if (!valid)
		create_application_render_target(0, RENDER_TARGET_MAIN);
	set_application_render_target_drawable(0, RENDER_TARGET_MAIN, 1);
	set_application_render_target_viewpoint(0, RENDER_TARGET_MAIN, &vis_vp);
	set_application_render_target_subject_viewpoint(0, RENDER_TARGET_MAIN, &vis_vp);
	set_draw_area_to_ui_object(object->obj);
	set_application_render_target_view_angle(0, RENDER_TARGET_MAIN, view_angle, VIEW_ANGLE_MODE_4_3);
	update_render_target_system();
	if (object->reflection)
	{
		multiply_4d_matrix_matrix(&object->instance->vp, &centre, &object_viewpoint);
		object->instance->vp.yv.x = -object->instance->vp.yv.x;
		object->instance->vp.yv.y = -object->instance->vp.yv.y;
		object->instance->vp.yv.z = -object->instance->vp.yv.z;
		object->instance->vp.yv.w = -object->instance->vp.yv.w;
		object->instance->inside_out = 1;
		object->instance->translucency = 32;
		object->instance->translucent = 1;
		draw_application_3d_object_instance(object->instance);
		if (object->shadow_instance)
		{
			set_3d_ambient_light(main_3d_env, sys_col_black, 0.0f);
			set_3d_main_light_with_angles(main_3d_env, sys_col_black, 1.0f, light_heading, light_pitch);
			multiply_4d_matrix_matrix(&object->shadow_instance->vp, &centre, &object_viewpoint);
			object->shadow_instance->inside_out = 0;
			object->shadow_instance->translucency = 255;
			object->shadow_instance->translucent = 0;
			draw_application_3d_object_instance(object->shadow_instance);
			set_3d_ambient_light(main_3d_env, ambient_colour, ambient_intensity);
			set_3d_main_light_with_angles(main_3d_env, light_colour, 1.0f, light_heading, light_pitch);
		}
	}
	multiply_4d_matrix_matrix(&object->instance->vp, &centre, &object_viewpoint);
	object->instance->inside_out = 0;
	object->instance->translucency = object->translucency;
	object->instance->translucent = object->translucent;
	draw_application_3d_object_instance(object->instance);
	if (!valid)
		destroy_application_render_target(0, RENDER_TARGET_MAIN);
	reset_draw_area();
	update_render_target_system();
	if (!begin_2d_rendering())
	{
#line 551 "\fr3\source\ui\ui_3d.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to resume 2d scene for the UI");
	}
	if (object->draw_function)
		object->draw_function(object);
}

// FUNCTION: 0x4a6c40
void update_ui_3d_object(UI_3D_OBJECT *object)
{
	if (fn_get_ui_object_drawable[object->obj->type](object->obj))
	{
		if (object->instance)
			draw_ui_3d_object(object);
		else if (get_ui_3d_object_loaded(object) == 1)
			create_ui_3d_object_instances(object);
	}
}

// FUNCTION: 0x4a6c80
void ui_3d_object_draw_function(UI_OBJECT *obj, int arg)
{
	update_ui_3d_object((UI_3D_OBJECT *)fn_get_ui_object_item_number2[obj->type](obj));
}

// FUNCTION: 0x4a6c90
void reset_ui_3d_object(UI_3D_OBJECT *object)
{
	unload_ui_3d_object(object);
	object->database_id.parts.database_id = 0xff;
	object->database_id.parts.database_index = 0xf;
	object->database_id.parts.type = 0xf;
	object->database_id.parts.index = 0xffff;
	object->loading = 0;
	object->loaded = 0;
	object->instance = 0;
	object->shadow_instance = 0;
	object->is_car = 0;
	safe_sprintf(object->name, sizeof(object->name), "");
	object->loaded_function = 0;
	object->car = 0;
	object->livery = 0;
	object->x = 0.0f;
	object->y = 0.0f;
	object->z = 0.0f;
	object->heading = 0.0f;
	object->pitch = 0.0f;
	object->roll = 0.0f;
	object->camera_x = 0.0f;
	object->camera_y = 0.0f;
	object->camera_z = 0.0f;
	object->camera_heading = 0.0f;
	object->camera_pitch = 0.0f;
	object->camera_roll = 0.0f;
	object->ambient_colour.r = 0x80;
	object->ambient_colour.g = 0x80;
	object->ambient_colour.b = 0x8c;
	object->ambient_colour.a = 0xff;
	object->light_colour.r = 0xc0;
	object->light_colour.g = 0xc0;
	object->light_colour.b = 0xc0;
	object->light_colour.a = 0xff;
	object->translucent = 0;
	object->translucency = 0xff;
	object->reflection = 1;
	object->light_pitch = 85.0f;
	object->light_heading = 30.0f;
	object->centred = 1;
}

// FUNCTION: 0x4a6dd0
void set_ui_3d_object_name(UI_3D_OBJECT *object, char *name, int is_car, int use_misc_database)
{
	object->use_misc_database = use_misc_database;
	if (!object->use_misc_database)
	{
		if (strcmp(object->name, name) != 0)
		{
			safe_sprintf(object->name, sizeof(object->name), name);
			object->is_car = is_car;
			load_ui_3d_object(object);
		}
	}
	else
	{
		safe_sprintf(object->name, sizeof(object->name), name);
		object->is_car = is_car;
		object->loading = 1;
		object->loaded = 1;
	}
}

// FUNCTION: 0x4a6e40
void set_ui_3d_object_path(UI_3D_OBJECT *object, char *path)
{
	safe_sprintf(object->path, sizeof(object->path), path);
}

// FUNCTION: 0x4a6e60
void set_ui_3d_object_loaded_function(UI_3D_OBJECT *object, void (*function)(UI_3D_OBJECT *object))
{
	object->loaded_function = function;
}

// FUNCTION: 0x4a6e70
void set_ui_3d_object_draw_function(UI_3D_OBJECT *object, void (*function)(UI_3D_OBJECT *object))
{
	object->draw_function = function;
}

// FUNCTION: 0x4a6e80
void set_ui_3d_object_car(UI_3D_OBJECT *object, struct DATABASE_CAR_STRUCT *car)
{
	object->car = car;
}

// FUNCTION: 0x4a6e90
void ui_3d_stub_4a6e90(void)
{
}

// FUNCTION: 0x4a6ea0
void set_ui_3d_object_ambient_colour(UI_3D_OBJECT *object, int r, int g, int b, int a)
{
	object->ambient_colour.r = r;
	object->ambient_colour.g = g;
	object->ambient_colour.b = b;
	object->ambient_colour.a = a;
}

// FUNCTION: 0x4a6ed0
void set_ui_3d_object_light_colour(UI_3D_OBJECT *object, int r, int g, int b, int a)
{
	object->light_colour.r = r;
	object->light_colour.g = g;
	object->light_colour.b = b;
	object->light_colour.a = a;
}

// FUNCTION: 0x4a6f00
void set_ui_3d_object_translucency(UI_3D_OBJECT *object, int translucent, int translucency)
{
	object->translucent = translucent;
	object->translucency = translucency;
}

// FUNCTION: 0x4a6f10
void set_ui_3d_object_reflection(UI_3D_OBJECT *object, int reflection)
{
	object->reflection = reflection;
}

// FUNCTION: 0x4a6f20
void set_ui_3d_object_light_heading(UI_3D_OBJECT *object, float heading)
{
	object->light_heading = heading;
}

// FUNCTION: 0x4a6f40
void set_ui_3d_object_light_pitch(UI_3D_OBJECT *object, float pitch)
{
	object->light_pitch = pitch;
}

// FUNCTION: 0x4a6f60
void set_ui_3d_object_centred(UI_3D_OBJECT *object, int centred)
{
	object->centred = centred;
}
