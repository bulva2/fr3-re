/* \fr3\source\app3d\app3d.c: the 3D side of the game as a whole: the lights, the lists of the cars and the other objects in
   the world, and which of them each view shows. Original range 0x514770-0x5165fe. Names are from FR2's app3d.c where it has
   them. */

#include <string.h>
#include <math.h>
#include <app3d.h>
#include <drafting.h>
#include <efftex.h>
#include <ent_data.h>
#include <entity.h>
#include <fontsys.h>
#include <fpu.h>
#include <frametime.h>
#include <gamepool.h>
#include <misc3d.h>
#include <obj3d.h>
#include <safemem.h>
#include <screen.h>
#include <ui_sys.h>
#include <3drelist.h>

#define PI 3.14159265359
#define RAD(angle) ((angle) * PI / 180.0)
#define GAME_POOL_3D 3
#define MAX_APPLICATION_MISC_OBJECTS 1024
#define NUM_SHADOW_TEXTURES 4

/* How much room one kind of list needs. */
typedef struct
{
	int unknown_0;
	int count;
	int unknown_8[3];
	int size;
	int unknown_18;
} LIST_REQUEST;

/* A light of a car, relative to the car. */
typedef struct
{
	VECTOR position;
	VECTOR face;
	int unknown_20[4];
	FLOAT_COLOUR colour;
} CAR_LIGHT_SOURCE;

typedef struct CAR_LIGHT_STRUCT
{
	CAR_LIGHT_SOURCE *light;
	int flare;
	struct CAR_LIGHT_STRUCT *next;
} CAR_LIGHT;

/* The objects in one square of the world. */
typedef struct
{
	int number_of_objects;
	OBJECT_3D_INSTANCE ***objects;
} MISC_OBJECT_SECTOR;

extern int main_screen;
extern int application_video_width;
extern int application_video_height;
extern int current_object_3d_shadow_height;
extern int current_object_3d_shadow_width;
extern int application_model_detail;
extern RGB_COLOUR sys_col_white;
extern RGB_COLOUR sys_col_black;

extern void *create_texture_list(MEMORY_POOL pool, int a, int b, int c);
extern void reset_texture_list(void *list);
extern void merge_texture_lists(void *list, LIST_REQUEST *request);
extern void set_active_screen(int screen);
extern void clear_render_target(RGB_COLOUR colour);
extern void draw_texture_rectangle(float x1, float y1, float x2, float y2, RGB_COLOUR colour, void *texture);
extern int begin_2d_rendering(void);
extern void end_2d_rendering(void);
extern void vector_xyzw_interpolate_function(void *result, void *a, void *b, float t);
extern double vector_xyz_sqr_range(VECTOR *a, VECTOR *b);
extern void vector_xyz_normalise_function(VECTOR *result, VECTOR *vector);
extern void set_3d_viewpoint(void *env, VIEWPOINT *vp);
extern void set_3d_viewport(void *env, float x1, float y1, float x2, float y2);
extern void set_3d_view_distances(void *env, float a, float b, float c, float d);
extern void set_3d_origin(void *env, float x, float y);
extern void set_3d_viewcone(void *env, float width, float height, float width_view_angle, float height_view_angle, int flags);
extern void set_3d_lightmode(void *env, int x);
extern void set_3d_fogmode(void *env, int mode);
extern void set_3d_fog_distances(void *env, float near_distance, float far_distance);
extern void initialise_3d_system(void);
extern void set_minimum_scene_approximation_number(int x);
extern int get_scene_approximation_number(int object, float distance);
extern int get_object_3d_scene_ptr(int id);
extern int get_object_3d_opaque_texture_list(OBJECT_3D_INSTANCE *instance, int id, int *count);
extern int get_object_3d_translucent_texture_list(OBJECT_3D_INSTANCE *instance, int id, int *count);
extern int get_object_3d_shadow_texture_list(OBJECT_3D_INSTANCE *instance, int id, int *count);
extern void set_object_3d_instance_relative_position(OBJECT_3D_INSTANCE *instance);
extern int get_object_3d_instance_visibility(OBJECT_3D_INSTANCE *instance);
extern int get_object_3d_shadow_bounding_box(int id);
extern int begin_rendering_system(void);
extern void end_rendering_system(void);
extern void insert_object_into_3d_scene(OBJECT_3D_INSTANCE *instance);
extern void draw_3d_scene(int x);
extern void initialise_3d_environment_map_textures(int a, int width, int height);
extern void initialise_3d_shadow_textures(int a, int width, int height);
extern void deinitialise_3d_shadow_textures(void);
extern void begin_3d_render_textures_stub(void);
extern void end_3d_render_textures_stub(void);
extern void *get_3d_mirror_texture(int player_index);
extern int get_3d_shadow_texture(int x);
extern void preload_instance_3d_textures(OBJECT_3D_INSTANCE *instance);
extern void reset_3d_flare_list_system(void);
extern void set_current_3d_flare_list(void *flare_list);
extern void draw_3d_shadow(OBJECT_3D_INSTANCE *instance, int shadow_index, VECTOR *light_direction, float a, float b, int visible);
extern void begin_3d_shadows(VIEWPOINT *vp);
extern void end_3d_shadows(void);
extern int get_track_system_track_loaded(void);
extern LIST_REQUEST *get_track_translucent_texture_list(void);
extern int get_track_sector_grid_width(void);
extern int get_track_sector_grid_height(void);
extern int get_track_sector_indices_from_position(float x, float z, int *column, int *row);
extern object_3d_id_number get_track_objects_id(void);
extern float get_track_sector_size(void);
extern RGB_COLOUR get_track_fog_colour(void);
extern VECTOR get_track_light_direction(void);
extern RGB_COLOUR get_track_light_ambient_colour(void);
extern RGB_COLOUR get_track_light_diffuse_colour(void);
extern float get_track_car_headlight_strength(void);
extern void track_texture_list_stub_464bb0(void *list);
extern SCENE_LIGHT *get_track_light_from_position(VECTOR *position);
extern float get_car_track_shadow_strength(OBJECT_3D_INSTANCE *instance);
extern float get_car_track_shadow_height_strength_factor(OBJECT_3D_INSTANCE *instance);
extern int get_car_track_shadow_dimensions(OBJECT_3D_INSTANCE *instance, float *radius, float *height, float *x, float *y);
extern void initialise_particle_system(void);
extern void deinitialise_particle_system(void);
extern void update_particle_system(float delta_time, VECTOR *a, VECTOR *b);
extern void initialise_snow(int number);
extern void deinitialise_snow(void);
extern void update_snow(int number, VECTOR **positions, float delta_time);
extern void initialise_sparks(void);
extern void update_sparks(float delta_time);
extern void initialise_leaves(void);
extern void set_leaf_trail_density(float x);
extern void update_leaf_areas(VECTOR **positions, int number, float delta_time);
extern void update_leaf_trail(float delta_time);
extern void initialise_tyremark_system(int x);
extern void reset_tyremark_system(int x);
extern int get_subject_body_visible_with_camera(ENTITY *camera_en, ENTITY *en);
extern int get_camera_follows_subject(ENTITY *camera_en, ENTITY *en);
extern OBJECT_3D_INSTANCE *construct_game_3d_object(int pool, int id);
extern void destruct_game_3d_object(int pool, OBJECT_3D_INSTANCE *instance);
extern void initialise_debug_3d_database_system(void);
extern void reset_unused_draw_settings(void);
extern void get_director_camera_positions(ENTITY *session, VECTOR **positions, int number);
extern void scan_entity_3d_objects(void);
extern void draw_hud(void);
extern long __stdcall RegFlushKey(void *key);

