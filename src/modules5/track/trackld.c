/* \modules5\track\trackld.c: loads a track and builds the sectors, objects, lights and effects of the track system from its 3D
   database. Names are FR2's where it has them (it kept these functions in trackini.c). Original range 0x45e810-0x4632fd. */

#include <windows.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include <float.h>
#include <debug.h>
#include <memalloc.h>
#include <safemem.h>
#include <safestr.h>
#include <mfile.h>
#include <random.h>
#include <rgb.h>
#include <vector.h>
#include <matrix.h>
#include <obj3d.h>
#include <trackdb.h>
#include <3dcamera.h>

#define MAXIMUM_LINE_LENGTH 256
#define NUMBER_OF_LIGHT_AREA_PASSES 2
#define MINIMUM_SUN_FLARE_SIZE 0.0001f
#define HUGE_OBJECT_DISTANCE 768.0f			/* an object seen from further away belongs to no sector */
#define MAXIMUM_DETAIL_OBJECTS_VIEW_DISTANCE 200.0f

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define RANDOM_NUMBER() (random_number_seed = random_number_seed * 1103515245 + 12345, (random_number_seed >> 16) & 0x7fff)

#define ALIGN_16(value) (((value) + 15) & ~15)
#define SET_VECTOR(v, x_value, y_value, z_value) \
	(v).x = x_value; \
	(v).y = y_value; \
	(v).z = z_value; \
	(v).w = 1.0f

/* sides of a sector that a point lies outside of */
#define OUTCODE_X_MIN 1
#define OUTCODE_Z_MIN 2
#define OUTCODE_X_MAX 4
#define OUTCODE_Z_MAX 8

#define GET_OUTCODE(outcode, x, z) \
	if (x < xmin) \
		outcode |= OUTCODE_X_MIN; \
	if (x > xmax) \
		outcode |= OUTCODE_X_MAX; \
	if (z < zmin) \
		outcode |= OUTCODE_Z_MIN; \
	if (z > zmax) \
		outcode |= OUTCODE_Z_MAX

typedef struct
{
	float r;
	float g;
	float b;
	float a;
} FLOAT_COLOUR;

typedef struct
{
	float x;
	float z;
} POINT_2D;

/* a light of a scene */
typedef struct SCENE_LIGHT
{
	VECTOR position;
	VECTOR direction;
	VECTOR centre;
	FLOAT_COLOUR diffuse;
	FLOAT_COLOUR ambient;
	float squared_radius;
	int light_name_index;
	int coverage_mesh_index;
} SCENE_LIGHT;

typedef struct
{
	float xmin;
	float xmax;
	float ymin;
	float ymax;
	float zmin;
	float zmax;
} OBJECT_3D_BOUNDS;

/* one of the lines that hide what is behind them */
struct TRACK_BOUNDARY_LINE
{
	object_3d_id_number type_id;
	float x;
	float z;
	float x_direction;
	float z_direction;
	float length;
	float reciprocal_length;
};

extern TRACK_OBJECT_3D_DATABASE *get_object_3d_database(object_3d_id_number id);
extern TRACK_OBJECT_3D_SCENE *get_object_3d_scene_ptr(object_3d_id_number id);
extern OBJECT_3D_BOUNDS *get_object_3d_bounding_box(object_3d_id_number id);
extern char *get_object_3d_name_from_id(object_3d_id_number id);
extern char *get_object_3d_camera_name_from_id(object_3d_id_number camera_id);
extern int get_object_3d_number_of_boundary_lines(object_3d_id_number id);
extern TRACK_BOUNDARY_LINE *get_object_3d_boundary_lines(object_3d_id_number id);
extern float get_object_3d_maximum_lod_distance(object_3d_id_number id);
extern TRACK_OBJECT_INSTANCE *construct_3d_object_using_memory(object_3d_id_number id, char *memory, int *memory_size_used);
extern int get_object_3d_scene_has_joints(object_3d_id_number object);
extern float get_object_3d_scene_joint_animation_length(object_3d_id_number object);
extern void set_object_3d_instance_joint_information(TRACK_OBJECT_INSTANCE *instance, float time);
extern object_3d_id_number get_object_3d_light_id_from_name(object_3d_id_number database_id, char *name);
extern SCENE_LIGHT *get_3d_scene_light(object_3d_id_number scene_id, unsigned int light_id, int light_depth);
extern int infinite_line_line_2d_intercept(VECTOR start1, VECTOR end1, VECTOR start2, VECTOR end2, VECTOR *intersection, float *distance1,
	float *distance2);
extern void vector_xyz_normalise_function(VECTOR *result, VECTOR *vector);
extern void vector_xyz_cross_product_function(VECTOR *result, VECTOR *a, VECTOR *b);
extern void reset_texture_list(TEXTURE_LIST *list);
extern int get_texture_in_texture_list(TEXTURE_LIST *list, TEXTURE *texture);
extern void add_texture_to_texture_list(TEXTURE_LIST *list, TEXTURE *texture);
extern void reset_3d_ground_elevation_system(void);
extern void build_track_sector_quadtree(TRACK_SECTOR *sector);
extern void destroy_track_sector_quadtree(TRACK_SECTOR *sector);
extern void find_track_particle_effects(void);
extern void create_track_particle_emitters(void);
extern void destroy_track_particle_emitters(void);
extern void initialise_leaf_areas(int number);
extern void deinitialise_leaf_areas(void);
extern void reset_leaf_area(int area);
extern void set_leaf_area(int area, VECTOR *position, VECTOR *width, VECTOR *height, VECTOR *length);
extern void set_number_of_leaf_areas(int number);
extern void set_snow_density(float density);
extern unsigned int get_renderer_type(void);

void unload_current_track(void);
void initialise_track_sector_textures(void);
void initialise_track_light_areas(void);
int is_light_triangle_in_sector(int outcode, float *x, float *z, float xmin, float zmin, float xmax, float zmax);
void initialise_track_lighting_conditions(void);
void initialise_track_environment_configuration(char *trackname);
void initialise_track_camera_flashes(TRACK_OBJECT_3D_SCENE *base_scene);
void initialise_track_objects_texture_transforms(void);
void initialise_track_animated_textures(void);
void initialise_track_light_flares(void);
void initialise_track_leaf_areas(void);

int track_particle_effects_enabled = 1;

// FUNCTION: 0x45e810
void set_track_particle_effects_enabled(int enabled)
{
	track_particle_effects_enabled = enabled;
}

