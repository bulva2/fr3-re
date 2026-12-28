/* \modules5\track\trackscn.c: finds the sectors of the track that are in view and puts what stands in them into the 3D scene,
   with the shadows of the cars. Names are FR2's; the name of the file is TIR's. Original range 0x465930-0x466e11. */

#include <stddef.h>
#include <math.h>
#include <vector.h>
#include <matrix.h>
#include <rgb.h>
#include <fpu.h>
#include <obj3d.h>
#include <trackdb.h>
#include <3denvset.h>
#include <3dview.h>
#include <flares.h>

#define PI 3.14159265f
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define VECTOR_COPY(v, a) ((v).x = (a).x, (v).y = (a).y, (v).z = (a).z, (v).w = (a).w)
#define VECTOR_SET(v, a, b, c, d) ((v).x = (a), (v).y = (b), (v).z = (c), (v).w = (d))
#define VECTOR_ADD(v, a) ((v).x += (a).x, (v).y += (a).y, (v).z += (a).z, (v).w += (a).w)
#define VECTOR_SUBTRACT(v, a, b) ((v).x = (a).x - (b).x, (v).y = (a).y - (b).y, (v).z = (a).z - (b).z, (v).w = (a).w - (b).w)

#define OUTSIDE_XMIN 1
#define OUTSIDE_ZMIN 2
#define OUTSIDE_XMAX 4
#define OUTSIDE_ZMAX 8
#define OUTSIDE_ALL 0xf

#define CAMERA_FLASH_TIME 0.1f
#define SHADOW_HEIGHT 1000.0f

/* app3d.h's */
struct SCENE_LIGHT
{
	int data_0[4];
	VECTOR direction;
	int data_20[4];
	FLOAT_COLOUR colour;
};

typedef struct
{
	float xmin;
	float xmax;
	float ymin;
	float ymax;
	float zmin;
	float zmax;
} OBJECT_3D_BOUNDS;

/* known members only */
typedef struct
{
	char data_0[0x48];
	float radius;
} OBJECT_3D_ENTRY;

/* a shadow that falls on a track object */
typedef struct SCENE_SHADOW
{
	VIEWPOINT vp;
	VIEWPOINT texture_transform;
	char data_80[0x40];
	object_3d_id_number texture_id;
	TEXTURE *texture;
	int data_c8;
	int data_cc;
	RGB_COLOUR colour;
	struct SCENE_SHADOW *next;
} SCENE_SHADOW;

extern void get_3d_transformation_heading_matrix(VIEWPOINT *m, float heading);
extern void set_object_3d_instance_joint_information(TRACK_OBJECT_INSTANCE *instance, float time);
extern OBJECT_3D_ENTRY *get_object_3d_scene_ptr(object_3d_id_number id);
extern VECTOR get_position_3d_view_position(VECTOR position);
extern OBJECT_3D_BOUNDS *get_object_3d_bounding_box(object_3d_id_number id);
extern OBJECT_3D_BOUNDS *get_object_3d_shadow_bounding_box(object_3d_id_number id);
extern int is_3d_sphere_visible(VECTOR position, float radius);
extern SCENE_SHADOW *get_object_3d_shadow(void);
extern int insert_object_into_3d_scene(TRACK_OBJECT_INSTANCE *object);
extern TEXTURE *get_3d_shadow_texture(int shadow_index);

extern float get_car_track_shadow_strength(TRACK_OBJECT_INSTANCE *car);
extern float get_car_track_shadow_height_strength_factor(TRACK_OBJECT_INSTANCE *car);
extern int get_car_track_shadow_dimensions(TRACK_OBJECT_INSTANCE *car, float *return_xmax, float *return_zmax, float *return_x, float *return_z);
extern float vector_xz_plane_distance_function(VECTOR *v, VECTOR *plane);
extern void vector_xyz_cross_product_function(VECTOR *result, VECTOR *v1, VECTOR *v2);
extern void vector_xyz_normalise_function(VECTOR *result, VECTOR *vector);

void construct_track_sector_shadows(TRACK_OBJECT_INSTANCE *sector_object, TRACK_OBJECT_INSTANCE *shadow_caster, float heading, int count);
void initialise_track_sector_occlusion(int player_index);
int get_track_sector_occluded(int player_index, VECTOR sector_position, float sector_radius);

int track_render_static_shadow_textures = 1;
void (*track_insert_tyremark_function)(void *tyremarks) = NULL;
int track_camera_light_flare_type = -1;

