/* \modules5\effects\pc\3dpartr.c: draws the particles of partemit.c. The emitters and the particles are sorted by their distance, the
   particles in a list for each blend mode; each particle is a square of 6 screen vertices. Names are ours. Original range
   0x46f960-0x470907. */

#include <stddef.h>
#include <math.h>
#include <debug.h>
#include <memalloc.h>
#include <safemem.h>
#include <rgb.h>
#include <vector.h>
#include <partemit.h>
#include <3dview.h>
#include <pshader.h>
#include <d3dwrap.h>
#include <clip.h>
#include <ui_sys.h>

#define NUMBER_OF_PARTICLE_BUFFERS 16
#define MAXIMUM_PARTICLE_VERTICES 9000
#define PARTICLE_VERTEX_FORMAT 0x144			/* D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1 */
#define MAXIMUM_RENDER_PARTICLES 512
#define MAXIMUM_RENDER_EMITTERS 128
#define NUMBER_OF_PARTICLE_BLENDS 4
#define MINIMUM_PARTICLE_ALPHA 8
#define VECTOR_COPY(d, s) ((d).x = (s).x, (d).y = (s).y, (d).z = (s).z, (d).w = (s).w)
/* a colour's four bytes in a vector, first as integers, then converted in place */
#define COLOUR_INT(x) (*(int *)&(x))
#define UNPACK_COLOUR(v, c) \
	COLOUR_INT((v).x) = (c) & 0xff; \
	COLOUR_INT((v).y) = ((c) >> 8) & 0xff; \
	COLOUR_INT((v).z) = ((c) >> 16) & 0xff; \
	COLOUR_INT((v).w) = ((c) >> 24) & 0xff
#define CONVERT_COLOUR_TO_FLOAT(v) \
	(v).x = (float)COLOUR_INT((v).x); \
	(v).y = (float)COLOUR_INT((v).y); \
	(v).z = (float)COLOUR_INT((v).z); \
	(v).w = (float)COLOUR_INT((v).w)
#define CONVERT_COLOUR_TO_INT(v) \
	COLOUR_INT((v).x) = (int)(v).x; \
	COLOUR_INT((v).y) = (int)(v).y; \
	COLOUR_INT((v).z) = (int)(v).z; \
	COLOUR_INT((v).w) = (int)(v).w
#define PACK_COLOUR(v) \
	((COLOUR_INT((v).x) & 0xff) | (COLOUR_INT((v).y) & 0xff) << 8 | (COLOUR_INT((v).z) & 0xff) << 16 | (COLOUR_INT((v).w) & 0xff) << 24)
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

typedef enum
{
	PARTICLE_BLEND_NORMAL,
	PARTICLE_BLEND_1,
	PARTICLE_BLEND_2,
	PARTICLE_BLEND_3
} PARTICLE_BLEND_TYPES;

typedef struct D3D_BUFFER D3D_BUFFER;
typedef float (*PARTICLE_ANIM_FUNCTION)(float interpolant);

typedef struct
{
	float x;
	float y;
	float z;
	float rhw;
	RGB_COLOUR colour;
	float u;
	float v;
} PARTICLE_VERTEX;

typedef struct RENDER_PARTICLE
{
	VECTOR position;				/* in view space; w is the size */
	RGB_COLOUR colour;
	short texture_slot;
	short visible;
	struct RENDER_PARTICLE *succ;
	struct RENDER_PARTICLE *pred;
} RENDER_PARTICLE;

typedef struct
{
	RENDER_PARTICLE *head;
	RENDER_PARTICLE *tail;
} RENDER_PARTICLE_LIST;

typedef struct RENDER_EMITTER
{
	PARTICLE *particles;
	float z;
	struct RENDER_EMITTER *succ;
	struct RENDER_EMITTER *pred;
} RENDER_EMITTER;

extern PARTICLE_ANIM_FUNCTION particle_anim_functions[];
extern double depth_multiplier;
extern double depth_add;

extern PARTICLE_EMITTER *get_first_particle_emitter(void);
extern VECTOR get_position_3d_view_position(VECTOR position);
extern int is_3d_sphere_visible(VECTOR position, float radius);
extern void vector_xyzw_interpolate_function(VECTOR *result, VECTOR *a, VECTOR *b, float interpolant);
extern void *get_particle_texture_slot_texture(int texture_slot);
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

