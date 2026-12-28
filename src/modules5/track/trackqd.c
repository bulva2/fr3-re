/* \modules5\track\trackqd.c: a quadtree over the ground triangles of each track sector, used to find the triangle under a
   position. New in FR3, so all names are ours. Original range 0x463300-0x46407c. */

#include <stddef.h>
#include <string.h>
#include <debug.h>
#include <memalloc.h>
#include <safemem.h>
#include <vector.h>
#include <obj3d.h>

#define MAXIMUM_QUADTREE_SURFACES 128
#define MAXIMUM_QUADTREE_NODES 2048
#define MAXIMUM_QUADTREE_TRIANGLES 16384
#define MAXIMUM_QUADTREE_DEPTH 5
#define QUADTREE_POINT_SIZE 3		/* floats */
#define QUADTREE_NO_NODE -1

#define ALIGN_4(p) ((float *)(((unsigned int)(p) + 3) & ~3))

#define SURFACE_HAS_COLOURS 0x40
#define SURFACE_HAS_SPECULAR 0x80
#define SURFACE_IS_GROUND 0x200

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
	float xmin;
	float xmax;
	float ymin;
	float ymax;
	float zmin;
	float zmax;
} OBJECT_3D_BOUNDS;

typedef struct
{
	char data_0[0x28];
	unsigned short number_of_surfaces;
	unsigned short *indices;
	OBJECT_3D_SURFACE *surfaces;
	float *points;
} OBJECT_3D_GEOMETRY;

typedef struct
{
	int geometry;
} OBJECT_3D_ENTRY;

typedef struct
{
	OBJECT_3D_SURFACE *surface;
	float *points;
	float *normals;
	unsigned short *indices;
} QUADTREE_SURFACE;

typedef struct
{
	float xmin;
	float xmax;
	float zmin;
	float zmax;
} QUADTREE_BOUNDS;

/* the tree while it's being built */
typedef struct BUILD_TRIANGLE
{
	unsigned char surface;
	unsigned char index;
	unsigned short data_2;
	unsigned short *indices;
	struct BUILD_TRIANGLE *next;
} BUILD_TRIANGLE;

typedef struct BUILD_NODE
{
	unsigned short depth;
	unsigned short number_of_triangles;
	BUILD_TRIANGLE *triangles;
	struct BUILD_NODE *children[4];
} BUILD_NODE;

typedef struct
{
	int number_of_surfaces;
	int number_of_nodes;
	int number_of_triangles;
	int point_size;
	QUADTREE_SURFACE surfaces[MAXIMUM_QUADTREE_SURFACES];
	QUADTREE_BOUNDS bounds;
	BUILD_NODE root;
	BUILD_NODE nodes[MAXIMUM_QUADTREE_NODES];
	BUILD_TRIANGLE triangles[MAXIMUM_QUADTREE_TRIANGLES];
} QUADTREE_BUILD_DATA;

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

typedef struct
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

typedef struct
{
	int data_0;
	object_3d_id_number object;
} QUADTREE_OBJECT;

/* trackdb.h's TRACK_SECTOR */
typedef struct
{
	int data_0;
	QUADTREE_OBJECT *base_object;
	char data_8[0x28];
	void *moveable_objects;
	QUADTREE *quadtree;
} QUADTREE_SECTOR;

extern OBJECT_3D_SURFACE *current_object_3d_surface;
extern unsigned short *current_object_3d_faces;
extern float *current_object_3d_surface_points;
extern float *object_3d_surface_point_diffuse;
extern unsigned short *current_object_3d_strip_data;

extern OBJECT_3D_ENTRY *get_object_3d_scene_ptr(int id);
extern OBJECT_3D_GEOMETRY *get_object_3d_geometry_ptr(int id);
extern OBJECT_3D_SURFACE *get_object_3d_next_surface(OBJECT_3D_SURFACE *surface);
extern OBJECT_3D_BOUNDS *get_object_3d_bounding_box(object_3d_id_number id);

void convert_quadtree_node(QUADTREE *quadtree, QUADTREE_NODE *node, BUILD_NODE *build_node);
void add_quadtree_triangle(BUILD_NODE *node, QUADTREE_BOUNDS *bounds, int surface, unsigned short *indices, int index);
int is_triangle_in_quadtree_bounds(QUADTREE_BOUNDS *bounds, int surface, unsigned short *indices, int index);
void get_quadtree_child_bounds(QUADTREE_BOUNDS *result, int child, QUADTREE_BOUNDS *bounds);
BUILD_NODE *create_quadtree_build_node(BUILD_NODE *parent, int depth);
BUILD_TRIANGLE *create_quadtree_build_triangle(int surface, unsigned short *indices, int index);
int should_divide_quadtree_node(QUADTREE_BOUNDS *bounds, int surface, unsigned short *indices, int index);
int is_position_in_quadtree_triangle(QUADTREE_SECTOR *sector, VECTOR position, QUADTREE_SURFACE *surfaces, QUADTREE_TRIANGLE *triangle);
int narrow_quadtree_bounds(QUADTREE_BOUNDS *bounds, float x, float z);

