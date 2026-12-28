/* \modules5\track\trackini.c: the track system, and what the rest of the game asks about the loaded track. Names are FR2's where it
   has them; there the file also held what is in trackld.c, trackupt.c and trackutl.c here. Original range 0x45dac0-0x45e805. */

#include <stddef.h>
#include <string.h>
#include <memalloc.h>
#include <safestr.h>
#include <obj3d.h>
#include <trackdb.h>
#include <matrix.h>

#define DIK_SPACE 0x39

#define MAX(a, b) ((a) > (b) ? (a) : (b))

extern int is_key_down(int key);
extern object_3d_id_number get_object_3d_texture_transform_id_from_name(object_3d_id_number id, char *name);
extern object_3d_id_number get_object_3d_boundary_type_id_from_name(object_3d_id_number id, char *name);

void add_track_boundary_type(TRACK_BOUNDARY_TYPES type, char *name);
void add_track_texture_transform(TRACK_TEXTURE_TRANSFORM_TYPES type, char *name);

char *track_animating_object_type_names[NUMBER_OF_TRACK_ANIMATING_OBJECT_TYPES] =
{
	"TRACK_ANIMATING_OBJECT_TYPE_INVALID",
	"TRACK_ANIMATING_OBJECT_TYPE_C130",
	"TRACK_ANIMATING_OBJECT_TYPE_F15",
	"TRACK_ANIMATING_OBJECT_TYPE_HELICOPTER",
	"TRACK_ANIMATING_OBJECT_TYPE_HOVERBOAT",
	"TRACK_ANIMATING_OBJECT_TYPE_LIGHT_AIRCRAFT",
	"TRACK_ANIMATING_OBJECT_TYPE_MARSH_BOAT",
	"TRACK_ANIMATING_OBJECT_TYPE_MONORAIL",
	"TRACK_ANIMATING_OBJECT_TYPE_PLANE_TAKING_OFF",
	"TRACK_ANIMATING_OBJECT_TYPE_TRAIN",
	"TRACK_ANIMATING_OBJECT_CAR1",
	"TRACK_ANIMATING_OBJECT_CAR2",
	"TRACK_ANIMATING_OBJECT_TRUCK1",
	"TRACK_ANIMATING_OBJECT_TRUCK2",
	"TRACK_ANIMATING_OBJECT_PLANE",
	"TRACK_ANIMATING_OBJECT_SCOOTER",
	"TRACK_ANIMATING_OBJECT_TRAINCARRIAGE"
};
int track_system_initialised = 0;
int track_system_track_loaded = 0;
int track_textures_preloaded = 0;

int number_of_track_elevation_checks;
int number_of_track_elevation_check_fails;
int number_of_track_elevation_cache_hits;
int number_of_track_elevation_cache_misses;
int maximum_track_elevation_cache_hits;
int maximum_track_elevation_cache_misses;
float average_track_elevation_cache_hits;
float average_track_elevation_cache_misses;
TRACK_LIGHT_LIST track_lights;
TRACK_TEXTURE_TRANSFORM_LIST track_texture_transforms;
TRACK_BOUNDARY_TYPE_LIST track_boundary_table;
TRACK_3D_DATABASE track_data;
TRACK_OCCLUDER_LIST track_occlusion_info;
char track_base_directory[256];
int number_of_track_elevation_frames;
int previous_number_of_track_elevation_cache_hits;
int previous_number_of_track_elevation_cache_misses;

extern int get_object_3d_number_of_boundary_lines(object_3d_id_number id);
extern TRACK_BOUNDARY_LINE *get_object_3d_boundary_lines(object_3d_id_number id);
extern void initialise_track_quadtree_system(void);

