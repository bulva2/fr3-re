/* \modules5\track\trackele.c: how high the ground is at a place, with a cache for each thing that asks often. Header name is ours. */
#ifndef TRACKELE_H
#define TRACKELE_H

#include <memalloc.h>
#include <objectid.h>
#include <rgb.h>
#include <vector.h>
#include <inst3d.h>
#include <trackqd.h>

typedef struct GROUND_ELEVATION_CACHE_STRUCT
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

extern void reset_3d_ground_elevation_system(void);
extern GROUND_ELEVATION_CACHE *create_3d_ground_elevation_cache(MEMORY_POOL pool);
extern void report_3d_ground_elevation_cache(GROUND_ELEVATION_CACHE *cache);
extern void destroy_3d_ground_elevation_cache(MEMORY_POOL pool, GROUND_ELEVATION_CACHE *cache);
extern object_3d_id_number get_3d_ground_last_elevation_system_texture(GROUND_ELEVATION_CACHE *cache);
extern RGB_COLOUR get_3d_ground_last_elevation_vertex_colour(GROUND_ELEVATION_CACHE *cache);
extern void validate_3d_ground_elevation_cache_system(void);
extern int get_3d_ground_elevation(VECTOR position, int unused, float *height, VECTOR *normal, GROUND_ELEVATION_CACHE *ground_cache);

#endif
