/* \modules5\effects\pc: draws particles as quads stretched along their velocity. The exe has no path for this file; it sits
   between 3dpartr.c and the playlist, all names are ours. */

#include <stddef.h>
#include <vector.h>
#include <3dview.h>
#include <rgb.h>
#include <streak.h>
#include <pshader.h>
#include <d3dwrap.h>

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

typedef struct D3D_BUFFER D3D_BUFFER;

extern void add_device_functions(void (*release)(void), void (*restore)(void));
extern void set_d3d_alpha_fog_zbuffer(int a, int b, int c, int d);
extern void set_d3d_vertex_format(int vertex_format);
extern void set_d3d_stream(int stream, D3D_BUFFER *vertices, int vertex_size);
extern void set_d3d_render_state_without_flush(int state, int fade);
extern void set_d3d_texture_without_flush(int stage, void *texture);
extern void set_d3d_sampler_state_without_flush(int stage, int state, unsigned int fade);
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, int fade);
extern void set_d3d_pipeline_type(int a);
extern void set_vertex_shader(int a);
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
	add_device_functions(destroy_streak_buffers, create_streak_buffers);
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
		streak_buffers[loop] = create_d3d_vertex_buffer(MAXIMUM_STREAK_VERTICES * sizeof(STREAK_VERTEX), 0x208, STREAK_VERTEX_FORMAT, 0);
}

// FUNCTION: 0x471850
void destroy_streak_buffers(void)
{
	int loop;

	for (loop = 0; loop < NUMBER_OF_STREAK_BUFFERS; loop++)
		if (streak_buffers[loop])
		{
			release_d3d_vertex_buffer(streak_buffers[loop]);
			streak_buffers[loop] = NULL;
		}
}

/* source uncertain: which scope each local is in, the nested block and the particle pointer were found by a search over stack slots
   (docs/uncertain-matches.md) */
