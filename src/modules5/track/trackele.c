/* \modules5\track\trackele.c: the height of the ground under a position, with a cache of the last triangle found. Names are
   FR2's (its cache has fewer members). Original range 0x466e20-0x467f0d. */

#include <stddef.h>
#include <string.h>
#include <math.h>
#include <debug.h>
#include <safemem.h>
#include <vector.h>
#include <rgb.h>
#include <obj3d.h>
#include <trackdb.h>

#define MAXIMUM_CACHE_ID 0x4000
#define NO_TEXTURE 0xffff
#define TEXTURE_3D_ID_TYPE 0x4000

#define GEOMETRY_HAS_COLOURS 0x1
#define GEOMETRY_HAS_SPECULAR 0x8
#define GEOMETRY_HAS_ALPHA 0x10

#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

/* known members only */
typedef struct
{
	unsigned short flags;
	unsigned short texture;
	unsigned short number_of_points;
	unsigned short number_of_strips;
} OBJECT_3D_SURFACE;

typedef struct
{
	char unknown_0[0x2a];
	unsigned char flags;
} OBJECT_3D_GEOMETRY;

typedef struct
{
	int geometry;
} OBJECT_3D_SCENE;

typedef struct
{
	signed char red;
	signed char green;
	signed char blue;
	signed char alpha;
} POINT_COLOUR;

/* trackqd.c's */
typedef struct
{
	OBJECT_3D_SURFACE *surface;
	float *points;
	POINT_COLOUR *colours;
	unsigned short *indices;
} QUADTREE_SURFACE;

typedef struct
{
	int number_of_nodes;
	int number_of_surfaces;
	int number_of_triangles;
	int point_size;
	QUADTREE_SURFACE *surfaces;
} QUADTREE;

typedef struct
{
	int id;
	OBJECT_3D_INSTANCE *object;
	OBJECT_3D_SURFACE *surface;
	POINT_COLOUR *colours;
	unsigned short *indices;
	float *points;
	int index;
	float x;
	float z;
	float height;
	VECTOR normal;
} GROUND_ELEVATION_CACHE;

extern OBJECT_3D_SURFACE *current_object_3d_surface;
extern float *current_object_3d_surface_points;
extern unsigned short *current_object_3d_strip_data;

extern OBJECT_3D_SCENE *get_object_3d_scene_ptr(object_3d_id_number id);
extern OBJECT_3D_GEOMETRY *get_object_3d_geometry_ptr(object_3d_id_number id);
extern int infinite_line_line_2d_intercept(VECTOR start1, VECTOR end1, VECTOR start2, VECTOR end2, VECTOR *intersection, float *distance1, float *distance2);
extern void vector_xyz_cross_product_function(VECTOR *result, VECTOR *a, VECTOR *b);
extern void vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *vector);
extern int get_track_sector_quadtree_triangle(TRACK_SECTOR *sector, VECTOR position, int *surface, unsigned short **indices, int *index);

int point_inside_xz_triangle_strip_top(VECTOR position, float *points, int point_size, unsigned short *indices, int index);
void reset_3d_ground_elevation_cache(GROUND_ELEVATION_CACHE *cache);

static int ground_elevation_cache_count = 0;
static int ground_elevation_cache_id = 0;

static VECTOR test_position;
static GROUND_ELEVATION_CACHE fallback_ground_elevation_cache;

// FUNCTION: 0x466e20
void reset_3d_ground_elevation_system(void)
{
	ground_elevation_cache_id++;
	while (ground_elevation_cache_id > MAXIMUM_CACHE_ID)
		ground_elevation_cache_id -= MAXIMUM_CACHE_ID;
	reset_3d_ground_elevation_cache(NULL);
}

// FUNCTION: 0x466e60
GROUND_ELEVATION_CACHE *create_3d_ground_elevation_cache(MEMORY_POOL pool)
{
	GROUND_ELEVATION_CACHE *cache;

	ground_elevation_cache_count++;
	cache = safe_malloc_aligned_memory(pool, sizeof(GROUND_ELEVATION_CACHE), 0);
	memset(cache, 0, sizeof(GROUND_ELEVATION_CACHE));
	cache->normal.x = 0.0f;
	cache->normal.y = 1.0f;
	cache->normal.z = 0.0f;
	cache->normal.w = 0.0f;
	cache->id = ground_elevation_cache_id;
	return cache;
}

