/* \modules5\track\trackld.c: loads a track and builds the sectors, objects, lights and effects of the track system from its 3D
   database. Names are FR2's where it has them (it kept these functions in trackini.c). Original range 0x45e810-0x4632fd. */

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

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define RANDOM_NUMBER() (random_number_seed = random_number_seed * 1103515245 + 12345, (random_number_seed >> 16) & 0x7fff)

typedef struct
{
	float r;
	float g;
	float b;
	float a;
} FLOAT_COLOUR;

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

/* sides of a sector that a point lies outside of */
#define OUTCODE_X_MIN 1
#define OUTCODE_Z_MIN 2
#define OUTCODE_X_MAX 4
#define OUTCODE_Z_MAX 8

extern TRACK_OBJECT_3D_DATABASE *func_438680(object_3d_id_number id);
extern TRACK_OBJECT_3D_SCENE *func_4386b0(object_3d_id_number id);
extern OBJECT_3D_BOUNDS *get_object_3d_bounding_box(object_3d_id_number id);
extern object_3d_id_number get_object_3d_light_id_from_name(object_3d_id_number database_id, char *name);
extern SCENE_LIGHT *get_3d_scene_light(object_3d_id_number scene_id, unsigned int light_id, int light_depth);
extern int infinite_line_line_2d_intercept(VECTOR start1, VECTOR end1, VECTOR start2, VECTOR end2, VECTOR *intersection, float *distance1,
	float *distance2);
extern void vector_xyz_normalise_function(VECTOR *result, VECTOR *vector);
extern void reset_texture_list(TEXTURE_LIST *list);
extern int get_texture_in_texture_list(TEXTURE_LIST *list, TEXTURE *texture);
extern void add_texture_to_texture_list(TEXTURE_LIST *list, TEXTURE *texture);
extern void destroy_track_sector_quadtree(TRACK_SECTOR *sector);
extern void destroy_track_particle_emitters(void);
extern void initialise_leaf_areas(int number);
extern void deinitialise_leaf_areas(void);
extern void reset_leaf_area(int area);
extern void set_leaf_area(int area, VECTOR *position, VECTOR *width, VECTOR *height, VECTOR *length);
extern void set_number_of_leaf_areas(int number);
extern unsigned int func_4144f0(void);

int is_light_triangle_in_sector(int outcode, float *x, float *z, float xmin, float zmin, float xmax, float zmax);
void initialise_track_animated_textures(void);

int track_particle_effects_enabled = 1;

// FUNCTION: 0x45e810
void set_track_particle_effects_enabled(int enabled)
{
	track_particle_effects_enabled = enabled;
}

// FUNCTION: 0x461960
void func_461960(void)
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
void func_4619d0(void)
{
	if (track_data.number_of_sectors)
	{
		int z;
		int x;

		for (z = 0; z < track_data.sector_grid_height; z++)
		{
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
		func_43aaa0(track_data.database_memory_pool, track_data.database_id, 0);
	if (track_lights.number_of_lights)
	{
		safe_free(track_data.memory_pool, track_lights.lights);
		track_lights.lights = NULL;
		track_lights.number_of_lights = 0;
		track_lights.flare_texture = NULL;
	}
	track_data.database_id = INVALID_OBJECT_3D_ID;
	track_data.horizon_id = INVALID_OBJECT_3D_ID;
	track_data.mini_horizon_id = INVALID_OBJECT_3D_ID;
	track_data.base_id = INVALID_OBJECT_3D_ID;
	track_data.reflection_id = INVALID_OBJECT_3D_ID;
	track_data.objects_id = INVALID_OBJECT_3D_ID;
	track_data.light_flares_id = INVALID_OBJECT_3D_ID;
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
	TRACK_OBJECT_3D_SCENE *scene = func_4386b0(id);
	TRACK_OBJECT_3D_DATABASE *db = func_438680(id);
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
		VECTOR intersection;
		float distance1;
		float distance2;
		int triangle_line;
		int sector_line;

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
			for (sector_line = 0; sector_line < 4; sector_line++)
			{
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
		SCENE_LIGHT *track_light;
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
			track_light = get_3d_scene_light(track_data.objects_id, light_id, 0);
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
	int blue;
	float density;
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
	switch (func_4144f0())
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
		total_flash_sectors = 0;
		total_flashes = 0;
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
	int x;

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

		track_data.animated_textures[count].db = func_438680(track_data.database_id);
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
	int count;
	TRACK_SECTOR *this_sector;
	TRACK_LIGHT *lights;

	if (!track_data.light_flares_scene)
	{
		track_lights.flare_texture = NULL;
		return;
	}
	track_lights.number_of_lights = track_data.light_flares_scene->number_of_placements;
	track_lights.lights = safe_malloc_aligned_memory(track_data.memory_pool, track_lights.number_of_lights * 32, 0);
	for (count = 0; count < track_data.light_flares_scene->number_of_placements; count++)
	{
		this_sector = get_track_sector_from_position(track_data.light_flares_scene->placements[count].x, track_data.light_flares_scene->placements[count].z);
		if (this_sector)
			this_sector->number_of_lights++;
	}
	lights = track_lights.lights;
	for (count = 0; count < track_data.number_of_sectors; count++)
	{
		this_sector = &track_data.sectors[count];
		if (this_sector->number_of_lights)
		{
			this_sector->lights = lights;
			lights += this_sector->number_of_lights;
			this_sector->number_of_lights = 0;
		}
	}
	for (count = 0; count < track_data.light_flares_scene->number_of_placements; count++)
	{
		TRACK_OBJECT_PLACEMENT *placement = &track_data.light_flares_scene->placements[count];

		this_sector = get_track_sector_from_position(placement->x, placement->z);
		if (this_sector)
		{
			this_sector->lights[this_sector->number_of_lights].x = placement->x;
			this_sector->lights[this_sector->number_of_lights].y = placement->y;
			this_sector->lights[this_sector->number_of_lights].z = placement->z;
			this_sector->lights[this_sector->number_of_lights].data_c = placement->heading;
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
