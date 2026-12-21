/* \modules5\effects\pc: draws particles as quads stretched along their velocity. The exe has no path for this file; it sits
   between 3dpartr.c and the playlist, all names are ours. */

#include <stddef.h>
#include <vector.h>
#include <3dview.h>
#include <rgb.h>

#define NUMBER_OF_STREAK_BUFFERS 8
#define MAXIMUM_STREAK_VERTICES 3600
#define STREAK_VERTEX_FORMAT 0x142				/* D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1 */
#define MIN(a, b) ((a) < (b) ? (a) : (b))

typedef struct
{
	float x;
	float y;
	float z;
	RGB_COLOUR colour;
	float u;
	float v;
} STREAK_VERTEX;

/* A particle and a system of them; known members only. */
typedef struct
{
	VECTOR position;
	char unknown_10[0x10];
	VECTOR velocity;
	int active;
	char unknown_34[0x4];
	float age;
	float brightness;
} STREAK_PARTICLE;

typedef struct
{
	STREAK_PARTICLE *particles;
	char unknown_4[0x8];
	int number_of_particles;
	char unknown_10[0x8];
	void *texture;
} STREAK_SYSTEM;

typedef struct D3D_BUFFER D3D_BUFFER;

extern void func_413b20(void (*release)(void), void (*restore)(void));
extern void func_415b30(int a, int b, int c, int d);
extern void func_4164b0(int vertex_format);
extern void func_4164e0(int stream, D3D_BUFFER *vertices, int vertex_size);
extern void func_4166d0(int state, int fade);
extern void func_416760(int stage, void *texture);
extern void func_416860(int stage, int state, unsigned int fade);
extern void func_4168a0(int stage, int state, int fade);
extern void func_416a90(int a);
extern void func_41de50(int primitive_type, int first_vertex, int number_of_primitives);
extern D3D_BUFFER *func_41df80(int length, int usage, int fvf, int pool);
extern void func_41e040(D3D_BUFFER *vertices);
extern STREAK_VERTEX *func_41e0f0(D3D_BUFFER *vertices, int offset, int size, int flags);
extern void func_41e1a0(D3D_BUFFER *vertices);
extern void func_428040(int a);
extern void func_4287a0(int a);
extern void vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *vector);
extern void vector_xyz_cross_product_function(VECTOR *result, VECTOR *a, VECTOR *b);

void create_streak_buffers(void);
void destroy_streak_buffers(void);

D3D_BUFFER *streak_buffers[NUMBER_OF_STREAK_BUFFERS];
STREAK_VERTEX *streak_vertex;
int streak_buffer_index = 0;

// FUNCTION: 0x4717e0
void initialise_streak_renderer(void)
{
	func_413b20(destroy_streak_buffers, create_streak_buffers);
	create_streak_buffers();
}

// FUNCTION: 0x471800
void deinitialise_streak_renderer(void)
{
	destroy_streak_buffers();
}

// FUNCTION: 0x471810
void create_streak_buffers(void)
{
	int loop;

	streak_buffer_index = 0;
	for (loop = 0; loop < NUMBER_OF_STREAK_BUFFERS; loop++)
		streak_buffers[loop] = func_41df80(MAXIMUM_STREAK_VERTICES * sizeof(STREAK_VERTEX), 0x208, STREAK_VERTEX_FORMAT, 0);
}

// FUNCTION: 0x471850
void destroy_streak_buffers(void)
{
	int loop;

	for (loop = 0; loop < NUMBER_OF_STREAK_BUFFERS; loop++)
		if (streak_buffers[loop])
		{
			func_41e040(streak_buffers[loop]);
			streak_buffers[loop] = NULL;
		}
}

/* not matching: the instructions are right, but one float to int temporary gets the last stack slot instead of the first
   (docs/nonmatching.md) */
