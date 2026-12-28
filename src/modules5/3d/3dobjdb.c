/* \modules5\3d\3dobjdb.c: loads the databases of 3d objects (the scenes, their geometry, joints, lights, cameras and so on) and frees them
   again. Names are FR2's, those of the asynchronous loading are ours. Original range 0x4383f0-0x43b77c. */

#include <stddef.h>
#include <string.h>
#include <windows.h>
#include <memalloc.h>
#include <safemem.h>
#include <safestr.h>
#include <debug.h>
#include <asyncf.h>
#include <3dobjdb.h>

#define MAXIMUM_3D_OBJECT_DATABASES 16
#define MAXIMUM_DATABASE_ID 255
#define MAXIMUM_3D_OBJECT_DATABASE_LOADS 4
#define MAXIMUM_NUMBER_OF_TEXTURE_TRANSFORMS 256
#define NO_TEXTURE 0xffff
#define ONE_THIRD (1.0f / 3.0f)

#define READ_INT(p) ((p) += 4, *(int *)((p) - 4))
#define READ_FLOAT(p) ((p) += 4, *(float *)((p) - 4))
#define READ_SHORT(p) ((p) += 2, *(unsigned short *)((p) - 2))
#define READ_BYTE(p) ((p) += 1, *(unsigned char *)((p) - 1))
#define ALIGN(p) (p) = (char *)(((unsigned int)(p) + 3) & ~3)

#define RESET_MEMORY_POOL(p) \
	(p).magic = 0xf; \
	(p).index = 0xfff; \
	(p).child = 0; \
	(p).has_children = 0; \
	(p).parent = 0xfff; \
	(p).tag = 3;

#define INVALIDATE_ID(id) \
	ID_DATABASE_ID(id) = 0xff; \
	ID_DATABASE_INDEX(id) = 0xf; \
	ID_TYPE(id) = 0xf; \
	ID_INDEX(id) = 0xffff;

#define CLEAR_ID(id) \
	ID_DATABASE_ID(id) = 0; \
	ID_DATABASE_INDEX(id) = 0; \
	ID_TYPE(id) = 0; \
	ID_INDEX(id) = 0;

typedef enum
{
	OBJECT_3D_DATABASE_LOAD_UNUSED,
	OBJECT_3D_DATABASE_LOAD_LOADING,
	OBJECT_3D_DATABASE_LOAD_ILLEGAL,
	OBJECT_3D_DATABASE_LOAD_UNLOADED
} OBJECT_3D_DATABASE_LOAD_STATUS;

/* a database whose files are being loaded */
typedef struct
{
	MEMORY_POOL pool;
	int in_use;
	int status;
	object_3d_id_number database_id;
	OBJECT_3D_DATABASE_INFO *database;
	char *information_data;
	char *texture_data;
	char *geometry_data;
	char *geometry_points_data;
	char *database_data;
	void *information_file;
	void *texture_file;
	void *geometry_file;
	void *geometry_points_file;
	void *database_file;
} OBJECT_3D_DATABASE_LOAD;

typedef union
{
	struct
	{
		unsigned int simple_scene : 1;
		unsigned int skinned_mesh_scene : 1;
		unsigned int has_locators : 1;
		unsigned int has_skeletal_animations : 1;
	} flags;
	unsigned int whole_value;
} OBJECT_3D_SCENE_EXPORTED_FLAGS;

typedef union
{
	struct
	{
		unsigned int contributes_to_collisions : 1;
		unsigned int is_sprite : 1;
		unsigned int padding : 30;
	} flags;
	unsigned int value;
} OBJECT_3D_SUB_OBJECT_FLAGS;

extern OBJECT_3D_SURFACE *current_object_3d_surface;
extern int current_object_3d_texture_transform_index;

extern void debug_printf(const char *format, ...);
extern void add_device_functions(void (*release)(void), void (*restore)(void));
extern void add_asynchronous_file_update(void (*fn)(void *data), void *data);
extern void remove_asynchronous_file_update(void (*fn)(void *data));
extern void update_asynchronous_file_system(int allow_new_file_load);
extern void *add_asynchronous_file_load(MEMORY_POOL pool, const char *filename, int memory_file, void *location);
extern int is_asynchronous_file_load_finished(void *file);
extern void *get_asynchronous_file_data(void *file);
extern void cancel_asynchronous_file_load(void *file);
extern int free_file_memory(MEMORY_POOL pool, void *data);
extern void abort_rendering_system(void);
extern char *initialise_3d_objects_info(MEMORY_POOL pool, OBJECT_3D_DATABASE_INFO *db, char *file_mem);
extern void deinitialise_3d_objects_info(MEMORY_POOL pool, OBJECT_3D_DATABASE_INFO *db);
extern void load_object_3d_textures(MEMORY_POOL pool, OBJECT_3D_DATABASE_INFO *db, void *data, unsigned int storage);
extern void unload_object_3d_textures(MEMORY_POOL pool, OBJECT_3D_DATABASE_INFO *db);
extern void create_object_3d_database_buffers(MEMORY_POOL pool, OBJECT_3D_DATABASE_INFO *db);
extern void destroy_object_3d_database_buffers(MEMORY_POOL pool, OBJECT_3D_DATABASE_INFO *db);
extern char *initialise_scene_quick_sub_object_search(object_3d_id_number scene_id, char *memory_ptr, int *unique_indices_mem, int *total_indices_mem);
extern void initialise_scene_visible_sub_objects(object_3d_id_number scene_id);
extern void initialise_scene_bounding_sub_objects(object_3d_id_number scene_id);
extern void set_scene_3d_joint_bind_pose(OBJECT_3D_SCENE_JOINT *joint);
extern void get_4d_matrix_from_rotation_order(VIEWPOINT *m, int rotation_order, float heading, float pitch, float roll, float x, float y, float z);
extern void engine_bezier_create(ANIMATION_CURVE *curve, float *x, float *y);
extern void engine_hermite_create(ANIMATION_CURVE *curve, float *x, float *y);
extern OBJECT_3D_SURFACE *read_object_3d_surface_header(OBJECT_3D_SURFACE *surface);

void destroy_all_object_3d_database_buffers(void);
void create_all_object_3d_database_buffers(void);
OBJECT_3D_DATABASE_INFO *get_free_object_3d_database(object_3d_id_number *database_id);
void release_object_3d_database(OBJECT_3D_DATABASE_INFO *db);
OBJECT_3D_DATABASE_INFO *get_object_3d_database(object_3d_id_number database_id);
OBJECT_3D *get_object_3d_geometry_ptr(object_3d_id_number geometry_id);
object_3d_id_number start_object_3d_database_load(MEMORY_POOL pool, char *directory);
int get_object_3d_database_loaded(object_3d_id_number database_id);
object_3d_id_number create_object_3d_database_from_load(MEMORY_POOL pool, OBJECT_3D_DATABASE_LOAD *load);
char *recursive_read_scene_joints(OBJECT_3D_SCENE_JOINT *joint, char *fp_mem_ptr);
OBJECT_3D_SURFACE *get_object_3d_next_surface(OBJECT_3D_SURFACE *surface);
char *initialise_3d_sub_object(char *fp_mem_ptr, OBJECT_3D_DATABASE_ENTRY *parent, OBJECT_3D_DATABASE_ENTRY *sub_object);
void unload_object_3d_database(MEMORY_POOL pool, object_3d_id_number database_id, int unload_when_loaded);
void destroy_object_3d_database(MEMORY_POOL pool, object_3d_id_number database_id);

int object_3d_system_initialised = 0;
int number_of_3d_scene_joints = 0;

OBJECT_3D_DATABASE_INFO *current_object_3d_database;
OBJECT_3D_DATABASE_INFO object_3d_databases_array[MAXIMUM_3D_OBJECT_DATABASES];
object_3d_id_number current_object_3d_database_id;
static int current_object_3d_database_counter;
static OBJECT_3D_SCENE_LINK_OBJECT *objects_3d_scene_link_ptr;
static OBJECT_3D_SCENE_LIGHT *objects_3d_scene_light_ptr;
static OBJECT_3D_SCENE_CAMERA_INFO *camera_info_array_ptr;
static OBJECT_3D_DATABASE_ENTRY *scene_sub_objects_array_ptr;
OBJECT_3D_SUB_OBJECT_INDEX *scene_sub_object_indices_array_ptr;
static float *scene_approximations_array_ptr;
static int *scene_texture_liveries_array_ptr;
static OBJECT_3D_LINE_SEGMENTS_INFO *scene_line_segment_headers_ptr;
static OBJECT_3D_LINE_SEGMENT *scene_line_segments_ptr;
static OBJECT_3D_SCENE_CAMERA_FLASH *scene_camera_flash_ptr;
static OBJECT_3D_SCENE_CAMERA_FLASH_INFO *scene_camera_flash_header_ptr;
static OBJECT_3D_SCENE_JOINT *scene_joint_array_ptr;
static OBJECT_3D_SCENE_LOCATOR *scene_locator_array_ptr;
static OBJECT_3D_SCENE_SKELETAL_ANIMATION *scene_skeletal_anim_ptr;
static OBJECT_3D_SUB_OBJECT_INDEX *current_scene_sub_object_index_array;
static OBJECT_3D_DATABASE_ENTRY *current_scene_sub_object_array;
static OBJECT_3D_DATABASE_LOAD object_3d_databases_load_requests_array[MAXIMUM_3D_OBJECT_DATABASE_LOADS];

/* down here because the number of declarations in front decides the order of the uninitialised globals */
void initialise_object_3d_database_scene_texture_animations(MEMORY_POOL pool, OBJECT_3D_DATABASE_INFO *db, int total_number_of_scenes);
void recurse_get_object_3d_texture_transformation_list(OBJECT_3D_DATABASE_ENTRY *scene, object_3d_id_number *list, int *number_of_entries);
void add_object_3d_geometry_to_texture_transformation_list(object_3d_id_number geometry_id, object_3d_id_number *list, int *number_of_entries);
void add_object_3d_texture_transformation_to_list(object_3d_id_number *list, int *number_of_entries, object_3d_id_number transformation_id);
OBJECT_3D_DATABASE_LOAD *get_free_object_3d_database_load(void);
OBJECT_3D_DATABASE_LOAD *get_object_3d_database_load(object_3d_id_number database_id);
int update_object_3d_database_load(OBJECT_3D_DATABASE_LOAD *load);
void update_object_3d_database_loads(void *data);
void cancel_object_3d_database_load(OBJECT_3D_DATABASE_LOAD *load);

// FUNCTION: 0x438400
void initialise_3d_object_system(void)
{
	int count;

	current_object_3d_database_counter = 0;
	for (count = 0; count < MAXIMUM_3D_OBJECT_DATABASES; count++)
		memset(&object_3d_databases_array[count], 0, sizeof(OBJECT_3D_DATABASE_INFO));
	for (count = 0; count < MAXIMUM_3D_OBJECT_DATABASE_LOADS; count++)
		memset(&object_3d_databases_load_requests_array[count], 0, sizeof(OBJECT_3D_DATABASE_LOAD));
	add_asynchronous_file_update(update_object_3d_database_loads, NULL);
	add_device_functions(destroy_all_object_3d_database_buffers, create_all_object_3d_database_buffers);
	object_3d_system_initialised = 1;
}