int track_number_of_shadow_textures;

// FUNCTION: 0x465930
void set_track_number_of_shadow_textures(int number_of_shadow_textures)
{
	track_number_of_shadow_textures = number_of_shadow_textures;
}

// FUNCTION: 0x465940
void set_track_insert_tyremark_function(void (*function)(void *tyremarks))
{
	track_insert_tyremark_function = function;
}

// FUNCTION: 0x465950
void set_track_camera_light_flare_type(int type)
{
	track_camera_light_flare_type = type;
}

// FUNCTION: 0x465960
void set_render_static_shadow_textures(int flag)
{
	track_render_static_shadow_textures = flag;
}

// FUNCTION: 0x465970
void insert_car_projections_into_track(TRACK_OBJECT_INSTANCE *instance, int shadow_index)
{
	VIEWPOINT mat;
	VECTOR relative;
	VECTOR point[4];
	VECTOR offset;
	float x_radius;
	float z_radius;
	float x_offset;
	float z_offset;
	int index_x;
	int index_z;
	int zmin;
	int zmax;
	int xmax;
	int count;
	int xmin;
	int x;
	int z;
	float heading;
	if (!track_render_static_shadow_textures && shadow_index == -1)
		return;
	if (!get_object_3d_shadow_bounding_box(instance->object))
		return;
	heading = (float)atan2(instance->vp.zv.x, instance->vp.zv.z);
	get_3d_transformation_heading_matrix(&mat, heading);
	VECTOR_COPY(mat.position, instance->vp.position);
	zmax = 0;
	xmax = 0;
	get_car_track_shadow_dimensions(instance, &x_radius, &z_radius, &x_offset, &z_offset);
	VECTOR_SET(offset, -x_offset, 0.0f, -z_offset, 0.0f);
	multiply_4d_matrix_vector(&relative, &mat, &offset);
	xmin = 0;
	zmin = 0;
	relative.y = 0.0f;
	zmin = 0;
	xmin = 0;
	VECTOR_SUBTRACT(mat.position, mat.position, relative);
	VECTOR_SET(point[0], -x_radius, 0.0f, -z_radius, 1.0f);
	VECTOR_SET(point[1], -x_radius, 0.0f, z_radius, 1.0f);
	VECTOR_SET(point[2], x_radius, 0.0f, -z_radius, 1.0f);
	VECTOR_SET(point[3], x_radius, 0.0f, z_radius, 1.0f);
	zmin = zmax = 0;
	xmin = xmax = 0;
	for (count = 0; count < 4; count++)
	{
		multiply_4d_matrix_vector(&point[count], &mat, &point[count]);
		get_track_sector_indices_from_position(point[count].x, point[count].z, &index_x, &index_z);
		if (count == 0)
		{
			xmin = index_x;
			xmax = index_x;
			zmin = index_z;
			zmax = index_z;
		}
		else
		{
			if (index_x < xmin)
				xmin = index_x;
			if (index_x > xmax)
				xmax = index_x;
			if (index_z < zmin)
				zmin = index_z;
			if (index_z > zmax)
				zmax = index_z;
		}
	}
	xmin--;
	xmax++;
	zmin--;
	zmax++;
	for (z = zmin; z <= zmax; z++)
	{
		for (x = xmin; x <= xmax; x++)
		{
			TRACK_SECTOR *this_sector = get_track_sector_from_sector_indices(x, z);
			if (this_sector && this_sector->base_object)
			{
				OBJECT_3D_BOUNDS *bounds;
				float sector_xmax;
				float sector_zmax;
				int outside;
				int index;
				float sector_xmin;
				float sector_zmin;
				bounds = get_object_3d_bounding_box(this_sector->base_object->object);
				sector_xmin = bounds->xmin + this_sector->base_object->vp.position.x;
				sector_xmax = bounds->xmax + this_sector->base_object->vp.position.x;
				sector_zmin = bounds->zmin + this_sector->base_object->vp.position.z;
				sector_zmax = bounds->zmax + this_sector->base_object->vp.position.z;
				outside = OUTSIDE_ALL;
				for (index = 0; index < 4; index++)
				{
					int outcode = 0;
					if (point[index].x < sector_xmin)
						outcode |= OUTSIDE_XMIN;
					if (point[index].x > sector_xmax)
						outcode |= OUTSIDE_XMAX;
					if (point[index].z < sector_zmin)
						outcode |= OUTSIDE_ZMIN;
					if (point[index].z > sector_zmax)
						outcode |= OUTSIDE_ZMAX;
					outside &= outcode;
				}
				if (!outside)
					construct_track_sector_shadows(this_sector->base_object, instance, heading, shadow_index);
			}
		}
	}
}