// FUNCTION: 0x45e840
void load_track(char *trackname, int single_player)
{
	int x;
	int z;
	int count;
	int size;
	int track_objects_memory_required;
	int huge_objects_memory_required;
	int moveable_objects_memory_required;
	int animating_objects_memory_required;
	int track_headers_memory_required;
	int sector_index;
	char *track_memory_ptr;
	char *huge_objects_ptr;
	char *animating_objects_ptr;
	char *moveable_objects_ptr;
	char name[256];
	float world_x_min;
	float world_x_max;
	float world_z_min;
	float world_z_max;

	reset_3d_ground_elevation_system();
	unload_current_track();
	if (!trackname)
	{
#line 137 "\modules5\track\trackld.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("TRACKINI: Load Track called with NULL Track Parameter");
	}
	safe_strcpy(track_data.track_name, sizeof(track_data.track_name), trackname);
	track_data.single_player = single_player;
	safe_sprintf(name, sizeof(name), "%s\\%s", get_track_base_directory(), trackname);
	track_data.database_id = load_object_3d_database(track_data.database_memory_pool, name);
	track_data.horizon_id = get_object_3d_id_from_name(track_data.database_id, "SKYDOME");
	track_data.mini_horizon_id = get_object_3d_id_from_name(track_data.database_id, "MINI_SKYDOME");
	safe_sprintf(name, sizeof(name), "%s_CUT_UP", trackname);
	track_data.base_id = get_object_3d_id_from_name(track_data.database_id, name);
	if (!OBJECT_3D_ID_VALID(track_data.base_id))
	{
#line 176 "\modules5\track\trackld.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Track %s does not have the correct track name in the export", trackname);
	}
	track_data.base_scene = get_object_3d_scene_ptr(track_data.base_id);
	if (track_data.base_scene)
	{
		TRACK_BOUNDARY_LINE *lines;

		track_occlusion_info.number_of_occluders = get_object_3d_number_of_boundary_lines(track_data.base_id);
		lines = get_object_3d_boundary_lines(track_data.base_id);
		for (count = 0; count < track_occlusion_info.number_of_occluders; count++)
		{
			VECTOR up;
			VECTOR direction;

			track_occlusion_info.occluders[count].point1.x = lines[count].x;
			track_occlusion_info.occluders[count].point1.y = 0.0f;
			track_occlusion_info.occluders[count].point1.z = lines[count].z;
			track_occlusion_info.occluders[count].point1.w = 0.0f;
			track_occlusion_info.occluders[count].point2.x = lines[count].x + lines[count].x_direction * lines[count].length;
			track_occlusion_info.occluders[count].point2.y = 0.0f;
			track_occlusion_info.occluders[count].point2.z = lines[count].z + lines[count].z_direction * lines[count].length;
			track_occlusion_info.occluders[count].point2.w = 0.0f;
			direction.x = lines[count].x_direction;
			direction.y = 0.0f;
			direction.z = lines[count].z_direction;
			direction.w = 0.0f;
			up.x = 0.0f;
			up.y = 1.0f;
			up.z = 0.0f;
			up.w = 0.0f;
			vector_xyz_cross_product_function(&track_occlusion_info.occluders[count].normal, &direction, &up);
			vector_xyz_normalise_function(&track_occlusion_info.occluders[count].normal, &track_occlusion_info.occluders[count].normal);
			track_occlusion_info.occluders[count].normal_dot_point1 = vector_xyz_dot_product_function(&track_occlusion_info.occluders[count].point1,
				&track_occlusion_info.occluders[count].normal);
			track_occlusion_info.occluders[count].radius = vector_xyz_range(&track_occlusion_info.occluders[count].point1,
				&track_occlusion_info.occluders[count].point2) * 0.5f;
		}
	}
	safe_sprintf(name, sizeof(name), "%s_REFLECTION", trackname);
	track_data.reflection_scene = NULL;
	track_data.reflection_id = get_object_3d_id_from_name(track_data.database_id, name);
	if (OBJECT_3D_ID_VALID(track_data.reflection_id))
		track_data.reflection_scene = get_object_3d_scene_ptr(track_data.reflection_id);
	track_data.sector_size = 64.0f;
	world_x_max = 0.0f;
	world_x_min = 0.0f;
	world_z_max = 0.0f;
	world_z_min = 0.0f;
	for (count = 0; count < track_data.base_scene->number_of_placements; count++)
	{
		if (count == 0)
		{
			world_x_max = track_data.base_scene->placements[count].x;
			world_x_min = track_data.base_scene->placements[count].x;
			world_z_max = track_data.base_scene->placements[count].z;
			world_z_min = track_data.base_scene->placements[count].z;
		}
		get_object_3d_bounding_box(track_data.base_scene->placements[count].object);
		if (track_data.base_scene->placements[count].y != 0.0f)
			track_data.sector_size = track_data.base_scene->placements[count].y;
		world_x_min = MIN(world_x_min, track_data.base_scene->placements[count].x);
		world_x_max = MAX(world_x_max, track_data.base_scene->placements[count].x);
		world_z_min = MIN(world_z_min, track_data.base_scene->placements[count].z);
		world_z_max = MAX(world_z_max, track_data.base_scene->placements[count].z);
	}
	if (track_data.reflection_scene)
	{
		for (count = 0; count < track_data.reflection_scene->number_of_placements; count++)
		{
			world_x_min = MIN(world_x_min, track_data.reflection_scene->placements[count].x);
			world_x_max = MAX(world_x_max, track_data.reflection_scene->placements[count].x);
			world_z_min = MIN(world_z_min, track_data.reflection_scene->placements[count].z);
			world_z_max = MAX(world_z_max, track_data.reflection_scene->placements[count].z);
		}
	}
	track_data.sector_grid_width = (int)((world_x_max - world_x_min) / track_data.sector_size) + 1;
	track_data.sector_grid_height = (int)((world_z_max - world_z_min) / track_data.sector_size) + 1;
	world_x_min -= track_data.sector_size * 0.5f;
	world_z_min -= track_data.sector_size * 0.5f;
	track_data.sector_position_x = world_x_min;
	track_data.sector_position_z = world_z_min;
	track_data.number_of_sectors = track_data.sector_grid_width * track_data.sector_grid_height;
	safe_sprintf(name, sizeof(name), "%s_OBJECTS", trackname);
	track_data.objects_id = get_object_3d_id_from_name(track_data.database_id, name);
	track_data.objects_scene = NULL;
	if (OBJECT_3D_ID_VALID(track_data.objects_id))
		track_data.objects_scene = get_object_3d_scene_ptr(track_data.objects_id);
	safe_sprintf(name, sizeof(name), "%s_ANIMATIONS", trackname);
	track_data.animations_id = get_object_3d_id_from_name(track_data.database_id, name);
	track_data.animations_scene = NULL;
	if (OBJECT_3D_ID_VALID(track_data.animations_id))
		track_data.animations_scene = get_object_3d_scene_ptr(track_data.animations_id);
	safe_sprintf(name, sizeof(name), "%s_PARTICLES", trackname);
	*(object_3d_id_number *)&track_data.particles.id = get_object_3d_id_from_name(track_data.database_id, name);
	track_data.particles.scene = NULL;
	if (OBJECT_3D_ID_VALID(*(object_3d_id_number *)&track_data.particles.id))
		track_data.particles.scene = (struct SCENE *)get_object_3d_scene_ptr(*(object_3d_id_number *)&track_data.particles.id);
	safe_sprintf(name, sizeof(name), "%s_LIGHT_FLARES", trackname);
	track_data.light_flares_id = get_object_3d_id_from_name(track_data.database_id, name);
	track_data.light_flares_scene = NULL;
	if (OBJECT_3D_ID_VALID(track_data.light_flares_id))
		track_data.light_flares_scene = get_object_3d_scene_ptr(track_data.light_flares_id);
	safe_sprintf(name, sizeof(name), "%s_FALLING_LEAVES", trackname);
	track_data.falling_leaves_id = get_object_3d_id_from_name(track_data.database_id, name);
	track_data.falling_leaves_scene = NULL;
	if (OBJECT_3D_ID_VALID(track_data.falling_leaves_id))
		track_data.falling_leaves_scene = get_object_3d_scene_ptr(track_data.falling_leaves_id);
	track_objects_memory_required = 0;
	for (count = 0; count < track_data.base_scene->number_of_placements; count++)
	{
		construct_3d_object_using_memory(track_data.base_scene->placements[count].object, NULL, &size);
		size = ALIGN_16(size);
		track_objects_memory_required += size;
	}
	if (track_data.reflection_scene)
	{
		for (count = 0; count < track_data.reflection_scene->number_of_placements; count++)
		{
			construct_3d_object_using_memory(track_data.reflection_scene->placements[count].object, NULL, &size);
			size = ALIGN_16(size);
			track_objects_memory_required += size;
		}
	}
	track_headers_memory_required = track_data.number_of_sectors * sizeof(TRACK_SECTOR) + track_data.sector_grid_height * sizeof(TRACK_SECTOR **) + track_data.sector_grid_width * sizeof(TRACK_SECTOR *) * track_data.sector_grid_height;
	track_headers_memory_required = ALIGN_16(track_headers_memory_required);
	track_memory_ptr = safe_malloc_aligned_memory(track_data.instance_memory_pool, track_headers_memory_required + track_objects_memory_required, 0);
	track_memory_ptr = (char *)ALIGN_16((unsigned int)track_memory_ptr);
	track_data.sector_grid = (TRACK_SECTOR ***)track_memory_ptr;
	track_memory_ptr += track_data.sector_grid_height * sizeof(TRACK_SECTOR **);
	for (count = 0; count < track_data.sector_grid_height; count++)
	{
		track_data.sector_grid[count] = (TRACK_SECTOR **)track_memory_ptr;
		track_memory_ptr += track_data.sector_grid_width * sizeof(TRACK_SECTOR *);
	}
	track_data.sectors = (TRACK_SECTOR *)track_memory_ptr;
	track_memory_ptr += track_data.number_of_sectors * sizeof(TRACK_SECTOR);
	track_memory_ptr = (char *)ALIGN_16((unsigned int)track_memory_ptr);
	sector_index = 0;
	for (z = 0; z < track_data.sector_grid_height; z++)
	{
		TRACK_SECTOR **ptr = track_data.sector_grid[z];

		for (x = 0; x < track_data.sector_grid_width; x++)
		{
			ptr[x] = &track_data.sectors[sector_index];
			track_data.sectors[sector_index].radius = 0.0f;
			track_data.sectors[sector_index].occlusion_radius = 0.0f;
			track_data.sectors[sector_index].number_of_objects = 0;
			track_data.sectors[sector_index].number_of_shared_objects = 0;
			track_data.sectors[sector_index].number_of_light_areas = 0;
			track_data.sectors[sector_index].number_of_lights = 0;
			track_data.sectors[sector_index].occlude_objects = 0;
			track_data.sectors[sector_index].objects = NULL;
			track_data.sectors[sector_index].shared_objects = NULL;
			track_data.sectors[sector_index].tyremarks = NULL;
			track_data.sectors[sector_index].moveable_objects = NULL;
			track_data.sectors[sector_index].base_object = NULL;
			track_data.sectors[sector_index].camera_flashes = NULL;
			track_data.sectors[sector_index].reflection_object = NULL;
			track_data.sectors[sector_index].light_areas = NULL;
			track_data.sectors[sector_index].quadtree = NULL;
			track_data.sectors[sector_index].lights = NULL;
			sector_index++;
		}
	}
	if (track_data.base_scene || track_data.reflection_scene)
	{
		TRACK_SECTOR *this_sector;

		if (track_data.base_scene)
		{
			for (count = 0; count < track_data.base_scene->number_of_placements; count++)
			{
				TRACK_OBJECT_PLACEMENT *link = &track_data.base_scene->placements[count];

				this_sector = get_track_sector_from_position(link->x, link->z);
				if (this_sector)
				{
					if ((*(object_3d_id_number *)&link->sub_object & 0xffff0000) == 0xffff0000)
						this_sector->base_object = (TRACK_OBJECT_INSTANCE *)link;
				}
			}
		}
		if (track_data.reflection_scene)
		{
			for (count = 0; count < track_data.reflection_scene->number_of_placements; count++)
			{
				TRACK_OBJECT_PLACEMENT *link = &track_data.reflection_scene->placements[count];

				this_sector = get_track_sector_from_position(link->x, link->z);
				if (this_sector)
					this_sector->reflection_object = (TRACK_OBJECT_INSTANCE *)link;
			}
		}
		for (z = 0; z < track_data.sector_grid_height; z++)
		{
			TRACK_OBJECT_PLACEMENT *link;

			for (x = 0; x < track_data.sector_grid_width; x++)
			{
				this_sector = get_track_sector_from_sector_indices(x, z);
				link = (TRACK_OBJECT_PLACEMENT *)this_sector->base_object;
				if (link)
				{
					this_sector->base_object = construct_3d_object_using_memory(link->object, track_memory_ptr, &size);
					track_memory_ptr += size;
					track_memory_ptr = (char *)ALIGN_16((unsigned int)track_memory_ptr);
					get_4d_transformation_matrix(&this_sector->base_object->vp, link->heading, 0.0f, 0.0f, link->x, 0.0f, link->z);
					build_track_sector_quadtree(this_sector);
				}
				link = (TRACK_OBJECT_PLACEMENT *)this_sector->reflection_object;
				if (link)
				{
					this_sector->reflection_object = construct_3d_object_using_memory(link->object, track_memory_ptr, &size);
					track_memory_ptr += size;
					track_memory_ptr = (char *)ALIGN_16((unsigned int)track_memory_ptr);
					get_4d_transformation_matrix(&this_sector->reflection_object->vp, link->heading, 0.0f, 0.0f, link->x, 0.0f, link->z);
				}
			}
		}
	}
	track_data.number_of_huge_objects = 0;
	track_data.number_of_detail_objects = 0;
	track_data.number_of_moveable_objects = 0;
	if (track_data.objects_scene)
	{
		TRACK_OBJECT_INSTANCE *instance;
		float lod_max_distance;
		float detail_objects_maximum_view_distance = 0.0f;	/* source uncertain: set to 0.0f again before its loop, but the slots need this one */

		track_objects_memory_required = 0;
		huge_objects_memory_required = 0;
		moveable_objects_memory_required = 0;
		animating_objects_memory_required = 0;
		if (track_data.objects_scene)
		{
			for (count = 0; count < track_data.objects_scene->number_of_placements; count++)
			{
				TRACK_OBJECT_PLACEMENT *link = &track_data.objects_scene->placements[count];
				TRACK_SECTOR *this_sector;

				if (link->single_player && !track_data.single_player)
					continue;
				this_sector = get_track_sector_from_position(link->x, link->z);
				switch (get_track_object_type(link->sub_object.number))
				{
					case TRACK_OBJECT_TYPE_MOVEABLE:
					{
						int number_of_fragments = get_track_object_number_of_fragments(link->object);
						int fragment_index;

						for (fragment_index = 0; fragment_index < number_of_fragments; fragment_index++)
						{
							object_3d_id_number fragment_id;

							if (number_of_fragments == 1)
								fragment_id = link->object;
							else
								fragment_id = get_track_object_fragment(link->object, fragment_index)->object;
							construct_3d_object_using_memory(fragment_id, NULL, &size);
							track_data.number_of_moveable_objects++;
							size = ALIGN_16(size);
							moveable_objects_memory_required += size;
						}
						break;
					}

					case TRACK_OBJECT_TYPE_DETAIL:
						if (this_sector)
						{
							construct_3d_object_using_memory(link->object, NULL, &size);
							this_sector->number_of_shared_objects++;
							track_data.number_of_detail_objects++;
							track_objects_memory_required += size;
						}
						else
						{
#line 698 "\modules5\track\trackld.c"
							set_error_location(__FILE__, __LINE__, 0); error_printf(" ---- Artist error:\n\nTrack: %s\n\nTrack detailed proxy object has been placed outside the whole of the track\n\nObject name: %s\n\nPosition in Maya: %f, %f\n\nTrack bounds: X: %f to %f Z: %f to %f", trackname, get_object_3d_name_from_id(link->object), -link->x, link->z, track_data.sector_position_x, track_data.sector_position_x + track_data.sector_grid_width * track_data.sector_size, track_data.sector_position_z, track_data.sector_position_z + track_data.sector_grid_height * track_data.sector_size);
						}
						break;

					case TRACK_OBJECT_TYPE_NORMAL:
					case TRACK_OBJECT_TYPE_4:
					case TRACK_OBJECT_TYPE_5:
					{
						float lod_max_distance;

						construct_3d_object_using_memory(link->object, NULL, &size);
						lod_max_distance = get_object_3d_maximum_lod_distance(link->object);
						if (lod_max_distance == 0.0f || lod_max_distance > HUGE_OBJECT_DISTANCE)
						{
							track_data.number_of_huge_objects++;
							size = ALIGN_16(size);
							huge_objects_memory_required += size;
						}
						else
						{
							if (this_sector)
								this_sector->number_of_objects++;
							else
							{
#line 744 "\modules5\track\trackld.c"
								set_error_location(__FILE__, __LINE__, 0); error_printf(" ---- Artist error:\n\nTrack: %s\n\nTrack side object has been placed outside the whole of the track\n\nObject name: %s\n\nPosition in Maya: %f, %f\n\nTrack bounds: X: %f to %f, Z: %f to %f", trackname, get_object_3d_name_from_id(link->object), -link->x, link->z, track_data.sector_position_x, track_data.sector_position_x + track_data.sector_grid_width * track_data.sector_size, track_data.sector_position_z, track_data.sector_position_z + track_data.sector_grid_height * track_data.sector_size);
							}
							track_objects_memory_required += size;
						}
						break;
					}

					default:
#line 767 "\modules5\track\trackld.c"
						set_error_location(__FILE__, __LINE__, 0); error_printf("Unknown type of track side object");
						break;
				}
			}
			for (count = 0; count < track_data.number_of_sectors; count++)
			{
				if (track_data.sectors[count].number_of_objects)
					track_headers_memory_required += track_data.sectors[count].number_of_objects * sizeof(TRACK_SECTOR_OBJECT);
				if (track_data.sectors[count].number_of_shared_objects)
					track_headers_memory_required += track_data.sectors[count].number_of_shared_objects * sizeof(TRACK_SECTOR_OBJECT);
			}
		}
		if (track_data.animations_scene)
		{
			int camera_index;

			for (camera_index = 0; camera_index < track_data.animations_scene->number_of_cameras; camera_index++)
			{
				char *camera_name = get_object_3d_camera_name_from_id(track_data.animations_scene->cameras[camera_index].name_id);
				object_3d_id_number scene_id = get_object_3d_id_from_name(track_data.database_id, camera_name);
				TRACK_OBJECT_3D_DATABASE *db;
				OBJECT_3D_CAMERA *camera;

				if (!OBJECT_3D_ID_VALID(scene_id))
				{
#line 818 "\modules5\track\trackld.c"
					set_error_location(__FILE__, __LINE__, 0); error_printf("Artist error:\n\nThere is an animated object, which is supposed to be constructed as\n\n'%s'\n\nBut this object does not exist", camera_name);
				}
				db = get_object_3d_database(scene_id);
				camera = &db->cameras[track_data.animations_scene->cameras[camera_index].index];
				if (!camera->animation)
				{
#line 826 "\modules5\track\trackld.c"
					set_error_location(__FILE__, __LINE__, 0); error_printf("Artist error\n\nAnimated track object with no keyframes\n\nObject name: %s\n\n", camera_name);
				}
				if (get_object_3d_camera_animation_timelength(camera) < 0.01f)
				{
#line 831 "\modules5\track\trackld.c"
					set_error_location(__FILE__, __LINE__, 0); error_printf("Artist error\n\nAnimated track object with a very short animation time length\n\nObject name: %s\n\nTime length: %f\n\n", camera_name, get_object_3d_camera_animation_timelength(camera));
				}
				construct_3d_object_using_memory(scene_id, NULL, &size);
				size = ALIGN_16(size);
				animating_objects_memory_required += size;
				track_data.number_of_animating_objects++;
			}
		}
		track_headers_memory_required = ALIGN_16(track_headers_memory_required);
		track_data.objects_memory_allocated = safe_malloc_aligned_memory(track_data.instance_memory_pool, track_objects_memory_required + track_headers_memory_required, 0);
		track_memory_ptr = track_data.objects_memory_allocated;
		huge_objects_ptr = NULL;
		if (track_data.number_of_huge_objects)
		{
			track_data.huge_objects = safe_malloc_aligned_memory(track_data.instance_memory_pool, track_data.number_of_huge_objects * sizeof(TRACK_OBJECT_INSTANCE *) + huge_objects_memory_required + 16, 0);
			huge_objects_ptr = (char *)track_data.huge_objects;
			huge_objects_ptr += track_data.number_of_huge_objects * sizeof(TRACK_OBJECT_INSTANCE *);
			huge_objects_ptr = (char *)ALIGN_16((unsigned int)huge_objects_ptr);
			track_data.number_of_huge_objects = 0;
		}
		animating_objects_ptr = NULL;
		if (track_data.number_of_animating_objects)
		{
			track_data.animating_objects = safe_malloc_aligned_memory(track_data.instance_memory_pool, track_data.number_of_animating_objects * sizeof(TRACK_ANIMATING_OBJECT) + animating_objects_memory_required + 16, 0);
			animating_objects_ptr = (char *)track_data.animating_objects;
			animating_objects_ptr += track_data.number_of_animating_objects * sizeof(TRACK_ANIMATING_OBJECT);
			animating_objects_ptr = (char *)ALIGN_16((unsigned int)animating_objects_ptr);
			track_data.number_of_animating_objects = 0;
		}
		moveable_objects_ptr = NULL;
		if (track_data.number_of_moveable_objects)
		{
			track_data.moveable_objects = safe_malloc_aligned_memory(track_data.instance_memory_pool, track_data.number_of_moveable_objects * sizeof(TRACK_MOVEABLE_OBJECT) + moveable_objects_memory_required + 16, 0);
			moveable_objects_ptr = (char *)track_data.moveable_objects;
			moveable_objects_ptr += track_data.number_of_moveable_objects * sizeof(TRACK_MOVEABLE_OBJECT);
			moveable_objects_ptr = (char *)ALIGN_16((unsigned int)moveable_objects_ptr);
			track_data.number_of_moveable_objects = 0;
		}
		for (count = 0; count < track_data.number_of_sectors; count++)
		{
			if (track_data.sectors[count].number_of_objects)
			{
				track_data.sectors[count].objects = (TRACK_SECTOR_OBJECT *)track_memory_ptr;
				track_memory_ptr += track_data.sectors[count].number_of_objects * sizeof(TRACK_SECTOR_OBJECT);
				track_data.sectors[count].number_of_objects = 0;
			}
		}
		track_memory_ptr = (char *)ALIGN_16((unsigned int)track_memory_ptr);
		for (count = 0; count < track_data.number_of_sectors; count++)
		{
			if (track_data.sectors[count].number_of_shared_objects)
			{
				track_data.sectors[count].shared_objects = (TRACK_SECTOR_OBJECT *)track_memory_ptr;
				track_memory_ptr += track_data.sectors[count].number_of_shared_objects * sizeof(TRACK_SECTOR_OBJECT);
				track_data.sectors[count].number_of_shared_objects = 0;
			}
		}
		track_memory_ptr = (char *)ALIGN_16((unsigned int)track_memory_ptr);
		for (count = 0; count < track_data.objects_scene->number_of_placements; count++)
		{
			TRACK_SECTOR *this_sector;
			TRACK_OBJECT_PLACEMENT *link = &track_data.objects_scene->placements[count];

			if (link->single_player && !track_data.single_player)
				continue;
			switch (get_track_object_type(link->sub_object.number))
			{
				case TRACK_OBJECT_TYPE_DETAIL:
				{
					this_sector = get_track_sector_from_position(link->x, link->z);
					if (this_sector)
					{
						this_sector->shared_objects[this_sector->number_of_shared_objects].instance = (TRACK_OBJECT_INSTANCE *)link;
						this_sector->shared_objects[this_sector->number_of_shared_objects].essential = 0;
						this_sector->number_of_shared_objects++;
					}
					break;
				}

				case TRACK_OBJECT_TYPE_NORMAL:
				case TRACK_OBJECT_TYPE_4:
				case TRACK_OBJECT_TYPE_5:
				{
					int type_4 = 0;
					int type_5 = 0;

					if (get_track_object_type(link->sub_object.number) == TRACK_OBJECT_TYPE_4)
						type_4 = 1;
					if (get_track_object_type(link->sub_object.number) == TRACK_OBJECT_TYPE_5)
						type_5 = 1;
					lod_max_distance = get_object_3d_maximum_lod_distance(link->object);
					if (lod_max_distance == 0.0f || lod_max_distance > HUGE_OBJECT_DISTANCE)
					{
						instance = construct_3d_object_using_memory(link->object, huge_objects_ptr, &size);
						track_data.huge_objects[track_data.number_of_huge_objects] = instance;
						huge_objects_ptr += size;
						huge_objects_ptr = (char *)ALIGN_16((unsigned int)huge_objects_ptr);
						get_4d_transformation_matrix(&instance->vp, -link->heading, -link->pitch, link->roll, link->x, link->y, link->z);
						instance->billboard = type_4;
						instance->double_sided = type_5;
						track_data.number_of_huge_objects++;
					}
					else if (lod_max_distance != 0.0f && lod_max_distance <= HUGE_OBJECT_DISTANCE)
					{
						this_sector = get_track_sector_from_position(link->x, link->z);
						if (this_sector)
						{
							this_sector->objects[this_sector->number_of_objects].instance = (TRACK_OBJECT_INSTANCE *)link;
							this_sector->objects[this_sector->number_of_objects].essential = 0;
							if (link->essential)
								this_sector->objects[this_sector->number_of_objects].essential = 1;
							this_sector->number_of_objects++;
						}
					}
					break;
				}
			}
		}
		for (count = 0; count < track_data.objects_scene->number_of_placements; count++)
		{
			TRACK_OBJECT_PLACEMENT *link = &track_data.objects_scene->placements[count];

			if (link->single_player && !track_data.single_player)
				continue;
			if (get_track_object_type(link->sub_object.number) == TRACK_OBJECT_TYPE_MOVEABLE)
			{
				int number_of_fragments = get_track_object_number_of_fragments(link->object);
				int fragment_index;

				for (fragment_index = 0; fragment_index < number_of_fragments; fragment_index++)
				{
					TRACK_OBJECT_PLACEMENT *fragment = NULL;
					object_3d_id_number fragment_id;
					VIEWPOINT vp;

					if (number_of_fragments == 1)
						fragment_id = link->object;
					else
					{
						fragment = get_track_object_fragment(link->object, fragment_index);
						fragment_id = fragment->object;
					}
					get_4d_transformation_matrix(&vp, -link->heading, -link->pitch, link->roll, link->x, link->y, link->z);
					track_data.moveable_objects[track_data.number_of_moveable_objects].id = *(OBJECT_3D_ID_BITS *)&track_data.database_id;
					track_data.moveable_objects[track_data.number_of_moveable_objects].id.database = 10;
					track_data.moveable_objects[track_data.number_of_moveable_objects].id.number = link->sub_object.number;
					instance = construct_3d_object_using_memory(fragment_id, moveable_objects_ptr, &size);
					moveable_objects_ptr += size;
					moveable_objects_ptr = (char *)ALIGN_16((unsigned int)moveable_objects_ptr);
					track_data.moveable_objects[track_data.number_of_moveable_objects].instance = instance;
					track_data.moveable_objects[track_data.number_of_moveable_objects].index = count;
					track_data.moveable_objects[track_data.number_of_moveable_objects].prev = NULL;
					track_data.moveable_objects[track_data.number_of_moveable_objects].next = NULL;
					track_data.moveable_objects[track_data.number_of_moveable_objects].sector = NULL;
					if (number_of_fragments == 1)
					{
						copy_matrix(&instance->vp, &vp);
						track_data.moveable_objects[track_data.number_of_moveable_objects].has_parent = 0;
						track_data.moveable_objects[track_data.number_of_moveable_objects].parent_index = 0;
						track_data.moveable_objects[track_data.number_of_moveable_objects].number_of_fragments = 0;
					}
					else
					{
						VIEWPOINT fragment_vp;

						get_4d_transformation_matrix(&fragment_vp, -fragment->heading, -fragment->pitch, fragment->roll, fragment->x, fragment->y, fragment->z);
						multiply_4d_matrix_matrix(&instance->vp, &fragment_vp, &vp);
						track_data.moveable_objects[track_data.number_of_moveable_objects].has_parent = 1;
						track_data.moveable_objects[track_data.number_of_moveable_objects].parent_index = fragment_index;
						track_data.moveable_objects[track_data.number_of_moveable_objects].number_of_fragments = number_of_fragments;
					}
					track_data.number_of_moveable_objects++;
				}
			}
		}
		if (track_data.animations_scene)
		{
			int scene_camera_index;

			for (scene_camera_index = 0; scene_camera_index < track_data.animations_scene->number_of_cameras; scene_camera_index++)
			{
				TRACK_OBJECT_3D_DATABASE *db;
				char *camera_name = get_object_3d_camera_name_from_id(track_data.animations_scene->cameras[scene_camera_index].name_id);
				object_3d_id_number scene_id = get_object_3d_id_from_name(track_data.database_id, camera_name);
				OBJECT_3D_CAMERA *camera;

				if (!OBJECT_3D_ID_VALID(scene_id))
				{
#line 1173 "\modules5\track\trackld.c"
					set_error_location(__FILE__, __LINE__, 0); error_printf("Artist error:\n\nThere is an animated object, which is supposed to be constructed as\n\n'%s'\n\nBut this object does not exist", camera_name);
				}
				db = get_object_3d_database(scene_id);
				camera = &db->cameras[track_data.animations_scene->cameras[scene_camera_index].index];
				instance = construct_3d_object_using_memory(scene_id, animating_objects_ptr, &size);
				animating_objects_ptr += size;
				animating_objects_ptr = (char *)ALIGN_16((unsigned int)animating_objects_ptr);
				track_data.animating_objects[track_data.number_of_animating_objects].type = get_track_animating_object_type_from_name(camera_name);
				track_data.animating_objects[track_data.number_of_animating_objects].instance = instance;
				track_data.animating_objects[track_data.number_of_animating_objects].t = 0.0f;
				track_data.animating_objects[track_data.number_of_animating_objects].animation_time = 0.0f;
				track_data.animating_objects[track_data.number_of_animating_objects].animation_period = 0.0f;
				track_data.animating_objects[track_data.number_of_animating_objects].camera = (TRACK_ANIMATION *)camera;
				if (get_object_3d_scene_has_joints(scene_id))
				{
					set_object_3d_instance_joint_information(instance, 0.0f);
					instance->joints_changed = 0;
					track_data.animating_objects[track_data.number_of_animating_objects].animation_period = get_object_3d_scene_joint_animation_length(scene_id);
				}
				if (OBJECT_3D_ID_VALID(((TRACK_ANIMATION *)camera)->id))
				{
					track_data.animating_objects[track_data.number_of_animating_objects].continuous = 0;
					track_data.animating_objects[track_data.number_of_animating_objects].currently_animating = 0;
					instance->visible = 0;
				}
				else
				{
					track_data.animating_objects[track_data.number_of_animating_objects].continuous = 1;
					track_data.animating_objects[track_data.number_of_animating_objects].currently_animating = 1;
					instance->visible = 1;
				}
				track_data.animating_objects[track_data.number_of_animating_objects].last_update_in_trigger_area = 0;
				track_data.animating_objects[track_data.number_of_animating_objects].time_elapsed_since_last_trigger = 60.0f;
				get_object_3d_camera_viewpoint(camera, 0.0f, &instance->vp);
				track_data.number_of_animating_objects++;
			}
		}
		for (z = 0; z < track_data.sector_grid_height; z++)
		{
			for (x = 0; x < track_data.sector_grid_width; x++)
			{
				TRACK_SECTOR *this_sector = track_data.sector_grid[z][x];

				for (count = 0; count < this_sector->number_of_objects; count++)
				{
					TRACK_OBJECT_PLACEMENT *link = (TRACK_OBJECT_PLACEMENT *)this_sector->objects[count].instance;
					int sector_int_x;
					int sector_int_z;
					OBJECT_3D_BOUNDS *bounds;

					get_track_sector_indices_from_position(link->x, link->z, &sector_int_x, &sector_int_z);
					bounds = get_object_3d_bounding_box(link->object);
					if (!bounds)
					{
#line 1254 "\modules5\track\trackld.c"
						set_error_location(__FILE__, __LINE__, 0); error_printf(" ---- Artist error:\n\nTrack: %s\n\nTrack side object has no bounding box\n\nObject name: %s\n\nPosition in Maya: %f, %f\n\nThis happens when there is a complex hierarchy in the object\nrather than just an LOD node with a single mesh node for each LOD\n\n", trackname, get_object_3d_name_from_id(link->object), -link->x, link->z);
					}
					this_sector->objects[count].instance = construct_3d_object_using_memory(link->object, track_memory_ptr, &size);
					track_memory_ptr += size;
					track_memory_ptr = (char *)ALIGN_16((unsigned int)track_memory_ptr);
					get_4d_transformation_matrix(&this_sector->objects[count].instance->vp, -link->heading, -link->pitch, link->roll, link->x, link->y, link->z);
					if (get_track_object_type(link->sub_object.number) == TRACK_OBJECT_TYPE_4)
						this_sector->objects[count].instance->billboard = 1;
					if (get_track_object_type(link->sub_object.number) == TRACK_OBJECT_TYPE_5)
						this_sector->objects[count].instance->double_sided = 1;
					if (get_object_3d_scene_has_joints(this_sector->objects[count].instance->object))
					{
						this_sector->objects[count].time = 0.0f;
						this_sector->objects[count].period = get_object_3d_scene_joint_animation_length(this_sector->objects[count].instance->object);
						this_sector->objects[count].next_animated_object = track_data.animated_objects;
						track_data.animated_objects = &this_sector->objects[count];
					}
				}
			}
		}
		detail_objects_maximum_view_distance = 0.0f;
		for (z = 0; z < track_data.sector_grid_height; z++)
		{
			for (x = 0; x < track_data.sector_grid_width; x++)
			{
				TRACK_SECTOR *this_sector;
				TRACK_SECTOR **ptr = track_data.sector_grid[z];
				float lod_distance;

				this_sector = ptr[x];
				for (count = 0; count < this_sector->number_of_shared_objects; count++)
				{
					TRACK_OBJECT_PLACEMENT *link = (TRACK_OBJECT_PLACEMENT *)this_sector->shared_objects[count].instance;

					instance = construct_3d_object_using_memory(link->object, track_memory_ptr, &size);
					this_sector->shared_objects[count].instance = instance;
					track_memory_ptr += size;
					track_memory_ptr = (char *)ALIGN_16((unsigned int)track_memory_ptr);
					this_sector->shared_objects[count].instance->billboard = 1;
					this_sector->shared_objects[count].instance->is_shared = 1;
					get_4d_transformation_matrix(&this_sector->shared_objects[count].instance->vp, -link->heading, -link->pitch, link->roll, link->x, link->y, link->z);
					lod_distance = get_object_3d_maximum_lod_distance(link->object);
					detail_objects_maximum_view_distance = MAX(detail_objects_maximum_view_distance, lod_distance);
				}
			}
		}
		if (detail_objects_maximum_view_distance > MAXIMUM_DETAIL_OBJECTS_VIEW_DISTANCE)
		{
#line 1330 "\modules5\track\trackld.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("Artist error\n\nDetail objects max view distance is %f\n\nThe maximum allowed is %f", detail_objects_maximum_view_distance, MAXIMUM_DETAIL_OBJECTS_VIEW_DISTANCE);
		}
		track_data.detail_objects_maximum_view_distance = detail_objects_maximum_view_distance;
	}
	track_lights.flare_texture = NULL;
	if (OBJECT_3D_ID_VALID(track_data.light_flares_id))
		initialise_track_light_flares();
	for (z = 0; z < track_data.sector_grid_height; z++)
	{
		for (x = 0; x < track_data.sector_grid_width; x++)
		{
			TRACK_SECTOR *this_sector = track_data.sector_grid[z][x];
			float centre_x;
			float centre_z;
			OBJECT_3D_BOUNDS sector_boundary;

			sector_boundary.xmin = FLT_MAX;
			sector_boundary.xmax = FLT_MIN;
			sector_boundary.ymin = FLT_MAX;
			sector_boundary.ymax = FLT_MIN;
			sector_boundary.zmin = FLT_MAX;
			sector_boundary.zmax = FLT_MIN;
			if (this_sector->base_object)
			{
				OBJECT_3D_BOUNDS *boundary = get_object_3d_bounding_box(this_sector->base_object->object);

				sector_boundary.xmin = MIN(sector_boundary.xmin, boundary->xmin);
				sector_boundary.xmax = MAX(sector_boundary.xmax, boundary->xmax);
				sector_boundary.ymin = MIN(sector_boundary.ymin, boundary->ymin);
				sector_boundary.ymax = MAX(sector_boundary.ymax, boundary->ymax);
				sector_boundary.zmin = MIN(sector_boundary.zmin, boundary->zmin);
				sector_boundary.zmax = MAX(sector_boundary.zmax, boundary->zmax);
			}
			else
			{
				sector_boundary.xmin = -track_data.sector_size;
				sector_boundary.xmax = track_data.sector_size;
				sector_boundary.ymin = 0.0f;
				sector_boundary.ymax = 0.0f;
				sector_boundary.zmin = -track_data.sector_size;
				sector_boundary.zmax = track_data.sector_size;
			}
			centre_x = x * track_data.sector_size + track_data.sector_position_x + track_data.sector_size * 0.5f;
			centre_z = z * track_data.sector_size + track_data.sector_position_z + track_data.sector_size * 0.5f;
			for (count = 0; count < this_sector->number_of_objects; count++)
			{
				OBJECT_3D_BOUNDS *object_boundaries;
				TRACK_OBJECT_INSTANCE *instance;
				OBJECT_3D_BOUNDS adjusted_sector_bounds;
				VIEWPOINT attitude;
				VECTOR cube[8];
				int cube_count;

				instance = this_sector->objects[count].instance;
				object_boundaries = get_object_3d_bounding_box(instance->object);
				copy_matrix(&attitude, &this_sector->objects[count].instance->vp);
				attitude.position.x = this_sector->objects[count].instance->vp.position.x - centre_x;
				attitude.position.y = this_sector->objects[count].instance->vp.position.y;
				attitude.position.z = this_sector->objects[count].instance->vp.position.z - centre_z;
				attitude.position.w = this_sector->objects[count].instance->vp.position.w;
				adjusted_sector_bounds = sector_boundary;
				SET_VECTOR(cube[0], object_boundaries->xmin, object_boundaries->ymin, object_boundaries->zmin);
				SET_VECTOR(cube[1], object_boundaries->xmax, object_boundaries->ymin, object_boundaries->zmin);
				SET_VECTOR(cube[2], object_boundaries->xmin, object_boundaries->ymax, object_boundaries->zmin);
				SET_VECTOR(cube[3], object_boundaries->xmax, object_boundaries->ymax, object_boundaries->zmin);
				SET_VECTOR(cube[4], object_boundaries->xmin, object_boundaries->ymin, object_boundaries->zmax);
				SET_VECTOR(cube[5], object_boundaries->xmax, object_boundaries->ymin, object_boundaries->zmax);
				SET_VECTOR(cube[6], object_boundaries->xmin, object_boundaries->ymax, object_boundaries->zmax);
				SET_VECTOR(cube[7], object_boundaries->xmax, object_boundaries->ymax, object_boundaries->zmax);
				for (cube_count = 0; cube_count < 8; cube_count++)
				{
					multiply_4d_matrix_vector(&cube[cube_count], &attitude, &cube[cube_count]);
					adjusted_sector_bounds.xmin = MIN(adjusted_sector_bounds.xmin, cube[cube_count].x);
					adjusted_sector_bounds.xmax = MAX(adjusted_sector_bounds.xmax, cube[cube_count].x);
					adjusted_sector_bounds.ymin = MIN(adjusted_sector_bounds.ymin, cube[cube_count].y);
					adjusted_sector_bounds.ymax = MAX(adjusted_sector_bounds.ymax, cube[cube_count].y);
					adjusted_sector_bounds.zmin = MIN(adjusted_sector_bounds.zmin, cube[cube_count].z);
					adjusted_sector_bounds.zmax = MAX(adjusted_sector_bounds.zmax, cube[cube_count].z);
				}
				sector_boundary = adjusted_sector_bounds;
			}
			{
				float radius;
				float xmax_squared = sector_boundary.xmax * sector_boundary.xmax;
				float xmin_squared = sector_boundary.xmin * sector_boundary.xmin;
				float ymax_squared = sector_boundary.ymax * sector_boundary.ymax;
				float ymin_squared = sector_boundary.ymin * sector_boundary.ymin;
				float zmax_squared = sector_boundary.zmax * sector_boundary.zmax;
				float zmin_squared = sector_boundary.zmin * sector_boundary.zmin;

				radius = xmax_squared + ymax_squared + zmax_squared;
				radius = MAX(radius, xmax_squared + ymax_squared + zmin_squared);
				radius = MAX(radius, xmax_squared + ymin_squared + zmax_squared);
				radius = MAX(radius, xmax_squared + ymin_squared + zmin_squared);
				radius = MAX(radius, xmin_squared + ymax_squared + zmax_squared);
				radius = MAX(radius, xmin_squared + ymax_squared + zmin_squared);
				radius = MAX(radius, xmin_squared + ymin_squared + zmax_squared);
				radius = MAX(radius, xmin_squared + ymin_squared + zmin_squared);
				this_sector->radius = (float)sqrt(radius);
				radius = xmax_squared + zmax_squared;
				radius = MAX(radius, xmax_squared + zmin_squared);
				radius = MAX(radius, xmin_squared + zmax_squared);
				radius = MAX(radius, xmin_squared + zmin_squared);
				this_sector->occlusion_radius = (float)sqrt(radius);
			}
			if (!(this_sector->base_object || this_sector->number_of_objects || this_sector->camera_flashes || this_sector->number_of_shared_objects ||
				this_sector->reflection_object || this_sector->moveable_objects || this_sector->lights))
				track_data.sector_grid[z][x] = NULL;
			else
			{
				float xmin = centre_x - this_sector->occlusion_radius;
				float xmax = centre_x + this_sector->occlusion_radius;
				float zmin = centre_z - this_sector->occlusion_radius;
				float zmax = centre_z + this_sector->occlusion_radius;

				for (count = 0; count < track_occlusion_info.number_of_occluders; count++)
				{
					POINT_2D point1;
					POINT_2D point2;
					float t;
					int outcode1 = 0;
					int outcode2 = 0;

					point1.x = track_occlusion_info.occluders[count].point1.x;
					point1.z = track_occlusion_info.occluders[count].point1.z;
					point2.x = track_occlusion_info.occluders[count].point2.x;
					point2.z = track_occlusion_info.occluders[count].point2.z;
					GET_OUTCODE(outcode1, point1.x, point1.z);
					GET_OUTCODE(outcode2, point2.x, point2.z);
					if (!(outcode1 & outcode2))
					{
						if (!(outcode1 | outcode2))
							this_sector->occlude_objects = 1;
						else
						{
							if (!(outcode1 & outcode2) && (outcode1 | outcode2) & OUTCODE_X_MIN)
							{
								if (outcode1 & OUTCODE_X_MIN)
								{
									t = (xmin - point2.x) / (point2.x - point1.x);
									point1.z = point2.z + t * (point2.z - point1.z);
									point1.x = xmin;
									outcode1 = 0;
									GET_OUTCODE(outcode1, point1.x, point1.z);
								}
								else if (outcode2 & OUTCODE_X_MIN)
								{
									t = (xmin - point1.x) / (point1.x - point2.x);
									point2.z = point1.z + t * (point1.z - point2.z);
									point2.x = xmin;
									outcode2 = 0;
									GET_OUTCODE(outcode2, point2.x, point2.z);
								}
							}
							if (!(outcode1 & outcode2) && (outcode1 | outcode2) & OUTCODE_X_MAX)
							{
								if (outcode1 & OUTCODE_X_MAX)
								{
									t = (xmax - point2.x) / (point2.x - point1.x);
									point1.z = point2.z + t * (point2.z - point1.z);
									point1.x = xmax;
									outcode1 = 0;
									GET_OUTCODE(outcode1, point1.x, point1.z);
								}
								else if (outcode2 & OUTCODE_X_MAX)
								{
									t = (xmax - point1.x) / (point1.x - point2.x);
									point2.z = point1.z + t * (point1.z - point2.z);
									point2.x = xmax;
									outcode2 = 0;
									GET_OUTCODE(outcode2, point2.x, point2.z);
								}
							}
							if (!(outcode1 & outcode2) && (outcode1 | outcode2) & OUTCODE_Z_MIN)
							{
								if (outcode1 & OUTCODE_Z_MIN)
								{
									t = (zmin - point2.z) / (point2.z - point1.z);
									point1.x = point2.x + t * (point2.x - point1.x);
									point1.z = zmin;
									outcode1 = 0;
									GET_OUTCODE(outcode1, point1.x, point1.z);
								}
								else if (outcode2 & OUTCODE_Z_MIN)
								{
									t = (zmin - point1.z) / (point1.z - point2.z);
									point2.x = point1.x + t * (point1.x - point2.x);
									point2.z = zmin;
									outcode2 = 0;
									GET_OUTCODE(outcode2, point2.x, point2.z);
								}
							}
							if (!(outcode1 & outcode2) && (outcode1 | outcode2) & OUTCODE_Z_MAX)
							{
								if (outcode1 & OUTCODE_Z_MAX)
								{
									t = (zmax - point2.z) / (point2.z - point1.z);
									point1.x = point2.x + t * (point2.x - point1.x);
									point1.z = zmax;
									outcode1 = 0;
									GET_OUTCODE(outcode1, point1.x, point1.z);
								}
								else if (outcode2 & OUTCODE_Z_MAX)
								{
									t = (zmax - point1.z) / (point1.z - point2.z);
									point2.x = point1.x + t * (point1.x - point2.x);
									point2.z = zmax;
									outcode2 = 0;
									GET_OUTCODE(outcode2, point2.x, point2.z);
								}
							}
								if (!(outcode1 & outcode2) || !(outcode1 | outcode2))
								this_sector->occlude_objects = 1;
						}
					}
				}
			}
		}
	}
	initialise_track_leaf_areas();
	if (OBJECT_3D_ID_VALID(track_data.objects_id))
		initialise_track_light_areas();
	reset_track_moveable_objects();
	initialise_track_camera_flashes(track_data.base_scene);
	initialise_track_sector_textures();
	initialise_track_objects_texture_transforms();
	if (track_particle_effects_enabled)
		find_track_particle_effects();
	initialise_track_boundary_types();
	initialise_track_lighting_conditions();
	check_track_unused_objects();
	initialise_track_environment_configuration(trackname);
	set_snow_density(track_data.snow_density);
	track_system_track_loaded = 1;
	create_track_particle_emitters();
}

