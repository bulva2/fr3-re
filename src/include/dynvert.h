/* d3dvert.c: room for triangles, lines and points in the dynamic vertex buffers, and the indices of a fan (d3dflush.c). Header name is ours. */
#ifndef DYNVERT_H
#define DYNVERT_H

#include <d3dvert.h>
#include <vertex.h>

extern D3D_VERTEX *allocate_line_vertices(void);
extern D3D_VERTEX *allocate_triangle_vertices(VERTEX *list, int *count);
extern D3D_VERTEX *allocate_point_vertices(VERTEX *list, int *count);
extern void add_triangle_fan_indices(int number_of_vertices, D3D_VERTEX *vertices);

#endif