// FUNCTION: 0x45dac0
void initialise_track_system(char *base_directory, float far_distance)
{
	track_system_track_loaded = 0;
	track_data.memory_pool = create_memory_pool("Track 3d Memory");
	track_data.database_memory_pool = create_memory_sub_pool(track_data.memory_pool, "Track 3d Database");
	track_data.instance_memory_pool = create_memory_sub_pool(track_data.memory_pool, "Track 3d Instances");
	safe_strcpy(track_base_directory, sizeof(track_base_directory), base_directory);
	number_of_track_elevation_checks = 0;
	number_of_track_elevation_check_fails = 0;
	number_of_track_elevation_cache_hits = 0;
	number_of_track_elevation_cache_misses = 0;
	previous_number_of_track_elevation_cache_hits = 0;
	previous_number_of_track_elevation_cache_misses = 0;
	maximum_track_elevation_cache_hits = 0;
	maximum_track_elevation_cache_misses = 0;
	average_track_elevation_cache_hits = 0.0f;
	average_track_elevation_cache_misses = 0.0f;
	number_of_track_elevation_frames = 0;
	track_data.sectors = NULL;
	track_data.number_of_sectors = 0;
	track_data.sector_grid = NULL;
	track_data.sector_grid_width = 0;
	track_data.sector_grid_height = 0;
	track_data.huge_objects = NULL;
	track_data.number_of_huge_objects = 0;
	track_data.detail_objects = NULL;
	track_data.number_of_detail_objects = 0;
	track_data.moveable_objects = NULL;
	track_data.number_of_moveable_objects = 0;
	track_data.far_distance = far_distance;
	track_data.horizon_textures = create_texture_list(track_data.instance_memory_pool, 32, 32, 1);
	track_data.track_textures = create_texture_list(track_data.instance_memory_pool, 64, 64, 0);
	track_data.track_objects_textures = create_texture_list(track_data.instance_memory_pool, 64, 64, 0);
	track_data.mini_horizon_textures = create_texture_list(track_data.instance_memory_pool, 8, 8, 1);
	track_data.track_reflection_textures = create_texture_list(track_data.instance_memory_pool, 8, 8, 0);
	track_data.track_translucent_textures = create_texture_list(track_data.instance_memory_pool, 64, 64, 0);
	track_data.sector_size = 0.0f;
	track_data.sector_position_x = 0.0f;
	track_data.sector_position_z = 0.0f;
	track_data.objects_memory_allocated = NULL;
	track_data.base_scene = NULL;
	track_data.reflection_scene = NULL;
	track_data.objects_scene = NULL;
	track_data.animations_scene = NULL;
	track_data.number_of_camera_flashes = 0;
	track_data.camera_flashes_info_array = NULL;
	track_data.camera_flashes_array = NULL;
	track_data.light_areas = NULL;
	track_data.database_id = INVALID_OBJECT_3D_ID;
	track_data.horizon_id = INVALID_OBJECT_3D_ID;
	track_data.mini_horizon_id = INVALID_OBJECT_3D_ID;
	track_data.base_id = INVALID_OBJECT_3D_ID;
	track_data.reflection_id = INVALID_OBJECT_3D_ID;
	track_data.objects_id = INVALID_OBJECT_3D_ID;
	track_data.animations_id = INVALID_OBJECT_3D_ID;
	track_data.shadow_texture_id = INVALID_OBJECT_3D_ID;
	track_data.headlight_texture_id = INVALID_OBJECT_3D_ID;
	track_data.sun_flare_type = -1;
	initialise_track_quadtree_system();
	track_system_initialised = 1;
}

// FUNCTION: 0x45dcd0
void initialise_track_particle_effects(char *filename)
{
	initialise_track_particles(&track_data.particles, filename);
}

// FUNCTION: 0x45dce0
int get_track_system_track_loaded(void)
{
	return track_system_track_loaded;
}

// FUNCTION: 0x45dcf0
char *get_track_base_directory(void)
{
	return track_base_directory;
}