// FUNCTION: 0x461960
void initialise_track_sector_textures(void)
{
	int x;
	int z;

	initialise_track_texture_lists();
	initialise_track_animated_textures();
	for (z = 0; z < track_data.sector_grid_height; z++)
	{
		TRACK_SECTOR **sector_row = track_data.sector_grid[z];

		for (x = 0; x < track_data.sector_grid_width; x++)
		{
			TRACK_SECTOR *this_sector = *sector_row;

			if (this_sector)
				this_sector->tyremarks = NULL;
			sector_row++;
		}
	}
}

// FUNCTION: 0x4619d0
void unload_current_track(void)
{
	if (track_data.number_of_sectors)
	{
		int z;

		for (z = 0; z < track_data.sector_grid_height; z++)
		{
			int x;

			for (x = 0; x < track_data.sector_grid_width; x++)
			{
				TRACK_SECTOR *this_sector = get_track_sector_from_sector_indices(x, z);

				if (this_sector)
					destroy_track_sector_quadtree(this_sector);
			}
		}
		if (track_data.objects_memory_allocated)
		{
			safe_free(track_data.instance_memory_pool, track_data.objects_memory_allocated);
			track_data.objects_memory_allocated = NULL;
		}
		if (track_data.sector_grid)
		{
			safe_free(track_data.instance_memory_pool, track_data.sector_grid);
			track_data.sector_grid = NULL;
		}
		track_data.sectors = NULL;
		track_data.number_of_sectors = 0;
	}
	if (track_data.light_areas)
	{
		safe_free(track_data.memory_pool, track_data.light_areas);
		track_data.light_areas = NULL;
	}
	track_data.animated_objects = NULL;
	if (track_data.moveable_objects)
	{
		safe_free(track_data.instance_memory_pool, track_data.moveable_objects);
		track_data.moveable_objects = NULL;
		track_data.number_of_moveable_objects = 0;
	}
	if (track_data.huge_objects)
	{
		safe_free(track_data.instance_memory_pool, track_data.huge_objects);
		track_data.huge_objects = NULL;
		track_data.number_of_huge_objects = 0;
	}
	if (track_data.animating_objects)
	{
		safe_free(track_data.instance_memory_pool, track_data.animating_objects);
		track_data.animating_objects = NULL;
		track_data.number_of_animating_objects = 0;
	}
	track_data.number_of_detail_objects = 0;
	if (OBJECT_3D_ID_VALID(track_data.database_id))
		unload_object_3d_database(track_data.database_memory_pool, track_data.database_id, 0);
	if (track_lights.number_of_lights)
	{
		safe_free(track_data.memory_pool, track_lights.lights);
		track_lights.lights = NULL;
		track_lights.number_of_lights = 0;
		track_lights.flare_texture = NULL;
	}
	track_data.light_flares_id = INVALID_OBJECT_3D_ID;
	track_data.horizon_id = INVALID_OBJECT_3D_ID;
	track_data.mini_horizon_id = INVALID_OBJECT_3D_ID;
	track_data.base_id = INVALID_OBJECT_3D_ID;
	track_data.reflection_id = INVALID_OBJECT_3D_ID;
	track_data.objects_id = INVALID_OBJECT_3D_ID;
	track_data.database_id = INVALID_OBJECT_3D_ID;
	track_data.base_scene = NULL;
	track_data.objects_scene = NULL;
	track_data.reflection_scene = NULL;
	track_data.light_flares_scene = NULL;
	reset_texture_list(track_data.horizon_textures);
	reset_texture_list(track_data.track_textures);
	reset_texture_list(track_data.track_objects_textures);
	reset_texture_list(track_data.mini_horizon_textures);
	reset_texture_list(track_data.track_reflection_textures);
	reset_texture_list(track_data.track_translucent_textures);
	destroy_track_particle_emitters();
	deinitialise_leaf_areas();
	track_data.number_of_camera_flashes = 0;
	if (track_data.camera_flashes_info_array)
	{
		safe_free(track_data.instance_memory_pool, track_data.camera_flashes_info_array);
		track_data.camera_flashes_info_array = NULL;
	}
	if (track_data.camera_flashes_array)
	{
		safe_free(track_data.instance_memory_pool, track_data.camera_flashes_array);
		track_data.camera_flashes_array = NULL;
	}
	track_data.sector_grid_width = 0;
	track_data.sector_grid_height = 0;
	track_system_track_loaded = 0;
}