QUADTREE_BUILD_DATA *quadtree_build_data = NULL;
int quadtree_total_memory = 0;
int quadtree_total_nodes = 0;

MEMORY_POOL quadtree_memory_pool;

// FUNCTION: 0x463300
void initialise_track_quadtree_system(void)
{
	quadtree_memory_pool = create_memory_pool("Track Quadtree Memory");
	quadtree_total_memory = 0;
	quadtree_total_nodes = 0;
	quadtree_build_data = safe_malloc_aligned_memory(quadtree_memory_pool, sizeof(QUADTREE_BUILD_DATA), 0);
}

// FUNCTION: 0x463340
void build_track_sector_quadtree(QUADTREE_SECTOR *sector)
{
	OBJECT_3D_GEOMETRY *geometry;
	char *ptr;
	int loop;
	int size;
	char *memory;
	float *points;
	OBJECT_3D_BOUNDS *object_bounds;

	sector->quadtree = NULL;
	quadtree_build_data->number_of_surfaces = 0;
	quadtree_build_data->number_of_nodes = 0;
	quadtree_build_data->number_of_triangles = 0;
	if (!sector->base_object)
		return;
	geometry = get_object_3d_geometry_ptr(get_object_3d_scene_ptr(sector->base_object->object)->geometry);
	if (!geometry)
		return;
	if (geometry && !geometry->number_of_surfaces)
		return;
	points = geometry->points;
	current_object_3d_surface = geometry->surfaces;
	current_object_3d_faces = geometry->indices;
	quadtree_build_data->point_size = QUADTREE_POINT_SIZE;
	for (loop = 0; loop < geometry->number_of_surfaces; loop++)
	{
		int number_of_strips;

		current_object_3d_surface_points = points;
		points += current_object_3d_surface->number_of_points * 3;
		points = ALIGN_4(points);
		object_3d_surface_point_diffuse = points;
		points += current_object_3d_surface->number_of_points;
		points = ALIGN_4(points);
		if (current_object_3d_surface->texture != 0xffff)
		{
			points += current_object_3d_surface->number_of_points;
			points = ALIGN_4(points);
		}
		if (current_object_3d_surface->flags & SURFACE_HAS_COLOURS)
		{
			points += current_object_3d_surface->number_of_points;
			points = ALIGN_4(points);
		}
		if (current_object_3d_surface->flags & SURFACE_HAS_SPECULAR)
		{
			points += current_object_3d_surface->number_of_points;
			points = ALIGN_4(points);
		}
		if (current_object_3d_surface->flags & SURFACE_IS_GROUND)
		{
			quadtree_build_data->surfaces[quadtree_build_data->number_of_surfaces].surface = current_object_3d_surface;
			quadtree_build_data->surfaces[quadtree_build_data->number_of_surfaces].normals = object_3d_surface_point_diffuse;
			quadtree_build_data->surfaces[quadtree_build_data->number_of_surfaces].points = current_object_3d_surface_points;
			quadtree_build_data->surfaces[quadtree_build_data->number_of_surfaces].indices = current_object_3d_faces;
			quadtree_build_data->number_of_surfaces++;
		}
		number_of_strips = current_object_3d_surface->number_of_strips;
		while (number_of_strips > 0)
		{
			current_object_3d_faces += *current_object_3d_faces + 1;
			number_of_strips--;
		}
		current_object_3d_surface = get_object_3d_next_surface(current_object_3d_surface);
	}
	object_bounds = get_object_3d_bounding_box(sector->base_object->object);
	quadtree_build_data->root.depth = 0;
	quadtree_build_data->bounds.xmin = object_bounds->xmin;
	quadtree_build_data->bounds.xmax = object_bounds->xmax;
	quadtree_build_data->bounds.zmin = object_bounds->zmin;
	quadtree_build_data->bounds.zmax = object_bounds->zmax;
	quadtree_build_data->root.number_of_triangles = 0;
	quadtree_build_data->root.triangles = NULL;
	quadtree_build_data->root.children[0] = NULL;
	quadtree_build_data->root.children[1] = NULL;
	quadtree_build_data->root.children[2] = NULL;
	quadtree_build_data->root.children[3] = NULL;
	for (loop = 0; loop < quadtree_build_data->number_of_surfaces; loop++)
	{
		int strip;

		current_object_3d_faces = quadtree_build_data->surfaces[loop].indices;
		for (strip = 0; strip < quadtree_build_data->surfaces[loop].surface->number_of_strips; strip++)
		{
			int index;

			current_object_3d_strip_data = current_object_3d_faces + 1;
			for (index = 0; index < *current_object_3d_faces - 2; index++)
			{
				if (current_object_3d_strip_data[index] != current_object_3d_strip_data[index + 1] && current_object_3d_strip_data[index] != current_object_3d_strip_data[index + 2] &&
					current_object_3d_strip_data[index + 1] != current_object_3d_strip_data[index + 2])
					add_quadtree_triangle(&quadtree_build_data->root, &quadtree_build_data->bounds, loop, current_object_3d_strip_data, index);
			}
			current_object_3d_faces += *current_object_3d_faces + 1;
		}
	}
	size = sizeof(QUADTREE) + quadtree_build_data->number_of_nodes * sizeof(QUADTREE_NODE);
	size += quadtree_build_data->number_of_surfaces * sizeof(QUADTREE_SURFACE);
	size += quadtree_build_data->number_of_triangles * sizeof(QUADTREE_TRIANGLE);
	memory = safe_malloc_aligned_memory(quadtree_memory_pool, size, 0);
	ptr = memory;
	sector->quadtree = (QUADTREE *)memory;
	sector->quadtree->number_of_surfaces = quadtree_build_data->number_of_surfaces;
	ptr += sizeof(QUADTREE);
	sector->quadtree->surfaces = (QUADTREE_SURFACE *)ptr;
	ptr += quadtree_build_data->number_of_surfaces * sizeof(QUADTREE_SURFACE);
	memcpy(sector->quadtree->surfaces, quadtree_build_data->surfaces, quadtree_build_data->number_of_surfaces * sizeof(QUADTREE_SURFACE));
	sector->quadtree->number_of_nodes = 0;
	sector->quadtree->nodes = (QUADTREE_NODE *)ptr;
	ptr += quadtree_build_data->number_of_nodes * sizeof(QUADTREE_NODE);
	sector->quadtree->number_of_triangles = 0;
	sector->quadtree->triangles = (QUADTREE_TRIANGLE *)ptr;
	ptr += quadtree_build_data->number_of_triangles * sizeof(QUADTREE_TRIANGLE);
	if (ptr - (char *)sector->quadtree != size)
	{
#line 518 "\modules5\track\trackqd.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Bug: Differing memory sizes (required: %08x, used: %08x)", size, ptr - (char *)sector->quadtree);
	}
	sector->quadtree->bounds = quadtree_build_data->bounds;
	sector->quadtree->root.number_of_triangles = 0;
	sector->quadtree->root.first_triangle = 0;
	sector->quadtree->point_size = quadtree_build_data->point_size;
	convert_quadtree_node(sector->quadtree, &sector->quadtree->root, &quadtree_build_data->root);
	if (sector->quadtree->number_of_triangles != quadtree_build_data->number_of_triangles)
	{
#line 542 "\modules5\track\trackqd.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Bug: Differing number of triangles (raw triangles: %d, search triangles: %d)", sector->quadtree->number_of_triangles,
			quadtree_build_data->number_of_triangles);
	}
	if (sector->quadtree->number_of_nodes != quadtree_build_data->number_of_nodes)
	{
#line 547 "\modules5\track\trackqd.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Bug: Differing number of nodes (raw nodes: %d, source nodes: %d", sector->quadtree->number_of_nodes,
			quadtree_build_data->number_of_nodes);
	}
	quadtree_total_memory += size;
	quadtree_total_nodes += quadtree_build_data->number_of_nodes;
}

