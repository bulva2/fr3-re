/* \modules5\track\trackqd.c: the quadtree over the ground triangles of a track sector. Header name is ours. */
#ifndef _TRACKQD_H
#define _TRACKQD_H

#include <3dobjdb.h>

typedef struct
{
	signed char red;
	signed char green;
	signed char blue;
	signed char alpha;
} POINT_COLOUR;
typedef struct
{
	OBJECT_3D_SURFACE *surface;
	float *points;
	POINT_COLOUR *colours;
	unsigned short *indices;
} QUADTREE_SURFACE;

typedef struct
{
	float xmin;
	float xmax;
	float zmin;
	float zmax;
} QUADTREE_BOUNDS;

/* the finished tree, one block of memory */
typedef struct
{
	unsigned char surface;
	unsigned char index;
	unsigned short *indices;
} QUADTREE_TRIANGLE;

typedef struct
{
	unsigned short number_of_triangles;
	unsigned short first_triangle;
	short children[4];
} QUADTREE_NODE;

typedef struct QUADTREE
{
	int number_of_nodes;
	int number_of_surfaces;
	int number_of_triangles;
	int point_size;
	QUADTREE_SURFACE *surfaces;
	QUADTREE_TRIANGLE *triangles;
	QUADTREE_NODE *nodes;
	QUADTREE_BOUNDS bounds;
	QUADTREE_NODE root;
} QUADTREE;

extern void initialise_track_quadtree_system(void);

#endif