// FUNCTION: 0x461c70
void initialise_track_light_areas(void)
{
	int pass;
	object_3d_id_number id = track_data.objects_id;
	TRACK_OBJECT_3D_SCENE *scene = get_object_3d_scene_ptr(id);
	TRACK_OBJECT_3D_DATABASE *db = get_object_3d_database(id);
	int number_of_light_areas = 0;

	for (pass = 0; pass < NUMBER_OF_LIGHT_AREA_PASSES; pass++)
	{
		int x;
		int z;
		TRACK_LIGHT_AREA *light_areas_ptr = NULL;

		if (pass == 1 && number_of_light_areas)
		{
			track_data.light_areas = safe_malloc_aligned_memory(track_data.memory_pool, number_of_light_areas * sizeof(TRACK_LIGHT_AREA), 0);
			light_areas_ptr = track_data.light_areas;
		}
		number_of_light_areas = 0;
		for (z = 0; z < track_data.sector_grid_height; z++)
		{
			for (x = 0; x < track_data.sector_grid_width; x++)
			{
				TRACK_SECTOR *this_sector = get_track_sector_from_sector_indices(x, z);

				if (this_sector && this_sector->base_object)
				{
					int has_light_areas = 1;

					this_sector->light_areas = NULL;
					if (pass == 1)
					{
						if (this_sector->number_of_light_areas)
						{
							this_sector->light_areas = light_areas_ptr;
							light_areas_ptr += this_sector->number_of_light_areas;
						}
						else
							has_light_areas = 0;
					}
					if (has_light_areas)
					{
						float xmax;
						int light;
						float zmin;
						float xmin = x * track_data.sector_size + track_data.sector_position_x;
						float zmax;

						zmin = z * track_data.sector_size + track_data.sector_position_z;
						xmax = xmin + track_data.sector_size;
						zmax = zmin + track_data.sector_size;
						this_sector->number_of_light_areas = 0;
						for (light = 0; light < scene->number_of_lights; light++)
						{
							if (scene->lights[light].coverage_mesh_index != -1)
							{
								int count;
								TRACK_COVERAGE_MESH *mesh = &db->coverage_meshes[scene->lights[light].coverage_mesh_index];

								for (count = 0; count < mesh->number_of_triangles; count++)
								{
									int combined_outcode;
									float triangle_z[3];
									float triangle_x[3];
									int point;
									int common_outcode;

									combined_outcode = 0;
									common_outcode = 0xf;
									triangle_x[0] = ((TRACK_LIGHT_TRIANGLE *)mesh->triangles)[count].x1;
									triangle_x[1] = ((TRACK_LIGHT_TRIANGLE *)mesh->triangles)[count].x2;
									triangle_x[2] = ((TRACK_LIGHT_TRIANGLE *)mesh->triangles)[count].x3;
									triangle_z[0] = ((TRACK_LIGHT_TRIANGLE *)mesh->triangles)[count].z1;
									triangle_z[1] = ((TRACK_LIGHT_TRIANGLE *)mesh->triangles)[count].z2;
									triangle_z[2] = ((TRACK_LIGHT_TRIANGLE *)mesh->triangles)[count].z3;
									for (point = 0; point < 3; point++)
									{
										int outcode = 0;

										if (triangle_x[point] < xmin)
											outcode |= OUTCODE_X_MIN;
										if (triangle_x[point] > xmax)
											outcode |= OUTCODE_X_MAX;
										if (triangle_z[point] < zmin)
											outcode |= OUTCODE_Z_MIN;
										if (triangle_z[point] > zmax)
											outcode |= OUTCODE_Z_MAX;
										combined_outcode |= outcode;
										common_outcode &= outcode;
									}
									if (!common_outcode && is_light_triangle_in_sector(combined_outcode, triangle_x, triangle_z, xmin, zmin, xmax, zmax))
									{
										if (pass == 1)
										{
											this_sector->light_areas[this_sector->number_of_light_areas].triangle = &((TRACK_LIGHT_TRIANGLE *)mesh->triangles)[count];
											this_sector->light_areas[this_sector->number_of_light_areas].light = &scene->lights[light];
										}
										this_sector->number_of_light_areas++;
										number_of_light_areas++;
									}
								}
							}
						}
					}
				}
			}
		}
	}
}