// FUNCTION: 0x438480
void deinitialise_3d_object_system(void)
{
	int count;

	remove_asynchronous_file_update(update_object_3d_database_loads);
	for (count = 0; count < MAXIMUM_3D_OBJECT_DATABASES; count++)
	{
		if (object_3d_databases_array[count].in_use)
		{
			object_3d_id_number database_id;

			CLEAR_ID(database_id)
			ID_DATABASE_INDEX(database_id) = count;
			ID_DATABASE_ID(database_id) = object_3d_databases_array[count].database_counter;
			unload_object_3d_database(object_3d_databases_array[count].pool, database_id, 0);
		}
	}
	object_3d_system_initialised = 0;
}

/* the Direct3D device is lost: no pool is needed to free its buffers */
// FUNCTION: 0x4384e0
void destroy_all_object_3d_database_buffers(void)
{
	MEMORY_POOL pool = NO_MEMORY_POOL;
	int count;

	for (count = 0; count < MAXIMUM_3D_OBJECT_DATABASES; count++)
	{
		if (object_3d_databases_array[count].in_use)
			destroy_object_3d_database_buffers(pool, &object_3d_databases_array[count]);
	}
}

/* and it's back */
// FUNCTION: 0x438520
void create_all_object_3d_database_buffers(void)
{
	int count;

	for (count = 0; count < MAXIMUM_3D_OBJECT_DATABASES; count++)
	{
		if (object_3d_databases_array[count].in_use)
			create_object_3d_database_buffers(object_3d_databases_array[count].pool, &object_3d_databases_array[count]);
	}
}

// FUNCTION: 0x438560
OBJECT_3D_DATABASE_INFO *get_free_object_3d_database(object_3d_id_number *database_id)
{
	int count = 0;

	while (object_3d_databases_array[count].in_use)
	{
		count++;
		if (count >= MAXIMUM_3D_OBJECT_DATABASES)
		{
#line 401 "\modules5\3d\3dobjdb.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Trying to load a 3d object database, but no free databases!");
			return NULL;
		}
	}
	object_3d_databases_array[count].in_use = 1;
	object_3d_databases_array[count].loaded = 0;
	object_3d_databases_array[count].unload = 0;
	object_3d_databases_array[count].database_counter = current_object_3d_database_counter;
	current_object_3d_database_counter++;
	while (current_object_3d_database_counter >= MAXIMUM_DATABASE_ID)
		current_object_3d_database_counter -= MAXIMUM_DATABASE_ID;
	*database_id = 0;
	ID_DATABASE_ID(*database_id) = object_3d_databases_array[count].database_counter;
	ID_DATABASE_INDEX(*database_id) = count;
	return &object_3d_databases_array[count];
}

// FUNCTION: 0x438660
void release_object_3d_database(OBJECT_3D_DATABASE_INFO *db)
{
	memset(db, 0, sizeof(OBJECT_3D_DATABASE_INFO));
}

// FUNCTION: 0x438680
OBJECT_3D_DATABASE_INFO *get_object_3d_database(object_3d_id_number database_id)
{
	return &object_3d_databases_array[ID_DATABASE_INDEX(database_id)];
}

// FUNCTION: 0x4386b0
OBJECT_3D_SCENE_DATABASE_ENTRY *get_object_3d_scene_ptr(object_3d_id_number scene_id)
{
	return &object_3d_databases_array[ID_DATABASE_INDEX(scene_id)].scenes[ID_INDEX(scene_id)];
}

// FUNCTION: 0x4386f0
OBJECT_3D *get_object_3d_geometry_ptr(object_3d_id_number geometry_id)
{
	if (!ID_INDEX(geometry_id))
		return NULL;
	return &object_3d_databases_array[ID_DATABASE_INDEX(geometry_id)].geometry[ID_INDEX(geometry_id)];
}

/* Loads a database and waits for it */
// FUNCTION: 0x438740
object_3d_id_number load_object_3d_database(MEMORY_POOL pool, char *directory)
{
	object_3d_id_number database_id;

#line 525
	set_error_location(__FILE__, __LINE__, 0);
	debug_printf("Reading 3d database: %s", directory);
	database_id = start_object_3d_database_load(pool, directory);
	while (!get_object_3d_database_loaded(database_id))
	{
		update_asynchronous_file_system(1);
		asynchronous_file_system_idle();
		Sleep(5);
	}
	return database_id;
}

/* starts loading a database; get_object_3d_database_loaded says when it's there */
// FUNCTION: 0x4387a0
object_3d_id_number start_object_3d_database_load(MEMORY_POOL pool, char *directory)
{
	OBJECT_3D_DATABASE_LOAD *load;
	char filename[512];

	load = get_free_object_3d_database_load();
	load->in_use = 1;
	load->status = OBJECT_3D_DATABASE_LOAD_LOADING;
	load->information_file = NULL;
	load->texture_file = NULL;
	load->geometry_file = NULL;
	load->geometry_points_file = NULL;
	load->database_file = NULL;
	load->information_data = NULL;
	load->texture_data = NULL;
	load->geometry_data = NULL;
	load->geometry_points_data = NULL;
	load->database_data = NULL;
	load->database = get_free_object_3d_database(&load->database_id);
	load->pool = pool;
	load->database->loaded = 0;
	safe_sprintf(filename, sizeof(filename), "%s\\%s", directory, "bininfo.bin");
	load->information_file = add_asynchronous_file_load(pool, filename, 0, NULL);
	safe_sprintf(filename, sizeof(filename), "%s\\%s", directory, "textures.dxt");
	load->texture_file = add_asynchronous_file_load(pool, filename, 1, NULL);
	safe_sprintf(filename, sizeof(filename), "%s\\%s", directory, "3dobjs.xbx");
	load->geometry_file = add_asynchronous_file_load(pool, filename, 1, NULL);
	safe_sprintf(filename, sizeof(filename), "%s\\%s", directory, "3dobjsp.xbx");
	load->geometry_points_file = add_asynchronous_file_load(pool, filename, 1, NULL);
	safe_sprintf(filename, sizeof(filename), "%s\\%s", directory, "3dobjdb.bin");
	load->database_file = add_asynchronous_file_load(pool, filename, 0, NULL);
	return load->database_id;
}

// FUNCTION: 0x438950
int get_object_3d_database_loaded(object_3d_id_number database_id)
{
	return get_object_3d_database(database_id)->loaded != 0;
}