// FUNCTION: 0x45dd00
void update_track_elevation_statistics(void)
{
	int hits;
	int misses;

	if (is_key_down(DIK_SPACE))
	{
		number_of_track_elevation_checks = 0;
		number_of_track_elevation_check_fails = 0;
		number_of_track_elevation_cache_hits = 0;
		number_of_track_elevation_cache_misses = 0;
		previous_number_of_track_elevation_cache_hits = 0;
		previous_number_of_track_elevation_cache_misses = 0;
		maximum_track_elevation_cache_hits = 0;
		maximum_track_elevation_cache_misses = 0;
		number_of_track_elevation_frames = 0;
	}
	hits = number_of_track_elevation_cache_hits - previous_number_of_track_elevation_cache_hits;
	misses = number_of_track_elevation_cache_misses - previous_number_of_track_elevation_cache_misses;
	previous_number_of_track_elevation_cache_hits = number_of_track_elevation_cache_hits;
	previous_number_of_track_elevation_cache_misses = number_of_track_elevation_cache_misses;
	number_of_track_elevation_frames++;
	maximum_track_elevation_cache_hits = MAX(maximum_track_elevation_cache_hits, hits);
	maximum_track_elevation_cache_misses = MAX(maximum_track_elevation_cache_misses, misses);
	average_track_elevation_cache_hits = number_of_track_elevation_cache_hits / (float)number_of_track_elevation_frames;
	average_track_elevation_cache_misses = number_of_track_elevation_cache_misses / (float)number_of_track_elevation_frames;
}

// FUNCTION: 0x45ddf0
TEXTURE_LIST *get_track_translucent_texture_list(void)
{
	return track_data.track_translucent_textures;
}

// FUNCTION: 0x45de10
TRACK_OBJECT_TYPES get_track_object_type(unsigned int type_index)
{
	switch (type_index)
	{
		case 0xfffc:
			return TRACK_OBJECT_TYPE_5;

		case 0xffff:
			return TRACK_OBJECT_TYPE_NORMAL;

		case 0xfffe:
			return TRACK_OBJECT_TYPE_DETAIL;

		case 0xfffd:
			return TRACK_OBJECT_TYPE_4;

		default:
			return TRACK_OBJECT_TYPE_MOVEABLE;
	}
}

// FUNCTION: 0x45de40
TRACK_ANIMATING_OBJECT_TYPES get_track_animating_object_type_from_name(char *name)
{
	if (!strcmp(name, "C_CXXX"))
		return TRACK_ANIMATING_OBJECT_C130;
	if (!strcmp(name, "F_XV"))
		return TRACK_ANIMATING_OBJECT_F15;
	if (!strnicmp(name, "HELICOPTER", strlen("HELICOPTER")))
		return TRACK_ANIMATING_OBJECT_HELICOPTER;
	if (!strcmp(name, "AIRBOAT"))
		return TRACK_ANIMATING_OBJECT_HOVERBOAT;
	if (!strcmp(name, "LIGHTAIRCRAFT"))
		return TRACK_ANIMATING_OBJECT_LIGHT_AIRCRAFT;
	if (!strnicmp(name, "BOAT", strlen("BOAT")))
		return TRACK_ANIMATING_OBJECT_MARSH_BOAT;
	if (!strcmp(name, "MONORAIL_TRAIN_II"))
		return TRACK_ANIMATING_OBJECT_MONORAIL;
	if (!strcmp(name, "BA_ANI_JET"))
		return TRACK_ANIMATING_OBJECT_PLANE_TAKING_OFF;
	if (!strcmp(name, "TRAIN"))
		return TRACK_ANIMATING_OBJECT_TRAIN;
	if (!strcmp(name, "JAPCOUPEII"))
		return TRACK_ANIMATING_OBJECT_CAR1;
	if (!strcmp(name, "BLUECOMPACTII"))
		return TRACK_ANIMATING_OBJECT_CAR1;
	if (!strcmp(name, "JAPYELLOWCARII"))
		return TRACK_ANIMATING_OBJECT_CAR1;
	if (!strcmp(name, "JAPTRUCKBIG11"))
		return TRACK_ANIMATING_OBJECT_TRUCK1;
	if (!strcmp(name, "HIGHAIRPLANE"))
		return TRACK_ANIMATING_OBJECT_PLANE;
	if (!strcmp(name, "SCOOTYBAN"))
		return TRACK_ANIMATING_OBJECT_SCOOTER;
	if (!strcmp(name, "JAPTRUCKBIG"))
		return TRACK_ANIMATING_OBJECT_TRUCK1;
	if (!strcmp(name, "JAPTRUCK"))
		return TRACK_ANIMATING_OBJECT_TRUCK2;
	if (!strcmp(name, "YELLOWSEDAN"))
		return TRACK_ANIMATING_OBJECT_CAR2;
	if (!strcmp(name, "BLUECOMPACT"))
		return TRACK_ANIMATING_OBJECT_CAR1;
	if (!strcmp(name, "CAR_I"))
		return TRACK_ANIMATING_OBJECT_CAR2;
	if (!strcmp(name, "CARH"))
		return TRACK_ANIMATING_OBJECT_TRAINCARRIAGE;
	if (!strcmp(name, "CARJ"))
		return TRACK_ANIMATING_OBJECT_TRAINCARRIAGE;
	if (!strcmp(name, "CARE"))
		return TRACK_ANIMATING_OBJECT_TRAINCARRIAGE;
	if (!strcmp(name, "CARD"))
		return TRACK_ANIMATING_OBJECT_TRAINCARRIAGE;
	if (!strcmp(name, "CARC"))
		return TRACK_ANIMATING_OBJECT_TRAINCARRIAGE;
	if (!strcmp(name, "CARA"))
		return TRACK_ANIMATING_OBJECT_TRAINCARRIAGE;
	if (!strcmp(name, "TRUCKII"))
		return TRACK_ANIMATING_OBJECT_TRUCK2;
	if (!strcmp(name, "TRUCKI"))
		return TRACK_ANIMATING_OBJECT_TRUCK1;
	return TRACK_ANIMATING_OBJECT_INVALID;
}