// FUNCTION: 0x466ec0
void reset_3d_ground_elevation_cache(GROUND_ELEVATION_CACHE *cache)
{
	if (!cache)
	{
		fallback_ground_elevation_cache.id = ground_elevation_cache_id;
		fallback_ground_elevation_cache.object = NULL;
	}
	else
	{
		cache->id = ground_elevation_cache_id;
		cache->object = NULL;
	}
}

// FUNCTION: 0x466ef0
void report_3d_ground_elevation_cache(GROUND_ELEVATION_CACHE *cache)
{
	if (!cache)
		cache = &fallback_ground_elevation_cache;
}

// FUNCTION: 0x466f00
void destroy_3d_ground_elevation_cache(MEMORY_POOL pool, GROUND_ELEVATION_CACHE *cache)
{
	ground_elevation_cache_count--;
	safe_free(pool, cache);
}

// FUNCTION: 0x466f10
object_3d_id_number get_3d_ground_last_elevation_system_texture(GROUND_ELEVATION_CACHE *cache)
{
	object_3d_id_number texture_id = INVALID_OBJECT_3D_ID;

	if (!cache)
		cache = &fallback_ground_elevation_cache;
	if (cache->object && cache->surface)
	{
		if (cache->surface->texture != NO_TEXTURE)
		{
			texture_id = cache->object->scene_id;
			texture_id = (texture_id & 0xffff) | (((int)cache->surface->texture & 0xffff) << 16);
			texture_id &= ~0xf000;
			texture_id |= TEXTURE_3D_ID_TYPE;
		}
	}
	return texture_id;
}