/* makes a database of the files that have been loaded */
// FUNCTION: 0x438970
object_3d_id_number create_object_3d_database_from_load(MEMORY_POOL pool, OBJECT_3D_DATABASE_LOAD *load)
{
	int total_number_of_objects;
	int total_number_of_scenes;
	int total_number_of_surfaces;
	int count;
	OBJECT_3D_SURFACE *current_surfaces;
	unsigned short *current_surface_indices;
	char *current_object_surface_points;
	char *fp_mem_ptr;
	int total_number_of_cameras;
	int total_number_of_camera_text;
	int total_number_of_coverage_meshes;
	int total_number_of_coverage_triangles;
	int total_number_of_scene_link_objects;
	int total_number_of_scene_lights;
	int total_number_of_line_segment_scenes;
	int total_number_of_line_segments;
	int total_number_of_camera_flash_scenes;
	int total_number_of_camera_flashes;
	int total_number_of_scene_camera_indices;
	int total_number_of_scene_sub_objects;
	int total_number_of_scene_sub_object_indices;
	int total_number_of_scene_simple_sub_objects;
	int total_number_of_scene_texture_liveries;
	int total_number_of_scene_approximations;
	int total_number_of_scene_joints;
	int total_number_of_scene_animations;
	int total_number_of_scene_animation_channels;
	int total_number_of_scene_animation_keyframes;
	int total_number_of_scene_locators;
	int total_number_of_scene_skeletal_animations;
	object_3d_id_number *scene_simple_sub_objects_array_ptr;
	int surface_count;
	char *database_data;
	int tmp;
	int version;

	current_object_3d_database = load->database;
	current_object_3d_database_id = load->database_id;
	current_object_3d_database->pool = pool;
	initialise_3d_objects_info(pool, current_object_3d_database, load->information_data);
	load_object_3d_textures(pool, current_object_3d_database, load->texture_data, 2);
	current_object_3d_database->object_database_surface_points = NULL;
	current_object_3d_database->geometry_raw_data = load->geometry_data;
	fp_mem_ptr = current_object_3d_database->geometry_raw_data;
	total_number_of_objects = READ_INT(fp_mem_ptr);
	current_object_3d_database->total_number_of_raw_3d_objects = total_number_of_objects;
	current_object_3d_database->geometry = (OBJECT_3D *)fp_mem_ptr;
	fp_mem_ptr += total_number_of_objects * sizeof(OBJECT_3D);
	total_number_of_surfaces = 0;
	current_object_3d_database->object_database_surfaces = (OBJECT_3D_SURFACE *)fp_mem_ptr;
	for (count = 0; count < total_number_of_objects; count++)
	{
		total_number_of_surfaces += current_object_3d_database->geometry[count].opaque.number_of_surfaces;
		total_number_of_surfaces += current_object_3d_database->geometry[count].translucent.number_of_surfaces;
	}
	for (count = 0; count < total_number_of_surfaces; count++)
		fp_mem_ptr = (char *)get_object_3d_next_surface((OBJECT_3D_SURFACE *)fp_mem_ptr);
	current_object_3d_database->object_database_surface_indices = (unsigned short *)fp_mem_ptr;
	current_object_3d_database->object_database_surface_points = load->geometry_points_data;
	current_surface_indices = current_object_3d_database->object_database_surface_indices;
	current_surfaces = current_object_3d_database->object_database_surfaces;
	current_object_surface_points = current_object_3d_database->object_database_surface_points;
	for (count = 0; count < total_number_of_objects; count++)
	{
		if (current_object_3d_database->geometry[count].opaque.number_of_surfaces)
		{
			current_object_3d_database->geometry[count].opaque.surfaces = current_surfaces;
			current_object_3d_database->geometry[count].opaque.indices = current_surface_indices;
			current_object_3d_database->geometry[count].opaque.points_data = current_object_surface_points;
			for (surface_count = 0; surface_count < current_object_3d_database->geometry[count].opaque.number_of_surfaces; surface_count++)
			{
				OBJECT_3D_SURFACE *surface = current_surfaces;

				for (tmp = 0; tmp < surface->number_of_strips; tmp++)
					current_surface_indices += *current_surface_indices + 1;
				current_object_surface_points += surface->number_of_points * 12;
				ALIGN(current_object_surface_points);
				if (surface->flags.skinned_surface)
				{
					current_object_surface_points += surface->number_of_points * 4;
					current_object_surface_points += surface->number_of_points * 16;
					ALIGN(current_object_surface_points);
				}
				current_object_surface_points += surface->number_of_points * 4;
				ALIGN(current_object_surface_points);
				if (surface->texture_index != NO_TEXTURE)
				{
					current_object_surface_points += surface->number_of_points * 4;
					ALIGN(current_object_surface_points);
				}
				if (surface->flags.dark_mapped)
				{
					current_object_surface_points += surface->number_of_points * 4;
					ALIGN(current_object_surface_points);
				}
				if (surface->flags.shadow_mapped)
				{
					current_object_surface_points += surface->number_of_points * 4;
					ALIGN(current_object_surface_points);
				}
				current_surfaces = get_object_3d_next_surface(current_surfaces);
			}
		}
		else
		{
			current_object_3d_database->geometry[count].opaque.indices = NULL;
			current_object_3d_database->geometry[count].opaque.surfaces = NULL;
			current_object_3d_database->geometry[count].opaque.points_data = NULL;
		}
		if (current_object_3d_database->geometry[count].translucent.number_of_surfaces)
		{
			current_object_3d_database->geometry[count].translucent.indices = current_surface_indices;
			current_object_3d_database->geometry[count].translucent.surfaces = current_surfaces;
			current_object_3d_database->geometry[count].translucent.points_data = current_object_surface_points;
			for (surface_count = 0; surface_count < current_object_3d_database->geometry[count].translucent.number_of_surfaces; surface_count++)
			{
				OBJECT_3D_SURFACE *surface = current_surfaces;

				for (tmp = 0; tmp < surface->number_of_strips; tmp++)
					current_surface_indices += *current_surface_indices + 1;
				current_object_surface_points += surface->number_of_points * 12;
				ALIGN(current_object_surface_points);
				if (surface->flags.skinned_surface)
				{
					current_object_surface_points += surface->number_of_points * 4;
					current_object_surface_points += surface->number_of_points * 16;
					ALIGN(current_object_surface_points);
				}
				current_object_surface_points += surface->number_of_points * 4;
				ALIGN(current_object_surface_points);
				if (surface->texture_index != NO_TEXTURE)
				{
					current_object_surface_points += surface->number_of_points * 4;
					ALIGN(current_object_surface_points);
				}
				if (surface->flags.shadow_mapped)
				{
					current_object_surface_points += surface->number_of_points * 4;
					ALIGN(current_object_surface_points);
				}
				if (surface->flags.dark_mapped)
				{
					current_object_surface_points += surface->number_of_points * 4;
					ALIGN(current_object_surface_points);
				}
				current_surfaces = get_object_3d_next_surface(current_surfaces);
			}
		}
		else
		{
			current_object_3d_database->geometry[count].translucent.indices = NULL;
			current_object_3d_database->geometry[count].translucent.surfaces = NULL;
			current_object_3d_database->geometry[count].translucent.points_data = NULL;
		}
	}
	for (count = 0; count < total_number_of_objects; count++)
		current_object_3d_database->geometry[count].opaque.flags.shadow_geometry = 0;

	database_data = load->database_data;
	fp_mem_ptr = database_data;
	version = READ_INT(fp_mem_ptr);
	total_number_of_scenes = READ_INT(fp_mem_ptr);
	current_object_3d_database->scenes = safe_malloc_aligned_memory(pool, (total_number_of_scenes + 1) * sizeof(OBJECT_3D_SCENE_DATABASE_ENTRY), 0);
	memset(current_object_3d_database->scenes, 0, (total_number_of_scenes + 1) * sizeof(OBJECT_3D_SCENE_DATABASE_ENTRY));
	total_number_of_scene_camera_indices = READ_INT(fp_mem_ptr);
	total_number_of_scene_link_objects = READ_INT(fp_mem_ptr);
	total_number_of_scene_lights = READ_INT(fp_mem_ptr);
	total_number_of_line_segment_scenes = READ_INT(fp_mem_ptr);
	total_number_of_line_segments = READ_INT(fp_mem_ptr);
	total_number_of_camera_flash_scenes = READ_INT(fp_mem_ptr);
	total_number_of_camera_flashes = READ_INT(fp_mem_ptr);
	total_number_of_scene_sub_objects = READ_INT(fp_mem_ptr);
	total_number_of_scene_sub_object_indices = READ_INT(fp_mem_ptr);
	total_number_of_scene_simple_sub_objects = READ_INT(fp_mem_ptr);
	total_number_of_scene_texture_liveries = READ_INT(fp_mem_ptr);
	total_number_of_scene_approximations = READ_INT(fp_mem_ptr);
	total_number_of_scene_joints = READ_INT(fp_mem_ptr);
	total_number_of_scene_animations = READ_INT(fp_mem_ptr);
	total_number_of_scene_locators = READ_INT(fp_mem_ptr);
	total_number_of_scene_skeletal_animations = 0;
	if (version > 17)
		total_number_of_scene_skeletal_animations = READ_INT(fp_mem_ptr);

	current_object_3d_database->camera_info_array = NULL;
	current_object_3d_database->scene_link_array = NULL;
	current_object_3d_database->scene_light_array = NULL;
	current_object_3d_database->scene_line_segments_array = NULL;
	current_object_3d_database->scene_line_segment_headers_array = NULL;
	current_object_3d_database->camera_flash_array = NULL;
	current_object_3d_database->camera_flash_headers_array = NULL;
	current_object_3d_database->scene_sub_objects_array = NULL;
	current_object_3d_database->scene_sub_object_indices_array = NULL;
	current_object_3d_database->scene_simple_sub_object_array = NULL;
	current_object_3d_database->scene_approximations_array = NULL;
	current_object_3d_database->scene_texture_liveries_array = NULL;
	current_object_3d_database->scene_joint_array = NULL;
	current_object_3d_database->scene_locator_array = NULL;
	current_object_3d_database->scene_skeletal_animation_array = NULL;

	if (total_number_of_scene_camera_indices)
		current_object_3d_database->camera_info_array = safe_malloc_aligned_memory(pool, total_number_of_scene_camera_indices * sizeof(OBJECT_3D_SCENE_CAMERA_INFO), 0);
	if (total_number_of_scene_link_objects)
		current_object_3d_database->scene_link_array = safe_malloc_aligned_memory(pool, total_number_of_scene_link_objects * sizeof(OBJECT_3D_SCENE_LINK_OBJECT), 0);
	if (total_number_of_scene_lights)
		current_object_3d_database->scene_light_array = safe_malloc_aligned_memory(pool, total_number_of_scene_lights * sizeof(OBJECT_3D_SCENE_LIGHT), 0);
	if (total_number_of_line_segment_scenes)
	{
		current_object_3d_database->scene_line_segments_array = safe_malloc_aligned_memory(pool, total_number_of_line_segments * sizeof(OBJECT_3D_LINE_SEGMENT), 0);
		current_object_3d_database->scene_line_segment_headers_array = safe_malloc_aligned_memory(pool, total_number_of_line_segment_scenes * sizeof(OBJECT_3D_LINE_SEGMENTS_INFO), 0);
	}
	if (total_number_of_camera_flash_scenes)
	{
		current_object_3d_database->camera_flash_array = safe_malloc_aligned_memory(pool, total_number_of_camera_flashes * sizeof(OBJECT_3D_SCENE_CAMERA_FLASH), 0);
		current_object_3d_database->camera_flash_headers_array = safe_malloc_aligned_memory(pool, total_number_of_camera_flash_scenes * sizeof(OBJECT_3D_SCENE_CAMERA_FLASH_INFO), 0);
	}
	if (total_number_of_scene_sub_objects)
		current_object_3d_database->scene_sub_objects_array = safe_malloc_aligned_memory(pool, total_number_of_scene_sub_objects * sizeof(OBJECT_3D_DATABASE_ENTRY), 0);
	if (total_number_of_scene_sub_object_indices)
		current_object_3d_database->scene_sub_object_indices_array = safe_malloc_aligned_memory(pool, total_number_of_scene_sub_object_indices * sizeof(OBJECT_3D_SUB_OBJECT_INDEX), 0);
	if (total_number_of_scene_simple_sub_objects)
		current_object_3d_database->scene_simple_sub_object_array = safe_malloc_aligned_memory(pool, total_number_of_scene_simple_sub_objects * sizeof(object_3d_id_number), 0);
	if (total_number_of_scene_texture_liveries)
		current_object_3d_database->scene_texture_liveries_array = safe_malloc_aligned_memory(pool, total_number_of_scene_texture_liveries * sizeof(int), 0);
	if (total_number_of_scene_approximations)
		current_object_3d_database->scene_approximations_array = safe_malloc_aligned_memory(pool, total_number_of_scene_approximations * sizeof(float), 0);
	if (total_number_of_scene_joints)
		current_object_3d_database->scene_joint_array = safe_malloc_aligned_memory(pool, total_number_of_scene_joints * sizeof(OBJECT_3D_SCENE_JOINT), 0);
	if (total_number_of_scene_locators)
		current_object_3d_database->scene_locator_array = safe_malloc_aligned_memory(pool, total_number_of_scene_locators * sizeof(OBJECT_3D_SCENE_LOCATOR), 0);
	if (total_number_of_scene_skeletal_animations)
		current_object_3d_database->scene_skeletal_animation_array = safe_malloc_aligned_memory(pool, total_number_of_scene_skeletal_animations * sizeof(OBJECT_3D_SCENE_SKELETAL_ANIMATION), 0);

	camera_info_array_ptr = current_object_3d_database->camera_info_array;
	objects_3d_scene_link_ptr = current_object_3d_database->scene_link_array;
	objects_3d_scene_light_ptr = current_object_3d_database->scene_light_array;
	scene_sub_objects_array_ptr = current_object_3d_database->scene_sub_objects_array;
	scene_sub_object_indices_array_ptr = current_object_3d_database->scene_sub_object_indices_array;
	scene_simple_sub_objects_array_ptr = current_object_3d_database->scene_simple_sub_object_array;
	scene_texture_liveries_array_ptr = current_object_3d_database->scene_texture_liveries_array;
	scene_approximations_array_ptr = current_object_3d_database->scene_approximations_array;
	scene_line_segments_ptr = current_object_3d_database->scene_line_segments_array;
	scene_line_segment_headers_ptr = current_object_3d_database->scene_line_segment_headers_array;
	scene_camera_flash_ptr = current_object_3d_database->camera_flash_array;
	scene_camera_flash_header_ptr = current_object_3d_database->camera_flash_headers_array;
	scene_joint_array_ptr = current_object_3d_database->scene_joint_array;
	scene_locator_array_ptr = current_object_3d_database->scene_locator_array;
	scene_skeletal_anim_ptr = current_object_3d_database->scene_skeletal_animation_array;

	for (count = 0; count < total_number_of_scenes; count++)
	{
		int scene_index;
		int number_of_scene_sub_objects;
		int number_of_scene_sub_object_indices;
		int number_of_line_segments;
		int number_of_camera_flashes;
		OBJECT_3D_SCENE_EXPORTED_FLAGS scene_flags;
		object_3d_id_number scene_id;
		OBJECT_3D_SCENE_DATABASE_ENTRY *scene;
		float x;
		float y;
		float z;
		float w;
		float temp;

		for (tmp = 0; tmp < 4; tmp++)
		{
			int marker = READ_INT(fp_mem_ptr);

			if (marker != -1)
			{
#line 1365
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("3d objects scene definitions file is corrupted");
			}
		}
		scene_index = READ_INT(fp_mem_ptr);
		scene_id = current_object_3d_database_id;
		ID_INDEX(scene_id) = scene_index;
		scene = &current_object_3d_database->scenes[scene_index];

		scene->number_of_scene_lights = READ_INT(fp_mem_ptr);
		if (scene->number_of_scene_lights)
		{
			scene->scene_lights = objects_3d_scene_light_ptr;
			objects_3d_scene_light_ptr += scene->number_of_scene_lights;
			for (tmp = 0; tmp < scene->number_of_scene_lights; tmp++)
			{
				x = READ_FLOAT(fp_mem_ptr);
				y = READ_FLOAT(fp_mem_ptr);
				z = READ_FLOAT(fp_mem_ptr);
				scene->scene_lights[tmp].position.x = x;
				scene->scene_lights[tmp].position.y = y;
				scene->scene_lights[tmp].position.z = z;
				scene->scene_lights[tmp].position.w = 0.0f;
				x = READ_FLOAT(fp_mem_ptr);
				y = READ_FLOAT(fp_mem_ptr);
				z = READ_FLOAT(fp_mem_ptr);
				scene->scene_lights[tmp].direction.x = x;
				scene->scene_lights[tmp].direction.y = y;
				scene->scene_lights[tmp].direction.z = z;
				scene->scene_lights[tmp].direction.w = 0.0f;
				x = READ_FLOAT(fp_mem_ptr);
				y = READ_FLOAT(fp_mem_ptr);
				z = READ_FLOAT(fp_mem_ptr);
				w = READ_FLOAT(fp_mem_ptr);
				scene->scene_lights[tmp].diffuse.x = x;
				scene->scene_lights[tmp].diffuse.y = y;
				scene->scene_lights[tmp].diffuse.z = z;
				scene->scene_lights[tmp].diffuse.w = w;
				x = READ_FLOAT(fp_mem_ptr);
				y = READ_FLOAT(fp_mem_ptr);
				z = READ_FLOAT(fp_mem_ptr);
				w = READ_FLOAT(fp_mem_ptr);
				scene->scene_lights[tmp].ambient.x = x;
				scene->scene_lights[tmp].ambient.y = y;
				scene->scene_lights[tmp].ambient.z = z;
				scene->scene_lights[tmp].ambient.w = w;
				temp = READ_FLOAT(fp_mem_ptr);
				scene->scene_lights[tmp].direction.w = temp;
				scene->scene_lights[tmp].light_name_index = READ_INT(fp_mem_ptr);
				scene->scene_lights[tmp].coverage_mesh_index = READ_INT(fp_mem_ptr);
				scene->scene_lights[tmp].squared_radius = READ_FLOAT(fp_mem_ptr);
				x = READ_FLOAT(fp_mem_ptr);
				y = READ_FLOAT(fp_mem_ptr);
				z = READ_FLOAT(fp_mem_ptr);
				scene->scene_lights[tmp].centre.x = x;
				scene->scene_lights[tmp].centre.y = y;
				scene->scene_lights[tmp].centre.z = z;
				scene->scene_lights[tmp].centre.w = 0.0f;
			}
		}

		number_of_line_segments = READ_INT(fp_mem_ptr);
		if (number_of_line_segments)
		{
			scene->has_line_segments = 1;
			scene->segments = scene_line_segment_headers_ptr;
			scene->segments->number_of_lines = number_of_line_segments;
			scene->segments->lines = scene_line_segments_ptr;
			scene_line_segment_headers_ptr++;
			scene_line_segments_ptr += number_of_line_segments;
			for (tmp = 0; tmp < number_of_line_segments; tmp++)
			{
				int boundary_index = READ_INT(fp_mem_ptr);

				scene->segments->lines[tmp].type_id = current_object_3d_database_id;
				ID_TYPE(scene->segments->lines[tmp].type_id) = OBJECT_3D_ID_TYPE_BOUNDARY_TYPE;
				ID_INDEX(scene->segments->lines[tmp].type_id) = boundary_index;
				scene->segments->lines[tmp].x = READ_FLOAT(fp_mem_ptr);
				scene->segments->lines[tmp].z = READ_FLOAT(fp_mem_ptr);
				scene->segments->lines[tmp].x_direction = READ_FLOAT(fp_mem_ptr);
				scene->segments->lines[tmp].z_direction = READ_FLOAT(fp_mem_ptr);
				scene->segments->lines[tmp].length = READ_FLOAT(fp_mem_ptr);
				scene->segments->lines[tmp].reciprocal_length = READ_FLOAT(fp_mem_ptr);
			}
		}
		else
		{
			scene->has_line_segments = 0;
			scene->segments = NULL;
		}

		number_of_camera_flashes = READ_INT(fp_mem_ptr);
		if (number_of_camera_flashes)
		{
			scene->camera_flashes = scene_camera_flash_header_ptr++;
			scene->camera_flashes->number_of_flashes = number_of_camera_flashes;
			scene->camera_flashes->flashes = scene_camera_flash_ptr;
			for (tmp = 0; tmp < number_of_camera_flashes; tmp++)
			{
				scene_camera_flash_ptr[tmp].x = READ_FLOAT(fp_mem_ptr);
				scene_camera_flash_ptr[tmp].y = READ_FLOAT(fp_mem_ptr);
				scene_camera_flash_ptr[tmp].z = READ_FLOAT(fp_mem_ptr);
			}
			scene_camera_flash_ptr += number_of_camera_flashes;
		}
		else
			scene->camera_flashes = NULL;

		scene->cameras = NULL;
		scene->number_of_cameras = READ_INT(fp_mem_ptr);
		if (scene->number_of_cameras)
		{
			int camera_count;

			scene->cameras = camera_info_array_ptr;
			camera_info_array_ptr += scene->number_of_cameras;
			for (camera_count = 0; camera_count < scene->number_of_cameras; camera_count++)
			{
				int camera_name_index = READ_INT(fp_mem_ptr);
				object_3d_id_number camera_name_id = current_object_3d_database_id;

				ID_TYPE(camera_name_id) = OBJECT_3D_ID_TYPE_CAMERA;
				ID_INDEX(camera_name_id) = camera_name_index;
				scene->cameras[camera_count].camera_name_id = camera_name_id;
				scene->cameras[camera_count].camera_index = READ_INT(fp_mem_ptr);
			}
		}

		scene->scene_link_objects = NULL;
		scene->number_of_scene_link_objects = READ_INT(fp_mem_ptr);
		if (scene->number_of_scene_link_objects)
		{
			scene->scene_link_objects = objects_3d_scene_link_ptr;
			for (tmp = 0; tmp < scene->number_of_scene_link_objects; tmp++)
			{
				int link_index = READ_INT(fp_mem_ptr);
				object_3d_id_number link_id = current_object_3d_database_id;

				ID_TYPE(link_id) = OBJECT_3D_ID_TYPE_SCENE;
				ID_INDEX(link_id) = link_index;
				objects_3d_scene_link_ptr->scene_id = link_id;
				ID_TYPE(link_id) = OBJECT_3D_ID_TYPE_SCENE_LINK_TYPE;
				link_index = READ_SHORT(fp_mem_ptr);
				ID_INDEX(link_id) = link_index;
				objects_3d_scene_link_ptr->type_id = link_id;
				objects_3d_scene_link_ptr->flags = READ_SHORT(fp_mem_ptr);
				objects_3d_scene_link_ptr->x = READ_FLOAT(fp_mem_ptr);
				objects_3d_scene_link_ptr->y = READ_FLOAT(fp_mem_ptr);
				objects_3d_scene_link_ptr->z = READ_FLOAT(fp_mem_ptr);
				objects_3d_scene_link_ptr->heading = READ_FLOAT(fp_mem_ptr);
				objects_3d_scene_link_ptr->pitch = READ_FLOAT(fp_mem_ptr);
				objects_3d_scene_link_ptr->roll = READ_FLOAT(fp_mem_ptr);
				objects_3d_scene_link_ptr++;
				total_number_of_scene_link_objects--;
			}
		}

		scene_flags.whole_value = READ_INT(fp_mem_ptr);
		scene->is_simple_object = scene_flags.flags.simple_scene;
		if (scene_flags.flags.has_locators)
		{
			int number_of_locators = READ_INT(fp_mem_ptr);
			int locator_index;

			scene->number_of_locators = number_of_locators;
			scene->scene_locators = scene_locator_array_ptr;
			for (locator_index = 0; locator_index < number_of_locators; locator_index++)
			{
				int name_index;

				scene_locator_array_ptr->x = READ_FLOAT(fp_mem_ptr);
				scene_locator_array_ptr->y = READ_FLOAT(fp_mem_ptr);
				scene_locator_array_ptr->z = READ_FLOAT(fp_mem_ptr);
				scene_locator_array_ptr->heading = READ_FLOAT(fp_mem_ptr);
				scene_locator_array_ptr->pitch = READ_FLOAT(fp_mem_ptr);
				scene_locator_array_ptr->roll = READ_FLOAT(fp_mem_ptr);
				name_index = READ_INT(fp_mem_ptr);
				scene_locator_array_ptr->id = current_object_3d_database_id;
				ID_TYPE(scene_locator_array_ptr->id) = OBJECT_3D_ID_TYPE_LOCATOR;
				ID_INDEX(scene_locator_array_ptr->id) = name_index;
				scene_locator_array_ptr++;
			}
		}
		if (scene_flags.flags.skinned_mesh_scene)
		{
			int joint_index;

			scene->total_number_of_joints = READ_INT(fp_mem_ptr);
			scene->number_of_joints = READ_INT(fp_mem_ptr);
			scene->scene_joints = scene_joint_array_ptr;
			scene_joint_array_ptr += scene->number_of_joints;
			for (joint_index = 0; joint_index < scene->number_of_joints; joint_index++)
				fp_mem_ptr = recursive_read_scene_joints(&scene->scene_joints[joint_index], fp_mem_ptr);
		}
		scene->number_of_skeletal_animations = 0;
		if (scene_flags.flags.has_skeletal_animations)
		{
			scene->number_of_skeletal_animations = READ_INT(fp_mem_ptr);
			scene->skeletal_animations = scene_skeletal_anim_ptr;
			scene_skeletal_anim_ptr += scene->number_of_skeletal_animations;
			for (tmp = 0; tmp < scene->number_of_skeletal_animations; tmp++)
			{
				int animation_name_index = READ_INT(fp_mem_ptr);
				int animation_scene_index = READ_INT(fp_mem_ptr);

				scene->skeletal_animations[tmp].animation_id = current_object_3d_database_id;
				scene->skeletal_animations[tmp].scene_id = current_object_3d_database_id;
				ID_TYPE(scene->skeletal_animations[tmp].animation_id) = OBJECT_3D_ID_TYPE_SKELETAL_ANIMATION;
				ID_TYPE(scene->skeletal_animations[tmp].scene_id) = OBJECT_3D_ID_TYPE_SCENE;
				ID_INDEX(scene->skeletal_animations[tmp].animation_id) = animation_name_index;
				ID_INDEX(scene->skeletal_animations[tmp].scene_id) = animation_scene_index;
			}
		}

		scene->lod_thresholds = NULL;
		scene->number_of_lod_thresholds = READ_INT(fp_mem_ptr);
		if (scene->number_of_lod_thresholds)
		{
			scene->lod_thresholds = scene_approximations_array_ptr;
			for (tmp = 0; tmp < scene->number_of_lod_thresholds; tmp++)
				scene->lod_thresholds[tmp] = READ_FLOAT(fp_mem_ptr);
			scene_approximations_array_ptr += scene->number_of_lod_thresholds;
		}

		number_of_scene_sub_objects = READ_INT(fp_mem_ptr);
		number_of_scene_sub_object_indices = READ_INT(fp_mem_ptr);
		current_scene_sub_object_array = NULL;
		current_scene_sub_object_index_array = NULL;
		if (number_of_scene_sub_object_indices)
		{
			current_scene_sub_object_index_array = scene_sub_object_indices_array_ptr;
			scene_sub_object_indices_array_ptr += number_of_scene_sub_object_indices;
		}
		if (number_of_scene_sub_objects)
		{
			current_scene_sub_object_array = scene_sub_objects_array_ptr;
			scene_sub_objects_array_ptr += number_of_scene_sub_objects;
		}
		scene->texture_liveries = NULL;
		scene->total_number_of_sub_object_indices = number_of_scene_sub_object_indices;
		scene->total_number_of_sub_objects = number_of_scene_sub_objects;
		scene->number_of_texture_liveries = READ_INT(fp_mem_ptr);
		if (scene->number_of_texture_liveries)
		{
			scene->texture_liveries = scene_texture_liveries_array_ptr;
			scene_texture_liveries_array_ptr += scene->number_of_texture_liveries;
			for (tmp = 0; tmp < scene->number_of_texture_liveries; tmp++)
				scene->texture_liveries[tmp] = READ_INT(fp_mem_ptr);
		}

		{
			int geometry_index = READ_INT(fp_mem_ptr);
			object_3d_id_number geometry_id = current_object_3d_database_id;

			ID_TYPE(geometry_id) = OBJECT_3D_ID_TYPE_GEOMETRY;
			ID_INDEX(geometry_id) = geometry_index;
			scene->geometry_id = geometry_id;
		}
		scene->shadow_polygon_object_index = READ_INT(fp_mem_ptr);
		if (scene->shadow_polygon_object_index)
			current_object_3d_database->geometry[scene->shadow_polygon_object_index].opaque.flags.shadow_geometry = 1;
		scene->collision_object_index = READ_INT(fp_mem_ptr);

		scene->sub_object_indices = NULL;
		scene->number_of_sub_object_indices = READ_INT(fp_mem_ptr);
		if (scene->number_of_sub_object_indices)
		{
			int index_count;

			scene->sub_object_indices = current_scene_sub_object_index_array;
			current_scene_sub_object_index_array += scene->number_of_sub_object_indices;
			for (index_count = 0; index_count < scene->number_of_sub_object_indices; index_count++)
			{
				int sub_object_index = READ_INT(fp_mem_ptr);
				int object_index = READ_INT(fp_mem_ptr);

				scene->sub_object_indices[index_count].sub_object_index = sub_object_index;
				scene->sub_object_indices[index_count].object_index = object_index;
			}
		}

		scene->number_of_sub_objects = READ_INT(fp_mem_ptr);
		if (scene->number_of_sub_objects)
		{
			int sub_object_total = scene->number_of_sub_objects;
			int sub_object_count;

			if (scene->is_simple_object)
			{
				scene->hierarchy.geometry_ids = scene_simple_sub_objects_array_ptr;
				scene_simple_sub_objects_array_ptr += sub_object_total;
				for (sub_object_count = 0; sub_object_count < sub_object_total; sub_object_count++)
				{
					int geometry_index = READ_INT(fp_mem_ptr);
					object_3d_id_number geometry_id;

					ID_INDEX(geometry_id) = geometry_index;
					ID_TYPE(geometry_id) = OBJECT_3D_ID_TYPE_GEOMETRY;
					ID_DATABASE_ID(geometry_id) = ID_DATABASE_ID(current_object_3d_database_id);
					ID_DATABASE_INDEX(geometry_id) = ID_DATABASE_INDEX(current_object_3d_database_id);
					scene->hierarchy.geometry_ids[sub_object_count] = geometry_id;
				}
			}
			else
			{
				OBJECT_3D_DATABASE_ENTRY *sub_objects = current_scene_sub_object_array;

				current_scene_sub_object_array += sub_object_total;
				current_object_3d_database->scenes[scene_index].hierarchy.sub_objects = sub_objects;
				for (sub_object_count = 0; sub_object_count < sub_object_total; sub_object_count++)
					fp_mem_ptr = initialise_3d_sub_object(fp_mem_ptr, NULL, &sub_objects[sub_object_count]);
			}
		}
		initialise_scene_visible_sub_objects(scene_id);
		initialise_scene_bounding_sub_objects(scene_id);
	}

	{
		object_3d_id_number scene_id;
		int total = 0;
		char *memory_ptr;

		current_object_3d_database->sub_object_quick_search_memory = NULL;
		for (count = 0; count < total_number_of_scenes; count++)
		{
			int unique_indices_mem;
			int total_indices_mem;

			scene_id = current_object_3d_database_id;
			ID_TYPE(scene_id) = OBJECT_3D_ID_TYPE_SCENE;
			ID_INDEX(scene_id) = count;
			/* source uncertain: nothing reads this result (only the memory's size is wanted here), but without the assignment other
			   locals get the registers */
			memory_ptr = initialise_scene_quick_sub_object_search(scene_id, NULL, &unique_indices_mem, &total_indices_mem);
			total += unique_indices_mem;
			total += total_indices_mem;
		}
		if (total)
		{
			memory_ptr = safe_malloc_aligned_memory(pool, total, 0);
			current_object_3d_database->sub_object_quick_search_memory = memory_ptr;
			for (count = 0; count < total_number_of_scenes; count++)
			{
				scene_id = current_object_3d_database_id;
				ID_TYPE(scene_id) = OBJECT_3D_ID_TYPE_SCENE;
				ID_INDEX(scene_id) = count;
				memory_ptr = initialise_scene_quick_sub_object_search(scene_id, memory_ptr, NULL, NULL);
			}
		}
	}
	initialise_object_3d_database_scene_texture_animations(pool, current_object_3d_database, total_number_of_scenes);

	if (total_number_of_scene_animations)
	{
		int keyframe_index;
		int animation_index;
		int channel_index;

		total_number_of_scene_animation_channels = READ_INT(fp_mem_ptr);
		total_number_of_scene_animation_keyframes = READ_INT(fp_mem_ptr);
		current_object_3d_database->scene_animations_array = safe_malloc_aligned_memory(pool, total_number_of_scene_animations * sizeof(OBJECT_3D_ANIMATION), 0);
		current_object_3d_database->scene_animation_channels_array = safe_malloc_aligned_memory(pool, total_number_of_scene_animation_channels * sizeof(OBJECT_3D_ANIMATION_CHANNEL), 0);
		current_object_3d_database->scene_animation_keyframes_array = safe_malloc_aligned_memory(pool, total_number_of_scene_animation_keyframes * sizeof(OBJECT_3D_ANIMATION_KEYFRAME), 0);
		channel_index = 0;
		for (animation_index = 0; animation_index < total_number_of_scene_animations; animation_index++)
		{
			current_object_3d_database->scene_animations_array[animation_index].number_of_channels = READ_INT(fp_mem_ptr);
			current_object_3d_database->scene_animations_array[animation_index].channels = &current_object_3d_database->scene_animation_channels_array[channel_index];
			channel_index += current_object_3d_database->scene_animations_array[animation_index].number_of_channels;
		}
		keyframe_index = 0;
		for (channel_index = 0; channel_index < total_number_of_scene_animation_channels; channel_index++)
		{
			current_object_3d_database->scene_animation_channels_array[channel_index].number_of_keyframes = READ_SHORT(fp_mem_ptr);
			current_object_3d_database->scene_animation_channels_array[channel_index].current_keyframe = 0;
			current_object_3d_database->scene_animation_channels_array[channel_index].weighted_tangents = READ_BYTE(fp_mem_ptr);
			current_object_3d_database->scene_animation_channels_array[channel_index].type = READ_BYTE(fp_mem_ptr);
			current_object_3d_database->scene_animation_channels_array[channel_index].keyframes = &current_object_3d_database->scene_animation_keyframes_array[keyframe_index];
			keyframe_index += current_object_3d_database->scene_animation_channels_array[channel_index].number_of_keyframes;
		}
		for (keyframe_index = 0; keyframe_index < total_number_of_scene_animation_keyframes; keyframe_index++)
		{
			current_object_3d_database->scene_animation_keyframes_array[keyframe_index].time = READ_FLOAT(fp_mem_ptr);
			current_object_3d_database->scene_animation_keyframes_array[keyframe_index].value = READ_FLOAT(fp_mem_ptr);
			current_object_3d_database->scene_animation_keyframes_array[keyframe_index].data.tangents.tan_in_x = READ_FLOAT(fp_mem_ptr);
			current_object_3d_database->scene_animation_keyframes_array[keyframe_index].data.tangents.tan_in_y = READ_FLOAT(fp_mem_ptr);
			current_object_3d_database->scene_animation_keyframes_array[keyframe_index].data.tangents.tan_out_x = READ_FLOAT(fp_mem_ptr);
			current_object_3d_database->scene_animation_keyframes_array[keyframe_index].data.tangents.tan_out_y = READ_FLOAT(fp_mem_ptr);
		}
		for (channel_index = 0; channel_index < total_number_of_scene_animation_channels; channel_index++)
		{
			OBJECT_3D_ANIMATION_CHANNEL *channel = &current_object_3d_database->scene_animation_channels_array[channel_index];

			for (keyframe_index = 0; keyframe_index < channel->number_of_keyframes - 1; keyframe_index++)
			{
				OBJECT_3D_ANIMATION_KEYFRAME *keyframe = &channel->keyframes[keyframe_index];
				OBJECT_3D_ANIMATION_KEYFRAME *next_keyframe = &channel->keyframes[keyframe_index + 1];

				if (keyframe->data.tangents.tan_out_x == 0.0f && keyframe->data.tangents.tan_out_y == 0.0f)
				{
					keyframe->data.curve.is_step = 1;
					keyframe->data.curve.is_weighted = 0;
				}
				else
				{
					float x[4];
					float y[4];

					x[0] = keyframe->time;
					y[0] = keyframe->value;
					x[1] = x[0] + keyframe->data.tangents.tan_out_x * ONE_THIRD;
					y[1] = y[0] + keyframe->data.tangents.tan_out_y * ONE_THIRD;
					x[3] = next_keyframe->time;
					y[3] = next_keyframe->value;
					x[2] = x[3] - next_keyframe->data.tangents.tan_in_x * ONE_THIRD;
					y[2] = y[3] - next_keyframe->data.tangents.tan_in_y * ONE_THIRD;
					keyframe->data.curve.is_step = 0;
					keyframe->data.curve.is_weighted = channel->weighted_tangents;
					if (keyframe->data.curve.is_weighted)
						engine_bezier_create(&keyframe->data.curve, x, y);
					else
						engine_hermite_create(&keyframe->data.curve, x, y);
				}
			}
		}
	}

	if (total_number_of_scene_joints)
	{
		int joint_index;
		OBJECT_3D_ANIMATION *animation;

		for (joint_index = 0; joint_index < total_number_of_scene_joints; joint_index++)
		{
			animation = NULL;
			if (current_object_3d_database->scene_joint_array[joint_index].animation.index != -1)
				animation = &current_object_3d_database->scene_animations_array[current_object_3d_database->scene_joint_array[joint_index].animation.index];
			current_object_3d_database->scene_joint_array[joint_index].animation.ptr = animation;
		}
	}

	total_number_of_coverage_meshes = READ_INT(fp_mem_ptr);
	total_number_of_coverage_triangles = READ_INT(fp_mem_ptr);
	if (total_number_of_coverage_meshes)
	{
		OBJECT_3D_COVERAGE_TRIANGLE *triangle_points;

		current_object_3d_database->number_of_coverage_meshes = total_number_of_coverage_meshes;
		current_object_3d_database->coverage_meshes = safe_malloc_aligned_memory(pool, total_number_of_coverage_meshes * sizeof(OBJECT_3D_COVERAGE_MESH), 0);
		triangle_points = safe_malloc_aligned_memory(pool, total_number_of_coverage_triangles * 3 * sizeof(OBJECT_3D_COVERAGE_TRIANGLE), 0);
		for (count = 0; count < total_number_of_coverage_meshes; count++)
		{
			int triangle_count;

			current_object_3d_database->coverage_meshes[count].triangles = triangle_points;
			current_object_3d_database->coverage_meshes[count].number_of_triangles = READ_INT(fp_mem_ptr);
			for (triangle_count = 0; triangle_count < current_object_3d_database->coverage_meshes[count].number_of_triangles; triangle_count++)
			{
				current_object_3d_database->coverage_meshes[count].triangles[triangle_count].x0 = READ_FLOAT(fp_mem_ptr);
				current_object_3d_database->coverage_meshes[count].triangles[triangle_count].z0 = READ_FLOAT(fp_mem_ptr);
				current_object_3d_database->coverage_meshes[count].triangles[triangle_count].x1 = READ_FLOAT(fp_mem_ptr);
				current_object_3d_database->coverage_meshes[count].triangles[triangle_count].z1 = READ_FLOAT(fp_mem_ptr);
				current_object_3d_database->coverage_meshes[count].triangles[triangle_count].x2 = READ_FLOAT(fp_mem_ptr);
				current_object_3d_database->coverage_meshes[count].triangles[triangle_count].z2 = READ_FLOAT(fp_mem_ptr);
			}
			triangle_points += current_object_3d_database->coverage_meshes[count].number_of_triangles * 3;
		}
	}
	else
	{
		current_object_3d_database->number_of_coverage_meshes = 0;
		current_object_3d_database->coverage_meshes = NULL;
	}

	total_number_of_cameras = READ_INT(fp_mem_ptr);
	total_number_of_camera_text = READ_INT(fp_mem_ptr);
	if (total_number_of_cameras)
	{
		char *camera_text;
		int camera_text_length;
		int character_index;
		int animation_index;

		current_object_3d_database->cameras_array = NULL;
		current_object_3d_database->camera_text_ptr = NULL;
		current_object_3d_database->cameras_array = safe_malloc_aligned_memory(pool, total_number_of_cameras * sizeof(OBJECT_3D_SCENE_CAMERA), 0);
		if (total_number_of_camera_text)
			current_object_3d_database->camera_text_ptr = safe_malloc_aligned_memory(pool, total_number_of_camera_text, 0);
		camera_text = current_object_3d_database->camera_text_ptr;
		for (count = 0; count < total_number_of_cameras; count++)
		{
			int coverage_mesh_index = READ_INT(fp_mem_ptr);

			current_object_3d_database->cameras_array[count].coverage_mesh_id = current_object_3d_database_id;
			ID_INDEX(current_object_3d_database->cameras_array[count].coverage_mesh_id) = coverage_mesh_index;
			current_object_3d_database->cameras_array[count].unknown_58 = READ_INT(fp_mem_ptr);
			camera_text_length = READ_INT(fp_mem_ptr);
			current_object_3d_database->cameras_array[count].camera_text = NULL;
			if (camera_text_length)
			{
				current_object_3d_database->cameras_array[count].camera_text = camera_text;
				for (character_index = 0; character_index < camera_text_length; character_index++)
					camera_text[character_index] = READ_BYTE(fp_mem_ptr);
				camera_text += camera_text_length;
			}
			animation_index = READ_INT(fp_mem_ptr);
			current_object_3d_database->cameras_array[count].animation = NULL;
			current_object_3d_database->cameras_array[count].animation_timelength = 0.0f;
			if (animation_index != -1)
			{
				OBJECT_3D_ANIMATION *animation;
				float timelength;
				int channel;

				current_object_3d_database->cameras_array[count].animation = &current_object_3d_database->scene_animations_array[animation_index];
				animation = current_object_3d_database->cameras_array[count].animation;
				timelength = 0.0f;
				for (channel = 0; channel < animation->number_of_channels; channel++)
				{
					float time = animation->channels[channel].keyframes[animation->channels[channel].number_of_keyframes - 1].time;

					if (time > timelength)
						timelength = time;
				}
				current_object_3d_database->cameras_array[count].animation_timelength = timelength;
			}
			current_object_3d_database->cameras_array[count].camera_position_control = READ_INT(fp_mem_ptr);
			current_object_3d_database->cameras_array[count].camera_orientation_control = READ_INT(fp_mem_ptr);
			current_object_3d_database->cameras_array[count].camera_zoom_control = READ_INT(fp_mem_ptr);
			current_object_3d_database->cameras_array[count].camera_framing = READ_INT(fp_mem_ptr);
			current_object_3d_database->cameras_array[count].camera_pan_lag_time = READ_FLOAT(fp_mem_ptr);
			current_object_3d_database->cameras_array[count].camera_zoom_reaction_time = READ_FLOAT(fp_mem_ptr);
			current_object_3d_database->cameras_array[count].camera_zoom_lag_time = READ_FLOAT(fp_mem_ptr);
			current_object_3d_database->cameras_array[count].camera_max_zoom_speed = READ_FLOAT(fp_mem_ptr);
			current_object_3d_database->cameras_array[count].camera_min_view_angle = READ_FLOAT(fp_mem_ptr);
			current_object_3d_database->cameras_array[count].camera_max_view_angle = READ_FLOAT(fp_mem_ptr);
			current_object_3d_database->cameras_array[count].camera_focus_pull = READ_INT(fp_mem_ptr);
			current_object_3d_database->cameras_array[count].camera_tracking_aim = READ_INT(fp_mem_ptr);
			current_object_3d_database->cameras_array[count].camera_shake = READ_INT(fp_mem_ptr);
			current_object_3d_database->cameras_array[count].camera_wobble = READ_INT(fp_mem_ptr);
			current_object_3d_database->cameras_array[count].x = READ_FLOAT(fp_mem_ptr);
			current_object_3d_database->cameras_array[count].y = READ_FLOAT(fp_mem_ptr);
			current_object_3d_database->cameras_array[count].z = READ_FLOAT(fp_mem_ptr);
			current_object_3d_database->cameras_array[count].heading = READ_FLOAT(fp_mem_ptr);
			current_object_3d_database->cameras_array[count].pitch = READ_FLOAT(fp_mem_ptr);
			current_object_3d_database->cameras_array[count].roll = READ_FLOAT(fp_mem_ptr);
			current_object_3d_database->cameras_array[count].viewangle = READ_FLOAT(fp_mem_ptr);
		}
	}

	create_object_3d_database_buffers(pool, current_object_3d_database);
	ID_TYPE(current_object_3d_database_id) = OBJECT_3D_ID_TYPE_DATABASE;
	ID_INDEX(current_object_3d_database_id) = 0;
	current_object_3d_database->loaded = 1;
	return current_object_3d_database_id;
}