// FUNCTION: 0x461f60
int is_light_triangle_in_sector(int outcode, float *x, float *z, float xmin, float zmin, float xmax, float zmax)
{
	if (outcode)
	{
		VECTOR sector_lines[4][2];
		VECTOR triangle_lines[3][2];
		int triangle_line;

		sector_lines[0][0].x = xmin;
		sector_lines[0][0].y = 0.0f;
		sector_lines[0][0].z = zmin;
		sector_lines[0][0].w = 0.0f;
		sector_lines[0][1].x = xmax;
		sector_lines[0][1].y = 0.0f;
		sector_lines[0][1].z = zmin;
		sector_lines[0][1].w = 0.0f;
		sector_lines[1][0].x = xmin;
		sector_lines[1][0].y = 0.0f;
		sector_lines[1][0].z = zmax;
		sector_lines[1][0].w = 0.0f;
		sector_lines[1][1].x = xmax;
		sector_lines[1][1].y = 0.0f;
		sector_lines[1][1].z = zmax;
		sector_lines[1][1].w = 0.0f;
		sector_lines[2][0].x = xmin;
		sector_lines[2][0].y = 0.0f;
		sector_lines[2][0].z = zmin;
		sector_lines[2][0].w = 0.0f;
		sector_lines[2][1].x = xmin;
		sector_lines[2][1].y = 0.0f;
		sector_lines[2][1].z = zmax;
		sector_lines[2][1].w = 0.0f;
		sector_lines[3][0].x = xmax;
		sector_lines[3][0].y = 0.0f;
		sector_lines[3][0].z = zmin;
		sector_lines[3][0].w = 0.0f;
		sector_lines[3][1].x = xmax;
		sector_lines[3][1].y = 0.0f;
		sector_lines[3][1].z = zmax;
		sector_lines[3][1].w = 0.0f;
		triangle_lines[0][0].x = x[0];
		triangle_lines[0][0].y = 0.0f;
		triangle_lines[0][0].z = z[0];
		triangle_lines[0][0].w = 0.0f;
		triangle_lines[0][1].x = x[1];
		triangle_lines[0][1].y = 0.0f;
		triangle_lines[0][1].z = z[1];
		triangle_lines[0][1].w = 0.0f;
		triangle_lines[1][0].x = x[1];
		triangle_lines[1][0].y = 0.0f;
		triangle_lines[1][0].z = z[1];
		triangle_lines[1][0].w = 0.0f;
		triangle_lines[1][1].x = x[2];
		triangle_lines[1][1].y = 0.0f;
		triangle_lines[1][1].z = z[2];
		triangle_lines[1][1].w = 0.0f;
		triangle_lines[2][0].x = x[2];
		triangle_lines[2][0].y = 0.0f;
		triangle_lines[2][0].z = z[2];
		triangle_lines[2][0].w = 0.0f;
		triangle_lines[2][1].x = x[0];
		triangle_lines[2][1].y = 0.0f;
		triangle_lines[2][1].z = z[0];
		triangle_lines[2][1].w = 0.0f;
		for (triangle_line = 0; triangle_line < 3; triangle_line++)
		{
			int sector_line;

			for (sector_line = 0; sector_line < 4; sector_line++)
			{
				float distance1;
				float distance2;
				VECTOR intersection;

				if (infinite_line_line_2d_intercept(triangle_lines[triangle_line][0], triangle_lines[triangle_line][1],
					sector_lines[sector_line][0], sector_lines[sector_line][1], &intersection, &distance1, &distance2))
				{
					if (distance1 >= 0.0f && distance1 <= 1.0f && distance2 >= 0.0f && distance2 <= 1.0f)
						return 1;
				}
			}
		}
		return 0;
	}
	return 1;
}

