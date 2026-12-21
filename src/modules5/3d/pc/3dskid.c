/* \modules5\3d\pc\3dskid.c (TIR's file name; the exe has no path): the vertices of the skid marks and how they are drawn.
   skid_system_* and set_skid_system_texture are TIR's names, the others ours. Original range 0x445130-0x4455f1. */

#include <stddef.h>
#include <vector.h>
#include <rgb.h>
#include <winmain.h>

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
typedef struct TEXTURE TEXTURE;

extern VIEWPOINT *visual_3d_vp;
extern int data_58cfd4;

extern void func_415b30(int a, int b, int c, int d);
extern void func_4164b0(int vertex_format);
extern void func_4164e0(int stream, D3D_BUFFER *vertices, int vertex_size);
extern void func_4165e0(int stage, void *texture);
extern void func_4166d0(int state, int value);
extern void func_4168a0(int stage, int state, int value);
extern void func_416a90(int a);
extern void func_41de50(int primitive_type, int first_vertex, int number_of_primitives);
extern D3D_BUFFER *func_41df80(int length, int usage, int fvf, int pool);
extern void func_41e040(D3D_BUFFER *vertices);
extern SKID_VERTEX *func_41e0f0(D3D_BUFFER *vertices, int offset, int size, int flags);
extern void func_41e1a0(D3D_BUFFER *vertices);
extern void *func_424030(TEXTURE *texture);
extern void func_428040(int a);
extern void func_4287a0(int a);

void deinitialise_skid_vertices(void);

SKID_VERTEX skid_vertices[MAXIMUM_SKID_VERTICES];
D3D_BUFFER *skid_buffers[NUMBER_OF_SKID_BUFFERS];
int skid_buffer_index;
float skid_texture_v;
SKID_VERTEX *skid_buffer_data = NULL;

// FUNCTION: 0x445130
void initialise_skid_vertices(void)
{
	skid_buffers[0] = func_41df80(sizeof(skid_vertices), 8, SKID_VERTEX_FORMAT, 1);
	skid_buffers[1] = func_41df80(sizeof(skid_vertices), 8, SKID_VERTEX_FORMAT, 1);
	skid_texture_v = 0.5f;
	skid_buffer_index = 0;
	add_shutdown_function(deinitialise_skid_vertices);
}

// FUNCTION: 0x445190
void deinitialise_skid_vertices(void)
{
	func_41e040(skid_buffers[0]);
	func_41e040(skid_buffers[1]);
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
	func_416a90(1);
	func_4164b0(SKID_VERTEX_FORMAT);
	func_428040(-1);
	func_4287a0(-1);
	func_4166d0(0x89, 0);
	func_415b30(1, 0, 1, 0);
	func_4166d0(0x1b, 1);
	func_4166d0(0x13, 5);
	func_4166d0(0x14, 6);
	func_4166d0(0x1c, 0);
	func_4166d0(0x7, 1);
	func_4166d0(0x17, data_58cfd4);
	func_4166d0(0xe, 0);
	func_4166d0(0xf, 1);
	func_4166d0(0x18, 1);
	func_4166d0(0x1d, 0);
	func_4166d0(0x88, 1);
	func_4166d0(0x16, 1);
	func_4168a0(0, 1, 4);
	func_4168a0(0, 2, 2);
	func_4168a0(0, 3, 0);
	func_4168a0(0, 4, 4);
	func_4168a0(0, 5, 2);
	func_4168a0(0, 6, 0);
	func_4168a0(0, 0xb, 0);
	func_4168a0(0, 0x18, 0);
	func_4168a0(1, 1, 1);
	func_4168a0(1, 4, 1);
	skid_buffer_index = 1 - skid_buffer_index;
	skid_buffer_data = func_41e0f0(skid_buffers[skid_buffer_index], 0, 0, 0);
	func_4164e0(0, skid_buffers[skid_buffer_index], sizeof(SKID_VERTEX));
}

// FUNCTION: 0x445490
void skid_system_finalise_transfer(void)
{
	func_41e1a0(skid_buffers[skid_buffer_index]);
}

// FUNCTION: 0x4454b0
void set_skid_system_texture(TEXTURE *texture)
{
	func_4165e0(0, func_424030(texture));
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
	func_41de50(5, first_vertex, number_of_triangles);
}