// FUNCTION: 0x43a650
char *recursive_read_scene_joints(OBJECT_3D_SCENE_JOINT *joint, char *fp_mem_ptr)
{
	int name_index;
	VIEWPOINT rotation;

	joint->flags.value = READ_INT(fp_mem_ptr);
	joint->scene_joint_index = READ_INT(fp_mem_ptr);
	name_index = READ_INT(fp_mem_ptr);
	joint->number_of_children = READ_INT(fp_mem_ptr);
	joint->animation.index = READ_INT(fp_mem_ptr);
	joint->bind_pose.xv.x = READ_FLOAT(fp_mem_ptr);
	joint->bind_pose.xv.y = READ_FLOAT(fp_mem_ptr);
	joint->bind_pose.xv.z = READ_FLOAT(fp_mem_ptr);
	joint->bind_pose.xv.w = READ_FLOAT(fp_mem_ptr);
	joint->bind_pose.yv.x = READ_FLOAT(fp_mem_ptr);
	joint->bind_pose.yv.y = READ_FLOAT(fp_mem_ptr);
	joint->bind_pose.yv.z = READ_FLOAT(fp_mem_ptr);
	joint->bind_pose.yv.w = READ_FLOAT(fp_mem_ptr);
	joint->bind_pose.zv.x = READ_FLOAT(fp_mem_ptr);
	joint->bind_pose.zv.y = READ_FLOAT(fp_mem_ptr);
	joint->bind_pose.zv.z = READ_FLOAT(fp_mem_ptr);
	joint->bind_pose.zv.w = READ_FLOAT(fp_mem_ptr);
	joint->bind_pose.position.x = READ_FLOAT(fp_mem_ptr);
	joint->bind_pose.position.y = READ_FLOAT(fp_mem_ptr);
	joint->bind_pose.position.z = READ_FLOAT(fp_mem_ptr);
	joint->bind_pose.position.w = READ_FLOAT(fp_mem_ptr);
	set_scene_3d_joint_bind_pose(joint);
	joint->x = READ_FLOAT(fp_mem_ptr);
	joint->y = READ_FLOAT(fp_mem_ptr);
	joint->z = READ_FLOAT(fp_mem_ptr);
	joint->heading = READ_FLOAT(fp_mem_ptr);
	joint->pitch = READ_FLOAT(fp_mem_ptr);
	joint->roll = READ_FLOAT(fp_mem_ptr);
	get_4d_matrix_from_rotation_order(&rotation, joint->flags.flags.rotation_order, joint->heading, joint->pitch, joint->roll, 0.0f, 0.0f, 0.0f);
	joint->orientation[0].x = rotation.xv.x;
	joint->orientation[0].y = rotation.xv.y;
	joint->orientation[0].z = rotation.xv.z;
	joint->orientation[0].w = rotation.xv.w;
	joint->orientation[1].x = rotation.yv.x;
	joint->orientation[1].y = rotation.yv.y;
	joint->orientation[1].z = rotation.yv.z;
	joint->orientation[1].w = rotation.yv.w;
	joint->orientation[2].x = rotation.zv.x;
	joint->orientation[2].y = rotation.zv.y;
	joint->orientation[2].z = rotation.zv.z;
	joint->orientation[2].w = rotation.zv.w;
	if (name_index == -1)
	{
		INVALIDATE_ID(joint->joint_name_id)
	}
	else
	{
		joint->joint_name_id = current_object_3d_database_id;
		ID_TYPE(joint->joint_name_id) = OBJECT_3D_ID_TYPE_JOINT;
		ID_INDEX(joint->joint_name_id) = name_index;
	}
	number_of_3d_scene_joints++;
	joint->children = NULL;
	if (joint->number_of_children)
	{
		int child_index;

		joint->children = scene_joint_array_ptr;
		scene_joint_array_ptr += joint->number_of_children;
		for (child_index = 0; child_index < joint->number_of_children; child_index++)
			fp_mem_ptr = recursive_read_scene_joints(&joint->children[child_index], fp_mem_ptr);
	}
	return fp_mem_ptr;
}