// FUNCTION: 0x4621b0
void initialise_track_lighting_conditions(void)
{
	track_data.sun_flare_visible = 0;
	if (OBJECT_3D_ID_VALID(track_data.objects_id))
	{
		object_3d_id_number light_id = get_object_3d_light_id_from_name(track_data.objects_id, "SUNLIGHT");

		track_data.light_ambient_colour.r = 0x80;
		track_data.light_ambient_colour.g = 0;
		track_data.light_ambient_colour.b = 0x80;
		track_data.light_ambient_colour.a = 0x80;
		track_data.light_diffuse_colour.r = 0x80;
		track_data.light_diffuse_colour.g = 0;
		track_data.light_diffuse_colour.b = 0x80;
		track_data.light_diffuse_colour.a = 0;
		track_data.light_direction.x = 0.0f;
		track_data.light_direction.y = -1.0f;
		track_data.light_direction.z = 0.0f;
		track_data.light_direction.w = 0.0f;
		track_data.light_flare_direction = track_data.light_direction;
		if (OBJECT_3D_ID_VALID(light_id))
		{
			SCENE_LIGHT *track_light = get_3d_scene_light(track_data.objects_id, light_id, 0);

			if (track_light)
			{
				track_data.light_ambient_colour.r = (unsigned char)(track_light->ambient.r * 255.0f);
				track_data.light_ambient_colour.g = (unsigned char)(track_light->ambient.g * 255.0f);
				track_data.light_ambient_colour.b = (unsigned char)(track_light->ambient.b * 255.0f);
				track_data.light_ambient_colour.a = (unsigned char)(track_light->ambient.a * 255.0f);
				track_data.light_diffuse_colour.r = (unsigned char)(track_light->diffuse.r * 255.0f);
				track_data.light_diffuse_colour.g = (unsigned char)(track_light->diffuse.g * 255.0f);
				track_data.light_diffuse_colour.b = (unsigned char)(track_light->diffuse.b * 255.0f);
				track_data.light_diffuse_colour.a = (unsigned char)(track_light->diffuse.a * 255.0f);
				track_data.light_direction.x = track_light->direction.x;
				track_data.light_direction.y = track_light->direction.y;
				track_data.light_direction.z = track_light->direction.z;
				track_data.light_direction.w = track_light->direction.w;
				track_data.light_specular_colour = track_data.light_diffuse_colour;
			}
			track_data.light_flare_direction = track_data.light_direction;
			if (OBJECT_3D_ID_VALID(track_data.horizon_id))
			{
				track_light = get_3d_scene_light(track_data.horizon_id, light_id, 0);
				if (track_light)
				{
					VECTOR new_direction;
					float dot_product;

					new_direction.x = -track_light->position.x;
					new_direction.y = -track_light->position.y;
					new_direction.z = -track_light->position.z;
					new_direction.w = 0.0f;
					vector_xyz_normalise_function(&new_direction, &new_direction);
					dot_product = vector_xyz_dot_product_function(&new_direction, &track_light->direction);
					dot_product = CLAMP(dot_product, -1.0f, 1.0f);
					track_data.light_flare_direction.x = new_direction.x;
					track_data.light_flare_direction.y = new_direction.y;
					track_data.light_flare_direction.z = new_direction.z;
					track_data.light_flare_direction.w = new_direction.w;
					track_data.light_flare_colour.r = (unsigned char)(track_light->diffuse.r * 255.0f);
					track_data.light_flare_colour.g = (unsigned char)(track_light->diffuse.g * 255.0f);
					track_data.light_flare_colour.b = (unsigned char)(track_light->diffuse.b * 255.0f);
					track_data.light_flare_colour.a = 0xff;
					track_data.sun_flare_visible = 1;
				}
				light_id = get_object_3d_light_id_from_name(track_data.objects_id, "SPECULAR_REFLECTION");
				if (OBJECT_3D_ID_VALID(light_id))
				{
					track_light = get_3d_scene_light(track_data.horizon_id, light_id, 0);
					if (track_light)
					{
						track_data.light_specular_colour.r = (unsigned char)(track_light->diffuse.r * 255.0f);
						track_data.light_specular_colour.g = (unsigned char)(track_light->diffuse.g * 255.0f);
						track_data.light_specular_colour.b = (unsigned char)(track_light->diffuse.b * 255.0f);
						track_data.light_specular_colour.a = (unsigned char)(track_light->diffuse.a * 255.0f);
					}
				}
			}
		}
	}
}