/* source uncertain (docs/uncertain-matches.md): which scope each local is in was found by a search over stack slots */
// FUNCTION: 0x466f60
RGB_COLOUR get_3d_ground_last_elevation_vertex_colour(GROUND_ELEVATION_CACHE *cache)
{
	float *point3;
	VECTOR vec3;
	float r3;
	VECTOR position;
	VECTOR vec2;
	float green;
	float dist1;
	float green_limited;
	VECTOR vec1;
	unsigned char value;
	float *point1;
	float *point2;
	float b2;
	float red_limited;
	RGB_COLOUR vertex_colour;
	float distance2;
	int index;
	float distance1;
	float total_distance2;
	float r1;
	float b1;
	float total_distance3;
	float *points;
	float blue;
	float red;
	unsigned short *triangle;
	POINT_COLOUR *colour1;
	unsigned short *indices;
	POINT_COLOUR *colour3;
	VECTOR intersection;
	float dist2;
	float total_distance1;
	POINT_COLOUR *colour2;
	POINT_COLOUR *colours;
	OBJECT_3D_GEOMETRY *geometry;
	float blue_limited;

	if (!cache)
		cache = &fallback_ground_elevation_cache;
	vertex_colour.r = 255;
	vertex_colour.g = 255;
	vertex_colour.b = 255;
	vertex_colour.a = 255;
	if (cache->object && cache->surface)
	{
		geometry = get_object_3d_geometry_ptr(get_object_3d_scene_ptr(cache->object->scene_id)->geometry);
		if (geometry->flags & GEOMETRY_HAS_COLOURS)
		{
			current_object_3d_surface = cache->surface;
			points = cache->points;
			colours = cache->colours;
			index = cache->index;
			indices = cache->indices;
			position.x = cache->x;
			position.y = 0;
			position.z = cache->z;
			position.w = 0;
			position.x -= cache->object->vp.position.x;
			position.y -= cache->object->vp.position.y;
			position.z -= cache->object->vp.position.z;
			position.w -= cache->object->vp.position.w;
			position.y = 0;
			triangle = &indices[index];
			point1 = &points[triangle[0] * 3];
			vec1.x = point1[0];
			vec1.y = 0;
			vec1.z = point1[2];
			vec1.w = 0;
			point2 = &points[triangle[1] * 3];
			vec2.x = point2[0];
			vec2.y = 0;
			vec2.z = point2[2];
			vec2.w = 0;
			point3 = &points[triangle[2] * 3];
			vec3.x = point3[0];
			vec3.y = 0;
			vec3.z = point3[2];
			vec3.w = 0;
			colour1 = &colours[triangle[0]];
			colour2 = &colours[triangle[1]];
			colour3 = &colours[triangle[2]];
			red = 0;
			green = 0;
			blue = 0;
			infinite_line_line_2d_intercept(vec1, vec2, position, vec3, &intersection, &distance1, &distance2);
			{
				float g1;
				float interp1;

				total_distance1 = vector_xyz_range(&intersection, &vec3);
				dist1 = vector_xyz_range(&position, &vec3);
				if (dist1 > 0.0f && total_distance1 > 0.0f)
				{
					r1 = (float)colour3->red;
					g1 = (float)colour3->green;
					b1 = (float)colour3->blue;
					interp1 = 1.0f - dist1 / total_distance1;
					if (r1 < 0.0f)
						r1 += 255.0f;
					if (g1 < 0.0f)
						g1 += 255.0f;
					if (b1 < 0.0f)
						b1 += 255.0f;
					red += interp1 * r1;
					green += interp1 * g1;
					blue += interp1 * b1;
				}
			}
			infinite_line_line_2d_intercept(vec1, vec3, position, vec2, &intersection, &distance1, &distance2);
			{
				float r2;

				total_distance2 = vector_xyz_range(&intersection, &vec2);
				dist2 = vector_xyz_range(&position, &vec2);
				if (dist2 > 0.0f && total_distance2 > 0.0f)
				{
					float interp2;
					float g2;

					r2 = (float)colour2->red;
					g2 = (float)colour2->green;
					b2 = (float)colour2->blue;
					interp2 = 1.0f - dist2 / total_distance2;
					if (r2 < 0.0f)
						r2 += 255.0f;
					if (g2 < 0.0f)
						g2 += 255.0f;
					if (b2 < 0.0f)
						b2 += 255.0f;
					red += interp2 * r2;
					green += interp2 * g2;
					blue += interp2 * b2;
				}
			}
			infinite_line_line_2d_intercept(vec2, vec3, position, vec1, &intersection, &distance1, &distance2);
			{
				float dist3;
				float g3;
				float b3;

				total_distance3 = vector_xyz_range(&intersection, &vec1);
				dist3 = vector_xyz_range(&position, &vec1);
				if (dist3 > 0.0f && total_distance3 > 0.0f)
				{
					float interp3;

					r3 = (float)colour1->red;
					g3 = (float)colour1->green;
					b3 = (float)colour1->blue;
					interp3 = 1.0f - dist3 / total_distance3;
					if (r3 < 0.0f)
						r3 += 255.0f;
					if (g3 < 0.0f)
						g3 += 255.0f;
					if (b3 < 0.0f)
						b3 += 255.0f;
					red += interp3 * r3;
					green += interp3 * g3;
					blue += interp3 * b3;
				}
			}
			red_limited = CLAMP(red, 0.0f, 255.0f);
			green_limited = CLAMP(green, 0.0f, 255.0f);
			blue_limited = CLAMP(blue, 0.0f, 255.0f);
			value = (int)red_limited;
			vertex_colour.r = value;
			value = (int)green_limited;
			vertex_colour.g = value;
			value = (int)blue_limited;
			vertex_colour.b = value;
			vertex_colour.a = 255;
		}
	}
	return vertex_colour;
}

// FUNCTION: 0x4676b0
void validate_3d_ground_elevation_cache_system(void)
{
	if (ground_elevation_cache_count > 0)
	{
#line 743 "\modules5\track\trackele.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("TRACKELE: %d Elevation Caches Undestroyed", ground_elevation_cache_count);
	}
}