/* get_object_3d_next_surface: steps over a surface's header and the optional parts that follow it */
// FUNCTION: 0x43a8a0
OBJECT_3D_SURFACE *get_object_3d_next_surface(OBJECT_3D_SURFACE *surface)
{
	char *ptr = (char *)surface;

	ptr += sizeof(OBJECT_3D_SURFACE);
	if (surface->flags.skinned_surface)
		ptr += 5 * sizeof(int);
	if (surface->flags.texture_transform)
		ptr += sizeof(int);
	if (surface->texture_index == NO_TEXTURE || surface->flags.translucent || surface->flags.luminous)
		ptr += sizeof(int);
	if (surface->flags.specular)
		ptr += sizeof(int);
	if (surface->flags.reflective)
		ptr += sizeof(int);
	if (surface->flags.shadow_mapped)
		ptr += sizeof(int);
	if (surface->flags.dark_mapped)
		ptr += sizeof(int);
	return (OBJECT_3D_SURFACE *)ptr;
}

// FUNCTION: 0x43a900
char *initialise_3d_sub_object(char *fp_mem_ptr, OBJECT_3D_DATABASE_ENTRY *parent, OBJECT_3D_DATABASE_ENTRY *sub_object)
{
	int index;
	int number_of_sub_object_indices;
	int number_of_sub_objects;
	object_3d_id_number id;
	OBJECT_3D_SUB_OBJECT_FLAGS flags;

	sub_object->parent = parent;
	index = READ_INT(fp_mem_ptr);
	flags.value = READ_INT(fp_mem_ptr);
	id = current_object_3d_database_id;
	ID_TYPE(id) = OBJECT_3D_ID_TYPE_GEOMETRY;
	ID_INDEX(id) = index;
	sub_object->geometry_id = id;
	sub_object->collision_contribution = flags.flags.contributes_to_collisions;
	sub_object->is_sprite = flags.flags.is_sprite;
	sub_object->x = READ_FLOAT(fp_mem_ptr);
	sub_object->y = READ_FLOAT(fp_mem_ptr);
	sub_object->z = READ_FLOAT(fp_mem_ptr);
	sub_object->heading = READ_FLOAT(fp_mem_ptr);
	sub_object->pitch = READ_FLOAT(fp_mem_ptr);
	sub_object->roll = READ_FLOAT(fp_mem_ptr);

	number_of_sub_object_indices = READ_INT(fp_mem_ptr);
	sub_object->sub_object_indices = NULL;
	sub_object->number_of_sub_object_indices = number_of_sub_object_indices;
	if (number_of_sub_object_indices)
	{
		int index_count;

		sub_object->sub_object_indices = current_scene_sub_object_index_array;
		current_scene_sub_object_index_array += sub_object->number_of_sub_object_indices;
		for (index_count = 0; index_count < sub_object->number_of_sub_object_indices; index_count++)
		{
			int sub_object_index = READ_INT(fp_mem_ptr);
			int object_index = READ_INT(fp_mem_ptr);

			sub_object->sub_object_indices[index_count].sub_object_index = sub_object_index;
			sub_object->sub_object_indices[index_count].object_index = object_index;
		}
	}

	number_of_sub_objects = READ_INT(fp_mem_ptr);
	sub_object->sub_objects = NULL;
	sub_object->number_of_sub_objects = number_of_sub_objects;
	if (number_of_sub_objects)
	{
		int sub_object_total = sub_object->number_of_sub_objects;
		int sub_object_count;
		OBJECT_3D_DATABASE_ENTRY *sub_objects = current_scene_sub_object_array;

		current_scene_sub_object_array += sub_object_total;
		sub_object->sub_objects = sub_objects;
		for (sub_object_count = 0; sub_object_count < sub_object_total; sub_object_count++)
			fp_mem_ptr = initialise_3d_sub_object(fp_mem_ptr, sub_object, &sub_objects[sub_object_count]);
	}
	return fp_mem_ptr;
}