// FUNCTION: 0x462640
void initialise_track_environment_configuration(char *trackname)
{
	char name[MAXIMUM_LINE_LENGTH];
	char buffer[MAXIMUM_LINE_LENGTH];
	int red;
	int green;
	MEMORY_FILE *fp;

	track_data.sun_flare_size = 0.25f;
	track_data.fog_start = 45.0f;
	track_data.fog_end = 550.0f;
	track_data.snow_density = 0.0f;
	track_data.fog_colour.r = 0;
	track_data.fog_colour.g = 0;
	track_data.fog_colour.b = 0;
	track_data.fog_colour.a = 0;
	track_data.car_headlight_strength = 1.0f;
	track_data.wetness = 0.0f;
	track_data.heathaze_strength = 0.0f;
	switch (get_renderer_type())
	{
		case 1:
		case 2:
			track_data.pc_full_fog_flag = 0;
			break;

		case 3:
		default:
			track_data.pc_full_fog_flag = 1;
			break;
	}
	safe_sprintf(name, sizeof(name), "%s\\configs\\%s.cfg", get_track_base_directory(), trackname);
	fp = safe_memory_file_open(track_data.memory_pool, name);
	if (fp)
	{
		while (sgets(buffer, sizeof(buffer), fp))
		{
			char *ptr;

			if (!strncmp(buffer, "//", 2))
				continue;
			for (ptr = buffer; *ptr; ptr++)
				*ptr = toupper(*ptr);
			if (!strncmp(buffer, "FOG", strlen("FOG")))
			{
				int blue;
				float density;

				sscanf(buffer, "FOG: %f %d %d %d", &density, &red, &green, &blue);
				track_data.fog_colour.r = red;
				track_data.fog_colour.g = green;
				track_data.fog_colour.b = blue;
				track_data.fog_colour.a = (int)(density * 255.0f);
			}
			else if (!strncmp(buffer, "CAR_HEADLIGHT_STRENGTH", strlen("CAR_HEADLIGHT_STRENGTH")))
				sscanf(buffer, "CAR_HEADLIGHT_STRENGTH: %f", &track_data.car_headlight_strength);
			else if (!strncmp(buffer, "TRACK_WETNESS", strlen("TRACK_WETNESS")))
				sscanf(buffer, "TRACK_WETNESS: %f", &track_data.wetness);
			else if (!strncmp(buffer, "SUN_FLARE_SIZE", strlen("SUN_FLARE_SIZE")))
			{
				sscanf(buffer, "SUN_FLARE_SIZE: %f", &track_data.sun_flare_size);
				track_data.sun_flare_size = MAX(track_data.sun_flare_size, MINIMUM_SUN_FLARE_SIZE);
			}
			else if (!strncmp(buffer, "HEAT_HAZE_STRENGTH", strlen("HEAT_HAZE_STRENGTH")))
				sscanf(buffer, "HEAT_HAZE_STRENGTH: %f", &track_data.heathaze_strength);
			else if (!strncmp(buffer, "SNOW_DENSITY", strlen("SNOW_DENSITY")))
				sscanf(buffer, "SNOW_DENSITY: %f", &track_data.snow_density);
		}
		safe_memory_file_close(track_data.memory_pool, fp);
	}
}

