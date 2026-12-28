/* \fr3\source\app3d\misc3d.c: the 3D database with the things every race needs (car shadow, racing line, map, particles).
   Original range 0x5170e0-0x5179b6. Names are from FR2 where it has them. */

#include <gamepool.h>
#include <debug.h>
#include <obj3d.h>
#include <misc3d.h>
#include "../database/surface.h"
#include <speedstr.h>
#include <trackdb.h>
#include <tracklin.h>
#include <texture.h>

#define MISC_3D_MEMORY_POOL 3

enum TYREMARK_TYPES
{
	TYREMARK_TYPE_NONE,
	TYREMARK_TYPE_SKID,
	TYREMARK_TYPE_DENT
};

extern void add_texture_to_texture_list(void *list, TEXTURE *texture);
extern void *create_texture_list(MEMORY_POOL pool, int a, int b, int c);
extern void set_track_number_of_shadow_textures(int x);
extern void set_track_insert_tyremark_function(void (*function)(void *object));
extern void set_track_camera_light_flare_type(int x);
extern void set_snow_texture(TEXTURE *texture);
extern void set_spark_texture(TEXTURE *texture);
extern void set_leaf_texture(TEXTURE *texture);
extern void set_tyremark_surface_wheel_effect(int surface_type, int noskid_effect, int skid_effect);
extern void insert_sector_tyremarks(void *object);
extern void set_track_map_track_texture(TEXTURE *texture);
extern void set_track_map_object_texture(TEXTURE *texture);

void *misc_icon_textures = 0;
object_3d_id_number misc_3d_database_id = INVALID_OBJECT_3D_ID;
object_3d_id_number misc_environment_texture_id = INVALID_OBJECT_3D_ID;
object_3d_id_number misc_shadow_texture_id = INVALID_OBJECT_3D_ID;
object_3d_id_number misc_headlight_texture_id = INVALID_OBJECT_3D_ID;
object_3d_id_number misc_racing_line_texture_id = INVALID_OBJECT_3D_ID;
object_3d_id_number misc_generic_car_id = INVALID_OBJECT_3D_ID;
MEMORY_POOL misc_3d_memory_pool = NO_MEMORY_POOL;
TEXTURE *misc_player_icon_texture = 0;
TEXTURE *misc_draft_icon_texture = 0;

// FUNCTION: 0x5170e0
void initialise_misc_3d_database_system(void)
{
	misc_3d_database_id = INVALID_OBJECT_3D_ID;
	misc_environment_texture_id = INVALID_OBJECT_3D_ID;
	misc_shadow_texture_id = INVALID_OBJECT_3D_ID;
	misc_headlight_texture_id = INVALID_OBJECT_3D_ID;
	misc_racing_line_texture_id = INVALID_OBJECT_3D_ID;
	misc_generic_car_id = INVALID_OBJECT_3D_ID;
	misc_3d_memory_pool = create_memory_pool("Misc app 3d");
}