// FUNCTION: 0x463870
void destroy_track_sector_quadtree(QUADTREE_SECTOR *sector)
{
	if (!sector->quadtree)
		return;
	safe_free(quadtree_memory_pool, sector->quadtree);
	sector->quadtree = NULL;
}

// FUNCTION: 0x4638a0
void convert_quadtree_node(QUADTREE *quadtree, QUADTREE_NODE *node, BUILD_NODE *build_node)
{
	int child;

	node->number_of_triangles = build_node->number_of_triangles;
	node->first_triangle = 0xffff;
	if (build_node->number_of_triangles)
	{
		BUILD_TRIANGLE *triangle;

		node->first_triangle = quadtree->number_of_triangles;
		triangle = build_node->triangles;
		while (triangle)
		{
			quadtree->triangles[quadtree->number_of_triangles].surface = triangle->surface;
			quadtree->triangles[quadtree->number_of_triangles].index = triangle->index;
			quadtree->triangles[quadtree->number_of_triangles].indices = triangle->indices;
			quadtree->number_of_triangles++;
			triangle = triangle->next;
		}
	}
	for (child = 0; child < 4; child++)
	{
		node->children[child] = QUADTREE_NO_NODE;
		if (build_node->children[child])
		{
			node->children[child] = quadtree->number_of_nodes;
			quadtree->number_of_nodes++;
			convert_quadtree_node(quadtree, &quadtree->nodes[node->children[child]], build_node->children[child]);
		}
	}
}