void *application_name_box_graphic = 0;
TEXTURE *application_unread_texture = 0;

OBJECT_3D_INSTANCE *application_misc_objects[MAX_APPLICATION_MISC_OBJECTS];
CAR_3D_STATE application_car_objects[MAX_APPLICATION_CAR_OBJECTS];
VIEWPOINT vis_vp;
APPLICATION_RENDER_SETTINGS application_render_setting_table[MAX_PLAYERS][NUM_APPLICATION_RENDER_TARGETS];
int application_misc_object_sector_height;
int application_misc_object_sector_width;
OBJECT_3D_INSTANCE ***application_misc_object_sector_objects;
float application_misc_sector_size;
MISC_OBJECT_SECTOR *misc_object_sectors;
void *application_car_shadows;
void *application_translucent_textures;
int number_of_application_car_objects;
int number_of_application_misc_objects;
void *application_misc_object_textures;
void *main_3d_env;

void initialise_application_render_textures(void);
void create_misc_object_sectors(void);
void destroy_misc_object_sectors(void);
MISC_OBJECT_SECTOR *get_misc_object_sector(float x, float z);
void set_application_render_states(void *env, float x, float y, float width, float height, float original_width,
	float original_height, float width_viewangle, float height_viewangle);
void scan_application_car_object_light_flares(APPLICATION_RENDER_SETTINGS *render_info, ENTITY *en, OBJECT_3D_INSTANCE *inst3d);
void draw_application_mirror_textures(void);
void set_application_3d_environment_settings(APPLICATION_RENDER_SETTINGS *render_info, int viewcone_approx);

#include <3denvset.h>
#include <flares.h>
#include <matrix.h>
#include <d3dwrap.h>
#include <parteff.h>

// FUNCTION: 0x514770
void initialise_application_3d_system(void)
{
	int render_screen_width;
	int render_screen_height;
	RGB_COLOUR light_colour;

	application_translucent_textures = create_texture_list(get_game_memory_pool(GAME_POOL_3D), 64, 64, 0);
	application_misc_object_textures = create_texture_list(get_game_memory_pool(GAME_POOL_3D), 128, 128, 0);
	application_car_shadows = create_texture_list(get_game_memory_pool(GAME_POOL_3D), 6, 6, 0);
	set_active_screen(main_screen);
	render_screen_width = get_screen_width(main_screen);
	render_screen_height = get_screen_height(main_screen);
	initialise_3d_system();
	reset_unused_draw_settings();
	initialise_application_sector_scan_table();
	reset_application_render_targets();
	initialise_misc_3d_database_system();
	initialise_debug_3d_database_system();
	load_misc_3d_database();
	initialise_application_render_textures();
	initialise_timer();
	update_frame_time();
	set_active_screen(main_screen);
	get_4d_transformation_matrix(&vis_vp, 0.0f, 0.0f, 0.0f, 1024.0f, 8.4f, 1024.0f);
	main_3d_env = create_3d_environment(get_game_memory_pool(GAME_POOL_3D));
	initialise_tyremark_system(45);
	initialise_light_flares();
	initialise_application_drafting_effect();
	light_colour.r = 104;
	light_colour.g = 110;
	light_colour.b = 114;
	light_colour.a = 0;
	set_3d_ambient_light(main_3d_env, light_colour, 1.5f);
	light_colour.r = 144;
	light_colour.g = 144;
	light_colour.b = 129;
	light_colour.a = 0;
	set_3d_main_light_with_angles(main_3d_env, light_colour, 1.0f, (float)RAD(25.0), (float)RAD(60.0));
	set_3d_lightmode(main_3d_env, 1);
	set_3d_viewport(main_3d_env, 0.0f, 0.0f, render_screen_width - 0.001f, render_screen_height - 0.001f);
	set_3d_view_distances(main_3d_env, 4000.0f, 0.25f, 1.0f, 0.0f);
	set_3d_origin(main_3d_env, (float)(render_screen_width / 2), (float)(render_screen_height / 2));
	set_3d_fogmode(main_3d_env, 2);
	set_3d_fog_distances(main_3d_env, 50.0f, 750.0f);
	light_colour.r = 192;
	light_colour.g = 192;
	light_colour.b = 200;
	light_colour.a = 255;
	set_3d_fog_colour(main_3d_env, light_colour);
	set_3d_active_environment(main_3d_env);
	set_active_screen(main_screen);
	load_particle_effect_include_file("effects\\include.inc");
}