// FUNCTION: 0x517120
void load_misc_3d_database(void)
{
	TEXTURE *blur_texture;
	TEXTURE *texture;
	object_3d_id_number id;

	if (OBJECT_3D_ID_VALID(misc_3d_database_id))
	{
#line 78 "\fr3\source\app3d\misc3d.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Unable to load a 3d misc database, there is already one loaded");
	}
	set_vb_unread_value(1);
	misc_3d_database_id = load_object_3d_database(get_game_memory_pool(MISC_3D_MEMORY_POOL), "3ddata\\misc");
	set_vb_unread_value(0);
	misc_generic_car_id = get_object_3d_id_from_name(misc_3d_database_id, "GENERIC_CAR");
	blur_texture = 0;
	id = get_object_3d_texture_id_from_name(misc_3d_database_id, "BLURMASK");
	if (OBJECT_3D_ID_VALID(id))
		blur_texture = get_object_3d_texture_ptr_from_id(id);
	set_application_unread_texture(blur_texture);
	misc_shadow_texture_id = get_object_3d_texture_id_from_name(misc_3d_database_id, "SHADOW");
	misc_environment_texture_id = get_object_3d_texture_id_from_name(misc_3d_database_id, "ENVIRO_3");
	misc_headlight_texture_id = get_object_3d_texture_id_from_name(misc_3d_database_id, "HEADS_ON_GROUND");
	if (!OBJECT_3D_ID_VALID(misc_headlight_texture_id))
	{
	}
	misc_racing_line_texture_id = get_object_3d_texture_id_from_name(misc_3d_database_id, "RACELINE");
	if (!OBJECT_3D_ID_VALID(misc_racing_line_texture_id))
	{
#line 143 "\fr3\source\app3d\misc3d.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Unable to find racing line texture in misc export");
	}
	texture = get_object_3d_texture_ptr_from_id(misc_racing_line_texture_id);
	texture->unread_flag = 0;
	texture->u_clamped = 0;
	texture->v_clamped = 0;
	texture->bilinear = 1;
	texture->mipmapped = 0;
	texture->unread_flag = 1;
	set_track_racing_line_texture(texture);
	id = get_object_3d_texture_id_from_name(misc_3d_database_id, "MAP_TRACK");
	if (OBJECT_3D_ID_VALID(id))
		set_track_map_track_texture(get_object_3d_texture_ptr_from_id(id));
	else
	{
#line 170 "\fr3\source\app3d\misc3d.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Unable to find Track Map TRACK texture in misc 3d export");
	}
	id = get_object_3d_texture_id_from_name(misc_3d_database_id, "MAP_DOT");
	if (OBJECT_3D_ID_VALID(id))
		set_track_map_object_texture(get_object_3d_texture_ptr_from_id(id));
	else
	{
#line 183 "\fr3\source\app3d\misc3d.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Unable to find Track Map OBJECT texture in misc 3d export");
	}
	id = get_object_3d_texture_id_from_name(misc_3d_database_id, "SPEED_STREAK");
	if (OBJECT_3D_ID_VALID(id))
		set_speed_streak_texture(get_object_3d_texture_ptr_from_id(id));
	texture = get_object_3d_texture_from_name(misc_3d_database_id, "SNOW_FLAKE");
	if (!texture)
	{
#line 203 "\fr3\source\app3d\misc3d.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Unable to find snow flake texture in the misc 3d export");
	}
	else
		set_snow_texture(texture);
	texture = get_object_3d_texture_from_name(misc_3d_database_id, "SPARK");
	if (!texture)
	{
#line 218 "\fr3\source\app3d\misc3d.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Unable to find spark texture in the misc 3d export");
	}
	else
		set_spark_texture(texture);
	texture = get_object_3d_texture_from_name(misc_3d_database_id, "LEAFS");
	if (!texture)
	{
#line 233 "\fr3\source\app3d\misc3d.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Unable to find leaf texture in the misc 3d export");
	}
	else
		set_leaf_texture(texture);
	initialise_misc_3d_icons();
}

// FUNCTION: 0x517550
void unload_misc_3d_database(void)
{
	if (OBJECT_3D_ID_VALID(misc_3d_database_id))
	{
		unload_object_3d_database(get_game_memory_pool(MISC_3D_MEMORY_POOL), misc_3d_database_id, 0);
		misc_3d_database_id = INVALID_OBJECT_3D_ID;
	}
}

// FUNCTION: 0x5175c0
object_3d_id_number get_misc_3d_database_id(void)
{
	return misc_3d_database_id;
}

// FUNCTION: 0x5175d0
object_3d_id_number get_misc_3d_shadow_texture_id(void)
{
	return misc_shadow_texture_id;
}

// FUNCTION: 0x5175e0
object_3d_id_number get_misc_3d_racing_line_texture_id(void)
{
	return misc_racing_line_texture_id;
}

// FUNCTION: 0x5175f0
object_3d_id_number get_misc_3d_headlight_texture_id(void)
{
	return misc_headlight_texture_id;
}

// FUNCTION: 0x517600
TEXTURE *get_misc_3d_environment_texture(void)
{
	return get_object_3d_texture_ptr_from_id(misc_environment_texture_id);
}

// FUNCTION: 0x517610
object_3d_id_number get_misc_3d_generic_car_id(void)
{
	return misc_generic_car_id;
}

