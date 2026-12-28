/* Draws the leaves of leaves.c: each leaf is a square that turns, one of 16 phases, with a quarter of the texture. File name and
   names are ours. Original range 0x470f60-0x4717d2. */

#include <stddef.h>
#include <rgb.h>
#include <vector.h>
#include <3dview.h>
#include <pshader.h>
#include <d3dwrap.h>

#define PI 3.14159265358979323846
#define NUMBER_OF_LEAF_BUFFERS 8
#define MAXIMUM_LEAF_VERTICES 768
#define LEAF_VERTEX_FORMAT 0x142				/* D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1 */
#define NUMBER_OF_LEAF_PHASES 16
#define LEAF_SIZE 0.12f
#define MIN(a, b) ((a) < (b) ? (a) : (b))

typedef struct
{
	float x;
	float y;
	float z;
	RGB_COLOUR colour;
	float u;
	float v;
} LEAF_VERTEX;

typedef struct
{
	VECTOR position;
	VECTOR velocity;
	VECTOR movement;
	int active;
	float data_34;
	float age;
	float size;
} LEAF;

/* The leaves of one area, or those behind the cars. */
typedef struct
{
	VECTOR data_0;
	VECTOR position;
	VECTOR width;
	VECTOR height;
	VECTOR length;
	LEAF *leaves;
	float time;
	float frame_time;
	float radius;
	float alpha;
	int visible;
	int number_of_leaves;
	int max_leaves;
	int number_of_active_leaves;
	int data_74;
	int first_leaf;
	void *texture;
} LEAF_SYSTEM;

typedef struct D3D_BUFFER D3D_BUFFER;

extern void add_device_functions(void (*release)(void), void (*restore)(void));
extern void set_d3d_alpha_fog_zbuffer(int a, int b, int c, int d);
extern void set_d3d_vertex_format(int vertex_format);
extern void set_d3d_stream(int stream, D3D_BUFFER *vertices, int vertex_size);
extern void set_d3d_render_state_without_flush(int state, int value);
extern void set_d3d_texture_without_flush(int stage, void *texture);
extern void set_d3d_sampler_state_without_flush(int stage, int state, unsigned int value);
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, int value);
extern void set_d3d_pipeline_type(int a);
extern void set_vertex_shader(int a);
extern void get_sin_cos_pair(float angle, float *sine, float *cosine);

void create_leaf_buffers(void);
void destroy_leaf_buffers(void);

D3D_BUFFER *leaf_buffers[NUMBER_OF_LEAF_BUFFERS];
LEAF_VERTEX *leaf_vertex;
int leaf_buffer_index = 0;

// FUNCTION: 0x470f60
void initialise_leaf_drawing(void)
{
	add_device_functions(destroy_leaf_buffers, create_leaf_buffers);
	create_leaf_buffers();
}

// FUNCTION: 0x470f80
void deinitialise_leaf_drawing(void)
{
	destroy_leaf_buffers();
}

// FUNCTION: 0x470f90
void create_leaf_buffers(void)
{
	int loop;

	leaf_buffer_index = 0;
	for (loop = 0; loop < NUMBER_OF_LEAF_BUFFERS; loop++)
		leaf_buffers[loop] = create_d3d_vertex_buffer(MAXIMUM_LEAF_VERTICES * sizeof(LEAF_VERTEX), 0x208, LEAF_VERTEX_FORMAT, 0);
}

// FUNCTION: 0x470fd0
void destroy_leaf_buffers(void)
{
	int loop;

	for (loop = 0; loop < NUMBER_OF_LEAF_BUFFERS; loop++)
		if (leaf_buffers[loop])
		{
			release_d3d_vertex_buffer(leaf_buffers[loop]);
			leaf_buffers[loop] = NULL;
		}
}