// FUNCTION: 0x5149d0
void deinitialise_application_3d_system(void)
{
	deinitialise_light_flares();
	deinitialise_3d_shadow_textures();
}

// FUNCTION: 0x5149e0
void build_application_dynamic_object_lists(void)
{
	int car;
	LIST_REQUEST shadow_request;
	int loop;
	int count;
	float height_viewangle;
	float width_viewangle;
	LIST_REQUEST misc_request;
	LIST_REQUEST car_request;
	int misc;
	OBJECT_3D_INSTANCE **instances;

	application_name_box_graphic = get_texture_graphic_from_filename("GRAPHICS\\GAME\\COMMON\\BUTTON.PSD");
	number_of_application_car_objects = 0;
	number_of_application_misc_objects = 0;
	scan_entity_3d_objects();
	create_misc_object_sectors();
	reset_texture_list(application_misc_object_textures);
	reset_texture_list(application_translucent_textures);
	reset_texture_list(application_car_shadows);
	for (count = 0; count < number_of_application_car_objects; count++)
	{
		car_request.size = get_object_3d_translucent_texture_list(application_car_objects[count].inst3d, application_car_objects[count].inst3d->scene_id,
			&car_request.count);
		merge_texture_lists(application_translucent_textures, &car_request);
	}
	for (misc = 0; misc < number_of_application_misc_objects; misc++)
	{
		misc_request.size = get_object_3d_opaque_texture_list(application_misc_objects[misc], application_misc_objects[misc]->scene_id,
			&misc_request.count);
		merge_texture_lists(application_misc_object_textures, &misc_request);
		misc_request.size = get_object_3d_translucent_texture_list(application_misc_objects[misc], application_misc_objects[misc]->scene_id,
			&misc_request.count);
		merge_texture_lists(application_translucent_textures, &misc_request);
	}
	track_texture_list_stub_464bb0(application_misc_object_textures);
	merge_texture_lists(application_translucent_textures, get_track_translucent_texture_list());
	for (car = 0; car < number_of_application_car_objects; car++)
	{
		shadow_request.size = get_object_3d_shadow_texture_list(application_car_objects[car].inst3d, application_car_objects[car].inst3d->scene_id,
			&shadow_request.count);
		for (loop = 0; loop < shadow_request.count; loop++)
			merge_texture_lists(application_car_shadows, &shadow_request);
	}
	d3dwrap_stub_41e210();
	width_viewangle = 70.0f;
	height_viewangle = (float)atan((float)tan(RAD(width_viewangle) * 0.5) * 0.75f) * 2.0f;
	width_viewangle = (float)RAD(width_viewangle);
	instances = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_3D),
		number_of_application_car_objects * sizeof(OBJECT_3D_INSTANCE *), 0);
	memset(instances, 0, number_of_application_car_objects * sizeof(OBJECT_3D_INSTANCE *));
	for (count = 0; count < number_of_application_car_objects; count++)
	{
		instances[count] = construct_game_3d_object(GAME_POOL_3D, application_car_objects[count].inst3d->scene_id);
		instances[count]->vp.position.x = 0.0f;
		instances[count]->vp.position.y = 0.0f;
		instances[count]->vp.position.z = 2.0f;
		instances[count]->vp.position.w = 0.0f;
	}
	set_3d_viewpoint(main_3d_env, &vis_vp);
	set_3d_view_distances(main_3d_env, 100.0f, 1.0f, 1.0f, 0.0f);
	get_4d_transformation_matrix(&vis_vp, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
	set_3d_active_environment(main_3d_env);
	set_application_render_states(main_3d_env, 0.0f, 0.0f, (float)application_video_width, (float)application_video_height, (float)application_video_width,
		(float)application_video_height, width_viewangle, height_viewangle);
	for (loop = 0; loop < 10; loop++)
	{
		reset_3d_scene_render_list_system();
		set_current_3d_render_list(create_3d_scene_render_list());
		set_minimum_scene_approximation_number(loop);
		if (begin_rendering_system())
		{
			for (count = 0; count < number_of_application_car_objects; count++)
				insert_object_into_3d_scene(instances[count]);
			draw_3d_scene(1);
			end_rendering_system();
		}
	}
	for (loop = 0; loop < number_of_application_car_objects; loop++)
	{
		destruct_game_3d_object(GAME_POOL_3D, instances[loop]);
		instances[loop] = 0;
	}
	safe_free(get_game_memory_pool(GAME_POOL_3D), instances);
	clear_render_target(sys_col_black);
	set_minimum_scene_approximation_number(0);
	RegFlushKey((void *)0x80000000);
	RegFlushKey((void *)0x80000001);
}

