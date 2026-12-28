/* \modules5\3d\pc\3dobjvb.c: the vertex and index buffers of the 3D objects. Header name is ours. */
#ifndef _3DOBJVB_H
#define _3DOBJVB_H

#include <3dobjdb.h>
#include <memalloc.h>
#include <obj3d.h>

extern void create_object_3d_database_buffers(MEMORY_POOL pool, OBJECT_3D_DATABASE_INFO *database);
extern void destroy_object_3d_database_buffers(MEMORY_POOL pool, OBJECT_3D_DATABASE_INFO *database);
extern int geometry_uses_fixed_pipeline(OBJECT_3D *geometry);
extern void set_geometry_buffers(int unused, OBJECT_3D *geometry, int *second_texture_stage, int *third_texture_stage);
extern int set_geometry_shader_buffers(OBJECT_3D *geometry);
extern void set_vb_reflection_texture(TEXTURE *texture);
extern void set_vb_specular_texture(TEXTURE *texture);
extern void draw_object_3d_triangles(int first_vertex, int number_of_vertices, int first_index, int number_of_indices);

#endif
