/* \modules5\graphics\pc\d3dwrap.c: the Direct3D 9 calls of the graphics code. Header name is ours. */
#ifndef D3DWRAP_H
#define D3DWRAP_H

#include <vector.h>

struct D3D_BUFFER;
struct D3D_TEXTURE;
struct D3D_QUERY;

extern void reset_d3d_counters(void);
extern void d3dwrap_stub_41d6d0(void);
extern void reset_d3d_light(void);
extern void check_vertex_shader_constants(void);
extern void get_d3d_transform(int state, VIEWPOINT *matrix);
extern void set_d3d_software_vertex_processing(int software);
extern int get_d3d_software_vertex_processing(void);
extern void set_d3d_transform(int state, VIEWPOINT *matrix);
extern void get_d3d_projection_matrix(VIEWPOINT *matrix);
extern void set_d3d_projection_matrix(VIEWPOINT *matrix);
extern void get_d3d_view_matrix(VIEWPOINT *matrix);
extern void set_d3d_view_matrix(VIEWPOINT *matrix);
extern void set_d3d_world_matrix(VIEWPOINT *matrix);
extern void get_d3d_world_matrix(VIEWPOINT *matrix);
extern void set_d3d_camera_relative_world_matrix(void);
extern void draw_d3d_triangle_list(int first_vertex, int number_of_vertices, int first_index, int number_of_indices);
extern void draw_d3d_triangle_strip(int first_vertex, int number_of_vertices, int first_index, int number_of_indices);
extern void draw_d3d_primitives(int type, int first_vertex, int number_of_primitives);
extern void draw_d3d_line_list(int first_vertex, int number_of_vertices, int first_index, int number_of_indices);
extern struct D3D_BUFFER *create_d3d_index_buffer(int length, int usage, int format, int pool);
extern struct D3D_BUFFER *create_d3d_vertex_buffer(int length, int usage, int fvf, int pool);
extern void release_d3d_index_buffer(struct D3D_BUFFER *buffer);
extern void release_d3d_vertex_buffer(struct D3D_BUFFER *buffer);
extern void *lock_d3d_index_buffer(struct D3D_BUFFER *buffer, int offset, int size, int discard);
extern void *lock_d3d_vertex_buffer(struct D3D_BUFFER *buffer, int offset, int size, int discard);
extern void unlock_d3d_index_buffer(struct D3D_BUFFER *buffer);
extern void unlock_d3d_vertex_buffer(struct D3D_BUFFER *buffer);
extern void preload_d3d_index_buffer(struct D3D_BUFFER *buffer);
extern void preload_d3d_vertex_buffer(struct D3D_BUFFER *buffer);
extern void d3dwrap_stub_41e210(void);
extern long validate_d3d_device(void);
extern int get_d3d_format_number_of_bits(int format);
extern int set_d3d_render_target(void *surface, void *zbuffer);
extern int get_d3d_render_target(void *surface, void *zbuffer);
extern int create_d3d_cube_texture(int size, int levels, int usage, int format, int pool, void *texture);
extern int create_d3d_texture(int width, int height, int levels, int usage, int format, int pool, void *texture);
extern int release_d3d_texture(struct D3D_TEXTURE *texture);
extern int release_d3d_surface(struct D3D_TEXTURE *surface);
extern int create_d3d_zbuffer(int width, int height, int format, int multisample, void *zbuffer);
extern int create_d3d_render_target(int width, int height, int format, int multisample, int lockable, void *surface);
extern int get_d3d_back_buffer(int index, int type, void *surface);
extern struct D3D_QUERY *create_d3d_occlusion_query(void);
extern void release_d3d_occlusion_query(struct D3D_QUERY *query);
extern void begin_d3d_occlusion_query(struct D3D_QUERY *query);
extern void end_d3d_occlusion_query(struct D3D_QUERY *query);
extern long get_d3d_occlusion_query_result(struct D3D_QUERY *query, unsigned long *number_of_pixels);

#endif