// FUNCTION: 0x514d30
void deinitialise_application_misc_objects(void)
{
	destroy_misc_object_sectors();
}

// FUNCTION: 0x514d40
void update_application_dynamic_objects(float delta_time)
{
	int count;
	float phase_time = delta_time;
	double blend_time = delta_time;

	blend_time *= 10.0;
	delta_time = (float)blend_time;
	if (!OBJECT_3D_ID_VALID(get_track_objects_id()))
		return;
	for (count = 0; count < number_of_application_car_objects; count++)
	{
		CAR_3D_STATE *car = &application_car_objects[count];
		SCENE_LIGHT *scene_light = get_track_light_from_position(&car->inst3d->vp.position);

		if (scene_light != car->track_light)
		{
			RGB_COLOUR colour;

			if (car->light_blend != 0.0f)
				car->previous_light = car->light;
			else if (car->track_light)
				car->previous_light = *car->track_light;
			else
			{
				car->previous_light.direction = get_track_light_direction();
				colour = get_track_light_diffuse_colour();
				car->previous_light.colour.r = colour.r / 255.0f;
				car->previous_light.colour.g = colour.g / 255.0f;
				car->previous_light.colour.b = colour.b / 255.0f;
				car->previous_light.colour.a = colour.a / 255.0f;
				colour = get_track_light_ambient_colour();
				car->previous_light.ambient.r = colour.r / 255.0f;
				car->previous_light.ambient.g = colour.g / 255.0f;
				car->previous_light.ambient.b = colour.b / 255.0f;
				car->previous_light.ambient.a = colour.a / 255.0f;
			}
			car->track_light = scene_light;
			if (scene_light)
				car->next_light = *scene_light;
			else
			{
				car->next_light.direction = get_track_light_direction();
				colour = get_track_light_diffuse_colour();
				car->next_light.colour.r = colour.r / 255.0f;
				car->next_light.colour.g = colour.g / 255.0f;
				car->next_light.colour.b = colour.b / 255.0f;
				car->next_light.colour.a = colour.a / 255.0f;
				colour = get_track_light_ambient_colour();
				car->next_light.ambient.r = colour.r / 255.0f;
				car->next_light.ambient.g = colour.g / 255.0f;
				car->next_light.ambient.b = colour.b / 255.0f;
				car->next_light.ambient.a = colour.a / 255.0f;
			}
			car->light_blend = 1.0f;
		}
		if (car->light_blend != 0.0f)
		{
			car->light_blend -= delta_time;
			if (car->light_blend > 0.0f)
			{
				float t = 1.0f - car->light_blend;

				vector_xyzw_interpolate_function(&car->light.colour, &car->previous_light.colour, &car->next_light.colour, t);
				vector_xyzw_interpolate_function(&car->light.ambient, &car->previous_light.ambient, &car->next_light.ambient, t);
				vector_xyzw_interpolate_function(&car->light.direction, &car->previous_light.direction, &car->next_light.direction, t);
				vector_xyz_normalise_function(&car->light.direction, &car->light.direction);
			}
			else
			{
				car->light_blend = 0.0f;
				car->light = car->next_light;
			}
		}
		car->inst3d->light = car->light_blend == 0.0f ? car->track_light : &car->light;
		car->inst3d->lit = 0;
		if (car->inst3d->light)
			car->inst3d->lit = 1;
		car->phase -= phase_time;
		while (car->phase < 0.0f)
			car->phase += 1.0f;
	}
}

// FUNCTION: 0x5151a0
void initialise_application_effects(void)
{
	create_particle_texture_slots();
	initialise_particle_system();
	initialise_snow(MAX_PLAYERS);
	initialise_sparks();
	initialise_leaves();
	set_leaf_trail_density(1.0f);
}

// FUNCTION: 0x5151d0
void deinitialise_application_effects(void)
{
	deinitialise_particle_system();
	deinitialise_snow();
}

// FUNCTION: 0x5151e0
void update_application_effects(float delta_time)
{
	VECTOR *positions[MAX_PLAYERS];
	int player_index;
	ENTITY *session;

	for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
		positions[player_index] = 0;
	session = get_session_entity();
	if (session)
		get_director_camera_positions(session, positions, MAX_PLAYERS);
	update_particle_system(delta_time, positions[0], positions[1]);
	update_snow(MAX_PLAYERS, positions, delta_time);
	update_sparks(delta_time);
	update_leaf_areas(positions, MAX_PLAYERS, delta_time);
	update_leaf_trail(delta_time);
	update_drafting_speed_streaks(delta_time);
	update_boost_effect_time(delta_time);
}

// FUNCTION: 0x515270
void set_application_render_states(void *env, float x, float y, float width, float height, float original_width,
	float original_height, float width_viewangle, float height_viewangle)
{
	int render_screen_width = get_screen_width(main_screen);
	int render_screen_height = get_screen_height(main_screen);
	float new_width_viewangle = (float)atan((float)tan(width_viewangle * 0.5f) * 1.0f) * 2.0f;
	float new_height_viewangle = (float)atan((float)tan(height_viewangle * 0.5f) * 1.0f) * 2.0f;

	set_3d_viewport(env, x, y, x + width, y + height);
	set_3d_origin(env, render_screen_width * 0.5f + x, render_screen_height * 0.5f + y);
	set_3d_viewcone(env, width, height, new_width_viewangle, new_height_viewangle, 4);
}