// FUNCTION: 0x517620
void initialise_application_track_system(void)
{
	set_track_insert_tyremark_function(insert_sector_tyremarks);
	set_track_sun_flare_type(0);
	set_track_camera_light_flare_type(4);
	set_track_number_of_shadow_textures(4);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_INVALID, TYREMARK_TYPE_NONE, TYREMARK_TYPE_NONE);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_UNKNOWN, TYREMARK_TYPE_NONE, TYREMARK_TYPE_NONE);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_TARMAC, TYREMARK_TYPE_NONE, TYREMARK_TYPE_SKID);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_STONE, TYREMARK_TYPE_NONE, TYREMARK_TYPE_SKID);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_PAVING, TYREMARK_TYPE_NONE, TYREMARK_TYPE_SKID);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_CONCRETE, TYREMARK_TYPE_NONE, TYREMARK_TYPE_SKID);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_WOOD, TYREMARK_TYPE_NONE, TYREMARK_TYPE_SKID);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_GRASS, TYREMARK_TYPE_DENT, TYREMARK_TYPE_DENT);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_GRAVEL, TYREMARK_TYPE_DENT, TYREMARK_TYPE_DENT);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_STREAM, TYREMARK_TYPE_DENT, TYREMARK_TYPE_NONE);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_WATERFALL, TYREMARK_TYPE_NONE, TYREMARK_TYPE_NONE);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_DIRT_ALASKA, TYREMARK_TYPE_DENT, TYREMARK_TYPE_DENT);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_GRAVEL_ALASKA, TYREMARK_TYPE_DENT, TYREMARK_TYPE_NONE);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_SNOW_ALASKA, TYREMARK_TYPE_DENT, TYREMARK_TYPE_DENT);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_SNOW_DRIVEABLE_ALASKA, TYREMARK_TYPE_DENT, TYREMARK_TYPE_DENT);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_STREAM_ALASKA, TYREMARK_TYPE_NONE, TYREMARK_TYPE_NONE);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_TARMAC_ALASKA, TYREMARK_TYPE_NONE, TYREMARK_TYPE_SKID);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_WOOD_ALASKA, TYREMARK_TYPE_NONE, TYREMARK_TYPE_SKID);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_CONCRETE_ENGLAND, TYREMARK_TYPE_NONE, TYREMARK_TYPE_NONE);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_DIRT_ENGLAND, TYREMARK_TYPE_DENT, TYREMARK_TYPE_DENT);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_GRASS_ENGLAND, TYREMARK_TYPE_DENT, TYREMARK_TYPE_NONE);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_GRASS_GRIPPY_ENGLAND, TYREMARK_TYPE_DENT, TYREMARK_TYPE_NONE);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_GRAVEL_ENGLAND, TYREMARK_TYPE_DENT, TYREMARK_TYPE_NONE);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_LEAVES_ENGLAND, TYREMARK_TYPE_NONE, TYREMARK_TYPE_NONE);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_TARMAC_ENGLAND, TYREMARK_TYPE_NONE, TYREMARK_TYPE_SKID);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_TARMAC_MOTORWAY_ENGLAND, TYREMARK_TYPE_NONE, TYREMARK_TYPE_SKID);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_DIRT_JAPAN, TYREMARK_TYPE_DENT, TYREMARK_TYPE_DENT);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_GRASS_JAPAN, TYREMARK_TYPE_DENT, TYREMARK_TYPE_NONE);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_TARMAC_JAPAN, TYREMARK_TYPE_NONE, TYREMARK_TYPE_SKID);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_CONCRETE_OVAL, TYREMARK_TYPE_NONE, TYREMARK_TYPE_SKID);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_GRASS_OVAL, TYREMARK_TYPE_DENT, TYREMARK_TYPE_NONE);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_SAND_OVAL, TYREMARK_TYPE_DENT, TYREMARK_TYPE_DENT);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_TARMAC_OVAL, TYREMARK_TYPE_NONE, TYREMARK_TYPE_SKID);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_DIRT_PACIFIC, TYREMARK_TYPE_DENT, TYREMARK_TYPE_DENT);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_GRASS_LONG_PACIFIC, TYREMARK_TYPE_DENT, TYREMARK_TYPE_NONE);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_GRASS_SHORT_PACIFIC, TYREMARK_TYPE_NONE, TYREMARK_TYPE_NONE);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_SAND_WET_PACIFIC, TYREMARK_TYPE_NONE, TYREMARK_TYPE_DENT);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_SAND_PACIFIC, TYREMARK_TYPE_DENT, TYREMARK_TYPE_DENT);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_SEA_BED_PACIFIC, TYREMARK_TYPE_NONE, TYREMARK_TYPE_DENT);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_SEA_SHORE_PACIFIC, TYREMARK_TYPE_NONE, TYREMARK_TYPE_DENT);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_STREAM_PACIFIC, TYREMARK_TYPE_NONE, TYREMARK_TYPE_NONE);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_STREAM_FAST_PACIFIC, TYREMARK_TYPE_NONE, TYREMARK_TYPE_NONE);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_TARMAC_PACIFIC, TYREMARK_TYPE_NONE, TYREMARK_TYPE_SKID);
	set_tyremark_surface_wheel_effect(TRACK_SURFACE_TYPE_WOOD_PACIFIC, TYREMARK_TYPE_NONE, TYREMARK_TYPE_SKID);
	set_track_light_texture_ids(misc_shadow_texture_id, misc_headlight_texture_id);
}

// FUNCTION: 0x517930
void initialise_misc_3d_icons(void)
{
	misc_icon_textures = create_texture_list(get_game_memory_pool(MISC_3D_MEMORY_POOL), 4, 4, 0);
	misc_draft_icon_texture = get_object_3d_texture_from_name(misc_3d_database_id, "CAR_DRAFT_ICON");
	add_texture_to_texture_list(misc_icon_textures, misc_draft_icon_texture);
	misc_player_icon_texture = get_object_3d_texture_from_name(misc_3d_database_id, "CAR_PLAYER_ICON");
	add_texture_to_texture_list(misc_icon_textures, misc_player_icon_texture);
}

// FUNCTION: 0x5179a0
TEXTURE *get_misc_3d_player_icon_texture(void)
{
	return misc_player_icon_texture;
}

// FUNCTION: 0x5179b0
TEXTURE *get_misc_3d_draft_icon_texture(void)
{
	return misc_draft_icon_texture;
}