void create_particle_buffers(void);
void destroy_particle_buffers(void);
void sort_render_particles(void);
void draw_render_particles(void);

int particle_renderer_initialised = 0;
MEMORY_POOL particle_render_pool = NO_MEMORY_POOL;
int particle_buffer_index = 0;
int number_of_render_particles = 0;
RENDER_PARTICLE *render_particles = NULL;
int number_of_render_emitters = 0;
RENDER_EMITTER *render_emitters = NULL;
D3D_BUFFER *particle_buffers[NUMBER_OF_PARTICLE_BUFFERS];
RENDER_PARTICLE_LIST particle_lists[NUMBER_OF_PARTICLE_BLENDS];

// FUNCTION: 0x46f960
void initialise_particle_renderer(void)
{
	int loop;

	particle_render_pool = create_memory_pool("Particle Render");
	number_of_render_particles = 0;
	render_particles = safe_malloc_aligned_memory(particle_render_pool, MAXIMUM_RENDER_PARTICLES * sizeof(RENDER_PARTICLE), 0x80);
	number_of_render_emitters = 0;
	render_emitters = safe_malloc_aligned_memory(particle_render_pool, MAXIMUM_RENDER_EMITTERS * sizeof(RENDER_EMITTER), 0x80);
	create_particle_buffers();
	for (loop = 0; loop < NUMBER_OF_PARTICLE_BLENDS; loop++)
	{
		particle_lists[loop].head = NULL;
		particle_lists[loop].tail = NULL;
	}
	add_device_functions(destroy_particle_buffers, create_particle_buffers);
	particle_renderer_initialised = 1;
}

// FUNCTION: 0x46f9f0
void deinitialise_particle_renderer(void)
{
	safe_free(particle_render_pool, render_particles);
	render_particles = NULL;
	safe_free(particle_render_pool, render_emitters);
	render_emitters = NULL;
	destroy_particle_buffers();
}

// FUNCTION: 0x46fa30
void create_particle_buffers(void)
{
	int loop;

	for (loop = 0; loop < NUMBER_OF_PARTICLE_BUFFERS; loop++)
	{
		particle_buffers[loop] = create_d3d_vertex_buffer(MAXIMUM_PARTICLE_VERTICES * sizeof(PARTICLE_VERTEX), 0x208, PARTICLE_VERTEX_FORMAT, 0);
		if (!particle_buffers[loop])
		{
#line 256 "\modules5\effects\pc\3dpartr.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Failed to create vertex buffer for particle system");
		}
	}
}

// FUNCTION: 0x46faa0
void destroy_particle_buffers(void)
{
	int loop;

	for (loop = 0; loop < NUMBER_OF_PARTICLE_BUFFERS; loop++)
		if (particle_buffers[loop])
		{
			release_d3d_vertex_buffer(particle_buffers[loop]);
			particle_buffers[loop] = NULL;
		}
}