// FUNCTION: 0x45e170
int get_track_number_of_moveable_objects(void)
{
	return track_data.number_of_moveable_objects;
}

// FUNCTION: 0x45e180
TRACK_MOVEABLE_OBJECT *get_track_moveable_objects(void)
{
	return track_data.moveable_objects;
}

// FUNCTION: 0x45e190
void initialise_track_boundary_types(void)
{
	track_boundary_table.number_of_types = 0;
	add_track_boundary_type(TRACK_BOUNDARY_STONE, "STONE");
	add_track_boundary_type(TRACK_BOUNDARY_DEFAULT, "DEFAULT");
	add_track_boundary_type(TRACK_BOUNDARY_METAL, "METAL");
	add_track_boundary_type(TRACK_BOUNDARY_WOOD, "WOOD");
	add_track_boundary_type(TRACK_BOUNDARY_HEDGE, "HEDGE");
}

// FUNCTION: 0x45e1f0
void add_track_boundary_type(TRACK_BOUNDARY_TYPES type, char *name)
{
	track_boundary_table.types[track_boundary_table.number_of_types].type = type;
	track_boundary_table.types[track_boundary_table.number_of_types].id = get_object_3d_boundary_type_id_from_name(get_track_database_id(), name);
	track_boundary_table.number_of_types++;
}

// FUNCTION: 0x45e220
void initialise_track_texture_transformations(void)
{
	track_texture_transforms.number_of_transforms = 0;
	add_track_texture_transform(TRACK_TEXTURE_TRANSFORM_WATERFALL, "WATERFALL");
	add_track_texture_transform(TRACK_TEXTURE_TRANSFORM_WATER, "WATER");
	add_track_texture_transform(TRACK_TEXTURE_TRANSFORM_CHEVRON_ARROW, "ARROWSLEFT");
	add_track_texture_transform(TRACK_TEXTURE_TRANSFORM_HELICOPTER_ROTOR, "ROTOR");
	add_track_texture_transform(TRACK_TEXTURE_TRANSFORM_SURF, "SURF");
	add_track_texture_transform(TRACK_TEXTURE_TRANSFORM_WAVES, "WAVES");
	add_track_texture_transform(TRACK_TEXTURE_TRANSFORM_WAVES2, "WAVES2");
}