// FUNCTION: 0x471890
void draw_streaks(STREAK_SYSTEM *system)
{
	unsigned char alpha;
	float centre_y;
	VECTOR view_position;
	float centre_x;
	unsigned char brightness;
	float centre_z;
	int loop;
	int number_of_quads;

	set_d3d_pipeline_type(1);
	set_d3d_vertex_format(STREAK_VERTEX_FORMAT);
	set_vertex_shader(-1);
	set_pixel_shader(-1);
	view_position = visual_3d_vp->position;
	set_d3d_render_state_without_flush(0x16, 1);
	set_d3d_render_state_without_flush(0x88, 1);
	set_d3d_render_state_without_flush(0x1d, 0);
	set_d3d_render_state_without_flush(0x1b, 1);
	set_d3d_render_state_without_flush(0xf, 0);
	set_d3d_render_state_without_flush(0x13, 5);
	set_d3d_render_state_without_flush(0x14, 1);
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
	streak_vertex = NULL;
	set_d3d_alpha_fog_zbuffer(1, 0, 1, 0);
	set_d3d_render_state_without_flush(0x13, 5);
	set_d3d_render_state_without_flush(0x14, 2);
	streak_vertex = lock_d3d_vertex_buffer(streak_buffers[streak_buffer_index], 0, 0, 1);
	number_of_quads = 0;
	for (loop = 0; loop < system->number_of_particles; loop++)
	{
		VECTOR position;
		int faded_alpha;
		VECTOR direction;
		float length;

		if (system->particles[loop].active == 1)
		{
			VECTOR velocity;
			STREAK_PARTICLE *particle;
			float age;
			float side_x;
			float fade;
			float stretch_x;
			float side_y;
			float side_z;
			float width;
			float stretch_y;
			float stretch_z;

			position = system->particles[loop].position;
			velocity = system->particles[loop].stretch;
			age = system->particles[loop].age * 0.6f;
			fade = MIN(1.0f, age) * 128.0f;
			faded_alpha = (unsigned char)fade;
			faded_alpha = 128 - faded_alpha;
			alpha = faded_alpha;
			{
				VECTOR side;

				particle = &system->particles[loop];
				brightness = particle->brightness * 255.0f;
				centre_x = position.x - view_position.x;
				centre_y = position.y - view_position.y;
				centre_z = position.z - view_position.z;
				stretch_x = velocity.x;
				stretch_y = velocity.y;
				stretch_z = velocity.z;
				direction.x = centre_x;
				direction.y = centre_y;
				direction.z = centre_z;
				direction.w = position.w - view_position.w;
				vector_xyz_safe_normalise_function(&direction, &direction);
				vector_xyz_safe_normalise_function(&velocity, &velocity);
				vector_xyz_cross_product_function(&side, &velocity, &direction);
				side_x = side.x;
				side_y = side.y;
				side_z = side.z;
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
				streak_vertex->x = centre_x + side_x * width;
				streak_vertex->y = centre_y + side_y * width;
				streak_vertex->z = centre_z + side_z * width;
				streak_vertex->colour.r = 255;
				streak_vertex->colour.g = brightness;
				streak_vertex->colour.b = brightness;
				streak_vertex->colour.a = alpha;
				streak_vertex->u = 0.0f;
				streak_vertex->v = 0.0f;
				streak_vertex++;
				streak_vertex->x = centre_x + side_x * width + stretch_x * length;
				streak_vertex->y = centre_y + side_y * width + stretch_y * length;
				streak_vertex->z = centre_z + side_z * width + stretch_z * length;
				streak_vertex->colour.r = 255;
				streak_vertex->colour.g = brightness;
				streak_vertex->colour.b = brightness;
				streak_vertex->colour.a = alpha;
				streak_vertex->u = 1.0f;
				streak_vertex->v = 0.0f;
				streak_vertex++;
				streak_vertex->x = centre_x - side_x * width + stretch_x * length;
				streak_vertex->y = centre_y - side_y * width + stretch_y * length;
				streak_vertex->z = centre_z - side_z * width + stretch_z * length;
				streak_vertex->colour.r = 255;
				streak_vertex->colour.g = brightness;
				streak_vertex->colour.b = brightness;
				streak_vertex->colour.a = alpha;
				streak_vertex->u = 1.0f;
				streak_vertex->v = 1.0f;
				streak_vertex++;
				streak_vertex->x = centre_x + side_x * width;
				streak_vertex->y = centre_y + side_y * width;
				streak_vertex->z = centre_z + side_z * width;
				streak_vertex->colour.r = 255;
				streak_vertex->colour.g = brightness;
				streak_vertex->colour.b = brightness;
				streak_vertex->colour.a = alpha;
				streak_vertex->u = 0.0f;
				streak_vertex->v = 0.0f;
				streak_vertex++;
				streak_vertex->x = centre_x - side_x * width + stretch_x * length;
				streak_vertex->y = centre_y - side_y * width + stretch_y * length;
				streak_vertex->z = centre_z - side_z * width + stretch_z * length;
				streak_vertex->colour.r = 255;
				streak_vertex->colour.g = brightness;
				streak_vertex->colour.b = brightness;
				streak_vertex->colour.a = alpha;
				streak_vertex->u = 1.0f;
				streak_vertex->v = 1.0f;
				streak_vertex++;
				streak_vertex->x = centre_x - side_x * width;
				streak_vertex->y = centre_y - side_y * width;
				streak_vertex->z = centre_z - side_z * width;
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
	}
	unlock_d3d_vertex_buffer(streak_buffers[streak_buffer_index]);
	streak_vertex = NULL;
	if (number_of_quads > 0)
	{
		set_d3d_stream(0, streak_buffers[streak_buffer_index], sizeof(STREAK_VERTEX));
		draw_d3d_primitives(4, 0, number_of_quads * 2);
		streak_buffer_index++;
	}
	while (streak_buffer_index >= NUMBER_OF_STREAK_BUFFERS)
		streak_buffer_index -= NUMBER_OF_STREAK_BUFFERS;
}