/* Puts the visible particles in the lists. Each new entry is searched for from the last one, since neighbours are near each other. */
// FUNCTION: 0x46fae0
void sort_render_particles(void)
{
	PARTICLE_EMITTER *emitter;
	VECTOR emitter_position;
	int loop;
	float fade_interpolant;
	VECTOR end_colour;
	RENDER_PARTICLE *last_inserted[NUMBER_OF_PARTICLE_BLENDS];
	RENDER_EMITTER *current = NULL;
	RENDER_EMITTER *last = NULL;
	RENDER_EMITTER *first = NULL;
	RENDER_EMITTER *entry;
	VECTOR fade_colour;

	number_of_render_emitters = 0;
	for (emitter = get_first_particle_emitter(); emitter; emitter = emitter->succ)
	{
		emitter_position = get_position_3d_view_position(emitter->centre);
		if (is_3d_sphere_visible(emitter_position, emitter->radius) && number_of_render_emitters < MAXIMUM_RENDER_EMITTERS)
		{
			RENDER_EMITTER *new_emitter = &render_emitters[number_of_render_emitters];
			float z = emitter_position.z;

			new_emitter->particles = emitter->particles;
			number_of_render_emitters++;
			new_emitter->z = z;
			if (first == NULL)
			{
				first = new_emitter;
				last = new_emitter;
				new_emitter->succ = NULL;
				new_emitter->pred = NULL;
			}
			else if (current->z < emitter_position.z)
			{
				current = current->succ;
				while (current && current->z < z)
					current = current->succ;
				if (current == NULL)
				{
					new_emitter->succ = NULL;
					new_emitter->pred = last;
					last->succ = new_emitter;
					last = new_emitter;
				}
				else
				{
					new_emitter->pred = current;
					new_emitter->succ = current->succ;
					if (new_emitter->succ)
					{
						new_emitter->succ->pred = new_emitter;
						current->succ = new_emitter;
					}
					else
					{
						last = new_emitter;
						current->succ = new_emitter;
					}
				}
			}
			else
			{
				current = current->pred;
				while (current && current->z > z)
					current = current->pred;
				if (current == NULL)
				{
					new_emitter->pred = NULL;
					new_emitter->succ = first;
					first->pred = new_emitter;
					first = new_emitter;
				}
				else
				{
					new_emitter->pred = current;
					new_emitter->succ = current->succ;
					if (new_emitter->succ)
					{
						new_emitter->succ->pred = new_emitter;
						current->succ = new_emitter;
					}
					else
					{
						last = new_emitter;
						current->succ = new_emitter;
					}
				}
			}
			current = new_emitter;
		}
	}
	number_of_render_particles = 0;
	for (loop = 0; loop < NUMBER_OF_PARTICLE_BLENDS; loop++)
	{
		particle_lists[loop].head = NULL;
		particle_lists[loop].tail = NULL;
		last_inserted[loop] = NULL;
	}
	for (entry = first; entry; entry = entry->succ)
	{
		PARTICLE *particle;
		float colour_interpolant;

		particle = entry->particles;
		while (particle)
		{
			if (number_of_render_particles < MAXIMUM_RENDER_PARTICLES)
			{
				float limited;
				RENDER_PARTICLE *new_particle = &render_particles[number_of_render_particles];
				float particle_width;
				RENDER_PARTICLE *current;
				VECTOR colour;
				float z;
				float fade_width;
				VECTOR position;
				float width;
				float fade;
				int blend = particle->blend;

				position = get_position_3d_view_position(particle->position);
				position.w = particle->size;
				z = position.z;
				new_particle->position = position;
				new_particle->texture_slot = particle->texture_slot;
				width = (float)ceil(ui_viewport.x2 - ui_viewport.x1);
				fade_width = width * 0.75f;
				particle_width = particle->size * 2.0f * active_3d_environment->width_factor / position.z;
				if (particle->animation.colour_change || particle->animation.fade)
				{
					unsigned int packed;
					VECTOR start_colour;

					colour_interpolant = particle_anim_functions[particle->animation.colour_change](particle->interpolant);
					fade_interpolant = particle_anim_functions[particle->animation.fade](particle->interpolant);
					packed = *(unsigned int *)&particle->start_colour;
					UNPACK_COLOUR(start_colour, packed);
					packed = *(unsigned int *)&particle->end_colour;
					UNPACK_COLOUR(end_colour, packed);
					CONVERT_COLOUR_TO_FLOAT(start_colour);
					CONVERT_COLOUR_TO_FLOAT(end_colour);
					VECTOR_COPY(colour, start_colour);
					VECTOR_COPY(fade_colour, start_colour);
					vector_xyzw_interpolate_function(&colour, &start_colour, &end_colour, colour_interpolant);
					vector_xyzw_interpolate_function(&fade_colour, &start_colour, &end_colour, fade_interpolant);
					colour.w = fade_colour.w;
					CONVERT_COLOUR_TO_INT(colour);
					*(int *)&new_particle->colour = ((COLOUR_INT(colour.w) & 0xff) << 24 | (((COLOUR_INT(colour.y) & 0xff) << 8 | (COLOUR_INT(colour.x) & 0xff)) | (COLOUR_INT(colour.z) & 0xff) << 16));
				}
				else
					*(int *)&new_particle->colour = *(int *)&particle->start_colour;
				if (particle_width > width)
				{
					particle = particle->succ;
					continue;
				}
				if (particle_width > fade_width)
				{
					fade = (width - particle_width) / (width - fade_width);
					new_particle->colour.a = new_particle->colour.a * fade;
				}
				if (particle_effects[particle->type->type.index].fade_distance != 0.0f && z < particle_effects[particle->type->type.index].fade_distance)
				{
					fade = z * particle_effects[particle->type->type.index].inverse_fade_distance;
					if (fade < 0.0f)
						limited = 0.0f;
					else
						limited = fade > 1.0f ? 1.0f : fade;
					new_particle->colour.a = new_particle->colour.a * limited;
				}
				if (new_particle->colour.a < MINIMUM_PARTICLE_ALPHA)
				{
					particle = particle->succ;
					continue;
				}
				if (last_inserted[blend])
				{
					current = last_inserted[blend];
					if (z < current->position.z)
					{
						current = current->succ;
						while (current && z < current->position.z)
							current = current->succ;
						if (current)
							current = current->pred;
						else
							current = particle_lists[blend].tail;
					}
					else
					{
						current = current->pred;
						while (current && z > current->position.z)
							current = current->pred;
					}
					if (current)
					{
						new_particle->pred = current;
						new_particle->succ = current->succ;
						if (current->succ)
							current->succ->pred = new_particle;
						else
							particle_lists[blend].tail = new_particle;
						current->succ = new_particle;
					}
					else
					{
						new_particle->pred = NULL;
						new_particle->succ = particle_lists[blend].head;
						if (particle_lists[blend].head)
						{
							new_particle->succ->pred = new_particle;
							particle_lists[blend].head = new_particle;
						}
						else
						{
							particle_lists[blend].head = new_particle;
							particle_lists[blend].tail = new_particle;
						}
					}
				}
				else
				{
					new_particle->pred = NULL;
					new_particle->succ = NULL;
					particle_lists[blend].head = new_particle;
					particle_lists[blend].tail = new_particle;
				}
				number_of_render_particles++;
				last_inserted[blend] = new_particle;
			}
			particle = particle->succ;
		}
	}
}