/* unload_object_3d_database. A database that is in use can be left to be unloaded at the next update, one that is still being loaded isn't loaded any further. */
// FUNCTION: 0x43aaa0
void unload_object_3d_database(MEMORY_POOL pool, object_3d_id_number database_id, int unload_later)
{
	current_object_3d_database = get_object_3d_database(database_id);
	if (current_object_3d_database->loaded)
	{
		if (unload_later)
			current_object_3d_database->unload = 1;
		else
			destroy_object_3d_database(pool, database_id);
	}
	else
	{
		OBJECT_3D_DATABASE_LOAD *load = get_object_3d_database_load(database_id);

		switch (load->status)
		{
			case OBJECT_3D_DATABASE_LOAD_LOADING:
				cancel_object_3d_database_load(load);
				break;

			case OBJECT_3D_DATABASE_LOAD_ILLEGAL:
#line 2722
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Illegal status of asynchronous 3d loading");
				break;

			case OBJECT_3D_DATABASE_LOAD_UNLOADED:
#line 2733
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Trying to unload a previously unloaded object 3d database");
				break;

			default:
#line 2740
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unknown status of asynchronous 3d loading");
				break;
		}
	}
}

/* frees a database */
// FUNCTION: 0x43ab60
void destroy_object_3d_database(MEMORY_POOL pool, object_3d_id_number database_id)
{
	current_object_3d_database = get_object_3d_database(database_id);
	abort_rendering_system();
	destroy_object_3d_database_buffers(pool, current_object_3d_database);
	if (current_object_3d_database->texture_transformation_id_array)
	{
		safe_free(pool, current_object_3d_database->texture_transformation_id_array);
		current_object_3d_database->texture_transformation_id_array = NULL;
	}
	if (current_object_3d_database->coverage_meshes)
	{
		safe_free(pool, current_object_3d_database->coverage_meshes->triangles);
		safe_free(pool, current_object_3d_database->coverage_meshes);
		current_object_3d_database->coverage_meshes = NULL;
	}
	if (current_object_3d_database->camera_info_array)
	{
		safe_free(pool, current_object_3d_database->camera_info_array);
		current_object_3d_database->camera_info_array = NULL;
	}
	if (current_object_3d_database->camera_text_ptr)
	{
		safe_free(pool, current_object_3d_database->camera_text_ptr);
		current_object_3d_database->camera_text_ptr = NULL;
	}
	if (current_object_3d_database->scene_animations_array)
	{
		safe_free(pool, current_object_3d_database->scene_animations_array);
		current_object_3d_database->scene_animations_array = NULL;
	}
	if (current_object_3d_database->scene_animation_channels_array)
	{
		safe_free(pool, current_object_3d_database->scene_animation_channels_array);
		current_object_3d_database->scene_animation_channels_array = NULL;
	}
	if (current_object_3d_database->scene_animation_keyframes_array)
	{
		safe_free(pool, current_object_3d_database->scene_animation_keyframes_array);
		current_object_3d_database->scene_animation_keyframes_array = NULL;
	}
	if (current_object_3d_database->scene_link_array)
	{
		safe_free(pool, current_object_3d_database->scene_link_array);
		current_object_3d_database->scene_link_array = NULL;
	}
	if (current_object_3d_database->scene_light_array)
	{
		safe_free(pool, current_object_3d_database->scene_light_array);
		current_object_3d_database->scene_light_array = NULL;
	}
	if (current_object_3d_database->camera_flash_array)
	{
		safe_free(pool, current_object_3d_database->camera_flash_array);
		current_object_3d_database->camera_flash_array = NULL;
	}
	if (current_object_3d_database->camera_flash_headers_array)
	{
		safe_free(pool, current_object_3d_database->camera_flash_headers_array);
		current_object_3d_database->camera_flash_headers_array = NULL;
	}
	if (current_object_3d_database->scene_line_segment_headers_array)
	{
		safe_free(pool, current_object_3d_database->scene_line_segment_headers_array);
		current_object_3d_database->scene_line_segment_headers_array = NULL;
	}
	if (current_object_3d_database->scene_line_segments_array)
	{
		safe_free(pool, current_object_3d_database->scene_line_segments_array);
		current_object_3d_database->scene_line_segments_array = NULL;
	}
	if (current_object_3d_database->scene_sub_objects_array)
	{
		safe_free(pool, current_object_3d_database->scene_sub_objects_array);
		current_object_3d_database->scene_sub_objects_array = NULL;
	}
	if (current_object_3d_database->scene_sub_object_indices_array)
	{
		safe_free(pool, current_object_3d_database->scene_sub_object_indices_array);
		current_object_3d_database->scene_sub_object_indices_array = NULL;
	}
	if (current_object_3d_database->scene_simple_sub_object_array)
	{
		safe_free(pool, current_object_3d_database->scene_simple_sub_object_array);
		current_object_3d_database->scene_simple_sub_object_array = NULL;
	}
	if (current_object_3d_database->sub_object_quick_search_memory)
	{
		safe_free(pool, current_object_3d_database->sub_object_quick_search_memory);
		current_object_3d_database->sub_object_quick_search_memory = NULL;
	}
	if (current_object_3d_database->scene_texture_liveries_array)
	{
		safe_free(pool, current_object_3d_database->scene_texture_liveries_array);
		current_object_3d_database->scene_texture_liveries_array = NULL;
	}
	if (current_object_3d_database->scene_approximations_array)
	{
		safe_free(pool, current_object_3d_database->scene_approximations_array);
		current_object_3d_database->scene_approximations_array = NULL;
	}
	if (current_object_3d_database->scene_joint_array)
	{
		safe_free(pool, current_object_3d_database->scene_joint_array);
		current_object_3d_database->scene_joint_array = NULL;
	}
	if (current_object_3d_database->scene_locator_array)
	{
		safe_free(pool, current_object_3d_database->scene_locator_array);
		current_object_3d_database->scene_locator_array = NULL;
	}
	safe_free(pool, current_object_3d_database->scenes);
	current_object_3d_database->scenes = NULL;
	if (current_object_3d_database->cameras_array)
	{
		safe_free(pool, current_object_3d_database->cameras_array);
		current_object_3d_database->cameras_array = NULL;
	}
	if (current_object_3d_database->geometry_raw_data)
	{
		free_file_memory(pool, current_object_3d_database->geometry_raw_data);
		current_object_3d_database->geometry_raw_data = NULL;
	}
	current_object_3d_database->geometry = NULL;
	current_object_3d_database->object_database_surface_indices = NULL;
	current_object_3d_database->object_database_surfaces = NULL;
	if (current_object_3d_database->object_database_surface_points)
	{
		free_file_memory(pool, current_object_3d_database->object_database_surface_points);
		current_object_3d_database->object_database_surface_points = NULL;
	}
	unload_object_3d_textures(pool, current_object_3d_database);
	deinitialise_3d_objects_info(pool, current_object_3d_database);
	current_object_3d_database->loaded = 0;
	release_object_3d_database(current_object_3d_database);
	current_object_3d_database = NULL;
}