// FUNCTION: 0x465cb0
void scan_track_reflection_sectors_into_3d_scene(int visible_scan_sector_distance, VECTOR *scan_origin)
{
	int x;
	TRACK_SECTOR *this_sector;
	int x_index;
	int z_index;
	float max_distance;
	int scan_distance;
	int z;
	max_distance = visible_scan_sector_distance + 0.5f;
	max_distance *= max_distance;
	float_to_int(max_distance, &scan_distance);
	get_track_sector_indices_from_position(scan_origin->x, scan_origin->z, &x_index, &z_index);
	for (z = -visible_scan_sector_distance; z <= visible_scan_sector_distance; z++)
	{
		for (x = -visible_scan_sector_distance; x <= visible_scan_sector_distance; x++)
		{
			if (x * x + z * z <= scan_distance)
			{
				this_sector = get_track_sector_from_sector_indices(x_index + x, z_index + z);
				if (this_sector && this_sector->reflection_object)
					insert_object_into_3d_scene(this_sector->reflection_object);
			}
		}
	}
}

// FUNCTION: 0x465d50
int scan_track_sectors_into_3d_scene(int player_index, int visible_scan_sector_distance, VECTOR *scan_origin, VISIBLE_SECTOR *visible_sectors, int maximum_number_of_visible_sectors)
{
	int xmax_index;
	int xmax;
	int zmax_index;
	int row;
	VECTOR x_step;
	int xmin;
	int x_index;
	int z;
	int z_index;
	VECTOR z_step;
	int xmin_index;
	int zmin;
	int zmin_index;
	float max_distance;
	int x;
	int visible_offset;
	int zmax;
	VECTOR row_centre;
	int scan_distance;

	max_distance = visible_scan_sector_distance + 0.5f;
	max_distance *= max_distance;
	float_to_int(max_distance, &scan_distance);
	initialise_track_sector_occlusion(player_index);
	get_track_sector_indices_from_position(scan_origin->x, scan_origin->z, &x_index, &z_index);
	visible_offset = 0;
	x_step.x = track_data.sector_size;
	row_centre.y = 0.0f;
	z_step.z = track_data.sector_size;
	row_centre.w = 0.0f;
	x_step.y = 0.0f;
	x_step.z = 0.0f;
	x_step.w = 0.0f;
	row_centre.x = track_data.sector_position_x + x_step.x * 0.5f;
	z_step.x = 0.0f;
	z_step.y = 0.0f;
	z_step.w = 0.0f;
	row_centre.z = track_data.sector_position_z + x_step.x * 0.5f;
	xmin_index = -visible_scan_sector_distance + x_index;
	zmin_index = -visible_scan_sector_distance + z_index;
	xmax_index = visible_scan_sector_distance + x_index;
	zmax_index = visible_scan_sector_distance + z_index;
	xmin = CLAMP(xmin_index, 0, track_data.sector_grid_width - 1);
	xmax = CLAMP(xmax_index, 0, track_data.sector_grid_width - 1);
	zmin = CLAMP(zmin_index, 0, track_data.sector_grid_height - 1);
	zmax = CLAMP(zmax_index, 0, track_data.sector_grid_height - 1);
	xmin -= x_index;
	xmax -= x_index;
	zmin -= z_index;
	zmax -= z_index;
	row = z_index + zmin;
	row_centre.x += z_step.x * row;
	row_centre.y += z_step.y * row;
	row_centre.z += z_step.z * row;
	row_centre.w += z_step.w * row;
	for (z = zmin; z <= zmax; z++)
	{
		TRACK_SECTOR **sector_row = track_data.sector_grid[z_index + z];
		VECTOR sector_centre;
		sector_centre.x = row_centre.x + x_step.x * (x_index + xmin);
		sector_centre.y = row_centre.y + x_step.y * (x_index + xmin);
		sector_centre.z = row_centre.z + x_step.z * (x_index + xmin);
		sector_centre.w = row_centre.w + x_step.w * (x_index + xmin);
		for (x = xmin; x <= xmax; x++)
		{
			TRACK_SECTOR *this_sector = sector_row[x_index + x];
			int range = x * x + z * z;
			if (range <= scan_distance && this_sector)
			{
				if (visible_offset >= maximum_number_of_visible_sectors)
				{
					x = xmax + 1;
					z = zmax + 1;
				}
				else
				{
					TRACK_OBJECT_INSTANCE *base_object;
					void *tyremarks;
					VECTOR relative_position;
					TRACK_CAMERA_FLASH_LIST *flashes;
					base_object = this_sector->base_object;
					relative_position = get_position_3d_view_position(sector_centre);
					if (base_object || this_sector->number_of_objects || this_sector->number_of_lights)
					{
						if (is_3d_sphere_visible(relative_position, this_sector->radius))
						{
							if (!get_track_sector_occluded(player_index, sector_centre, this_sector->occlusion_radius))
							{
								visible_sectors[visible_offset].sector = this_sector;
								visible_sectors[visible_offset].distance = vector_xyz_sqr_magnitude(&relative_position);
								visible_offset++;
								if (base_object)
								{
									if (!get_track_sector_occluded(player_index, base_object->vp.position, get_object_3d_scene_ptr(base_object->object)->radius))
									{
										if (insert_object_into_3d_scene(base_object))
										{
											if (this_sector->tyremarks && track_insert_tyremark_function && range <= 4)
												track_insert_tyremark_function(this_sector->tyremarks);
										}
										base_object->light = NULL;
										base_object->has_shadow = 0;
									}
								}
								if (this_sector->camera_flashes && track_camera_light_flare_type != -1)
								{
									int light_flare_index = this_sector->camera_flashes->number_of_flashes;
									TRACK_CAMERA_FLASH *this_flash = this_sector->camera_flashes->flashes;
									for (; light_flare_index > 0; light_flare_index--, this_flash++)
									{
										if (this_flash->delta_time <= CAMERA_FLASH_TIME)
										{
											VECTOR position;
											RGB_COLOUR col;
											int intensity;
											VECTOR_SET(position, this_flash->x, this_flash->y, this_flash->z, 0.0f);
											intensity = (CAMERA_FLASH_TIME - this_flash->delta_time) * 10.0f * 255.0f;
											col.r = intensity;
											col.g = intensity;
											col.b = intensity;
											col.a = intensity;
											add_light_flare(track_camera_light_flare_type, &position, NULL, col, 2.0f, 0);
										}
									}
								}
							}
						}
						else
						{
							if (range <= 1 && this_sector->tyremarks && track_insert_tyremark_function)
								track_insert_tyremark_function(this_sector->tyremarks);
						}
					}
				}
			}
			VECTOR_ADD(sector_centre, x_step);
		}
		VECTOR_ADD(row_centre, z_step);
	}
	return visible_offset;
}