// FUNCTION: 0x471890
void draw_streaks(STREAK_SYSTEM *system)
{
	int number_of_quads;
	VECTOR view_position;
	int loop;

	func_416a90(1);
	func_4164b0(STREAK_VERTEX_FORMAT);
	func_428040(-1);
	func_4287a0(-1);
	view_position = visual_3d_vp->position;
	func_4166d0(0x16, 1);
	func_4166d0(0x88, 1);
	func_4166d0(0x1d, 0);
	func_4166d0(0x1b, 1);
	func_4166d0(0xf, 0);
	func_4166d0(0x13, 5);
	func_4166d0(0x14, 1);
	func_4166d0(0x7, 0);
	func_4166d0(0x91, 1);
	func_4166d0(0x93, 1);
	func_4166d0(0x92, 1);
	func_4166d0(0x94, 1);
	if (system->texture)
		func_416760(0, system->texture);
	func_4168a0(0, 1, 4);
	func_4168a0(0, 2, 2);
	func_4168a0(0, 3, 0);
	func_4168a0(0, 4, 4);
	func_4168a0(0, 5, 2);
	func_4168a0(0, 6, 0);
	func_416860(0, 5, 2);
	func_416860(0, 6, 2);
	func_4168a0(1, 1, 1);
	func_4168a0(1, 4, 1);
	streak_vertex = NULL;
	func_415b30(1, 0, 1, 0);
	func_4166d0(0x13, 5);
	func_4166d0(0x14, 2);
	streak_vertex = func_41e0f0(streak_buffers[streak_buffer_index], 0, 0, 1);
	number_of_quads = 0;
	for (loop = 0; loop < system->number_of_particles; loop++)
	{
		if (system->particles[loop].active == 1)
		{
			VECTOR velocity;
			VECTOR side;
			VECTOR direction;
			VECTOR half_width;
			VECTOR centre;
			VECTOR stretch;
			VECTOR position;
			int faded_alpha;
			unsigned char alpha;
			unsigned char brightness;
			float width;
			int fade;
			float length;

			position = system->particles[loop].position;
			velocity = system->particles[loop].velocity;
			fade = (unsigned char)(MIN(1.0f, system->particles[loop].age * 0.6f) * 128.0f);
			faded_alpha = 128 - (unsigned char)fade;
			alpha = faded_alpha;
			brightness = system->particles[loop].brightness * 255.0f;
			centre.x = position.x - view_position.x;
			centre.y = position.y - view_position.y;
			centre.z = position.z - view_position.z;
			direction.w = position.w - view_position.w;
			stretch.x = velocity.x;
			stretch.y = velocity.y;
			stretch.z = velocity.z;
			direction.x = centre.x;
			direction.y = centre.y;
			direction.z = centre.z;
			vector_xyz_safe_normalise_function(&direction, &direction);
			vector_xyz_safe_normalise_function(&velocity, &velocity);
			vector_xyz_cross_product_function(&side, &velocity, &direction);
			half_width.x = side.x;
			half_width.y = side.y;
			half_width.z = side.z;
			width = 0.25f;
			length = 1.8f - system->particles[loop].brightness;
			if (!(loop & 0x10))
			{
				width = 0.3f;
				length = 0.3f;
			}
			if (!(loop & 0x20))
				alpha <<= 2;
			length *= 0.8f;
			streak_vertex->x = centre.x + half_width.x * width;
			streak_vertex->y = centre.y + half_width.y * width;
			streak_vertex->z = centre.z + half_width.z * width;
			streak_vertex->colour.r = 255;
			streak_vertex->colour.g = brightness;
			streak_vertex->colour.b = brightness;
			streak_vertex->colour.a = alpha;
			streak_vertex->u = 0.0f;
			streak_vertex->v = 0.0f;
			streak_vertex++;
			streak_vertex->x = centre.x + half_width.x * width + stretch.x * length;
			streak_vertex->y = centre.y + half_width.y * width + stretch.y * length;
			streak_vertex->z = centre.z + half_width.z * width + stretch.z * length;
			streak_vertex->colour.r = 255;
			streak_vertex->colour.g = brightness;
			streak_vertex->colour.b = brightness;
			streak_vertex->colour.a = alpha;
			streak_vertex->u = 1.0f;
			streak_vertex->v = 0.0f;
			streak_vertex++;
			streak_vertex->x = centre.x - half_width.x * width + stretch.x * length;
			streak_vertex->y = centre.y - half_width.y * width + stretch.y * length;
			streak_vertex->z = centre.z - half_width.z * width + stretch.z * length;
			streak_vertex->colour.r = 255;
			streak_vertex->colour.g = brightness;
			streak_vertex->colour.b = brightness;
			streak_vertex->colour.a = alpha;
			streak_vertex->u = 1.0f;
			streak_vertex->v = 1.0f;
			streak_vertex++;
			streak_vertex->x = centre.x + half_width.x * width;
			streak_vertex->y = centre.y + half_width.y * width;
			streak_vertex->z = centre.z + half_width.z * width;
			streak_vertex->colour.r = 255;
			streak_vertex->colour.g = brightness;
			streak_vertex->colour.b = brightness;
			streak_vertex->colour.a = alpha;
			streak_vertex->u = 0.0f;
			streak_vertex->v = 0.0f;
			streak_vertex++;
			streak_vertex->x = centre.x - half_width.x * width + stretch.x * length;
			streak_vertex->y = centre.y - half_width.y * width + stretch.y * length;
			streak_vertex->z = centre.z - half_width.z * width + stretch.z * length;
			streak_vertex->colour.r = 255;
			streak_vertex->colour.g = brightness;
			streak_vertex->colour.b = brightness;
			streak_vertex->colour.a = alpha;
			streak_vertex->u = 1.0f;
			streak_vertex->v = 1.0f;
			streak_vertex++;
			streak_vertex->x = centre.x - half_width.x * width;
			streak_vertex->y = centre.y - half_width.y * width;
			streak_vertex->z = centre.z - half_width.z * width;
			streak_vertex->colour.r = 255;
			streak_vertex->colour.g = brightness;
			streak_vertex->colour.b = brightness;
			streak_vertex->colour.a = alpha;
			streak_vertex->u = 0.0f;
			streak_vertex->v = 1.0f;
			streak_vertex++;
			number_of_quads++;
		}
	}
	func_41e1a0(streak_buffers[streak_buffer_index]);
	streak_vertex = NULL;
	if (number_of_quads > 0)
	{
		func_4164e0(0, streak_buffers[streak_buffer_index], sizeof(STREAK_VERTEX));
		func_41de50(4, 0, number_of_quads * 2);
		streak_buffer_index++;
	}
	while (streak_buffer_index >= NUMBER_OF_STREAK_BUFFERS)
		streak_buffer_index -= NUMBER_OF_STREAK_BUFFERS;
}