// FUNCTION: 0x4676f0
int get_3d_ground_elevation(VECTOR position, int unused, float *height, VECTOR *normal, GROUND_ELEVATION_CACHE *ground_cache)
{
	int x_index;
	float x_offset;
	float *points;
	float x;
	float z;
	VECTOR vec1;
	int surface;
	int point_size;
	float z2;
	float x1;
	float y1;
	int z_step;
	float z1;
	int x_step;
	TRACK_SECTOR *sectors[4];
	int z_index;
	float y2;
	float x3;
	float dy;
	float z_offset;
	unsigned short *triangle;
	POINT_COLOUR *colours;
	float x2;
	int number_of_sectors;
	float vx;
	float vy;
	float z3;
	float vz;
	VECTOR n;
	VECTOR vec2;
	float *point;
	int index;
	unsigned short *indices;
	float y3;
	int loop;
	GROUND_ELEVATION_CACHE *cache = ground_cache;

	if (!cache)
		cache = &fallback_ground_elevation_cache;
	x = position.x;
	z = position.z;
	number_of_track_elevation_checks++;
	get_track_sector_indices_from_position(x, z, &x_index, &z_index);
	number_of_sectors = 0;
	x_step = 1;
	z_step = 1;
	get_track_sector_offset_from_position(x, z, &x_offset, &z_offset);
	if (x_offset < 0.0f)
		x_step = -1;
	if (z_offset < 0.0f)
		z_step = -1;
	if (fabs(x_offset) > fabs(z_offset))
	{
		sectors[number_of_sectors++] = get_track_sector_from_sector_indices(x_index, z_index);
		sectors[number_of_sectors++] = get_track_sector_from_sector_indices(x_index + x_step, z_index);
		sectors[number_of_sectors++] = get_track_sector_from_sector_indices(x_index + x_step, z_index + z_step);
		sectors[number_of_sectors++] = get_track_sector_from_sector_indices(x_index, z_index + z_step);
	}
	else
	{
		sectors[number_of_sectors++] = get_track_sector_from_sector_indices(x_index, z_index);
		sectors[number_of_sectors++] = get_track_sector_from_sector_indices(x_index, z_index + z_step);
		sectors[number_of_sectors++] = get_track_sector_from_sector_indices(x_index + x_step, z_index + z_step);
		sectors[number_of_sectors++] = get_track_sector_from_sector_indices(x_index + x_step, z_index);
	}
	for (loop = 0; loop < number_of_sectors; loop++)
	{
		TRACK_SECTOR *sector = sectors[loop];

		if (sector && sector->base_object)
		{

			test_position.x = position.x - sector->base_object->vp.position.x;
			test_position.y = position.y - sector->base_object->vp.position.y;
			test_position.z = position.z - sector->base_object->vp.position.z;
			test_position.w = position.w - sector->base_object->vp.position.w;
			if (cache->object && sector->base_object == cache->object)
			{
				if (cache->id != ground_elevation_cache_id)
				{
#line 1687 "\modules5\track\trackele.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("TRACKELE: elevation cache from a different track?");
				}
				get_object_3d_geometry_ptr(get_object_3d_scene_ptr(cache->object->scene_id)->geometry);
				{
				float *triangle_points = cache->points;
				int triangle_index = cache->index;

				current_object_3d_surface = cache->surface;
				current_object_3d_strip_data = cache->indices;
				current_object_3d_surface_points = triangle_points;
				if (point_inside_xz_triangle_strip_top(test_position, triangle_points, 3, current_object_3d_strip_data, triangle_index))
				{
					float *point = &triangle_points[current_object_3d_strip_data[triangle_index] * 3];

					vx = point[0];
					vy = point[1];
					vz = point[2];
					*normal = cache->normal;
					dy = (-((vx - test_position.x) * cache->normal.x) - (vz - test_position.z) * cache->normal.z) / cache->normal.y;
					number_of_track_elevation_cache_hits++;
					cache->height = *height = vy - dy;
					cache->x = x;
					cache->z = z;
					return 1;
				}
				}
			}
			number_of_track_elevation_cache_misses = 1 + number_of_track_elevation_cache_misses;
			normal->x = 0.0f;
			normal->y = 1.0f;
			normal->z = 0.0f;
			normal->w = 0.0f;
			if (get_track_sector_quadtree_triangle(sector, test_position, &surface, &indices, &index))
			{
				QUADTREE *quadtree = sector->quadtree;

				points = quadtree->surfaces[surface].points;
				/* source uncertain (docs/uncertain-matches.md): this store leaves no code, but is needed for the stack slots */
				colours = NULL;
				colours = quadtree->surfaces[surface].colours;
				current_object_3d_surface = quadtree->surfaces[surface].surface;
				point_size = quadtree->point_size;
				triangle = &indices[index];
				point = &points[triangle[0] * point_size];
				x1 = point[0];
				y1 = point[1];
				z1 = point[2];
				point = &points[triangle[1] * point_size];
				x2 = point[0];
				y2 = point[1];
				z2 = point[2];
				point = &points[triangle[2] * point_size];
				x3 = point[0];
				y3 = point[1];
				z3 = point[2];
				if (index & 1)
				{
					vec1.x = x1 - x2;
					vec1.y = y1 - y2;
					vec1.z = z1 - z2;
					vec1.w = 0;
					vec2.x = x2 - x3;
					vec2.y = y2 - y3;
					vec2.z = z2 - z3;
					vec2.w = 0;
				}
				else
				{
					vec1.x = x2 - x1;
					vec1.y = y2 - y1;
					vec1.z = z2 - z1;
					vec1.w = 0;
					vec2.x = x1 - x3;
					vec2.y = y1 - y3;
					vec2.z = z1 - z3;
					vec2.w = 0;
				}
				vector_xyz_cross_product_function(&n, &vec2, &vec1);
				vector_xyz_safe_normalise_function(&n, &n);
				dy = (-((x1 - test_position.x) * n.x) - (z1 - test_position.z) * n.z) / n.y;
				*normal = n;
				*height = y1 - dy;
				cache->normal = n;
				cache->surface = current_object_3d_surface;
				cache->points = points;
				cache->colours = colours;
				cache->index = index;
				cache->indices = indices;
				cache->object = sector->base_object;
				cache->x = x;
				cache->z = z;
				cache->height = *height;
				return 1;
			}
		}
	}
	*normal = cache->normal;
	*height = cache->height;
	cache->object = NULL;
	number_of_track_elevation_check_fails++;
	return 0;
}