// FUNCTION: 0x466260
void scan_track_objects_into_3d_scene(int player_index, VISIBLE_SECTOR *visible_sectors, int number_of_visible_sectors, int no_details)
{
	OBJECT_3D_ENTRY *entry;
	TRACK_ANIMATING_OBJECT *animating_objects;
	int count;
	TRACK_MOVEABLE_OBJECT *moveable_object_list;
	int number_of_huge_objects;
	TRACK_OBJECT_INSTANCE **huge_objects;
	int number_of_animating_objects;
	float track_detail_sqr_maximum_view_distance;
	int count_2;
	TRACK_SECTOR *this_sector;
	int object_count;
	int number_of_objects;
	int number_of_shared_objects;
	track_detail_sqr_maximum_view_distance = get_track_detail_objects_maximum_view_distance() + track_data.sector_size;
	if (active_3d_environment)
		track_detail_sqr_maximum_view_distance /= (float)fabs(active_3d_environment->approximation_factor);
	track_detail_sqr_maximum_view_distance *= track_detail_sqr_maximum_view_distance;
	if (number_of_visible_sectors)
	{
		for (count = 0; count < number_of_visible_sectors; count++)
		{
			this_sector = visible_sectors[count].sector;
			number_of_objects = this_sector->number_of_objects;
			if (number_of_objects)
			{
				for (object_count = 0; object_count < number_of_objects; object_count++)
				{
					int draw = 0;
					if (this_sector->objects[object_count].essential)
						draw = 1;
					else if (!no_details)
						draw = 1;
					if (draw)
					{
						entry = get_object_3d_scene_ptr(this_sector->objects[object_count].instance->object);
						{
							int visible = 0;
							if (!this_sector->occlude_objects)
								visible = 1;
							else if (!get_track_sector_occluded(player_index, this_sector->objects[object_count].instance->vp.position, entry->radius))
								visible = 1;
							if (visible)
							{
								if (insert_object_into_3d_scene(this_sector->objects[object_count].instance))
								{
									if (this_sector->objects[object_count].instance->joints_changed)
									{
										set_object_3d_instance_joint_information(this_sector->objects[object_count].instance, this_sector->objects[object_count].time);
										this_sector->objects[object_count].instance->joints_changed = 0;
									}
								}
							}
						}
					}
				}
			}
			if (visible_sectors[count].distance < track_detail_sqr_maximum_view_distance)
			{
				number_of_objects = this_sector->number_of_shared_objects;
				{
					for (count_2 = 0; count_2 < number_of_objects; count_2++)
					{
						if (!no_details)
							insert_object_into_3d_scene(this_sector->shared_objects[count_2].instance);
					}
				}
			}
			for (moveable_object_list = this_sector->moveable_objects; moveable_object_list; moveable_object_list = moveable_object_list->next)
			{
				if (moveable_object_list->instance->visible)
					insert_object_into_3d_scene(moveable_object_list->instance);
			}
		}
	}
	number_of_huge_objects = track_data.number_of_huge_objects;
	if (number_of_huge_objects)
	{
		huge_objects = track_data.huge_objects;
		for (count = 0; count < number_of_huge_objects; count++)
			insert_object_into_3d_scene(huge_objects[count]);
	}
	if (!no_details)
	{
		number_of_animating_objects = track_data.number_of_animating_objects;
		if (number_of_animating_objects)
		{
			animating_objects = track_data.animating_objects;
			for (count = 0; count < number_of_animating_objects; count++)
			{
				if (animating_objects[count].instance->visible)
				{
					if (insert_object_into_3d_scene(animating_objects[count].instance))
					{
						if (animating_objects[count].instance->joints_changed)
						{
							set_object_3d_instance_joint_information(animating_objects[count].instance, animating_objects[count].animation_time);
							animating_objects[count].instance->joints_changed = 0;
						}
					}
				}
			}
		}
	}
}