// FUNCTION: 0x515360
void insert_car_object_into_application(ENTITY *en, OBJECT_3D_INSTANCE *instance, int cockpit_instance)
{
	int count;

	application_car_objects[number_of_application_car_objects].en = en;
	application_car_objects[number_of_application_car_objects].inst3d = instance;
	application_car_objects[number_of_application_car_objects].shadow_bounding_box = get_object_3d_shadow_bounding_box(instance->scene_id);
	application_car_objects[number_of_application_car_objects].light_blend = 0.0f;
	application_car_objects[number_of_application_car_objects].track_light = 0;
	application_car_objects[number_of_application_car_objects].phase = 0.0f;
	if (OBJECT_3D_ID_VALID(get_track_objects_id()))
		application_car_objects[number_of_application_car_objects].track_light = get_track_light_from_position(&instance->vp.position);
	if (application_car_objects[number_of_application_car_objects].track_light)
	{
		application_car_objects[number_of_application_car_objects].next_light =
		*application_car_objects[number_of_application_car_objects].track_light;
		application_car_objects[number_of_application_car_objects].light =
		*application_car_objects[number_of_application_car_objects].track_light;
	}
	for (count = 0; count < MAX_PLAYERS; count++)
		application_car_objects[number_of_application_car_objects].translucency[count] = 1.0f;
	preload_instance_3d_textures(instance);
	number_of_application_car_objects++;
}

// FUNCTION: 0x5154e0
void insert_misc_object_into_application(OBJECT_3D_INSTANCE *instance)
{
	application_misc_objects[number_of_application_misc_objects] = instance;
	preload_instance_3d_textures(instance);
	number_of_application_misc_objects++;
}

// FUNCTION: 0x515500
void rebuild_misc_object_sectors(void)
{
	destroy_misc_object_sectors();
	create_misc_object_sectors();
}

// FUNCTION: 0x515510
void set_application_car_object_translucency_value(ENTITY *en, int player_index, float translucency)
{
	int count;

	for (count = 0; count < number_of_application_car_objects; count++)
		if (application_car_objects[count].en == en)
		{
			application_car_objects[count].translucency[player_index] = translucency;
			return;
		}
}

// FUNCTION: 0x515570
void set_application_car_objects_translucency(int player_index)
{
	int count;
	int int_value;

	for (count = 0; count < number_of_application_car_objects; count++)
	{
		if (application_car_objects[count].translucency[player_index] < 1.0f)
		{
			int_value = (int)(application_car_objects[count].translucency[player_index] * 255.0f);
			application_car_objects[count].inst3d->translucency = int_value;
			application_car_objects[count].inst3d->translucent = 1;
		}
		else
		{
			application_car_objects[count].inst3d->translucency = 255;
			application_car_objects[count].inst3d->translucent = 0;
		}
	}
}

// FUNCTION: 0x515610
void assign_car_shadow_textures(APPLICATION_RENDER_SETTINGS *render_info)
{
	if (render_info->first_car)
	{
		int available[NUM_SHADOW_TEXTURES];
		int used[NUM_SHADOW_TEXTURES];
		int count;
		VIEW_CAR *car;

		for (count = 0; count < NUM_SHADOW_TEXTURES; count++)
		{
			used[count] = 0;
			available[count] = render_info->shadow_textures[count];
		}
		for (car = render_info->first_car; car; car = car->next)
		{
			int object;
			int size;

			insert_object_into_3d_scene(car->inst3d);
			car->inst3d->fixed_approximation = 0;
			object = get_object_3d_scene_ptr(car->inst3d->scene_id);
			size = get_scene_approximation_number(object, car->inst3d->approximation_distance);
			if (size < NUM_SHADOW_TEXTURES)
			{
				if (available[size] > 0)
				{
					available[size]--;
					used[size]++;
				}
				else
				{
					int found = 0;

					for (count = size; count >= 0; count--)
						if (!found && available[count] > 0)
						{
							found = 1;
							available[count]--;
							used[count]++;
						}
					if (!found)
						for (count = size + 1; count < NUM_SHADOW_TEXTURES; count++)
							if (!found && available[count] > 0)
							{
								available[count]--;
								used[count]++;
								car->inst3d->fixed_approximation = 1;
								car->inst3d->approximation = count;
								found = 1;
							}
				}
			}
		}
	}
}

