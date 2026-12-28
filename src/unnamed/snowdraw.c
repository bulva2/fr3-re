/* Draws the snow of snow.c: each particle is a square of 6 screen vertices. File name and names are ours. Original range
   0x470910-0x470f5f. */

#include <stddef.h>
#include <rgb.h>
#include <vector.h>
#include <3dview.h>
#include <pshader.h>
#include <d3dwrap.h>
#include <clip.h>
#include <ui_sys.h>

#define NUMBER_OF_SNOW_BUFFERS 8
#define MAXIMUM_SNOW_VERTICES 3600
#define SNOW_VERTEX_FORMAT 0x144				/* D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1 */
#define SNOW_SIZE 0.12f
#define MIN(a, b) ((a) < (b) ? (a) : (b))

typedef struct
{
	float x;
	float y;
	float z;
	float rhw;
	RGB_COLOUR colour;
	float u;
	float v;
} SNOW_VERTEX;

typedef struct
{
	VECTOR position;
	VECTOR velocity;
	float ground_height;
	float age;
	float size;
} SNOW_PARTICLE;

/* The snow around one player. */
typedef struct
{
	SNOW_PARTICLE *particles;
	VECTOR velocity;
	int data_14;
	int number_of_particles;
	VECTOR position;
	void *texture;
} SNOW_SYSTEM;

typedef struct D3D_BUFFER D3D_BUFFER;

extern double depth_multiplier;
extern double depth_add;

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
extern VECTOR get_position_3d_view_position(VECTOR position);

void create_snow_buffers(void);
void destroy_snow_buffers(void);

D3D_BUFFER *snow_buffers[NUMBER_OF_SNOW_BUFFERS];
SNOW_VERTEX *snow_vertex;
int snow_buffer_index = 0;

// FUNCTION: 0x470910
void initialise_snow_renderer(void)
{
	add_device_functions(destroy_snow_buffers, create_snow_buffers);
	create_snow_buffers();
}

// FUNCTION: 0x470930
void deinitialise_snow_renderer(void)
{
	destroy_snow_buffers();
}

// FUNCTION: 0x470940
void create_snow_buffers(void)
{
	int loop;

	snow_buffer_index = 0;
	for (loop = 0; loop < NUMBER_OF_SNOW_BUFFERS; loop++)
		snow_buffers[loop] = create_d3d_vertex_buffer(MAXIMUM_SNOW_VERTICES * sizeof(SNOW_VERTEX), 0x208, SNOW_VERTEX_FORMAT, 0);
}

// FUNCTION: 0x470980
void destroy_snow_buffers(void)
{
	int loop;

	for (loop = 0; loop < NUMBER_OF_SNOW_BUFFERS; loop++)
		if (snow_buffers[loop])
		{
			release_d3d_vertex_buffer(snow_buffers[loop]);
			snow_buffers[loop] = NULL;
		}
}