// FUNCTION: 0x462980
void initialise_track_camera_flashes(TRACK_OBJECT_3D_SCENE *base_scene)
{
	if (base_scene && base_scene->camera_flashes)
	{
		struct TRACK_SCENE_CAMERA_FLASHES *camera_flashes = base_scene->camera_flashes;
		int count;
		int total_flashes;
		int total_flash_sectors;

		for (count = 0; count < camera_flashes->number_of_flashes; count++)
		{
			TRACK_SECTOR *this_sector = get_track_sector_from_position(camera_flashes->flashes[count].x, camera_flashes->flashes[count].z);

			if (this_sector)
				((int)this_sector->camera_flashes)++;
			else
			{
#line 2648 "\modules5\track\trackld.c"
				set_error_location(__FILE__, __LINE__, 0); error_printf("Unable to find a track sector to put camera flashes");
			}
		}
		total_flashes = 0;
		total_flash_sectors = 0;
		for (count = 0; count < track_data.number_of_sectors; count++)
		{
			TRACK_SECTOR *this_sector = &track_data.sectors[count];

			if (this_sector->camera_flashes)
			{
				total_flash_sectors++;
				total_flashes += (int)this_sector->camera_flashes;
			}
		}
		track_data.camera_flashes_info_array = safe_malloc_aligned_memory(track_data.memory_pool, total_flash_sectors * sizeof(TRACK_CAMERA_FLASH_LIST), 0);
		track_data.camera_flashes_array = safe_malloc_aligned_memory(track_data.memory_pool, total_flashes * sizeof(TRACK_CAMERA_FLASH), 0);
		track_data.number_of_camera_flashes = total_flashes;
		total_flash_sectors = 0;
		total_flashes = 0;
		for (count = 0; count < track_data.number_of_sectors; count++)
		{
			TRACK_SECTOR *this_sector = &track_data.sectors[count];

			if (this_sector->camera_flashes)
			{
				TRACK_CAMERA_FLASH_LIST *flash_info = &((TRACK_CAMERA_FLASH_LIST *)track_data.camera_flashes_info_array)[total_flash_sectors];
				int flash_index;
				int sector_flash_index;
				TRACK_CAMERA_FLASH *flashes;

				flash_info->number_of_flashes = (int)this_sector->camera_flashes;
				flashes = &track_data.camera_flashes_array[total_flashes];
				flash_info->flashes = flashes;
				this_sector->camera_flashes = flash_info;
				total_flashes += flash_info->number_of_flashes;
				total_flash_sectors++;
				sector_flash_index = 0;
				for (flash_index = 0; flash_index < camera_flashes->number_of_flashes; flash_index++)
				{
					TRACK_SECTOR *flash_sector = get_track_sector_from_position(camera_flashes->flashes[flash_index].x, camera_flashes->flashes[flash_index].z);

					if (flash_sector == &track_data.sectors[count])
					{
						flash_sector->camera_flashes->flashes[sector_flash_index].x = camera_flashes->flashes[flash_index].x;
						flash_sector->camera_flashes->flashes[sector_flash_index].y = camera_flashes->flashes[flash_index].y;
						flash_sector->camera_flashes->flashes[sector_flash_index].z = camera_flashes->flashes[flash_index].z;
						flash_sector->camera_flashes->flashes[sector_flash_index].delta_time = RANDOM_NUMBER() * (1.0f / 32767.0f) * 8.1f;
						sector_flash_index++;
					}
				}
			}
		}
	}
}

// FUNCTION: 0x462bd0
void initialise_track_objects_texture_transforms(void)
{
	int count;
	int z;

	initialise_track_texture_transformations();
	for (count = 0; count < track_data.number_of_huge_objects; count++)
		set_track_object_texture_transforms(track_data.huge_objects[count]);
	for (count = 0; count < track_data.number_of_animating_objects; count++)
		set_track_object_texture_transforms(track_data.animating_objects[count].instance);
	for (z = 0; z < track_data.sector_grid_height; z++)
	{
		int x;

		for (x = 0; x < track_data.sector_grid_width; x++)
		{
			TRACK_SECTOR *this_sector = track_data.sector_grid[z][x];

			if (this_sector)
			{
				TRACK_MOVEABLE_OBJECT *moveable_object;

				for (count = 0; count < this_sector->number_of_objects; count++)
					set_track_object_texture_transforms(this_sector->objects[count].instance);
				for (moveable_object = this_sector->moveable_objects; moveable_object; moveable_object = moveable_object->next)
					set_track_object_texture_transforms(moveable_object->instance);
			}
		}
	}
}

// FUNCTION: 0x462d00
void initialise_track_animated_textures(void)
{
	int count;

	for (count = 0; count < NUMBER_OF_TRACK_ANIMATED_TEXTURES; count++)
	{
		object_3d_id_number id;
		int texture_count;
		TEXTURE *texture;
		char buffer[MAXIMUM_LINE_LENGTH];

		track_data.animated_textures[count].db = get_object_3d_database(track_data.database_id);
		track_data.animated_textures[count].target_texture_index = -1;
		track_data.animated_textures[count].current_index = 0;
		track_data.animated_textures[count].number_of_source_textures = 0;
		track_data.animated_textures[count].delta_time_counter = 0.0f;
		switch (count)
		{
			case 0:
			default:
				track_data.animated_textures[count].time_period = 0.25f;
				break;

			case 1:
				track_data.animated_textures[count].time_period = 0.125f;
				break;

			case 2:
				track_data.animated_textures[count].time_period = 0.375f;
				break;

			case 3:
				track_data.animated_textures[count].time_period = 0.1f;
				break;

			case 4:
				track_data.animated_textures[count].time_period = 0.06f;
				break;

			case 5:
				track_data.animated_textures[count].time_period = 0.06f;
				break;

			case 6:
				track_data.animated_textures[count].time_period = 0.06f;
				break;

			case 7:
				track_data.animated_textures[count].time_period = 3.0f;
				break;

			case 8:
				track_data.animated_textures[count].time_period = 0.1875f;
				break;
		}
		for (texture_count = 0; texture_count < TRACK_ANIMATED_TEXTURE_SOURCES; texture_count++)
			track_data.animated_textures[count].source_texture_indices[texture_count] = -1;
		safe_sprintf(buffer, sizeof(buffer), "ANIMATED%d", count + 1);
		id = get_object_3d_texture_id_from_name(track_data.database_id, buffer);
		if (OBJECT_3D_ID_VALID(id))
		{
			int add_to_objects_texture_list;
			int add_to_translucent_texture_list;

			int in_list;

			texture = get_object_3d_texture_ptr_from_id(id);
			add_to_translucent_texture_list = 0;
			in_list = get_texture_in_texture_list(track_data.track_objects_textures, texture);
			add_to_objects_texture_list = 0;
			if (in_list)
				add_to_objects_texture_list = 1;
			if (get_texture_in_texture_list(track_data.track_translucent_textures, texture))
				add_to_translucent_texture_list = 1;
			track_data.animated_textures[count].target_texture_index = (unsigned int)id >> 16;
			for (texture_count = 0; texture_count < TRACK_ANIMATED_TEXTURE_SOURCES; texture_count++)
			{
				safe_sprintf(buffer, sizeof(buffer), "ANIMATED%d_%d", count + 1, texture_count + 1);
				id = get_object_3d_texture_id_from_name(track_data.database_id, buffer);
				if (OBJECT_3D_ID_VALID(id))
				{
					track_data.animated_textures[count].number_of_source_textures = texture_count + 1;
					track_data.animated_textures[count].source_texture_indices[texture_count] = (unsigned int)id >> 16;
					texture = get_object_3d_texture_ptr_from_id(id);
					if (add_to_objects_texture_list)
						add_texture_to_texture_list(track_data.track_objects_textures, texture);
					if (add_to_translucent_texture_list)
						add_texture_to_texture_list(track_data.track_translucent_textures, texture);
				}
				else
					track_data.animated_textures[count].source_texture_indices[texture_count] = -1;
			}
		}
	}
}

// FUNCTION: 0x463000
void initialise_track_light_flares(void)
{
	TRACK_LIGHT *lights;
	int sector;
	TRACK_SECTOR *this_sector;
	int number_of_lights;
	TRACK_OBJECT_PLACEMENT *placement;
	int count;
	int light;

	if (!track_data.light_flares_scene)
	{
		track_lights.flare_texture = NULL;
		return;
	}
	number_of_lights = track_data.light_flares_scene->number_of_placements;
	track_lights.number_of_lights = number_of_lights;
	track_lights.lights = safe_malloc_aligned_memory(track_data.memory_pool, track_lights.number_of_lights * 32, 0);
	for (count = 0; count < track_data.light_flares_scene->number_of_placements; count++)
	{
		placement = &track_data.light_flares_scene->placements[count];
		this_sector = get_track_sector_from_position(placement->x, placement->z);
		if (this_sector)
			this_sector->number_of_lights++;
	}
	lights = track_lights.lights;
	for (sector = 0; sector < track_data.number_of_sectors; sector++)
	{
		if (track_data.sectors[sector].number_of_lights)
		{
			this_sector = &track_data.sectors[sector];
			this_sector->lights = lights;
			lights += this_sector->number_of_lights;
			this_sector->number_of_lights = 0;
		}
	}
	for (light = 0; light < track_data.light_flares_scene->number_of_placements; light++)
	{
		placement = &track_data.light_flares_scene->placements[light];
		this_sector = get_track_sector_from_position(placement->x, placement->z);
		if (this_sector)
		{
			this_sector->lights[this_sector->number_of_lights].x = placement->x;
			this_sector->lights[this_sector->number_of_lights].y = placement->y;
			this_sector->lights[this_sector->number_of_lights].z = placement->z;
			this_sector->lights[this_sector->number_of_lights].heading = placement->heading;
			this_sector->number_of_lights++;
		}
	}
	track_lights.flare_texture = get_object_3d_texture_from_name(track_data.database_id, "TRACK_LIGHT_FLARE");
}

// FUNCTION: 0x463160
void initialise_track_leaf_areas(void)
{
	if (track_data.falling_leaves_scene)
	{
		int number_of_areas = track_data.falling_leaves_scene->number_of_placements;
		int count;

		initialise_leaf_areas(number_of_areas);
		set_number_of_leaf_areas(number_of_areas);
		for (count = 0; count < number_of_areas; count++)
		{
			TRACK_OBJECT_PLACEMENT *placement = &track_data.falling_leaves_scene->placements[count];
			VIEWPOINT attitude;
			OBJECT_3D_BOUNDS *bounds;
			VECTOR position;
			VECTOR width;
			VECTOR height;
			VECTOR length;

			get_4d_transformation_matrix(&attitude, -placement->heading, -placement->pitch, placement->roll, placement->x, placement->y, placement->z);
			bounds = get_object_3d_bounding_box(placement->object);
			position.x = (bounds->xmin + bounds->xmax) * 0.5f;
			position.y = (bounds->ymin + bounds->ymax) * 0.5f;
			position.z = (bounds->zmin + bounds->zmax) * 0.5f;
			position.w = 0.0f;
			multiply_4d_matrix_vector(&position, &attitude, &position);
			attitude.position.x += position.x;
			attitude.position.y += position.y;
			attitude.position.z += position.z;
			attitude.position.w += position.w;
			width.x = bounds->xmax;
			width.y = 0.0f;
			width.z = 0.0f;
			width.w = 0.0f;
			height.x = 0.0f;
			height.y = bounds->ymax;
			height.z = 0.0f;
			height.w = 0.0f;
			length.x = 0.0f;
			length.y = 0.0f;
			length.z = bounds->zmax;
			length.w = 0.0f;
			multiply_4d_matrix_vector(&width, &attitude, &width);
			multiply_4d_matrix_vector(&height, &attitude, &height);
			multiply_4d_matrix_vector(&length, &attitude, &length);
			set_leaf_area(count, &attitude.position, &length, &height, &width);
			reset_leaf_area(count);
		}
	}
	else
		set_number_of_leaf_areas(0);
}