// FUNCTION: 0x515740
void scan_application_car_objects_for_view(APPLICATION_RENDER_SETTINGS *render_info, int player, int render_target)
{
	int number_of_cars;
	int count;
	VIEW_CAR *last_car;
	VIEW_CAR *car = 0;
	VIEW_CAR *first_car = 0;

	render_info->first_car = 0;
	number_of_cars = 0;
	last_car = 0;
	for (count = 0; count < number_of_application_car_objects; count++)
	{
		int visibility_flag = 1 << (player * 2 + render_target);
		unsigned int flags = ((CAR_ENTITY *)application_car_objects[count].en->data)->visibility_flags;

		flags &= visibility_flag ^ 0xff;
		if (application_car_objects[count].inst3d->visible)
		{
			OBJECT_3D_INSTANCE *instance = application_car_objects[count].inst3d;

			set_object_3d_instance_relative_position(instance);
			get_object_3d_scene_ptr(instance->scene_id);
			if (get_object_3d_instance_visibility(instance) != 3)
			{
				int visible_from_camera = 1;

				if (render_info->camera_en && !get_subject_body_visible_with_camera(render_info->camera_en, application_car_objects[count].en))
					visible_from_camera = 0;
				flags |= (1 << (player * 2 + render_target));
				if (visible_from_camera)
				{
					VIEW_CAR *new_car = &render_info->view_cars[number_of_cars];

					new_car->next = 0;
					new_car->state = &application_car_objects[count];
					new_car->inst3d = instance;
					new_car->prev = 0;
					number_of_cars++;
					if (application_car_objects[count].en->type == ENTITY_TYPE_CAR)
						scan_application_car_object_light_flares(render_info, application_car_objects[count].en, instance);
					if (get_camera_follows_subject(render_info->camera_en, application_car_objects[count].en))
						last_car = new_car;
					else
					{
						if (!car)
						{
							car = new_car;
							first_car = new_car;
						}
						else if (new_car->inst3d->view_position.z > car->inst3d->view_position.z)
						{
							while (car->next)
							{
								if (new_car->inst3d->view_position.z < car->next->inst3d->view_position.z)
								{
									new_car->next = car->next;
									new_car->prev = car;
									car->next->prev = new_car;
									car->next = new_car;
									car = new_car;
									break;
								}
								car = car->next;
							}
							if (!car->next)
							{
								car->next = new_car;
								new_car->next = 0;
								new_car->prev = car;
								car = new_car;
							}
						}
						else
						{
							while (car->prev)
							{
								if (new_car->inst3d->view_position.z > car->prev->inst3d->view_position.z)
								{
									new_car->next = car;
									car->prev->next = new_car;
									new_car->prev = car->prev;
									car->prev = new_car;
									car = new_car;
									break;
								}
								car = car->prev;
							}
							if (!car->prev)
							{
								car->prev = new_car;
								new_car->next = car;
								new_car->prev = 0;
								first_car = new_car;
								car = new_car;
							}
						}
						render_info->first_car = first_car;
					}
				}
			}
		}
		((CAR_ENTITY *)application_car_objects[count].en->data)->visibility_flags = flags;
	}
	if (last_car)
	{
		last_car->next = render_info->first_car;
		if (render_info->first_car)
			render_info->first_car->prev = last_car;
		render_info->first_car = last_car;
	}
}

// FUNCTION: 0x515990
void scan_application_car_object_light_flares(APPLICATION_RENDER_SETTINGS *render_info, ENTITY *en, OBJECT_3D_INSTANCE *inst3d)
{
	VECTOR pos;
	VECTOR face;
	CAR_LIGHT *brake_light;
	float brake_strength;
	VECTOR offset;
	float headlight_strength = get_track_car_headlight_strength();
	RGB_COLOUR col;
	int r;
	CAR_LIGHT *headlight;
	int g;
	int b;
	CAR_LIGHT_SOURCE *light;

	brake_strength = headlight_strength > 0.2f ? headlight_strength : 0.2f;
	brake_strength = ((CAR_ENTITY *)en->data)->brake_light_strength * brake_strength;
	if (inst3d->translucent)
	{
		float factor = (int)inst3d->translucency / 255.0f;

		headlight_strength *= factor;
		brake_strength *= factor;
	}
	for (headlight = ((CAR_ENTITY *)en->data)->headlights; headlight; headlight = headlight->next)
	{
		light = headlight->light;
		pos = inst3d->vp.position;
		multiply_3d_matrix_vector(&offset, &inst3d->vp, &light->position);
		pos.x += offset.x;
		pos.y += offset.y;
		pos.z += offset.z;
		pos.w += offset.w;
		multiply_3d_matrix_vector(&face, &inst3d->vp, &light->face);
		float_to_int(light->colour.r * 255.0f * headlight_strength, &r);
		float_to_int(light->colour.g * 255.0f * headlight_strength, &g);
		float_to_int(light->colour.b * 255.0f * headlight_strength, &b);
		col.r = r;
		col.g = g;
		col.b = b;
		col.a = 255;
		add_light_flare(2, &pos, &face, col, 1.2f, headlight->flare);
	}

	{
		CAR_LIGHT *rear_light;

		for (rear_light = ((CAR_ENTITY *)en->data)->rear_lights; rear_light; rear_light = rear_light->next)
		{
			light = rear_light->light;
			pos = inst3d->vp.position;
			multiply_3d_matrix_vector(&offset, &inst3d->vp, &light->position);
			pos.x += offset.x;
			pos.y += offset.y;
			pos.z += offset.z;
			pos.w += offset.w;
			multiply_3d_matrix_vector(&face, &inst3d->vp, &light->face);
			float_to_int(light->colour.r * 255.0f * headlight_strength, &r);
			float_to_int(light->colour.g * 255.0f * headlight_strength, &g);
			float_to_int(light->colour.b * 255.0f * headlight_strength, &b);
			col.r = r;
			col.g = g;
			col.b = b;
			col.a = 255;
			add_light_flare(3, &pos, &face, col, 0.3f, rear_light->flare);
		}
	}
	for (brake_light = ((CAR_ENTITY *)en->data)->brake_lights; brake_light; brake_light = brake_light->next)
	{
		light = brake_light->light;
		pos = inst3d->vp.position;
		multiply_3d_matrix_vector(&offset, &inst3d->vp, &light->position);
		pos.x += offset.x;
		pos.y += offset.y;
		pos.z += offset.z;
		pos.w += offset.w;
		multiply_3d_matrix_vector(&face, &inst3d->vp, &light->face);
		col.r = (unsigned char)(light->colour.r * 255.0f * brake_strength);
		col.g = (unsigned char)(light->colour.g * 255.0f * brake_strength);
		col.b = (unsigned char)(light->colour.b * 255.0f * brake_strength);
		col.a = 255;
		add_light_flare(3, &pos, &face, col, 0.3f, brake_light->flare);
	}

}