// FUNCTION: 0x45e2a0
void add_track_texture_transform(TRACK_TEXTURE_TRANSFORM_TYPES type, char *name)
{
	object_3d_id_number transform_id = get_object_3d_texture_transform_id_from_name(track_data.database_id, name);

	if (OBJECT_3D_ID_VALID(transform_id))
	{
		track_texture_transforms.transforms[track_texture_transforms.number_of_transforms].type = type;
		track_texture_transforms.transforms[track_texture_transforms.number_of_transforms].time = 0.0f;
		track_texture_transforms.transforms[track_texture_transforms.number_of_transforms].id = transform_id;
		set_4d_identity_matrix(&track_texture_transforms.transforms[track_texture_transforms.number_of_transforms].transform);
		track_texture_transforms.number_of_transforms++;
	}
}

// FUNCTION: 0x45e370
TRACK_TEXTURE_TRANSFORM *get_track_texture_transform_from_id(object_3d_id_number id)
{
	int count;

	for (count = 0; count < track_texture_transforms.number_of_transforms; count++)
	{
		if ((unsigned int)track_texture_transforms.transforms[count].id >> 16 == (unsigned int)id >> 16)
			return &track_texture_transforms.transforms[count];
	}
	return NULL;
}

// FUNCTION: 0x45e3c0
int get_track_sector_grid_width(void)
{
	return track_data.sector_grid_width;
}

// FUNCTION: 0x45e3d0
int get_track_sector_grid_height(void)
{
	return track_data.sector_grid_height;
}

// FUNCTION: 0x45e3e0
int get_track_sector_indices_from_position(float x, float z, int *x_index, int *z_index)
{
	float float_x_offset;
	float float_z_offset;
	int x_offset;
	int z_offset;

	float_x_offset = x - track_data.sector_position_x;
	float_x_offset /= track_data.sector_size;
	float_z_offset = z - track_data.sector_position_z;
	float_z_offset /= track_data.sector_size;
	x_offset = (int)float_x_offset;
	z_offset = (int)float_z_offset;
	*x_index = x_offset;
	*z_index = z_offset;
	if (x_offset >= 0 && x_offset < track_data.sector_grid_width && z_offset >= 0 && z_offset < track_data.sector_grid_height)
		return 1;
	return 0;
}

// FUNCTION: 0x45e470
void get_track_sector_offset_from_position(float x, float z, float *x_offset, float *z_offset)
{
	float float_x_offset;
	float float_z_offset;
	int sector_x;
	int sector_z;

	float_x_offset = x - track_data.sector_position_x;
	float_z_offset = z - track_data.sector_position_z;
	sector_x = (int)(float_x_offset / track_data.sector_size);
	sector_x *= (int)track_data.sector_size;
	sector_z = (int)(float_z_offset / track_data.sector_size);
	sector_z *= (int)track_data.sector_size;
	float_x_offset -= sector_x + track_data.sector_size * 0.5f;
	float_z_offset -= sector_z + track_data.sector_size * 0.5f;
	*x_offset = float_x_offset;
	*z_offset = float_z_offset;
}

// FUNCTION: 0x45e520
TRACK_SECTOR *get_track_sector_from_position(float x, float z)
{
	int x_index;
	int z_index;

	if (get_track_sector_indices_from_position(x, z, &x_index, &z_index))
	{
		TRACK_SECTOR **x_sectors = track_data.sector_grid[z_index];

		return x_sectors[x_index];
	}
	return NULL;
}

// FUNCTION: 0x45e560
TRACK_SECTOR *get_track_sector_from_sector_indices(int x_index, int z_index)
{
	if (x_index >= 0 && x_index < track_data.sector_grid_width && z_index >= 0 && z_index < track_data.sector_grid_height)
		return track_data.sector_grid[z_index][x_index];
	return NULL;
}

// FUNCTION: 0x45e5a0
TRACK_BOUNDARY_LINE *get_track_boundary_lines(float x, float z, int *number_of_lines)
{
	TRACK_SECTOR *sector = get_track_sector_from_position(x, z);

	if (!sector || !sector->base_object)
	{
		*number_of_lines = 0;
		return NULL;
	}
	*number_of_lines = get_object_3d_number_of_boundary_lines(sector->base_object->scene_id);
	return get_object_3d_boundary_lines(sector->base_object->scene_id);
}

