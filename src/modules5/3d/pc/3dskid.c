/* \modules5\3d\pc\3dskid.c (TIR's file name; the exe has no path): the vertices of the skid marks and how they are drawn.
   skid_system_* and set_skid_system_texture are TIR's names, the others ours. Original range 0x445130-0x4455f1. */

#include <stddef.h>
#include <vector.h>
#include <rgb.h>
#include <winmain.h>
#include <pshader.h>
#include <d3dwrap.h>

#define MAXIMUM_SKID_VERTICES 12800
#define SKID_VERTEX_FORMAT 0x142				/* D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1 */
#define NUMBER_OF_SKID_BUFFERS 2
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

typedef struct
{
	float x;
	float y;
	float z;
	RGB_COLOUR colour;
	float u;
	float v;
} SKID_VERTEX;

typedef struct D3D_BUFFER D3D_BUFFER;
typedef struct TEXTURE_STRUCT TEXTURE;

extern VIEWPOINT *visual_3d_vp;
extern int depth_compare_function;

extern void set_d3d_alpha_fog_zbuffer(int a, int b, int c, int d);
extern void set_d3d_vertex_format(int vertex_format);
extern void set_d3d_stream(int stream, D3D_BUFFER *vertices, int vertex_size);
extern void set_d3d_texture(int stage, void *texture);
extern void set_d3d_render_state_without_flush(int state, int value);
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, int value);
extern void set_d3d_pipeline_type(int a);
extern void *get_texture_d3d_texture(TEXTURE *texture);
extern void set_vertex_shader(int a);

void deinitialise_skid_vertices(void);

SKID_VERTEX skid_vertices[MAXIMUM_SKID_VERTICES];
D3D_BUFFER *skid_buffers[NUMBER_OF_SKID_BUFFERS];
int skid_buffer_index;
float skid_texture_v;
SKID_VERTEX *skid_buffer_data = NULL;

// FUNCTION: 0x445130
void initialise_skid_vertices(void)
{
	skid_buffers[0] = create_d3d_vertex_buffer(sizeof(skid_vertices), 8, SKID_VERTEX_FORMAT, 1);
	skid_buffers[1] = create_d3d_vertex_buffer(sizeof(skid_vertices), 8, SKID_VERTEX_FORMAT, 1);
	skid_texture_v = 0.5f;
	skid_buffer_index = 0;
	add_shutdown_function(deinitialise_skid_vertices);
}

// FUNCTION: 0x445190
void deinitialise_skid_vertices(void)
{
	release_d3d_vertex_buffer(skid_buffers[0]);
	release_d3d_vertex_buffer(skid_buffers[1]);
	skid_buffers[0] = NULL;
	skid_buffers[1] = NULL;
}

// FUNCTION: 0x4451c0
void set_skid_texture_v(float v)
{
	skid_texture_v = v;
}

// FUNCTION: 0x4451d0
void get_skid_vertices(int first_vertex, VECTOR *left, VECTOR *right)
{
	SKID_VERTEX *vertex = &skid_vertices[first_vertex];

	left->x = vertex[0].x;
	left->y = vertex[0].y;
	left->z = vertex[0].z;
	left->w = 1.0f;
	right->x = vertex[1].x;
	right->y = vertex[1].y;
	right->z = vertex[1].z;
	right->w = 1.0f;
}

// FUNCTION: 0x445220
void set_skid_vertices(int first_vertex, VECTOR *left, VECTOR *right, RGB_COLOUR colour)
{
	SKID_VERTEX *vertex = &skid_vertices[first_vertex];

	vertex[0].x = left->x;
	vertex[0].y = left->y;
	vertex[0].z = left->z;
	vertex[0].colour = colour;
	vertex[0].u = 0.0f;
	vertex[0].v = skid_texture_v;
	vertex[1].x = right->x;
	vertex[1].y = right->y;
	vertex[1].z = right->z;
	vertex[1].colour = colour;
	vertex[1].u = 1.0f;
	vertex[1].v = skid_texture_v;
}