// FUNCTION: 0x515d50
int app3d_stub_515d50(void)
{
	return 0;
}

// FUNCTION: 0x515d60
void set_application_unread_texture(TEXTURE *texture)
{
	application_unread_texture = texture;
}

// FUNCTION: 0x515d70
TEXTURE *get_application_unread_texture(void)
{
	return application_unread_texture;
}

// FUNCTION: 0x515d80
void draw_application_2d_scene(void)
{
	set_3d_viewport(main_3d_env, 0.0f, 0.0f, (float)get_screen_width(main_screen), (float)get_screen_height(main_screen));
	set_3d_active_environment(main_3d_env);
	if (begin_2d_rendering())
	{
		draw_application_mirror_textures();
		draw_hud();
		end_2d_rendering();
	}
}

// FUNCTION: 0x515df0
void draw_application_mirror_textures(void)
{
	int player_index;

	for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
	{
		APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][RENDER_TARGET_MIRROR];

		if (render_info->valid && render_info->drawable)
		{
			void *texture = get_3d_mirror_texture(player_index);

			if (texture)
				draw_texture_rectangle(render_info->x1, render_info->y1, render_info->x2, render_info->y2, sys_col_white, texture);
		}
	}
}

// FUNCTION: 0x515e50
void reset_application_3d_scene(void)
{
	reset_3d_scene_render_list_system();
	reset_3d_flare_list_system();
	if (get_track_system_track_loaded())
	{
		RGB_COLOUR colour = get_track_fog_colour();

		if (colour.a)
		{
			set_3d_fog_colour(main_3d_env, colour);
			set_3d_fogmode(main_3d_env, 1);
			return;
		}
	}
	set_3d_fogmode(main_3d_env, 2);
}

// FUNCTION: 0x515ec0
void update_render_target_system(void)
{
	reset_application_3d_scene();
	update_environment_map_render_targets();
	update_application_render_targets();
}

// FUNCTION: 0x515ed0
void draw_application_create_car_lists(void)
{
	int player_index;

	for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
	{
		int render_target;

		set_application_car_objects_translucency(player_index);
		for (render_target = 0; render_target < NUM_APPLICATION_RENDER_TARGETS; render_target++)
		{
			APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

			if (render_info->valid && render_info->drawable)
			{
				switch (render_target)
				{
					case RENDER_TARGET_MAIN:
					case RENDER_TARGET_MIRROR:
						set_application_3d_environment_settings(render_info, 4);
						set_current_3d_flare_list(render_info->flare_list);
						scan_application_car_objects_for_view(render_info, player_index, render_target);
						break;
				}
			}
		}
	}
}

// FUNCTION: 0x515f60
void process_shadows(void)
{
	int count;
	VIEWPOINT shadow_matrix;
	VECTOR light_direction;
	float xmax;
	float zmax;
	float distance;

	if (!get_3d_shadow_texture(0))
		return;
	light_direction = get_track_light_direction();
	for (count = 0; count < number_of_application_car_objects; count++)
	{
		float x;
		float y;
		OBJECT_3D_INSTANCE *instance;

		if (application_car_objects[count].shadow_index == -1)
			continue;
		instance = application_car_objects[count].inst3d;
		if (get_car_track_shadow_dimensions(instance, &xmax, &zmax, &x, &y))
		{
			float height_viewangle;

			distance = xmax / (float)tan(RAD(22.5));
			height_viewangle = (float)atan(zmax / distance) * 2.0f;
			get_4d_transformation_matrix(&shadow_matrix, 0.0f, (float)RAD(90.0), 0.0f, 0.0f, 0.0f, 0.0f);
			shadow_matrix.position.x = -x;
			shadow_matrix.position.y = -y;
			shadow_matrix.position.z = distance;
			shadow_matrix.position.w = 1.0f;
			set_3d_view_distances(main_3d_env, 100.0f, 0.01f, 1.0f, 0.0f);
			set_3d_viewport(main_3d_env, 0.0f, 0.0f, current_object_3d_shadow_width - 0.5f, current_object_3d_shadow_height - 0.5f);
			set_3d_viewcone(main_3d_env, (float)current_object_3d_shadow_width, (float)current_object_3d_shadow_height, (float)RAD(45.0), height_viewangle, 4);
			set_3d_active_environment(main_3d_env);
			if (begin_rendering_system())
			{
				begin_3d_shadows(&shadow_matrix);
				draw_3d_shadow(instance, application_car_objects[count].shadow_index, &light_direction, get_car_track_shadow_strength(instance),
					get_car_track_shadow_height_strength_factor(instance), application_car_objects[count].visible);
				end_3d_shadows();
				end_rendering_system();
			}
		}
	}
}

// FUNCTION: 0x516120
void initialise_application_render_textures(void)
{
	begin_3d_render_textures_stub();
	switch (application_model_detail)
	{
		case 0:
		case 1:
			initialise_3d_environment_map_textures(2, 128, 128);
			break;
		case 2:
		default:
			initialise_3d_environment_map_textures(2, 256, 256);
			break;
	}
	initialise_3d_shadow_textures(4, 128, 128);
	end_3d_render_textures_stub();
}

// FUNCTION: 0x516170
void initialise_application_tyremarks(void)
{
	reset_tyremark_system(800);
}