// FUNCTION: 0x45e5f0
object_3d_id_number get_track_database_id(void)
{
	return track_data.database_id;
}

// FUNCTION: 0x45e600
object_3d_id_number get_track_base_id(void)
{
	return track_data.base_id;
}

// FUNCTION: 0x45e610
object_3d_id_number get_track_objects_id(void)
{
	return track_data.objects_id;
}

// FUNCTION: 0x45e620
object_3d_id_number get_track_horizon_id(void)
{
	return track_data.horizon_id;
}

// FUNCTION: 0x45e630
object_3d_id_number get_track_mini_horizon_id(void)
{
	return track_data.mini_horizon_id;
}

// FUNCTION: 0x45e640
float get_track_world_x_offset(void)
{
	return track_data.sector_position_x;
}

// FUNCTION: 0x45e650
float get_track_world_z_offset(void)
{
	return track_data.sector_position_z;
}

// FUNCTION: 0x45e660
float get_track_sector_size(void)
{
	return track_data.sector_size;
}

// FUNCTION: 0x45e670
float get_track_detail_objects_maximum_view_distance(void)
{
	return track_data.detail_objects_maximum_view_distance;
}

// FUNCTION: 0x45e680
int get_track_number_of_huge_objects(void)
{
	return track_data.number_of_huge_objects;
}

// FUNCTION: 0x45e690
OBJECT_3D_INSTANCE **get_track_huge_objects(void)
{
	return track_data.huge_objects;
}

// FUNCTION: 0x45e6a0
int get_track_number_of_animating_objects(void)
{
	return track_data.number_of_animating_objects;
}

// FUNCTION: 0x45e6b0
TRACK_ANIMATING_OBJECT *get_track_animating_objects(void)
{
	return track_data.animating_objects;
}

// FUNCTION: 0x45e6c0
RGB_COLOUR get_track_fog_colour(void)
{
	return track_data.fog_colour;
}

// FUNCTION: 0x45e6d0
float get_track_fog_start(void)
{
	return track_data.fog_start;
}

// FUNCTION: 0x45e6e0
float get_track_fog_end(void)
{
	return track_data.fog_end;
}

// FUNCTION: 0x45e6f0
int get_track_pc_full_fog_flag(void)
{
	return track_data.pc_full_fog_flag;
}

// FUNCTION: 0x45e700
float get_track_wetness(void)
{
	return track_data.wetness;
}

// FUNCTION: 0x45e710
float get_track_heathaze_strength(void)
{
	return track_data.heathaze_strength;
}

// FUNCTION: 0x45e720
TEXTURE *get_track_sun_reflection_flare_texture(void)
{
	return track_data.sun_reflection_flare_texture;
}

// FUNCTION: 0x45e730
VECTOR get_track_sun_position(void)
{
	return track_data.sun_position;
}

// FUNCTION: 0x45e760
VECTOR get_track_light_direction(void)
{
	return track_data.light_direction;
}

// FUNCTION: 0x45e790
RGB_COLOUR get_track_light_ambient_colour(void)
{
	return track_data.light_ambient_colour;
}

// FUNCTION: 0x45e7a0
RGB_COLOUR get_track_light_diffuse_colour(void)
{
	return track_data.light_diffuse_colour;
}

// FUNCTION: 0x45e7b0
TEXTURE *get_track_lights_texture(void)
{
	return track_lights.flare_texture;
}

// FUNCTION: 0x45e7c0
object_3d_id_number get_track_shadow_texture_id(void)
{
	return track_data.shadow_texture_id;
}

// FUNCTION: 0x45e7d0
object_3d_id_number get_track_headlight_texture_id(void)
{
	return track_data.headlight_texture_id;
}

// FUNCTION: 0x45e7e0
float get_track_car_headlight_strength(void)
{
	return track_data.car_headlight_strength;
}

// FUNCTION: 0x45e7f0
int get_track_number_of_occluders(void)
{
	return track_occlusion_info.number_of_occluders;
}

// FUNCTION: 0x45e800
TRACK_OCCLUDER *get_track_occluders(void)
{
	return track_occlusion_info.occluders;
}