// FUNCTION: 0x445280
void move_skid_vertices(int first_vertex, VECTOR *left, VECTOR *right)
{
	SKID_VERTEX *vertex = &skid_vertices[first_vertex];

	vertex[0].x = left->x;
	vertex[0].y = left->y;
	vertex[0].z = left->z;
	vertex[1].x = right->x;
	vertex[1].y = right->y;
	vertex[1].z = right->z;
}

// FUNCTION: 0x4452c0
void skid_system_initialise_pipeline(void)
{
	set_d3d_pipeline_type(1);
	set_d3d_vertex_format(SKID_VERTEX_FORMAT);
	set_vertex_shader(-1);
	set_pixel_shader(-1);
	set_d3d_render_state_without_flush(0x89, 0);
	set_d3d_alpha_fog_zbuffer(1, 0, 1, 0);
	set_d3d_render_state_without_flush(0x1b, 1);
	set_d3d_render_state_without_flush(0x13, 5);
	set_d3d_render_state_without_flush(0x14, 6);
	set_d3d_render_state_without_flush(0x1c, 0);
	set_d3d_render_state_without_flush(0x7, 1);
	set_d3d_render_state_without_flush(0x17, depth_compare_function);
	set_d3d_render_state_without_flush(0xe, 0);
	set_d3d_render_state_without_flush(0xf, 1);
	set_d3d_render_state_without_flush(0x18, 1);
	set_d3d_render_state_without_flush(0x1d, 0);
	set_d3d_render_state_without_flush(0x88, 1);
	set_d3d_render_state_without_flush(0x16, 1);
	set_d3d_texture_stage_state_without_flush(0, 1, 4);
	set_d3d_texture_stage_state_without_flush(0, 2, 2);
	set_d3d_texture_stage_state_without_flush(0, 3, 0);
	set_d3d_texture_stage_state_without_flush(0, 4, 4);
	set_d3d_texture_stage_state_without_flush(0, 5, 2);
	set_d3d_texture_stage_state_without_flush(0, 6, 0);
	set_d3d_texture_stage_state_without_flush(0, 0xb, 0);
	set_d3d_texture_stage_state_without_flush(0, 0x18, 0);
	set_d3d_texture_stage_state_without_flush(1, 1, 1);
	set_d3d_texture_stage_state_without_flush(1, 4, 1);
	skid_buffer_index = 1 - skid_buffer_index;
	skid_buffer_data = lock_d3d_vertex_buffer(skid_buffers[skid_buffer_index], 0, 0, 0);
	set_d3d_stream(0, skid_buffers[skid_buffer_index], sizeof(SKID_VERTEX));
}

// FUNCTION: 0x445490
void skid_system_finalise_transfer(void)
{
	unlock_d3d_vertex_buffer(skid_buffers[skid_buffer_index]);
}

// FUNCTION: 0x4454b0
void set_skid_system_texture(TEXTURE *texture)
{
	set_d3d_texture(0, get_texture_d3d_texture(texture));
}

// FUNCTION: 0x4454d0
void skid_system_transfer_points(int first_vertex, int number_of_vertices, float fade_start, float fade_end)
{
	float fade_range = fade_end - fade_start;
	int loop;

	for (loop = first_vertex; loop < first_vertex + number_of_vertices; loop++)
	{
		SKID_VERTEX *vertex;
		float alpha;
		float fade;
		int faded_alpha;
		VECTOR relative_position;

		skid_buffer_data[loop] = skid_vertices[loop];
		relative_position.x = skid_vertices[loop].x - visual_3d_vp->position.x;
		relative_position.y = skid_vertices[loop].y - visual_3d_vp->position.y;
		relative_position.z = skid_vertices[loop].z - visual_3d_vp->position.z;
		relative_position.w = 1.0f;
		fade = (vector_xyz_magnitude(&relative_position) - fade_start) / fade_range;
		fade = 1.0f - CLAMP(fade, 0.0f, 1.0f);
		alpha = skid_vertices[loop].colour.a;
		alpha *= fade;
		vertex = &skid_buffer_data[loop];
		faded_alpha = alpha;
		vertex->colour.a = faded_alpha;
	}
}

// FUNCTION: 0x4455e0
void render_skid(int first_vertex, int number_of_triangles)
{
	draw_d3d_primitives(5, first_vertex, number_of_triangles);
}