// FUNCTION: 0x43af40
void initialise_object_3d_database_scene_texture_animations(MEMORY_POOL pool, OBJECT_3D_DATABASE_INFO *db, int total_number_of_scenes)
{
	object_3d_id_number *allocated_transformation_id_array = NULL;
	object_3d_id_number transformation_id_array[MAXIMUM_NUMBER_OF_TEXTURE_TRANSFORMS];
	int pass;

	db->texture_transformation_id_array = NULL;
	for (pass = 0; pass < 2; pass++)
	{
		int total_number_of_texture_animation_indices = 0;
		int scene_index;

		for (scene_index = 0; scene_index < total_number_of_scenes; scene_index++)
		{
			int number_of_texture_transforms;
			OBJECT_3D_SCENE_DATABASE_ENTRY *scene = &db->scenes[scene_index];

			number_of_texture_transforms = 0;
			if (scene->number_of_lod_thresholds)
			{
				int lod_index;

				for (lod_index = 0; lod_index < scene->number_of_lod_thresholds; lod_index++)
				{
					if (scene->is_simple_object)
						add_object_3d_geometry_to_texture_transformation_list(scene->hierarchy.geometry_ids[lod_index], transformation_id_array, &number_of_texture_transforms);
					else
						recurse_get_object_3d_texture_transformation_list(&scene->hierarchy.sub_objects[lod_index], transformation_id_array, &number_of_texture_transforms);
				}
			}
			else
			{
				int sub_object_index;

				if (scene->is_simple_object)
				{
					for (sub_object_index = 0; sub_object_index < scene->number_of_sub_objects; sub_object_index++)
						add_object_3d_geometry_to_texture_transformation_list(scene->hierarchy.geometry_ids[sub_object_index], transformation_id_array, &number_of_texture_transforms);
				}
				else
				{
					add_object_3d_geometry_to_texture_transformation_list(scene->geometry_id, transformation_id_array, &number_of_texture_transforms);
					for (sub_object_index = 0; sub_object_index < scene->number_of_sub_objects; sub_object_index++)
						recurse_get_object_3d_texture_transformation_list(&scene->hierarchy.sub_objects[sub_object_index], transformation_id_array, &number_of_texture_transforms);
				}
			}
			if (pass == 1)
			{
				scene->number_of_texture_transformations = number_of_texture_transforms;
				if (scene->number_of_texture_transformations)
				{
					scene->texture_transformation_ids = &allocated_transformation_id_array[total_number_of_texture_animation_indices];
					memcpy(scene->texture_transformation_ids, transformation_id_array, scene->number_of_texture_transformations * sizeof(object_3d_id_number));
				}
				else
					scene->texture_transformation_ids = NULL;
			}
			total_number_of_texture_animation_indices += number_of_texture_transforms;
		}
		if (pass == 0)
		{
			if (!total_number_of_texture_animation_indices)
				return;
			allocated_transformation_id_array = safe_malloc_aligned_memory(pool, total_number_of_texture_animation_indices * sizeof(object_3d_id_number), 0);
			db->texture_transformation_id_array = allocated_transformation_id_array;
		}
	}
}