// FUNCTION: 0x467d00
int get_point_colour_size(OBJECT_3D_GEOMETRY *geometry)
{
	if (!(geometry->flags & GEOMETRY_HAS_COLOURS))
		return 8;
	if (geometry->flags & GEOMETRY_HAS_SPECULAR && geometry->flags & GEOMETRY_HAS_ALPHA)
		return 10;
	if (geometry->flags & GEOMETRY_HAS_SPECULAR || geometry->flags & GEOMETRY_HAS_ALPHA)
		return 8;
	return 6;
}

// FUNCTION: 0x467d40
int point_inside_xz_triangle_strip_top(VECTOR position, float *points, int point_size, unsigned short *indices, int index)
{
	int odd;
	float dz_3;
	float x_2;
	float x_3;
	float z1;
	float x2;
	int offset;
	float z_3;
	float x1;
	float dx;
	float dz;
	float z_2;
	float x;
	float cross;
	float z;
	float dx_3;
	float z2;
	float dx_2;
	float x3;
	float z3;
	float dz_2;

	indices += index;
	offset = indices[0] * point_size;
	x1 = points[offset] - position.x;
	z1 = points[offset + 2] - position.z;
	offset = indices[1] * point_size;
	x2 = points[offset] - position.x;
	z2 = points[offset + 2] - position.z;
	offset = indices[2] * point_size;
	x3 = points[offset] - position.x;
	z3 = points[offset + 2] - position.z;
	odd = index & 1;
	if (odd)
	{
		dx = x2 - x1;
		dz = z2 - z1;
		x = x1;
		z = z1;
	}
	else
	{
		dx = x1 - x2;
		dz = z1 - z2;
		x = x2;
		z = z2;
	}
	cross = x * dz - dx * z;
	if (cross >= 0.0f)
	{
		if (odd)
		{
			dx_2 = x1 - x3;
			dz_2 = z1 - z3;
			x_2 = x3;
			z_2 = z3;
		}
		else
		{
			dx_2 = x3 - x1;
			dz_2 = z3 - z1;
			x_2 = x1;
			z_2 = z1;
		}
		cross = x_2 * dz_2 - dx_2 * z_2;
		if (cross >= 0.0f)
		{
			if (odd)
			{
				dx_3 = x3 - x2;
				dz_3 = z3 - z2;
				x_3 = x2;
				z_3 = z2;
			}
			else
			{
				dx_3 = x2 - x3;
				dz_3 = z2 - z3;
				x_3 = x3;
				z_3 = z3;
			}
			cross = x_3 * dz_3 - dx_3 * z_3;
			if (cross >= 0.0f)
				return 1;
		}
	}
	return 0;
}