// source uncertain (docs/uncertain-matches.md): the order of the components
// FUNCTION: 0x471010
void draw_leaf_system(LEAF_SYSTEM *system)
{
	int number_of_quads;
	VECTOR position;
	float v;
	float angle;
	float sine;
	VECTOR corners_2[NUMBER_OF_LEAF_PHASES];
	VECTOR corners_3[NUMBER_OF_LEAF_PHASES];
	VECTOR view_position;
	int frame;
	VECTOR corners_1[NUMBER_OF_LEAF_PHASES];
	int loop;
	float system_alpha;
	VECTOR corner_4;
	VECTOR corners_4[NUMBER_OF_LEAF_PHASES];
	float cosine;

	if (!system->number_of_leaves)
		return;
	set_d3d_pipeline_type(1);
	set_d3d_vertex_format(LEAF_VERTEX_FORMAT);
	set_vertex_shader(-1);
	set_pixel_shader(-1);
	set_d3d_render_state_without_flush(0x16, 1);
	set_d3d_render_state_without_flush(0x88, 1);
	set_d3d_render_state_without_flush(0x1d, 0);
	set_d3d_render_state_without_flush(0x1b, 1);
	set_d3d_render_state_without_flush(0xf, 0);
	set_d3d_render_state_without_flush(0x7, 0);
	set_d3d_render_state_without_flush(0x91, 1);
	set_d3d_render_state_without_flush(0x93, 1);
	set_d3d_render_state_without_flush(0x92, 1);
	set_d3d_render_state_without_flush(0x94, 1);
	if (system->texture)
		set_d3d_texture_without_flush(0, system->texture);
	set_d3d_texture_stage_state_without_flush(0, 1, 4);
	set_d3d_texture_stage_state_without_flush(0, 2, 2);
	set_d3d_texture_stage_state_without_flush(0, 3, 0);
	set_d3d_texture_stage_state_without_flush(0, 4, 4);
	set_d3d_texture_stage_state_without_flush(0, 5, 2);
	set_d3d_texture_stage_state_without_flush(0, 6, 0);
	set_d3d_sampler_state_without_flush(0, 5, 2);
	set_d3d_sampler_state_without_flush(0, 6, 2);
	set_d3d_texture_stage_state_without_flush(1, 1, 1);
	set_d3d_texture_stage_state_without_flush(1, 4, 1);
	leaf_vertex = NULL;
	set_d3d_alpha_fog_zbuffer(1, 0, 1, 0);
	set_d3d_render_state_without_flush(0x13, 5);
	set_d3d_render_state_without_flush(0x14, 6);
	leaf_vertex = lock_d3d_vertex_buffer(leaf_buffers[leaf_buffer_index], 0, 0, 1);
	view_position = visual_3d_vp->position;
	number_of_quads = 0;
	for (loop = 0; loop < NUMBER_OF_LEAF_PHASES; loop++)
	{
		angle = loop * 0.5f + system->time * 2.0f;
		get_sin_cos_pair(angle, &sine, &cosine);
		corners_1[loop].x = sine * LEAF_SIZE;
		corners_1[loop].y = 0.0f;
		corners_1[loop].z = cosine * LEAF_SIZE;
		corners_1[loop].w = 0.0f;
		get_sin_cos_pair(angle + (float)(PI / 2.0), &sine, &cosine);
		corners_2[loop].x = sine * LEAF_SIZE;
		corners_2[loop].y = 0.0f;
		corners_2[loop].z = cosine * LEAF_SIZE;
		corners_2[loop].w = 0.0f;
		get_sin_cos_pair(angle + (float)PI, &sine, &cosine);
		corners_3[loop].x = sine * LEAF_SIZE;
		corners_3[loop].y = 0.0f;
		corners_3[loop].z = cosine * LEAF_SIZE;
		corners_3[loop].w = 0.0f;
		get_sin_cos_pair(angle + (float)(PI * 1.5), &sine, &cosine);
		corners_4[loop].x = sine * LEAF_SIZE;
		corners_4[loop].y = 0.0f;
		corners_4[loop].z = cosine * LEAF_SIZE;
		corners_4[loop].w = 0.0f;
		corners_1[loop].y = corners_1[loop].y + sine * LEAF_SIZE;
		corners_2[loop].y += sine * LEAF_SIZE;
		corners_3[loop].y += -sine * LEAF_SIZE;
		corners_4[loop].y = corners_4[loop].y + -sine * LEAF_SIZE;
	}
	system_alpha = system->alpha;
	for (loop = 0; loop < system->number_of_leaves; loop++)
	{
		if (system->leaves[loop].active == 1)
		{
			VECTOR corner_3;
			LEAF *leaf;
			VECTOR corner_1;
			VECTOR corner_2;
			float u;
			unsigned char alpha;

			frame = loop & (NUMBER_OF_LEAF_PHASES - 1);
			if (loop & 1)
			{
				if (loop & 2)
				{
					u = 0.0f;
					v = 0.0f;
				}
				else
				{
					u = 0.5f;
					v = 0.0f;
				}
			}
			else
			{
				if (loop & 2)
				{
					u = 0.0f;
					v = 0.5f;
				}
				else
				{
					u = 0.5f;
					v = 0.5f;
				}
			}
			leaf = &system->leaves[loop];
			position = system->leaves[loop].position;
			alpha = system_alpha * 255.0f * MIN(1.0f, leaf->age * 1.6f);
			position.x = position.x - view_position.x;
			position.y -= view_position.y;
			position.z = position.z - view_position.z;
			position.w -= view_position.w;
			corner_1.w = position.w + corners_1[frame].w;
			corner_1.x = position.x + corners_1[frame].x;
			corner_1.y = position.y + corners_1[frame].y;
			corner_1.z = position.z + corners_1[frame].z;
			corner_2.w = position.w + corners_2[frame].w;
			corner_2.x = position.x + corners_2[frame].x;
			corner_2.y = position.y + corners_2[frame].y;
			corner_2.z = position.z + corners_2[frame].z;
			corner_3.w = position.w + corners_3[frame].w;
			corner_3.x = position.x + corners_3[frame].x;
			corner_3.y = position.y + corners_3[frame].y;
			corner_3.z = position.z + corners_3[frame].z;
			corner_4.w = position.w + corners_4[frame].w;
			corner_4.x = position.x + corners_4[frame].x;
			corner_4.y = position.y + corners_4[frame].y;
			corner_4.z = position.z + corners_4[frame].z;
			leaf_vertex->x = corner_1.x;
			leaf_vertex->y = corner_1.y;
			leaf_vertex->z = corner_1.z;
			leaf_vertex->colour.r = 0xcd;
			leaf_vertex->colour.g = 0xcd;
			leaf_vertex->colour.b = 0xcd;
			leaf_vertex->colour.a = alpha;
			leaf_vertex->u = u;
			leaf_vertex->v = v;
			leaf_vertex++;
			leaf_vertex->x = corner_2.x;
			leaf_vertex->y = corner_2.y;
			leaf_vertex->z = corner_2.z;
			leaf_vertex->colour.r = 0xcd;
			leaf_vertex->colour.g = 0xcd;
			leaf_vertex->colour.b = 0xcd;
			leaf_vertex->colour.a = alpha;
			leaf_vertex->u = u + 0.5f;
			leaf_vertex->v = v;
			leaf_vertex++;
			leaf_vertex->x = corner_3.x;
			leaf_vertex->y = corner_3.y;
			leaf_vertex->z = corner_3.z;
			leaf_vertex->colour.r = 0xcd;
			leaf_vertex->colour.g = 0xcd;
			leaf_vertex->colour.b = 0xcd;
			leaf_vertex->colour.a = alpha;
			leaf_vertex->u = u + 0.5f;
			leaf_vertex->v = v + 0.5f;
			leaf_vertex++;
			leaf_vertex->x = corner_1.x;
			leaf_vertex->y = corner_1.y;
			leaf_vertex->z = corner_1.z;
			leaf_vertex->colour.r = 0xcd;
			leaf_vertex->colour.g = 0xcd;
			leaf_vertex->colour.b = 0xcd;
			leaf_vertex->colour.a = alpha;
			leaf_vertex->u = u;
			leaf_vertex->v = v;
			leaf_vertex++;
			leaf_vertex->x = corner_3.x;
			leaf_vertex->y = corner_3.y;
			leaf_vertex->z = corner_3.z;
			leaf_vertex->colour.r = 0xcd;
			leaf_vertex->colour.g = 0xcd;
			leaf_vertex->colour.b = 0xcd;
			leaf_vertex->colour.a = alpha;
			leaf_vertex->u = u + 0.5f;
			leaf_vertex->v = v + 0.5f;
			leaf_vertex++;
			leaf_vertex->x = corner_4.x;
			leaf_vertex->y = corner_4.y;
			leaf_vertex->z = corner_4.z;
			leaf_vertex->colour.r = 0xcd;
			leaf_vertex->colour.g = 0xcd;
			leaf_vertex->colour.b = 0xcd;
			leaf_vertex->colour.a = alpha;
			leaf_vertex->u = u;
			leaf_vertex->v = v + 0.5f;
			leaf_vertex++;
			number_of_quads++;
		}
	}
	unlock_d3d_vertex_buffer(leaf_buffers[leaf_buffer_index]);
	leaf_vertex = NULL;
	if (number_of_quads > 0)
	{
		set_d3d_stream(0, leaf_buffers[leaf_buffer_index], sizeof(LEAF_VERTEX));
		draw_d3d_primitives(4, 0, number_of_quads * 2);
		leaf_buffer_index++;
	}
	while (leaf_buffer_index >= NUMBER_OF_LEAF_BUFFERS)
		leaf_buffer_index -= NUMBER_OF_LEAF_BUFFERS;
}