// FUNCTION: 0x4709c0
void draw_snow(SNOW_SYSTEM *snow)
{
	float centre_y;
	int number_of_quads;
	int loop;
	float centre_x;

	if (!snow->texture)
		return;
	set_d3d_pipeline_type(1);
	set_d3d_vertex_format(SNOW_VERTEX_FORMAT);
	set_vertex_shader(-1);
	set_pixel_shader(-1);
	set_d3d_render_state_without_flush(0x16, 1);
	set_d3d_render_state_without_flush(0x88, 1);
	set_d3d_render_state_without_flush(0x1d, 0);
	set_d3d_render_state_without_flush(0x1b, 1);
	set_d3d_render_state_without_flush(0xf, 0);
	set_d3d_render_state_without_flush(0x13, 5);
	set_d3d_render_state_without_flush(0x14, 6);
	set_d3d_render_state_without_flush(0x7, 0);
	set_d3d_render_state_without_flush(0x91, 1);
	set_d3d_render_state_without_flush(0x93, 1);
	set_d3d_render_state_without_flush(0x92, 1);
	set_d3d_render_state_without_flush(0x94, 1);
	set_d3d_texture_without_flush(0, snow->texture);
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
	centre_x = ui_viewport.x1 + (ui_viewport.x2 - ui_viewport.x1) * 0.5f;
	centre_y = ui_viewport.y1 + (ui_viewport.y2 - ui_viewport.y1) * 0.5f;
	snow_vertex = NULL;
	set_d3d_alpha_fog_zbuffer(1, 0, 1, 0);
	set_d3d_render_state_without_flush(0x13, 5);
	set_d3d_render_state_without_flush(0x14, 6);
	snow_vertex = lock_d3d_vertex_buffer(snow_buffers[snow_buffer_index], 0, 0, 1);
	number_of_quads = 0;
	for (loop = 0; loop < snow->number_of_particles; loop++)
	{
		float sine;
		float u1;
		float rhw;
		VECTOR position;
		float size;
		unsigned char alpha;
		float v1;
		float v2;
		float x;
		float cosine;
		VECTOR *view_position;
		float z;
		float y;
		float u2;

		u1 = 0.0f;
		v1 = 0.0f;
		u2 = 1.0f;
		v2 = 1.0f;
		position = snow->particles[loop].position;
		alpha = MIN(snow->particles[loop].size, snow->particles[loop].age * 1.2f) * 255.0f;
		position = get_position_3d_view_position(position);
		view_position = &position;
		position.w = SNOW_SIZE;
		if (position.z == 0.0f)
			position.z = 0.001f;
		rhw = 1.0f / view_position->z;
		x = active_3d_environment->width_factor * view_position->x * rhw + centre_x;
		y = centre_y - active_3d_environment->height_factor * view_position->y * rhw;
		size = active_3d_environment->height_factor * SNOW_SIZE * rhw;
		if (view_position->z < clip_hither || x + size < ui_viewport.x1 || x - size > ui_viewport.x2 || y + size < ui_viewport.y1 ||
			y - size > ui_viewport.y2)
			continue;
		cosine = size;
		sine = 0;			/* the rotation is never used, as in 3dpartr.c */
		z = rhw * depth_multiplier + (float)depth_add;
		snow_vertex->x = x - cosine - sine;
		snow_vertex->y = y - cosine + sine;
		snow_vertex->z = z;
		snow_vertex->rhw = rhw;
		snow_vertex->colour.r = 0xff;
		snow_vertex->colour.g = 0xff;
		snow_vertex->colour.b = 0xff;
		snow_vertex->colour.a = alpha;
		snow_vertex->u = u1;
		snow_vertex->v = v1;
		snow_vertex++;
		snow_vertex->x = x + cosine - sine;
		snow_vertex->y = y - cosine - sine;
		snow_vertex->z = z;
		snow_vertex->rhw = rhw;
		snow_vertex->colour.r = 0xff;
		snow_vertex->colour.g = 0xff;
		snow_vertex->colour.b = 0xff;
		snow_vertex->colour.a = alpha;
		snow_vertex->u = u2;
		snow_vertex->v = v1;
		snow_vertex++;
		snow_vertex->x = x + cosine + sine;
		snow_vertex->y = y + cosine - sine;
		snow_vertex->z = z;
		snow_vertex->rhw = rhw;
		snow_vertex->colour.r = 0xff;
		snow_vertex->colour.g = 0xff;
		snow_vertex->colour.b = 0xff;
		snow_vertex->colour.a = alpha;
		snow_vertex->u = u2;
		snow_vertex->v = v2;
		snow_vertex++;
		snow_vertex->x = x - cosine + sine;
		snow_vertex->y = y + cosine + sine;
		snow_vertex->z = z;
		snow_vertex->rhw = rhw;
		snow_vertex->colour.r = 0xff;
		snow_vertex->colour.g = 0xff;
		snow_vertex->colour.b = 0xff;
		snow_vertex->colour.a = alpha;
		snow_vertex->u = u1;
		snow_vertex->v = v2;
		snow_vertex++;
		snow_vertex->x = x - cosine - sine;
		snow_vertex->y = y - cosine + sine;
		snow_vertex->z = z;
		snow_vertex->rhw = rhw;
		snow_vertex->colour.r = 0xff;
		snow_vertex->colour.g = 0xff;
		snow_vertex->colour.b = 0xff;
		snow_vertex->colour.a = alpha;
		snow_vertex->u = u1;
		snow_vertex->v = v1;
		snow_vertex++;
		snow_vertex->x = x + cosine + sine;
		snow_vertex->y = y + cosine - sine;
		snow_vertex->z = z;
		snow_vertex->rhw = rhw;
		snow_vertex->colour.r = 0xff;
		snow_vertex->colour.g = 0xff;
		snow_vertex->colour.b = 0xff;
		snow_vertex->colour.a = alpha;
		snow_vertex->u = u2;
		snow_vertex->v = v2;
		snow_vertex++;
		number_of_quads++;
	}
	unlock_d3d_vertex_buffer(snow_buffers[snow_buffer_index]);
	snow_vertex = NULL;
	if (number_of_quads)
	{
		set_d3d_stream(0, snow_buffers[snow_buffer_index], sizeof(SNOW_VERTEX));
		draw_d3d_primitives(4, 0, number_of_quads * 2);
	}
	snow_buffer_index++;
	while (snow_buffer_index >= NUMBER_OF_SNOW_BUFFERS)
		snow_buffer_index -= NUMBER_OF_SNOW_BUFFERS;
}