// FUNCTION: 0x466460
void construct_track_sector_shadows(TRACK_OBJECT_INSTANCE *sector_object, TRACK_OBJECT_INSTANCE *shadow_caster, float heading, int count)
{
	SCENE_SHADOW *shadow;
	OBJECT_3D_BOUNDS *shadow_bounds;
	VECTOR relative;
	float strength;
	float h;
	float xmax;
	VECTOR offset;
	float x;
	TEXTURE *texture;
	float y;
	int texture_id;
	SCENE_SHADOW *next;
	float zmax;
	VIEWPOINT mat;
	float z;
	float w;
	shadow = get_object_3d_shadow();
	shadow->texture = NULL;
	if (count != -1)
		shadow->texture = get_3d_shadow_texture(count);
	get_4d_transformation_matrix(&shadow->vp, heading, -PI / 2, 0.0f, shadow_caster->vp.position.x, shadow_caster->vp.position.y + SHADOW_HEIGHT, shadow_caster->vp.position.z);
	shadow_bounds = get_object_3d_shadow_bounding_box(shadow_caster->object);
	x = 0.0f;
	z = 0.0f;
	if (shadow->texture)
	{
		get_car_track_shadow_dimensions(shadow_caster, &xmax, &zmax, &x, &z);
		w = SHADOW_HEIGHT / xmax;
		h = SHADOW_HEIGHT / zmax;
	}
	else
	{
		xmax = MAX((float)fabs(shadow_bounds->xmin), (float)fabs(shadow_bounds->xmax));
		zmax = MAX((float)fabs(shadow_bounds->zmin), (float)fabs(shadow_bounds->zmax));
		w = SHADOW_HEIGHT;
		w /= xmax;
		h = SHADOW_HEIGHT;
		h /= zmax;
	}
	VECTOR_SET(shadow->texture_transform.xv, w, 0.0f, 0.0f, 0.0f);
	VECTOR_SET(shadow->texture_transform.yv, 0.0f, h, 0.0f, 0.0f);
	VECTOR_SET(shadow->texture_transform.zv, 0.0f, 0.0f, 1.0f, 0.0f);
	VECTOR_SET(shadow->texture_transform.position, 0.0f, 0.0f, 0.0f, 1.0f);
	get_4d_transformation_matrix(&mat, heading, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
	VECTOR_SET(offset, -x, 0.0f, -z, 0.0f);
	multiply_4d_matrix_vector(&relative, &mat, &offset);
	relative.y = 0.0f;
	VECTOR_SUBTRACT(shadow->vp.position, shadow->vp.position, relative);
	shadow->texture_id = get_track_shadow_texture_id();
	shadow->data_c8 = 0;
	strength = get_car_track_shadow_strength(shadow_caster);
	if (shadow->texture)
	{
		*(unsigned int *)&shadow->colour = 0xff000000;
	}
	else
	{
		shadow->texture = get_object_3d_texture_ptr_from_id(get_track_shadow_texture_id());
		strength *= get_car_track_shadow_height_strength_factor(shadow_caster);
		shadow->colour.r = 0;
		shadow->colour.g = 0;
		shadow->colour.b = 0;
		shadow->colour.a = strength * 255.0f;
	}
	shadow->next = (SCENE_SHADOW *)sector_object->light;
	sector_object->light = (struct SCENE_LIGHT *)shadow;
	sector_object->has_shadow = 1;
}

// FUNCTION: 0x466720
float get_car_track_shadow_strength(TRACK_OBJECT_INSTANCE *car)
{
	float strength;

	if (car->lit)
		strength = car->light->colour.a * 1.0f;
	else
	{
		RGB_COLOUR shadow_colour = get_track_light_diffuse_colour();

		strength = shadow_colour.a / 255.0f * 1.0f;
	}
	return strength;
}

// FUNCTION: 0x466770
float get_car_track_shadow_height_strength_factor(TRACK_OBJECT_INSTANCE *car)
{
	float strength = (3.0f - car->height_above_ground) * 0.5f;

	strength = CLAMP(strength, 0.0f, 1.0f);
	if (car->translucent)
	{
		int int_level = car->translucency;

		strength *= int_level / 255.0f;
	}
	return strength;
}

// FUNCTION: 0x466810
int get_car_track_shadow_dimensions(TRACK_OBJECT_INSTANCE *car, float *return_xmax, float *return_zmax, float *return_x, float *return_z)
{
	VECTOR direction;
	float width;
	VIEWPOINT mat;
	VECTOR point[8];
	float zmax;
	float zmin;
	OBJECT_3D_BOUNDS *shadow_bounds;
	float xmax;
	int count;
	float depth;
	float xmin;
	if (!get_object_3d_shadow_bounding_box(car->object))
		return 0;
	if (car->lit)
		direction = car->light->direction;
	else
		direction = get_track_light_direction();
	direction.w = 0.0f;
	multiply_4d_transpose_matrix_vector(&direction, &car->vp, &direction);
	shadow_bounds = get_object_3d_shadow_bounding_box(car->object);
	xmax = 0.0f;
	xmin = 0.0f;
	zmax = 0.0f;
	zmin = 0.0f;
	set_4d_identity_matrix(&mat);
	VECTOR_SET(mat.yv, direction.x, 0.0f, direction.z, 0.0f);
	for (count = 0; count < 8; count++)
	{
		VECTOR_SET(point[count], 0.0f, 0.0f, 0.0f, 1.0f);
		point[count].x = count & 1 ? shadow_bounds->xmax : shadow_bounds->xmin;
		point[count].y = count & 2 ? shadow_bounds->ymax : shadow_bounds->ymin;
		point[count].z = count & 4 ? shadow_bounds->zmax : shadow_bounds->zmin;
		multiply_4d_matrix_vector(&point[count], &mat, &point[count]);
		if (!count)
		{
			xmin = point[count].x;
			xmax = point[count].x;
			zmin = point[count].z;
			zmax = point[count].z;
		}
		else
		{
			xmax = MAX(xmax, point[count].x);
			xmin = MIN(xmin, point[count].x);
			zmax = MAX(zmax, point[count].z);
			zmin = MIN(zmin, point[count].z);
		}
	}
	width = (xmax - xmin) * 0.5f;
	depth = (zmax - zmin) * 0.5f;
	*return_xmax = width * (129.0f / 128.0f);
	*return_zmax = depth * (129.0f / 128.0f);
	*return_x = (xmax + xmin) * 0.5f - (shadow_bounds->xmax + shadow_bounds->xmin) * 0.5f;
	*return_z = (zmax + zmin) * 0.5f - (shadow_bounds->zmax + shadow_bounds->zmin) * 0.5f;
	return 1;
}

// FUNCTION: 0x466ac0
void initialise_track_sector_occlusion(int player_index)
{
	int number_of_occluders;
	TRACK_OCCLUDER *occluder;
	int count;
	TRACK_VISIBLE_OCCLUDER *visible_occluder;
	int number_of_visible_occluders;
	VECTOR normal;

	number_of_occluders = get_track_number_of_occluders();
	number_of_visible_occluders = 0;
	occluder = track_occlusion_info.occluders;
	visible_occluder = track_occlusion_info.visible_occluders[player_index];
	for (count = 0; count < number_of_occluders; count++)
	{
		VECTOR centre;
		VECTOR relative;
		VECTOR relative2;
		VECTOR view_normal1;
		VECTOR relative1;
		VECTOR view_normal2;
		VECTOR up;

		centre.x = occluder[count].point1.x + occluder[count].point2.x;
		centre.y = occluder[count].point1.y + occluder[count].point2.y;
		centre.z = occluder[count].point1.z + occluder[count].point2.z;
		centre.x *= 0.5f;
		centre.y *= 0.5f;
		centre.z *= 0.5f;
		centre.w = occluder[count].point1.w + occluder[count].point2.w;
		relative.x = centre.x - visual_3d_vp->position.x;
		relative.y = centre.y - visual_3d_vp->position.y;
		relative.z = centre.z - visual_3d_vp->position.z;
		relative.w = 0.0f;
		multiply_4d_transpose_matrix_vector(&relative, visual_3d_vp, &relative);
		VECTOR_COPY(normal, occluder[count].normal);
		normal.w = occluder[count].normal_dot_point1;
		visible_occluder[count].view_distance = vector_xyz_dot_product_function(&visual_3d_vp->position, &normal) - occluder[count].normal_dot_point1;
		VECTOR_SUBTRACT(relative1, occluder[count].point1, visual_3d_vp->position);
		VECTOR_SUBTRACT(relative2, occluder[count].point2, visual_3d_vp->position);
		relative1.y = 0.0f;
		relative2.y = 0.0f;
		VECTOR_SET(up, 0.0f, 1.0f, 0.0f, 1.0f);
		up.w = 0.0f;
		vector_xyz_cross_product_function(&view_normal1, &relative1, &up);
		vector_xyz_cross_product_function(&view_normal2, &relative2, &up);
		vector_xyz_normalise_function(&view_normal1, &view_normal1);
		vector_xyz_normalise_function(&view_normal2, &view_normal2);
		view_normal1.w = vector_xyz_dot_product_function(&visual_3d_vp->position, &view_normal1);
		view_normal2.w = vector_xyz_dot_product_function(&visual_3d_vp->position, &view_normal2);
		VECTOR_COPY(visible_occluder[count].view_normal1, view_normal1);
		VECTOR_COPY(visible_occluder[count].view_normal2, view_normal2);
		VECTOR_COPY(visible_occluder[count].normal, normal);
		number_of_visible_occluders += 1;
	}
	track_occlusion_info.number_of_visible_occluders[player_index] = number_of_visible_occluders;
}

// FUNCTION: 0x466d20
int get_track_sector_occluded(int player_index, VECTOR sector_position, float sector_radius)
{
	int count;
	int number_of_occluders = track_occlusion_info.number_of_visible_occluders[player_index];
	TRACK_VISIBLE_OCCLUDER *occluders = track_occlusion_info.visible_occluders[player_index];

	for (count = 0; count < number_of_occluders; count++)
	{
		float sector_distance = vector_xz_plane_distance_function(&sector_position, &occluders[count].normal);

		if ((float)fabs(sector_distance) >= sector_radius && occluders[count].view_distance * sector_distance < 0.0f)
		{
			float distance1 = vector_xz_plane_distance_function(&sector_position, &occluders[count].view_normal1);
			float distance2 = vector_xz_plane_distance_function(&sector_position, &occluders[count].view_normal2);

			if ((float)fabs(distance1) >= sector_radius && (float)fabs(distance2) >= sector_radius)
			{
				if (occluders[count].view_distance < 0.0f)
				{
					if (distance1 <= 0.0f && distance2 >= 0.0f)
						return 1;
				}
				else
				{
					if (distance1 >= 0.0f && distance2 <= 0.0f)
						return 1;
				}
			}
		}
	}
	return 0;
}