// FUNCTION: 0x516180
void set_application_3d_environment_settings(APPLICATION_RENDER_SETTINGS *render_info, int viewcone_approx)
{
	if (!render_info->valid)
		return;
	set_3d_view_distances(main_3d_env, 4000.0f, render_info->distance_factor, 1.0f, 0.0f);
	set_3d_viewport(main_3d_env, render_info->viewport_x1, render_info->viewport_y1, render_info->viewport_x2 - 0.001f,
		render_info->viewport_y2 - 0.001f);
	set_3d_viewcone(main_3d_env, render_info->viewport_x2 - render_info->viewport_x1,
		render_info->viewport_y2 - render_info->viewport_y1, render_info->width_view_angle, render_info->height_view_angle,
		viewcone_approx);
	set_3d_viewpoint(main_3d_env, &render_info->vp);
	set_3d_active_environment(main_3d_env);
}

// FUNCTION: 0x516220
void create_misc_object_sectors(void)
{
	int loop;
	MISC_OBJECT_SECTOR *sector;
	int count;
	int size;
	int size2;
	int number;

	if (!number_of_application_misc_objects)
		return;
	application_misc_sector_size = get_track_sector_size();
	application_misc_object_sector_width = get_track_sector_grid_width();
	application_misc_object_sector_height = get_track_sector_grid_height();
	size = application_misc_object_sector_height * application_misc_object_sector_width * sizeof(MISC_OBJECT_SECTOR);
	misc_object_sectors = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_3D), size, 0);
	memset(misc_object_sectors, 0, size);
	number = 0;
	for (count = 0; count < number_of_application_misc_objects; count++)
	{
		float x1 = application_misc_objects[count]->vp.position.x;
		float z1 = application_misc_objects[count]->vp.position.z;

		sector = get_misc_object_sector(x1, z1);
		if (sector)
		{
			sector->number_of_objects++;
			number++;
		}
	}
	size2 = number * sizeof(OBJECT_3D_INSTANCE **);
	application_misc_object_sector_objects = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_3D), size2, 0);
	memset(application_misc_object_sector_objects, 0, size2);
	{
		OBJECT_3D_INSTANCE ***objects = application_misc_object_sector_objects;

		for (loop = 0; loop < application_misc_object_sector_width * application_misc_object_sector_height; loop++)
		{
			if (misc_object_sectors[loop].number_of_objects)
			{
				misc_object_sectors[loop].objects = objects;
				objects += misc_object_sectors[loop].number_of_objects;
				misc_object_sectors[loop].number_of_objects = 0;
			}
		}
	}
	for (loop = 0; loop < number_of_application_misc_objects; loop++)
	{
		float x2 = application_misc_objects[loop]->vp.position.x;
		float z2 = application_misc_objects[loop]->vp.position.z;

		sector = get_misc_object_sector(x2, z2);
		if (sector)
		{
			sector->objects[sector->number_of_objects] = application_misc_objects + loop;
			sector->number_of_objects += 1;
		}
	}
}

// FUNCTION: 0x516380
void destroy_misc_object_sectors(void)
{
	if (misc_object_sectors)
	{
		safe_free(get_game_memory_pool(GAME_POOL_3D), misc_object_sectors);
		misc_object_sectors = 0;
	}
	if (application_misc_object_sector_objects)
	{
		safe_free(get_game_memory_pool(GAME_POOL_3D), application_misc_object_sector_objects);
		application_misc_object_sector_objects = 0;
	}
}

// FUNCTION: 0x5163f0
void scan_misc_object_sectors(APPLICATION_RENDER_SETTINGS *render_info)
{
	int column;
	int row;
	int z;
	VECTOR *scan_origin;
	int x;

	if (!misc_object_sectors)
		return;
	scan_origin = get_render_target_scan_origin(render_info);
	if (!get_track_sector_indices_from_position(scan_origin->x, scan_origin->z, &column, &row))
		return;
	for (z = -render_info->sector_scan_radius / 4; z <= render_info->sector_scan_radius / 4; z++)
		for (x = -render_info->sector_scan_radius / 4; x <= render_info->sector_scan_radius / 4; x++)
		{
			int sector_x = x + column;
			int sector_z = z + row;

			if (sector_x >= 0 && sector_x < application_misc_object_sector_width && sector_z >= 0 &&
				sector_z < application_misc_object_sector_height)
			{
				int loop;
				MISC_OBJECT_SECTOR *sector = &misc_object_sectors[sector_z * application_misc_object_sector_width + sector_x];

				for (loop = 0; loop < sector->number_of_objects; loop++)
				{
					if ((*sector->objects[loop])->visible)
					{
						double sqr_range = vector_xyz_sqr_range(&render_info->vp.position, &(*sector->objects[loop])->vp.position);

						if (sqr_range < 150.0 * 150.0)
						{
							float range = (float)sqrt(sqr_range);

							if (range < 100.0f)
							{
								(*sector->objects[loop])->translucent = 0;
								(*sector->objects[loop])->translucency = 255;
							}
							else
							{
								range -= 100.0f;
								range = (float)(range * 0.02);
								(*sector->objects[loop])->translucent = 1;
								(*sector->objects[loop])->translucency = 255 - (int)(range * 255.0f);
							}
							insert_object_into_3d_scene(*sector->objects[loop]);
						}
					}
				}
			}
		}
}

// FUNCTION: 0x5165c0
MISC_OBJECT_SECTOR *get_misc_object_sector(float x, float z)
{
	int column;
	int row;

	if (get_track_sector_indices_from_position(x, z, &column, &row))
		return &misc_object_sectors[row * application_misc_object_sector_width + column];
	return 0;
}