// FUNCTION: 0x463970
void add_quadtree_triangle(BUILD_NODE *node, QUADTREE_BOUNDS *bounds, int surface, unsigned short *indices, int index)
{
	if (!is_triangle_in_quadtree_bounds(bounds, surface, indices, index))
		is_triangle_in_quadtree_bounds(bounds, surface, indices, index);
	if (node->depth >= MAXIMUM_QUADTREE_DEPTH || !should_divide_quadtree_node(bounds, surface, indices, index))
	{
		BUILD_TRIANGLE *triangle = create_quadtree_build_triangle(surface, indices, index);

		triangle->next = node->triangles;
		node->triangles = triangle;
		node->number_of_triangles++;
	}
	else
	{
		int child;

		for (child = 0; child < 4; child++)
		{
			QUADTREE_BOUNDS child_bounds;

			get_quadtree_child_bounds(&child_bounds, child, bounds);
			if (is_triangle_in_quadtree_bounds(&child_bounds, surface, indices, index))
			{
				if (!node->children[child])
					node->children[child] = create_quadtree_build_node(node, node->depth + 1);
				add_quadtree_triangle(node->children[child], &child_bounds, surface, indices, index);
			}
		}
	}
}

// FUNCTION: 0x463a70
int is_triangle_in_quadtree_bounds(QUADTREE_BOUNDS *bounds, int surface, unsigned short *indices, int index)
{
	float *point;
	float x;
	float z;
	int point_outcode;
	int outcode = 0xf;
	QUADTREE_SURFACE *data = &quadtree_build_data->surfaces[surface];
	float *points = data->points;
	int point_size = quadtree_build_data->point_size;
	int loop;

	for (loop = 0; loop < 3; loop++)
	{
		point = &points[indices[index + loop] * point_size];
		x = point[0];
		z = point[2];
		point_outcode = 0;
		if (x < bounds->xmin)
			point_outcode = 1;
		else if (x > bounds->xmax)
			point_outcode = 4;
		if (z < bounds->zmin)
			point_outcode |= 2;
		else if (z > bounds->zmax)
			point_outcode |= 8;
		outcode &= point_outcode;
	}
	return !outcode;
}

// FUNCTION: 0x463b30
void get_quadtree_child_bounds(QUADTREE_BOUNDS *result, int child, QUADTREE_BOUNDS *bounds)
{
	float x = (bounds->xmin + bounds->xmax) * 0.5f;
	float z = (bounds->zmin + bounds->zmax) * 0.5f;

	if (child & 1)
	{
		result->xmin = bounds->xmin;
		result->xmax = x;
	}
	else
	{
		result->xmin = x;
		result->xmax = bounds->xmax;
	}
	if (child & 2)
	{
		result->zmin = bounds->zmin;
		result->zmax = z;
	}
	else
	{
		result->zmin = z;
		result->zmax = bounds->zmax;
	}
}

// FUNCTION: 0x463ba0
BUILD_NODE *create_quadtree_build_node(BUILD_NODE *parent, int depth)
{
	BUILD_NODE *node = &quadtree_build_data->nodes[quadtree_build_data->number_of_nodes];

	quadtree_build_data->number_of_nodes++;
	node->depth = depth;
	node->number_of_triangles = 0;
	node->triangles = NULL;
	node->children[0] = NULL;
	node->children[1] = NULL;
	node->children[2] = NULL;
	node->children[3] = NULL;
	return node;
}

// FUNCTION: 0x463c00
BUILD_TRIANGLE *create_quadtree_build_triangle(int surface, unsigned short *indices, int index)
{
	BUILD_TRIANGLE *triangle = &quadtree_build_data->triangles[quadtree_build_data->number_of_triangles];

	quadtree_build_data->number_of_triangles++;
	triangle->surface = surface;
	triangle->data_2 = 0;
	triangle->indices = indices;
	triangle->next = NULL;
	triangle->index = index;
	return triangle;
}