// FUNCTION: 0x43b100
void recurse_get_object_3d_texture_transformation_list(OBJECT_3D_DATABASE_ENTRY *scene, object_3d_id_number *list, int *number_of_entries)
{
	int count;

	add_object_3d_geometry_to_texture_transformation_list(scene->geometry_id, list, number_of_entries);
	for (count = 0; count < scene->number_of_sub_objects; count++)
		recurse_get_object_3d_texture_transformation_list(&scene->sub_objects[count], list, number_of_entries);
}

// FUNCTION: 0x43b150
void add_object_3d_geometry_to_texture_transformation_list(object_3d_id_number geometry_id, object_3d_id_number *list, int *number_of_entries)
{
	OBJECT_3D *geometry = get_object_3d_geometry_ptr(geometry_id);
	int surfaces_left;
	object_3d_id_number transformation_id;

	if (!geometry)
		return;
	get_object_3d_database(geometry_id);
	current_object_3d_surface = geometry->opaque.surfaces;
	for (surfaces_left = geometry->opaque.number_of_surfaces; surfaces_left > 0; surfaces_left--)
	{
		read_object_3d_surface_header(current_object_3d_surface);
		if (current_object_3d_surface->flags.texture_transform)
		{
			transformation_id = geometry_id;
			ID_TYPE(transformation_id) = OBJECT_3D_ID_TYPE_TEXTURE_TRANSFORM;
			ID_INDEX(transformation_id) = current_object_3d_texture_transform_index;
			add_object_3d_texture_transformation_to_list(list, number_of_entries, transformation_id);
		}
		current_object_3d_surface = get_object_3d_next_surface(current_object_3d_surface);
	}
	current_object_3d_surface = geometry->translucent.surfaces;
	for (surfaces_left = geometry->translucent.number_of_surfaces; surfaces_left > 0; surfaces_left--)
	{
		read_object_3d_surface_header(current_object_3d_surface);
		if (current_object_3d_surface->flags.texture_transform)
		{
			transformation_id = geometry_id;
			ID_TYPE(transformation_id) = OBJECT_3D_ID_TYPE_TEXTURE_TRANSFORM;
			ID_INDEX(transformation_id) = current_object_3d_texture_transform_index;
			add_object_3d_texture_transformation_to_list(list, number_of_entries, transformation_id);
		}
		current_object_3d_surface = get_object_3d_next_surface(current_object_3d_surface);
	}
}

// FUNCTION: 0x43b260
void add_object_3d_texture_transformation_to_list(object_3d_id_number *list, int *number_of_entries, object_3d_id_number transformation_id)
{
	int count;

	for (count = 0; count < *number_of_entries; count++)
	{
		if (ID_INDEX(list[count]) == ID_INDEX(transformation_id))
			return;
	}
	list[*number_of_entries] = transformation_id;
	(*number_of_entries)++;
}

// FUNCTION: 0x43b2b0
OBJECT_3D_DATABASE_LOAD *get_free_object_3d_database_load(void)
{
	int count = 0;

	while (object_3d_databases_load_requests_array[count].in_use)
	{
		count++;
		if (count >= MAXIMUM_3D_OBJECT_DATABASE_LOADS)
			return NULL;
	}
	return &object_3d_databases_load_requests_array[count];
}

// FUNCTION: 0x43b2e0
OBJECT_3D_DATABASE_LOAD *get_object_3d_database_load(object_3d_id_number database_id)
{
	int count;

	for (count = 0; count < MAXIMUM_3D_OBJECT_DATABASE_LOADS; count++)
	{
		if (object_3d_databases_load_requests_array[count].in_use
			&& ID_DATABASE_ID(object_3d_databases_load_requests_array[count].database_id) == ID_DATABASE_ID(database_id)
			&& ID_DATABASE_INDEX(object_3d_databases_load_requests_array[count].database_id) == ID_DATABASE_INDEX(database_id)
			&& ID_TYPE(object_3d_databases_load_requests_array[count].database_id) == ID_TYPE(database_id)
			&& ID_INDEX(object_3d_databases_load_requests_array[count].database_id) == ID_INDEX(database_id))
			return &object_3d_databases_load_requests_array[count];
	}
	return NULL;
}

/* takes the files that have been loaded; returns whether all are there */
// FUNCTION: 0x43b370
int update_object_3d_database_load(OBJECT_3D_DATABASE_LOAD *load)
{
	int result;

	if (!load->information_data)
	{
		load->information_data = get_asynchronous_file_data(load->information_file);
		if (load->information_data)
		{
			if (is_asynchronous_file_load_finished(load->information_file))
				load->information_file = NULL;
			else
			{
#line 3324
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Error loading database");
			}
		}
	}
	if (!load->texture_data && load->texture_file)
	{
		load->texture_data = get_asynchronous_file_data(load->texture_file);
		if (load->texture_data)
		{
			if (is_asynchronous_file_load_finished(load->texture_file))
				load->texture_file = NULL;
			else
			{
#line 3341
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Error loading database");
			}
		}
	}
	if (!load->geometry_data && load->geometry_file)
	{
		load->geometry_data = get_asynchronous_file_data(load->geometry_file);
		if (load->geometry_data)
		{
			if (is_asynchronous_file_load_finished(load->geometry_file))
				load->geometry_file = NULL;
			else
			{
#line 3358
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Error loading database");
			}
		}
	}
	if (!load->geometry_points_data && load->geometry_points_file)
	{
		load->geometry_points_data = get_asynchronous_file_data(load->geometry_points_file);
		if (load->geometry_points_data)
		{
			if (is_asynchronous_file_load_finished(load->geometry_points_file))
				load->geometry_points_file = NULL;
			else
			{
#line 3375
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Error loading database");
			}
		}
	}
	if (!load->database_data && load->database_file)
	{
		load->database_data = get_asynchronous_file_data(load->database_file);
		if (load->database_data)
		{
			if (is_asynchronous_file_load_finished(load->database_file))
				load->database_file = NULL;
			else
			{
#line 3392
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Error loading database");
			}
		}
	}
	result = 0;
	if (load->information_data && load->texture_data && load->geometry_data && load->geometry_points_data && load->database_data)
		result = 1;
	return result;
}

/* finishes the databases whose files have all been loaded, and unloads the ones that aren't wanted any more */
// FUNCTION: 0x43b540
void update_object_3d_database_loads(void *data)
{
	int count;

	for (count = 0; count < MAXIMUM_3D_OBJECT_DATABASE_LOADS; count++)
	{
		OBJECT_3D_DATABASE_LOAD *load = &object_3d_databases_load_requests_array[count];

		if (load->in_use)
		{
			if (update_object_3d_database_load(load))
			{
				create_object_3d_database_from_load(load->pool, load);
				load->information_data = NULL;
				safe_free(load->pool, load->texture_data);
				load->texture_data = NULL;
				load->geometry_data = NULL;
				load->geometry_points_data = NULL;
				safe_free(load->pool, load->database_data);
				load->database_data = NULL;
				load->database->loaded = 1;
				load->database = NULL;
				load->information_data = NULL;
				load->texture_data = NULL;
				load->geometry_data = NULL;
				load->geometry_points_data = NULL;
				load->database_data = NULL;
				RESET_MEMORY_POOL(load->pool)
				INVALIDATE_ID(load->database_id)
				load->status = OBJECT_3D_DATABASE_LOAD_UNUSED;
				load->in_use = 0;
			}
		}
	}
	for (count = 0; count < MAXIMUM_3D_OBJECT_DATABASES; count++)
	{
		if (object_3d_databases_array[count].in_use && object_3d_databases_array[count].loaded && object_3d_databases_array[count].unload)
		{
			object_3d_id_number database_id;

			CLEAR_ID(database_id)
			ID_DATABASE_ID(database_id) = object_3d_databases_array[count].database_counter;
			ID_DATABASE_INDEX(database_id) = count;
			unload_object_3d_database(object_3d_databases_array[count].pool, database_id, 0);
		}
	}
}

/* stops loading a database */
// FUNCTION: 0x43b640
void cancel_object_3d_database_load(OBJECT_3D_DATABASE_LOAD *load)
{
	if (load->information_file)
	{
		cancel_asynchronous_file_load(load->information_file);
		load->information_file = NULL;
	}
	if (load->texture_file)
	{
		cancel_asynchronous_file_load(load->texture_file);
		load->texture_file = NULL;
	}
	if (load->geometry_file)
	{
		cancel_asynchronous_file_load(load->geometry_file);
		load->geometry_file = NULL;
	}
	if (load->geometry_points_file)
	{
		cancel_asynchronous_file_load(load->geometry_points_file);
		load->geometry_points_file = NULL;
	}
	if (load->database_file)
	{
		cancel_asynchronous_file_load(load->database_file);
		load->database_file = NULL;
	}
	if (load->information_data)
	{
		safe_free(load->pool, load->information_data);
		load->information_data = NULL;
	}
	if (load->texture_data)
	{
		safe_free(load->pool, load->texture_data);
		load->texture_data = NULL;
	}
	if (load->geometry_data)
	{
		safe_free(load->pool, load->geometry_data);
		load->geometry_data = NULL;
	}
	if (load->geometry_points_data)
	{
		safe_free(load->pool, load->geometry_points_data);
		load->geometry_points_data = NULL;
	}
	if (load->database_data)
	{
		safe_free(load->pool, load->database_data);
		load->database_data = NULL;
	}
	load->database->loaded = 0;
	release_object_3d_database(load->database);
	load->database = NULL;
	INVALIDATE_ID(load->database_id)
	RESET_MEMORY_POOL(load->pool)
	load->status = OBJECT_3D_DATABASE_LOAD_UNUSED;
	load->in_use = 0;
}