// FUNCTION: 0x4701a0
void draw_particles(void)
{
	sort_render_particles();
	draw_render_particles();
}

// FUNCTION: 0x4701c0
void draw_render_particles(void)
{
	int blend;
	float centre_y;
	int drawn = 0;
	float centre_x;

	set_d3d_pipeline_type(1);
	set_d3d_vertex_format(PARTICLE_VERTEX_FORMAT);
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
	set_d3d_render_state_without_flush(0x9, 2);
	set_d3d_render_state_without_flush(0x91, 1);
	set_d3d_render_state_without_flush(0x93, 1);
	set_d3d_render_state_without_flush(0x92, 1);
	set_d3d_render_state_without_flush(0x94, 1);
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
	for (blend = 0; blend < NUMBER_OF_PARTICLE_BLENDS; blend++)
	{
		RENDER_PARTICLE *particle;
		RENDER_PARTICLE_LIST *list;
		int texture_slot;
		int count;
		int first;
		PARTICLE_VERTEX *vertex;

		list = &particle_lists[blend];
		if (!list->head)
			continue;
		switch (blend)
		{
			case PARTICLE_BLEND_NORMAL:
				set_d3d_alpha_fog_zbuffer(1, 0, 1, 1);
				break;
			case PARTICLE_BLEND_1:
				set_d3d_alpha_fog_zbuffer(1, 0, 1, 1);
				set_d3d_render_state_without_flush(0x13, 2);
				set_d3d_render_state_without_flush(0x14, 2);
				break;
			case PARTICLE_BLEND_2:
				set_d3d_alpha_fog_zbuffer(1, 0, 1, 0);
				set_d3d_render_state_without_flush(0x13, 2);
				set_d3d_render_state_without_flush(0x14, 2);
				break;
			case PARTICLE_BLEND_3:
				set_d3d_alpha_fog_zbuffer(1, 0, 1, 0);
				break;
			default:
#line 1071 "\modules5\effects\pc\3dpartr.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unknown render type - %d", blend);
				break;
		}
		vertex = lock_d3d_vertex_buffer(particle_buffers[particle_buffer_index], 0, 0, 1);
		for (particle = list->head; particle; particle = particle->succ)
		{
			VECTOR *position = &particle->position;
			float rhw;
			float cosine;
			float brightness;
			float z;
			float particle_size;
			float sine;
			float size;
			RGB_COLOUR colour_2;
			RGB_COLOUR colour_1;
			float y;
			float x;

			particle_size = position->w;
			if (particle->position.z == 0.0f)
				particle->position.z = 0.001f;
			rhw = 1.0f / position->z;
			x = active_3d_environment->width_factor * position->x * rhw + centre_x;
			y = centre_y - active_3d_environment->height_factor * position->y * rhw;
			size = active_3d_environment->height_factor * particle_size * rhw;
			if (position->z < clip_hither || x + size < ui_viewport.x1 || x - size > ui_viewport.x2 || y + size < ui_viewport.y1 ||
				y - size > ui_viewport.y2)
				particle->visible = 0;
			else
			{
				sine = 0;			/* the particles' rotation is never used */
				particle->visible = 1;
				cosine = size;
				z = rhw * depth_multiplier + depth_add;
				if (blend == PARTICLE_BLEND_2)
					brightness = particle->colour.a * (1.0f / 255.0f);
				else
					brightness = 1.0f;
				colour_1.r = particle->colour.r * brightness;
				colour_1.g = particle->colour.g * brightness;
				colour_1.b = particle->colour.b * brightness;
				colour_1.a = particle->colour.a;
				colour_2.r = (float)particle->colour.r * brightness * 0.5f;
				colour_2.g = (float)particle->colour.g * brightness * 0.5f;
				colour_2.b = (float)particle->colour.b * brightness * 0.5f;
				colour_2.a = colour_1.a;
				vertex->x = x - cosine - sine;
				vertex->y = y - cosine + sine;
				vertex->z = z;
				vertex->rhw = rhw;
				vertex->colour = colour_1;
				vertex->u = 0.0f;
				vertex->v = 0.0f;
				vertex++;
				vertex->x = x + cosine - sine;
				vertex->y = y - cosine - sine;
				vertex->z = z;
				vertex->rhw = rhw;
				vertex->colour = colour_1;
				vertex->u = 1.0f;
				vertex->v = 0.0f;
				vertex++;
				vertex->x = x + cosine + sine;
				vertex->y = y + cosine - sine;
				vertex->z = z;
				vertex->rhw = rhw;
				vertex->colour = colour_2;
				vertex->u = 1.0f;
				vertex->v = 1.0f;
				vertex++;
				vertex->x = x - cosine + sine;
				vertex->y = y + cosine + sine;
				vertex->z = z;
				vertex->rhw = rhw;
				vertex->colour = colour_2;
				vertex->u = 0.0f;
				vertex->v = 1.0f;
				vertex++;
				vertex->x = x - cosine - sine;
				vertex->y = y - cosine + sine;
				vertex->z = z;
				vertex->rhw = rhw;
				vertex->colour = colour_1;
				vertex->u = 0.0f;
				vertex->v = 0.0f;
				vertex++;
				vertex->x = x + cosine + sine;
				vertex->y = y + cosine - sine;
				vertex->z = z;
				vertex->rhw = rhw;
				vertex->colour = colour_2;
				vertex->u = 1.0f;
				vertex->v = 1.0f;
				vertex++;
			}
		}
		unlock_d3d_vertex_buffer(particle_buffers[particle_buffer_index]);
		first = 0;
		texture_slot = -1;
		set_d3d_stream(0, particle_buffers[particle_buffer_index], sizeof(PARTICLE_VERTEX));
		count = 0;
		for (particle = list->head; particle; particle = particle->succ)
		{
			if (particle->visible)
			{
				if (particle->texture_slot != texture_slot)
				{
					texture_slot = particle->texture_slot;
					if (first < count)
					{
						draw_d3d_primitives(4, first * 6, (count - first) * 2);
						first = count;
					}
					set_d3d_texture_without_flush(0, get_particle_texture_slot_texture(particle->texture_slot));
				}
				count++;
			}
		}
		if (first < count)
			draw_d3d_primitives(4, first * 6, (count - first) * 2);
		particle_buffer_index++;
		if (particle_buffer_index == NUMBER_OF_PARTICLE_BUFFERS)
			particle_buffer_index = 0;
	}
	if (drawn)
		set_d3d_render_state_without_flush(8, 3);
}