// FUNCTION: 0x463c50
int should_divide_quadtree_node(QUADTREE_BOUNDS *bounds, int surface, unsigned short *indices, int index)
{
	int loop;
	QUADTREE_BOUNDS child_bounds;
	int count = 0;

	for (loop = 0; loop < 4; loop++)
	{
		get_quadtree_child_bounds(&child_bounds, loop, bounds);
		if (is_triangle_in_quadtree_bounds(&child_bounds, surface, indices, index))
			count++;
	}
	if (count < 4)
		return 1;
	count = 0;
	for (loop = 0; loop < 4; loop++)
	{
		get_quadtree_child_bounds(&child_bounds, loop, bounds);
		if (is_triangle_in_quadtree_bounds(&child_bounds, surface, indices, index))
		{
			int sub_loop;

			for (sub_loop = 0; sub_loop < 4; sub_loop++)
			{
				QUADTREE_BOUNDS sub_bounds;

				get_quadtree_child_bounds(&sub_bounds, sub_loop, &child_bounds);
				if (is_triangle_in_quadtree_bounds(&sub_bounds, surface, indices, index))
					count++;
			}
		}
	}
	if (count < 5)
		return 1;
	return 0;
}

// FUNCTION: 0x463d20
int get_track_sector_quadtree_triangle(QUADTREE_SECTOR *sector, VECTOR position, int *surface, unsigned short **indices, int *index)
{
	if (sector->quadtree)
	{
		float x = position.x;
		QUADTREE_BOUNDS bounds;
		QUADTREE_NODE *node;
		float z = position.z;

		bounds = sector->quadtree->bounds;
		node = &sector->quadtree->root;
		while (node)
		{
			int child;

			if (node->number_of_triangles)
			{
				QUADTREE_TRIANGLE *triangle = &sector->quadtree->triangles[node->first_triangle];
				int loop;

				for (loop = 0; loop < node->number_of_triangles; loop++)
				{
					if (is_position_in_quadtree_triangle(sector, position, sector->quadtree->surfaces, triangle))
					{
						*surface = triangle->surface;
						*indices = triangle->indices;
						*index = triangle->index;
						return 1;
					}
					triangle++;
				}
			}
			child = narrow_quadtree_bounds(&bounds, x, z);
			if (node->children[child] == QUADTREE_NO_NODE)
				break;
			node = &sector->quadtree->nodes[node->children[child]];
		}
	}
	return 0;
}

// FUNCTION: 0x463e10
int is_position_in_quadtree_triangle(QUADTREE_SECTOR *sector, VECTOR position, QUADTREE_SURFACE *surfaces, QUADTREE_TRIANGLE *triangle)
{
	int point_size;
	int odd;
	int index;
	float x_2;
	unsigned short *list;
	float dz;
	float dz_3;
	float dx_2;
	float dx;
	float x_3;
	float z1;
	float z;
	float cross;
	QUADTREE *quadtree;
	float x2;
	float *points;
	float x1;
	float x;
	float dx_3;
	float z2;
	unsigned short *indices;
	int offset;
	float dz_2;
	float x3;
	float z_3;
	float z3;
	float z_2;
	QUADTREE_SURFACE *surface = surfaces;

	surface += triangle->surface;
	points = surface->points;
	index = triangle->index;
	list = triangle->indices;
	indices = &list[index];
	quadtree = sector->quadtree;
	point_size = quadtree->point_size;
	offset = indices[0] * point_size;
	x1 = points[offset] - position.x;
	z1 = points[offset + 2] - position.z;
	offset = indices[1] * point_size;
	x2 = points[offset] - position.x;
	z2 = points[offset + 2] - position.z;
	offset = indices[2] * point_size;
	x3 = points[offset] - position.x;
	z3 = points[offset + 2] - position.z;
	odd = triangle->index & 1;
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

// FUNCTION: 0x464000
int narrow_quadtree_bounds(QUADTREE_BOUNDS *bounds, float x, float z)
{
	float x_centre = (bounds->xmin + bounds->xmax) * 0.5f;
	float z_centre = (bounds->zmin + bounds->zmax) * 0.5f;
	int child = 0;

	if (x < x_centre)
	{
		bounds->xmax = x_centre;
		child = 1;
	}
	else
		bounds->xmin = x_centre;
	if (z < z_centre)
	{
		bounds->zmax = z_centre;
		child |= 2;
	}
	else
		bounds->zmin = z_centre;
	return child;
}
