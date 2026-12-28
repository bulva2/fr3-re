/* \modules5\3d\pc\3dflares.c: draws the light flares, the reflections they make in the camera's lens and on a wet track, the sun's
   reflection and the lights along the track. Names are FR2's where it has them (3dflare.c), the others ours.
   Original range 0x445600-0x447c5e. */

#include <stddef.h>
#include <string.h>
#include <math.h>
#include <debug.h>
#include <memalloc.h>
#include <safemem.h>
#include <winmain.h>
#include <winsize.h>
#include <pshader.h>
#include <d3dwrap.h>
#include <flares.h>
#include <3dview.h>

#define FLARE_VERTEX_FORMAT 0x144			/* D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1 */
#define NUMBER_OF_FLARE_TYPES 5
#define MAXIMUM_LIGHT_FLARES 1024
#define NUMBER_OF_OCCLUSION_SLOTS 1024
#define NUMBER_OF_FLARE_BUFFERS 8
#define NUMBER_OF_LENS_TEXTURES 2
#define NUMBER_OF_LENS_REFLECTIONS 9
#define MAXIMUM_FLARE_LISTS 16
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

typedef struct D3D_BUFFER D3D_BUFFER;
typedef struct D3D_QUERY D3D_QUERY;
typedef struct TEXTURE TEXTURE;

typedef struct
{
	float x;
	float y;
	float z;
	float rhw;
	RGB_COLOUR colour;
	float u;
	float v;
} FLARE_VERTEX;

typedef struct
{
	LIGHT_FLARE *flares[NUMBER_OF_FLARE_TYPES];
} FLARE_LIST;

typedef struct
{
	int type;
	float position;
	float size;
	unsigned char r;
	unsigned char g;
	unsigned char b;
	unsigned char a;
} LENS_REFLECTION;

typedef struct
{
	D3D_BUFFER *vertex_buffer;
	D3D_BUFFER *index_buffer;
	FLARE_VERTEX *vertices;
	unsigned short *indices;
	int number_of_vertices;
	int number_of_indices;
	int vertices_size;
	int indices_size;
} LENS_BUFFER;

typedef struct
{
	D3D_QUERY *query;
	int used;
	int issued;
	unsigned long number_of_visible_pixels;
	int number_of_pixels;
} OCCLUSION_SLOT;

/* known members only */
typedef struct
{
	void *device;
	char unknown_4[0x28];
	int data_2c;
	char unknown_30[0x30];
	int colour_write_enable;
	char unknown_64[0x44];
	int occlusion_queries;
} D3D_STATE;

typedef struct
{
	float x1;
	float y1;
	float x2;
	float y2;
} UI_VIEWPORT;

extern D3D_STATE data_5b36f4;
extern UI_VIEWPORT ui_viewport;
extern int object_3d_track_speculars_enabled;

extern void add_device_functions(void (*release)(void), void (*restore)(void));
extern void set_d3d_alpha_fog_zbuffer(int a, int b, int c, int d);
extern void func_416a90(int a);
extern void set_vertex_shader(int shader);
extern void set_d3d_vertex_format(int vertex_format);
extern void set_d3d_stream(int stream, D3D_BUFFER *vertices, int vertex_size);
extern void set_d3d_indices(D3D_BUFFER *indices, int base_vertex);
extern void set_d3d_texture_without_flush(int stage, TEXTURE *texture);
extern int set_d3d_render_state_without_flush(int state, unsigned long value);
extern void set_d3d_sampler_state_without_flush(int stage, int state, unsigned long value);
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, unsigned long value);
extern void get_position_3d_relative_position(VECTOR *position, VECTOR *relative_position);
extern void multiply_4d_matrix_vector(VECTOR *result, VIEWPOINT *m, VECTOR *v);
extern void vector_xyz_normalise_function(VECTOR *result, VECTOR *vector);

void create_3d_flare_buffers(void);
void destroy_3d_flare_buffers(void);
void create_flare_occlusion_slots(void);
void destroy_flare_occlusion_slots(void);
float get_flare_occlusion(LIGHT_FLARE *flare, VECTOR *position, int slot);
int draw_flare_occlusion_quads(LIGHT_FLARE *flare, VECTOR *position);
void render_3d_flare_lens_reflections(VECTOR *position, float size, float strength);
void render_3d_flare_lens_reflection(int index, VECTOR *position, float size, float strength);
void draw_3d_flare_lens_reflections(void);

const LENS_REFLECTION lens_reflections[NUMBER_OF_LENS_REFLECTIONS] =
{
	{ 1, 1.2f, 0.21f, 124, 90, 40 },
	{ 0, 0.5f, 0.32f, 40, 40, 92 },
	{ 0, 0.4f, 0.17f, 80, 80, 90 },
	{ 0, 0.185f, 0.1f, 112, 64, 64 },
	{ 0, 0.05f, 0.01f, 200, 200, 200 },
	{ 0, -0.18f, 0.025f, 100, 100, 100 },
	{ 0, -0.48f, 0.28f, 40, 25, 10 },
	{ 0, -0.55f, 0.185f, 80, 60, 25 },
	{ 1, -0.96f, 0.6f, 28, 40, 24 }
};

MEMORY_POOL flare_memory_pool = NO_MEMORY_POOL;
D3D_BUFFER *sprite_vertex_buffer = NULL;
D3D_BUFFER *occlusion_vertex_buffer = NULL;
D3D_BUFFER *sprite_index_buffer = NULL;
int lens_reflections_enabled = 0;
int lens_reflections_added = 0;
int number_of_occlusion_quads = 0;

OCCLUSION_SLOT occlusion_query_slots[NUMBER_OF_OCCLUSION_SLOTS];
TEXTURE *lens_textures[NUMBER_OF_LENS_TEXTURES];
LENS_BUFFER lens_buffer[NUMBER_OF_LENS_TEXTURES];
D3D_BUFFER *flare_vertex_buffer[NUMBER_OF_FLARE_BUFFERS];
LIGHT_FLARE data_80a5c8[MAXIMUM_LIGHT_FLARES];
FLARE_LIST *flare_lists;
TEXTURE *reflected_flare_textures[NUMBER_OF_FLARE_TYPES];
TEXTURE *track_light_tex;
float viewport_half_width;
FLARE_VERTEX *light_vertices;
int number_of_reflected_flares;
int total_flare_count;
TEXTURE *flare_texture[NUMBER_OF_FLARE_TYPES];
int flare_vertex_buffer_locked;
float viewport_half_height;
int number_of_track_lights;
int vertex_buffer_index;
int used_flare_list_count;
FLARE_LIST *current_3d_flare_list;

// FUNCTION: 0x445600
void initialise_3d_flare_system(int count)
{
	flare_memory_pool = create_memory_pool("Flare Rendering System");
	memset(lens_buffer, 0, sizeof(lens_buffer));
	memset(lens_textures, 0, sizeof(lens_textures));
	create_3d_flare_buffers();
	flare_lists = safe_malloc_aligned_memory(flare_memory_pool, MAXIMUM_FLARE_LISTS * sizeof(FLARE_LIST), 0);
	current_3d_flare_list = NULL;
	used_flare_list_count = 0;
	lens_reflections_enabled = 0;
	if (data_5b36f4.occlusion_queries)
	{
		create_flare_occlusion_slots();
		add_device_functions(destroy_flare_occlusion_slots, create_flare_occlusion_slots);
	}
}

// FUNCTION: 0x445690
void deinitialise_3d_flare_system(void)
{
	destroy_3d_flare_buffers();
	if (flare_lists)
	{
		safe_free(flare_memory_pool, flare_lists);
		flare_lists = NULL;
	}
	destroy_flare_occlusion_slots();
}

// FUNCTION: 0x4456d0
void destroy_3d_flare_buffers(void)
{
	int loop;

	for (loop = 0; loop < NUMBER_OF_FLARE_BUFFERS; loop++)
	{
		if (flare_vertex_buffer[loop])
		{
			release_d3d_vertex_buffer(flare_vertex_buffer[loop]);
			flare_vertex_buffer[loop] = NULL;
		}
	}
	if (sprite_vertex_buffer)
	{
		release_d3d_vertex_buffer(sprite_vertex_buffer);
		sprite_vertex_buffer = NULL;
	}
	if (sprite_index_buffer)
	{
		release_d3d_index_buffer(sprite_index_buffer);
		sprite_index_buffer = NULL;
	}
	for (loop = 0; loop < NUMBER_OF_LENS_TEXTURES; loop++)
	{
		if (lens_buffer[loop].vertex_buffer)
		{
			release_d3d_vertex_buffer(lens_buffer[loop].vertex_buffer);
			lens_buffer[loop].vertex_buffer = NULL;
		}
		if (lens_buffer[loop].index_buffer)
		{
			release_d3d_index_buffer(lens_buffer[loop].index_buffer);
			lens_buffer[loop].index_buffer = NULL;
		}
	}
}

/* source uncertain: count is set to the vertices of a flare buffer and cleared right after, only the registers show it */
// FUNCTION: 0x445770
void create_3d_flare_buffers(void)
{
	int count;
	int type;
	int loop;
	int first;
	int vertices_size;
	int indices_size;
	unsigned short *indices;

	sprite_vertex_buffer = create_d3d_vertex_buffer(4 * sizeof(FLARE_VERTEX), 8, FLARE_VERTEX_FORMAT, 1);
	sprite_index_buffer = create_d3d_index_buffer(6 * sizeof(unsigned short), 0x48, 0x65, 1);
	for (type = 0; type < NUMBER_OF_LENS_TEXTURES; type++)
	{
		vertices_size = 0;
		indices_size = 0;
		for (loop = 0; loop < NUMBER_OF_FLARE_TYPES; loop++)
		{
			count = MAXIMUM_LIGHT_FLARES * 6;
			for (count = 0; count < NUMBER_OF_LENS_REFLECTIONS; count++)
			{
				if (lens_reflections[count].type == type)
				{
					vertices_size += 4 * sizeof(FLARE_VERTEX);
					indices_size += 6 * sizeof(FLARE_VERTEX);
				}
			}
		}
		lens_buffer[type].vertex_buffer = create_d3d_vertex_buffer(vertices_size, 8, FLARE_VERTEX_FORMAT, 1);
		lens_buffer[type].index_buffer = create_d3d_index_buffer(indices_size, 0x48, 0x65, 1);
		lens_buffer[type].vertices_size = vertices_size;
		lens_buffer[type].indices_size = indices_size;
	}
	indices = lock_d3d_index_buffer(sprite_index_buffer, 0, 0, 0);
	for (count = 0; count < NUMBER_OF_LENS_TEXTURES; count++)
		lens_buffer[count].indices = lock_d3d_index_buffer(lens_buffer[count].index_buffer, 0, 0, 0);
	indices[0] = 0;
	indices[1] = 1;
	indices[2] = 2;
	indices[3] = 0;
	indices[4] = 2;
	indices[5] = 3;
	for (type = 0; type < NUMBER_OF_LENS_TEXTURES; type++)
	{
		first = 0;
		indices = lens_buffer[type].indices;
		count = lens_buffer[type].vertices_size / sizeof(FLARE_VERTEX);
		for (loop = 0; loop < count; loop++)
		{
			*indices++ = first;
			*indices++ = first + 1;
			*indices++ = first + 2;
			*indices++ = first;
			*indices++ = first + 2;
			*indices++ = first + 3;
			first += 4;
		}
	}
	unlock_d3d_index_buffer(sprite_index_buffer);
	for (type = 0; type < NUMBER_OF_LENS_TEXTURES; type++)
		unlock_d3d_index_buffer(lens_buffer[type].index_buffer);
	for (type = 0; type < NUMBER_OF_FLARE_BUFFERS; type++)
		flare_vertex_buffer[type] = create_d3d_vertex_buffer(MAXIMUM_LIGHT_FLARES * 6 * sizeof(FLARE_VERTEX), 8, FLARE_VERTEX_FORMAT, 1);
	vertex_buffer_index = 0;
	flare_vertex_buffer_locked = 0;
	light_vertices = NULL;
}

// FUNCTION: 0x445990
void reset_3d_flare_textures(void)
{
	int loop;

	for (loop = 0; loop < NUMBER_OF_FLARE_TYPES; loop++)
	{
		flare_texture[loop] = NULL;
		reflected_flare_textures[loop] = NULL;
	}
}

// FUNCTION: 0x4459b0
void set_3d_flare_textures(int flare_type, TEXTURE *texture, TEXTURE *reflected_texture)
{
	flare_texture[flare_type] = texture;
	reflected_flare_textures[flare_type] = reflected_texture;
}

// FUNCTION: 0x4459c0
void set_3d_flare_lens_texture(int lens_type, TEXTURE *texture)
{
	lens_textures[lens_type] = texture;
}

// FUNCTION: 0x4459d0
void reset_3d_flare_list_system(void)
{
	used_flare_list_count = 0;
}

// FUNCTION: 0x4459e0
FLARE_LIST *get_3d_flare_list(void)
{
	FLARE_LIST *list;

	list = &flare_lists[used_flare_list_count];
	list->flares[0] = NULL;
	list->flares[1] = NULL;
	list->flares[2] = NULL;
	list->flares[3] = NULL;
	list->flares[4] = NULL;
	used_flare_list_count++;
	return list;
}

// FUNCTION: 0x445a30
void set_current_3d_flare_list(FLARE_LIST *list)
{
	current_3d_flare_list = list;
}

// FUNCTION: 0x445a40
FLARE_VERTEX *get_3d_flare_vertices(int first_vertex)
{
	if (!flare_vertex_buffer_locked)
	{
		flare_vertex_buffer_locked = 1;
		light_vertices = lock_d3d_vertex_buffer(flare_vertex_buffer[vertex_buffer_index], 0, MAXIMUM_LIGHT_FLARES * 6 * sizeof(FLARE_VERTEX), 0);
	}
	return &light_vertices[first_vertex];
}

// FUNCTION: 0x445aa0
void render_3d_flare(LIGHT_FLARE *flare, VECTOR *position, int *count)
{
	RGB_COLOUR colour;
	float x;
	float y;
	float x_offset;
	float t;
	float size;
	VECTOR *view_direction;
	float y_offset;
	float rhw;
	FLARE_VERTEX *vertices;
	float z;
	float alpha;

	vertices = get_3d_flare_vertices(total_flare_count * 6);
	x = position->x;
	y = position->y;
	z = position->z;
	rhw = position->w;
	colour = flare->col;
	if (data_5b36f4.occlusion_queries)
		colour.a = colour.a * flare->unknown_38;
	size = flare->size;
	view_direction = &visual_3d_vp->zv;
	y_offset = size * active_3d_environment->height_factor * rhw;
	x_offset = y_offset;
	if (flare->fixed_size)
	{
		colour.r = colour.r * (colour.a * (1.0f / 255.0f));
		colour.g = colour.g * (colour.a * (1.0f / 255.0f));
		colour.b = colour.b * (colour.a * (1.0f / 255.0f));
		size *= ui_viewport.y2 - ui_viewport.y1;
		y_offset = size;
		x_offset = size;
	}
	if (flare->directional)
	{
		float dp3 = vector_xyz_dot_product_function(&flare->facing_vector, view_direction);
		float sin_theta;
		float cos_theta;

		if (dp3 > 0.0f)
			dp3 = 0.0f;
		dp3 *= dp3;
		dp3 *= dp3;
		size = active_3d_environment->height_factor * rhw * dp3 * size;
		sin_theta = (float)sin(dp3 * 3.0f);
		cos_theta = (float)cos(dp3 * 3.0f);
		t = cos_theta * size;
		y_offset = t + sin_theta * size;
		x_offset = t - sin_theta * size;
		colour.a = colour.a * dp3 * flare->unknown_38;
		alpha = colour.a * (1.0f / 255.0f);
		colour.r = colour.r * alpha;
		colour.g = colour.g * alpha;
		colour.b = colour.b * alpha;
	}
	if (flare->distance_fade)
	{
		float fade = (0.997f - z) * 50.0f;

		if (fade > 1.0f)
			fade = 1.0f;
		else if (fade < 0.0f)
			fade = 0.0f;
		colour.a = colour.a * fade;
		colour.r = colour.r * fade;
		colour.g = colour.g * fade;
		colour.b = colour.b * fade;
	}
	vertices[0].x = x - x_offset;
	vertices[0].y = y - y_offset;
	vertices[0].z = z;
	vertices[0].rhw = rhw;
	vertices[0].colour = colour;
	vertices[0].u = 0.0f;
	vertices[0].v = 0.0f;
	vertices[1].x = x + y_offset;
	vertices[1].y = y - x_offset;
	vertices[1].z = z;
	vertices[1].rhw = rhw;
	vertices[1].colour = colour;
	vertices[1].u = 1.0f;
	vertices[1].v = 0.0f;
	vertices[2].x = x + x_offset;
	vertices[2].y = y + y_offset;
	vertices[2].z = z;
	vertices[2].rhw = rhw;
	vertices[2].colour = colour;
	vertices[2].u = 1.0f;
	vertices[2].v = 1.0f;
	vertices[3].x = x + x_offset;
	vertices[3].y = y + y_offset;
	vertices[3].z = z;
	vertices[3].rhw = rhw;
	vertices[3].colour = colour;
	vertices[3].u = 1.0f;
	vertices[3].v = 1.0f;
	vertices[4].x = x - y_offset;
	vertices[4].y = y + x_offset;
	vertices[4].z = z;
	vertices[4].rhw = rhw;
	vertices[4].colour = colour;
	vertices[4].u = 0.0f;
	vertices[4].v = 1.0f;
	vertices[5].x = x - x_offset;
	vertices[5].y = y - y_offset;
	vertices[5].z = z;
	vertices[5].rhw = rhw;
	vertices[5].colour = colour;
	vertices[5].u = 0.0f;
	vertices[5].v = 0.0f;
	total_flare_count++;
	(*count)++;
}

/* source uncertain: x1, y1 and y2 named, the fourth corner value not */
// FUNCTION: 0x445ee0
void render_3d_track_light(VECTOR *position, float size, int *count)
{
	float y2;
	float y1;
	float x1;
	float x;
	float y;
	FLARE_VERTEX *vertices;
	RGB_COLOUR colour;
	float z;
	float rhw;
	float radius;

	vertices = get_3d_flare_vertices(total_flare_count * 6);
	x = position->x;
	y = position->y;
	z = position->z;
	rhw = position->w;
	colour.r = 0xff;
	colour.g = 0xff;
	colour.b = 0xff;
	colour.a = 0xff;
	radius = size * active_3d_environment->height_factor * rhw;
	x1 = x - radius;
	vertices[0].x = x1;
	y1 = y - radius;
	vertices[0].y = y1;
	vertices[0].z = z;
	vertices[0].rhw = rhw;
	vertices[0].colour = colour;
	vertices[0].u = 0.0f;
	vertices[0].v = 0.0f;
	vertices[1].x = x + radius;
	vertices[1].y = y - radius;
	vertices[1].z = z;
	vertices[1].rhw = rhw;
	vertices[1].colour = colour;
	vertices[1].u = 1.0f;
	vertices[1].v = 0.0f;
	vertices[2].x = x + radius;
	y2 = y + radius;
	vertices[2].y = y2;
	vertices[2].z = z;
	vertices[2].rhw = rhw;
	vertices[2].colour = colour;
	vertices[2].u = 1.0f;
	vertices[2].v = 1.0f;
	vertices[3].x = x + radius;
	vertices[3].y = y + radius;
	vertices[3].z = z;
	vertices[3].rhw = rhw;
	vertices[3].colour = colour;
	vertices[3].u = 1.0f;
	vertices[3].v = 1.0f;
	vertices[4].x = x - radius;
	vertices[4].y = y + radius;
	vertices[4].z = z;
	vertices[4].rhw = rhw;
	vertices[4].colour = colour;
	vertices[4].u = 0.0f;
	vertices[4].v = 1.0f;
	vertices[5].x = x - radius;
	vertices[5].y = y - radius;
	vertices[5].z = z;
	vertices[5].rhw = rhw;
	vertices[5].colour = colour;
	vertices[5].u = 0.0f;
	vertices[5].v = 0.0f;
	total_flare_count++;
	(*count)++;
}

// FUNCTION: 0x446090
int get_3d_flare_screen_position(LIGHT_FLARE *flare, VECTOR *world_position, VECTOR *screen_position, float z_offset, int clip)
{
	VECTOR offset_screen_position;
	float x_radius = 0.0f;
	VECTOR relative_position;
	VECTOR offset_position;
	float scale[2];
	float y_radius = 0.0f;
	float *s = scale;
	float rhw;
	VIEWPOINT matrix;

	get_d3d_projection_matrix(&matrix);
	get_position_3d_relative_position(world_position, &relative_position);
	relative_position.w = 1.0f;
	offset_position = relative_position;
	offset_position.z -= z_offset;
	if (relative_position.z < 0.0001f)
		return 0;
	multiply_4d_matrix_vector(screen_position, &matrix, &relative_position);
	rhw = 1.0f / screen_position->w;
	s[0] = rhw * viewport_half_width;
	s[1] = rhw * -viewport_half_height;
	screen_position->x = screen_position->x * s[0];
	screen_position->y = screen_position->y * s[1];
	screen_position->z = screen_position->z * rhw;
	screen_position->w = rhw;
	screen_position->x += viewport_half_width + ui_viewport.x1;
	screen_position->y += viewport_half_height + ui_viewport.y1;
	if (clip)
	{
		float x;
		float width;
		float y;
		float height;

		width = ui_viewport.x2 - ui_viewport.x1;
		height = ui_viewport.y2 - ui_viewport.y1;
		x = screen_position->x / width;
		y = screen_position->y / height;

		if (data_5b36f4.occlusion_queries)
		{
			x_radius = flare->sample_radius * (1.0f / 640.0f);
			y_radius = flare->sample_radius * (1.0f / 480.0f);
		}
		if (x < -x_radius || x > 1.0f + x_radius || y < -y_radius || y > 1.0f + y_radius)
			return 0;
	}
	multiply_4d_matrix_vector(&offset_screen_position, &matrix, &offset_position);
	screen_position->z = offset_screen_position.z / offset_screen_position.w;
	return 1;
}

// FUNCTION: 0x446240
int get_3d_track_light_screen_position(VECTOR *world_position, VECTOR *screen_position, float size)
{
	VECTOR offset_screen_position;
	float scale[2];
	VECTOR offset_position;
	float *s = scale;
	VIEWPOINT matrix;
	float rhw;
	VECTOR relative_position;
	float radius;

	get_d3d_projection_matrix(&matrix);
	get_position_3d_relative_position(world_position, &relative_position);
	relative_position.w = 1.0f;
	offset_position = relative_position;
	if (relative_position.z < 0.0001f)
		return 0;
	multiply_4d_matrix_vector(screen_position, &matrix, &relative_position);
	rhw = 1.0f / screen_position->w;
	s[0] = rhw * viewport_half_width;
	s[1] = rhw * -viewport_half_height;
	screen_position->x = screen_position->x * s[0];
	screen_position->y = screen_position->y * s[1];
	screen_position->z = screen_position->z * rhw;
	screen_position->w = rhw;
	screen_position->x += viewport_half_width + ui_viewport.x1;
	screen_position->y += viewport_half_height + ui_viewport.y1;
	radius = size * active_3d_environment->height_factor * rhw;
	if (screen_position->x < ui_viewport.x1 - radius)
		return 0;
	if (screen_position->x > ui_viewport.x2 + radius)
		return 0;
	if (screen_position->y < ui_viewport.y1 - radius)
		return 0;
	if (screen_position->y > ui_viewport.y2 + radius)
		return 0;
	multiply_4d_matrix_vector(&offset_screen_position, &matrix, &offset_position);
	screen_position->z = offset_screen_position.z / offset_screen_position.w;
	return 1;
}

// FUNCTION: 0x4463b0
void render_3d_light_flares(void)
{
	int counts[NUMBER_OF_FLARE_TYPES];
	VECTOR position;
	LIGHT_FLARE *flare;
	int type;
	int loop;
	int first_flare = 0;

	total_flare_count = 0;
	func_416a90(1);
	set_d3d_vertex_format(FLARE_VERTEX_FORMAT);
	set_vertex_shader(-1);
	set_pixel_shader(-1);
	viewport_half_width = (ui_viewport.x2 - ui_viewport.x1) * 0.5f;
	viewport_half_height = (ui_viewport.y2 - ui_viewport.y1) * 0.5f;
	for (type = 0; type < NUMBER_OF_FLARE_TYPES; type++)
	{
		flare = current_3d_flare_list->flares[type];
		counts[type] = 0;
		for (; flare; flare = flare->next)
		{
			if (get_3d_flare_screen_position(flare, &flare->world_position, &position, 1.5f, 1))
			{
				flare->unknown_38 = 1.0f;
				if (data_5b36f4.occlusion_queries && flare->occlude)
					flare->unknown_38 = get_flare_occlusion(flare, &position, flare->occlusion_slot);
				if (flare->unknown_38 > 0.0f)
					render_3d_flare(flare, &position, &counts[type]);
			}
		}
	}
	if (flare_vertex_buffer_locked)
	{
		flare_vertex_buffer_locked = 0;
		light_vertices = NULL;
		unlock_d3d_vertex_buffer(flare_vertex_buffer[vertex_buffer_index]);
	}
	set_d3d_render_state_without_flush(0x1b, 1);
	set_d3d_render_state_without_flush(0xf, 0);
	set_d3d_render_state_without_flush(0x13, 2);
	set_d3d_render_state_without_flush(0x14, 2);
	set_d3d_render_state_without_flush(0x16, 1);
	set_d3d_render_state_without_flush(0x88, 1);
	set_d3d_render_state_without_flush(0x89, 0);
	set_d3d_render_state_without_flush(0x1d, 0);
	if (data_5b36f4.occlusion_queries)
		set_d3d_render_state_without_flush(0x7, 0);
	else
		set_d3d_render_state_without_flush(0x7, 1);
	set_d3d_render_state_without_flush(0xe, 0);
	set_d3d_stream(0, flare_vertex_buffer[vertex_buffer_index], sizeof(FLARE_VERTEX));
	for (type = 0; type < NUMBER_OF_FLARE_TYPES; type++)
	{
		if (counts[type] > 0)
		{
			set_d3d_texture_without_flush(0, flare_texture[type]);
			set_d3d_sampler_state_without_flush(0, 5, 2);
			set_d3d_sampler_state_without_flush(0, 6, 2);
			set_d3d_sampler_state_without_flush(0, 7, 0);
			set_d3d_texture_stage_state_without_flush(0, 0xb, 0);
			set_d3d_texture_stage_state_without_flush(0, 1, 4);
			set_d3d_texture_stage_state_without_flush(0, 2, 2);
			set_d3d_texture_stage_state_without_flush(0, 3, 0);
			set_d3d_texture_stage_state_without_flush(0, 4, 4);
			set_d3d_texture_stage_state_without_flush(0, 5, 2);
			set_d3d_texture_stage_state_without_flush(0, 6, 0);
			set_d3d_texture_stage_state_without_flush(1, 1, 1);
			set_d3d_texture_stage_state_without_flush(1, 4, 1);
			draw_d3d_primitives(4, first_flare * 6, counts[type] * 2);
			first_flare += counts[type];
		}
	}
	set_d3d_render_state_without_flush(0x7, 0);
	vertex_buffer_index++;
	if (vertex_buffer_index == NUMBER_OF_FLARE_BUFFERS)
		vertex_buffer_index = 0;
	if (data_5b36f4.occlusion_queries)
	{
		for (loop = 0; loop < NUMBER_OF_LENS_TEXTURES; loop++)
		{
			lens_buffer[loop].vertices = lock_d3d_vertex_buffer(lens_buffer[loop].vertex_buffer, 0, 0, 0);
			lens_buffer[loop].number_of_vertices = 0;
			lens_buffer[loop].number_of_indices = 0;
			lens_reflections_added = 0;
		}
		for (type = 0; type < NUMBER_OF_FLARE_TYPES; type++)
		{
			flare = current_3d_flare_list->flares[type];
			counts[type] = 0;
			for (; flare; flare = flare->next)
			{
				if (get_3d_flare_screen_position(flare, &flare->world_position, &position, 1.5f, 1) && flare->unknown_38 > 0.0f && flare->bit5)
				{
					float size;

					if (flare->fixed_size)
						size = application_video_width * flare->size;
					render_3d_flare_lens_reflections(&position, size, flare->unknown_38);
				}
			}
		}
		for (loop = 0; loop < NUMBER_OF_LENS_TEXTURES; loop++)
		{
			unlock_d3d_vertex_buffer(lens_buffer[loop].vertex_buffer);
			lens_buffer[loop].vertices = NULL;
		}
		if (lens_reflections_added)
			draw_3d_flare_lens_reflections();
	}
}

// FUNCTION: 0x4467a0
void render_3d_reflected_flare(LIGHT_FLARE *flare, VECTOR *position, int *count)
{
	float view_factor;
	float cos_theta;
	unsigned char alpha;
	FLARE_VERTEX *vertices;
	RGB_COLOUR colour;
	float x;
	float rhw;
	float z;
	float y;
	float size;
	float x_offset;
	float y_offset;

	vertices = get_3d_flare_vertices(number_of_reflected_flares);
	x = position->x;
	y = position->y;
	z = position->z;
	rhw = position->w;
	colour = flare->col;
	size = flare->size;
	y_offset = size;
	x_offset = size;
	if (flare->fixed_size)
	{
		alpha = 0;

		colour.r *= alpha;
		colour.g *= alpha;
		colour.b *= alpha;
		size *= ui_viewport.y2 - ui_viewport.y1;
		size *= 2.0f;
		y_offset = size;
		x_offset = size;
	}
	if (flare->directional)
	{
		VECTOR view_direction;
		float dp3;
		float sin_theta;
		alpha = 0;

		view_direction.x = flare->world_position.x - visual_3d_vp->position.x;
		view_direction.y = flare->world_position.y - visual_3d_vp->position.y;
		view_direction.z = flare->world_position.z - visual_3d_vp->position.z;
		view_direction.w = 0.0f;
		vector_xyz_normalise_function(&view_direction, &view_direction);
		dp3 = vector_xyz_dot_product_function(&flare->facing_vector, &view_direction);
		if (dp3 > 0.0f)
			dp3 = 0.0f;
		dp3 *= dp3;
		dp3 *= dp3;
		view_factor = active_3d_environment->height_factor * rhw;
		size = view_factor * dp3 * 0.5f * size;
		sin_theta = (float)sin(0.0f);
		cos_theta = (float)cos(0.0f);
		y_offset = cos_theta * size;
		y_offset += sin_theta * size;
		x_offset = cos_theta * size;
		x_offset -= sin_theta * size;
		alpha = 0;
		colour.r *= alpha;
		colour.g *= alpha;
		colour.b *= alpha;
	}
	if (flare->distance_fade)
	{
		float fade = (0.997f - z) * 50.0f;

		if (fade > 1.0f)
			fade = 1.0f;
		else if (fade < 0.0f)
			fade = 0.0f;
		{
			alpha = fade;

			colour.a *= alpha;
			colour.r *= alpha;
			colour.g *= alpha;
			colour.b *= alpha;
		}
	}
	vertices[0].x = x - x_offset;
	vertices[0].y = y - y_offset;
	vertices[0].z = z;
	vertices[0].rhw = rhw;
	vertices[0].colour = colour;
	vertices[0].u = 0.0f;
	vertices[0].v = 0.0f;
	vertices[1].x = x + y_offset;
	vertices[1].y = y - x_offset;
	vertices[1].z = z;
	vertices[1].rhw = rhw;
	vertices[1].colour = colour;
	vertices[1].u = 1.0f;
	vertices[1].v = 0.0f;
	vertices[2].x = x + x_offset;
	vertices[2].y = y + y_offset;
	vertices[2].z = z;
	vertices[2].rhw = rhw;
	vertices[2].colour = colour;
	vertices[2].u = 1.0f;
	vertices[2].v = 1.0f;
	vertices[3].x = x + x_offset;
	vertices[3].y = y + y_offset;
	vertices[3].z = z;
	vertices[3].rhw = rhw;
	vertices[3].colour = colour;
	vertices[3].u = 1.0f;
	vertices[3].v = 1.0f;
	vertices[4].x = x - y_offset;
	vertices[4].y = y + x_offset;
	vertices[4].z = z;
	vertices[4].rhw = rhw;
	vertices[4].colour = colour;
	vertices[4].u = 0.0f;
	vertices[4].v = 1.0f;
	vertices[5].x = x - x_offset;
	vertices[5].y = y - y_offset;
	vertices[5].z = z;
	vertices[5].rhw = rhw;
	vertices[5].colour = colour;
	vertices[5].u = 0.0f;
	vertices[5].v = 0.0f;
	number_of_reflected_flares++;
	(*count)++;
}

// FUNCTION: 0x446af0
void render_3d_reflected_light_flares(void)
{
	int counts[NUMBER_OF_FLARE_TYPES];
	VECTOR screen_position;
	VECTOR position;
	LIGHT_FLARE *flare;
	int type;
	int first_flare = 0;

	number_of_reflected_flares = 0;
	func_416a90(1);
	set_d3d_vertex_format(FLARE_VERTEX_FORMAT);
	set_vertex_shader(-1);
	set_pixel_shader(-1);
	viewport_half_width = (ui_viewport.x2 - ui_viewport.x1) * 0.5f;
	viewport_half_height = (ui_viewport.y2 - ui_viewport.y1) * 0.5f;
	for (type = 0; type < NUMBER_OF_FLARE_TYPES; type++)
	{
		flare = current_3d_flare_list->flares[type];
		counts[type] = 0;
		for (; flare; flare = flare->next)
		{
			position = flare->world_position;
			position.y -= flare->height * 2.0f;
			if (get_3d_flare_screen_position(flare, &position, &screen_position, 0.0f, 1))
				render_3d_reflected_flare(flare, &screen_position, &counts[type]);
		}
	}
	if (flare_vertex_buffer_locked)
	{
		flare_vertex_buffer_locked = 0;
		light_vertices = NULL;
		unlock_d3d_vertex_buffer(flare_vertex_buffer[vertex_buffer_index]);
	}
	set_d3d_alpha_fog_zbuffer(0, 0, 0, 0);
	set_d3d_render_state_without_flush(0x16, 1);
	set_d3d_render_state_without_flush(0xa8, 8);
	set_d3d_render_state_without_flush(0xf, 0);
	set_d3d_render_state_without_flush(0x88, 1);
	set_d3d_render_state_without_flush(0x89, 0);
	set_d3d_render_state_without_flush(0x1d, 0);
	set_d3d_render_state_without_flush(0x94, 1);
	set_d3d_texture_stage_state_without_flush(0, 1, 2);
	set_d3d_texture_stage_state_without_flush(0, 4, 2);
	set_d3d_texture_stage_state_without_flush(1, 1, 1);
	set_d3d_stream(0, flare_vertex_buffer[vertex_buffer_index], sizeof(FLARE_VERTEX));
	for (type = 0; type < NUMBER_OF_FLARE_TYPES; type++)
	{
		if (counts[type] > 0)
		{
			set_d3d_texture_without_flush(0, reflected_flare_textures[type]);
			draw_d3d_primitives(4, first_flare * 6, counts[type] * 2);
			first_flare += counts[type];
		}
	}
	vertex_buffer_index++;
	if (vertex_buffer_index == NUMBER_OF_FLARE_BUFFERS)
		vertex_buffer_index = 0;
	set_d3d_render_state_without_flush(0xa8, 7);
}

/* source uncertain: the width, size, vertices and v locals */
// FUNCTION: 0x446d30
void render_3d_track_specular(TEXTURE *texture, VECTOR *light_position, RGB_COLOUR *light_colour, float scale)
{
	FLARE_VERTEX *locked;
	float v;
	float width;
	VECTOR direction;
	VECTOR world_position;
	VECTOR flat_direction;
	float x;
	FLARE_VERTEX *vertices;
	RGB_COLOUR sprite_colour;
	float y;
	float size;
	VECTOR screen_position;

	if (!object_3d_track_speculars_enabled || !data_5b36f4.data_2c || !data_5b36f4.colour_write_enable)
		return;
	viewport_half_width = (ui_viewport.x2 - ui_viewport.x1) * 0.5f;
	viewport_half_height = (ui_viewport.y2 - ui_viewport.y1) * 0.5f;
	direction.x = light_position->x;
	direction.y = light_position->y;
	direction.z = light_position->z;
	direction.w = light_position->w;
	flat_direction.x = light_position->x;
	flat_direction.y = light_position->y;
	flat_direction.z = light_position->z;
	flat_direction.w = light_position->w;
	direction.y = light_position->y * -0.5f;
	flat_direction.y = 0.0f;
	direction.w = 1.0f;
	flat_direction.w = 1.0f;
	if (vector_xyz_sqr_magnitude(&direction) <= 0.01f)
		return;
	if (vector_xyz_sqr_magnitude(&flat_direction) == 0.0f)
		return;
	vector_xyz_normalise_function(&direction, &direction);
	vector_xyz_normalise_function(&flat_direction, &flat_direction);
	size = vector_xyz_dot_product_function(&flat_direction, &direction);
	world_position.x = flat_direction.x * 4000.0f;
	world_position.y = 0.0f;
	world_position.z = flat_direction.z * 4000.0f;
	world_position.w = 1.0f;
	if (!get_3d_flare_screen_position(NULL, &world_position, &screen_position, 0.0f, 0))
		return;
	set_d3d_render_state_without_flush(0x1b, 0);
	set_d3d_render_state_without_flush(0x1c, 0);
	set_d3d_render_state_without_flush(0x7, 0);
	set_d3d_render_state_without_flush(0xe, 0);
	set_d3d_render_state_without_flush(0x18, 0);
	set_d3d_render_state_without_flush(0x16, 3);
	set_d3d_render_state_without_flush(0x89, 0);
	set_d3d_texture_stage_state_without_flush(0, 1, 4);
	set_d3d_texture_stage_state_without_flush(0, 2, 2);
	set_d3d_texture_stage_state_without_flush(0, 3, 0);
	set_d3d_texture_stage_state_without_flush(0, 4, 4);
	set_d3d_texture_stage_state_without_flush(0, 5, 2);
	set_d3d_texture_stage_state_without_flush(0, 6, 0);
	set_d3d_texture_stage_state_without_flush(1, 1, 1);
	set_d3d_texture_stage_state_without_flush(1, 4, 1);
	set_d3d_render_state_without_flush(0xa8, 8);
	set_d3d_texture_without_flush(0, texture);
	width = ui_viewport.x2 - ui_viewport.x1;
	viewport_half_width = width * 0.5f;
	size = scale * viewport_half_width;
	width = size;
	x = screen_position.x;
	y = screen_position.y;
	sprite_colour.r = 0xff;
	sprite_colour.g = 0xff;
	sprite_colour.b = 0xff;
	sprite_colour.a = 0xff;
	locked = lock_d3d_vertex_buffer(sprite_vertex_buffer, 0, 4 * sizeof(FLARE_VERTEX), 0);
	vertices = locked;
	v = 0.0f;
	vertices->x = x - width;
	vertices->y = y - size;
	vertices->z = 10.0f;
	vertices->rhw = 0.1f;
	vertices->colour = sprite_colour;
	vertices->u = 0.0f;
	vertices->v = v;
	vertices++;
	vertices->x = x + width;
	vertices->y = y - size;
	vertices->z = 10.0f;
	vertices->rhw = 0.1f;
	vertices->colour = sprite_colour;
	vertices->u = 1.0f;
	vertices->v = v;
	vertices++;
	vertices->x = x + width;
	vertices->y = y + size;
	vertices->z = 10.0f;
	vertices->rhw = 0.1f;
	vertices->colour = sprite_colour;
	vertices->u = 1.0f;
	vertices->v = 1.0f;
	vertices++;
	vertices->x = x - width;
	vertices->y = y + size;
	vertices->z = 10.0f;
	vertices->rhw = 0.1f;
	vertices->colour = sprite_colour;
	vertices->u = 0.0f;
	vertices->v = 1.0f;
	vertices++;
	unlock_d3d_vertex_buffer(sprite_vertex_buffer);
	func_416a90(1);
	set_d3d_vertex_format(FLARE_VERTEX_FORMAT);
	set_vertex_shader(-1);
	set_pixel_shader(-1);
	set_d3d_stream(0, sprite_vertex_buffer, sizeof(FLARE_VERTEX));
	set_d3d_indices(sprite_index_buffer, 0);
	draw_d3d_triangle_list(0, 4, 0, 6);
	set_d3d_render_state_without_flush(0xa8, 7);
}

// FUNCTION: 0x4470f0
void set_lens_reflections_enabled(int enabled)
{
	lens_reflections_enabled = enabled;
}

// FUNCTION: 0x447100
void render_3d_flare_lens_reflections(VECTOR *position, float size, float strength)
{
	int loop;

	if (!lens_reflections_enabled)
		return;
	set_d3d_render_state_without_flush(0x7, 0);
	for (loop = 0; loop < NUMBER_OF_LENS_REFLECTIONS; loop++)
		render_3d_flare_lens_reflection(loop, position, size, strength);
}

/* source uncertain: the v1 local, the place of y1 and the empty test of index, which only ends a block */
// FUNCTION: 0x447150
void render_3d_flare_lens_reflection(int index, VECTOR *position, float size, float strength)
{
	float dx;
	float y1;
	float red;
	float green;
	int type;
	float v1;
	float y2;
	float blue;
	FLARE_VERTEX *vertices;
	float dy;
	float distance;
	TEXTURE *texture;
	float px;
	float x2;
	float py;
	float x;
	float radius;
	float height;
	float y;
	float width;
	float x1;
	unsigned char r;
	unsigned char g;
	unsigned char b;

	type = lens_reflections[index].type;
	texture = lens_textures[type];
	if (!texture)
		return;
	lens_reflections_added = 1;
	vertices = lens_buffer[type].vertices;
	radius = lens_reflections[index].size * size;
	width = (ui_viewport.x2 - ui_viewport.x1) * 0.5f;
	height = (ui_viewport.y2 - ui_viewport.y1) * 0.5f;
	px = position->x;
	py = position->y;
	distance = lens_reflections[index].position;
	v1 = 1.0f;
	dx = px - width;
	dy = py - height;
	x = dx * distance + width;
	y = dy * distance + height;
	y1 = y - radius;
	red = lens_reflections[index].r;
	red *= strength;
	green = lens_reflections[index].g;
	green *= strength;
	blue = lens_reflections[index].b;
	blue *= strength;
	x2 = x - radius;
	x1 = x + radius;
	y2 = y + radius;
	r = red;
	g = green;
	b = blue;
	vertices->x = x1;
	vertices->y = y1;
	vertices->z = position->z;
	vertices->rhw = 0.1f;
	vertices->colour.r = r;
	vertices->colour.g = g;
	vertices->colour.b = b;
	vertices->colour.a = 0xff;
	vertices->u = 1.0f;
	vertices->v = 0.0f;
	vertices++;
	vertices->x = x2;
	vertices->y = y1;
	vertices->z = position->z;
	vertices->rhw = 0.1f;
	vertices->colour.r = r;
	vertices->colour.g = g;
	vertices->colour.b = b;
	vertices->colour.a = 0xff;
	vertices->u = 0.0f;
	vertices->v = 0.0f;
	vertices++;
	vertices->x = x2;
	vertices->y = y2;
	vertices->z = position->z;
	vertices->rhw = 0.1f;
	vertices->colour.r = r;
	vertices->colour.g = g;
	vertices->colour.b = b;
	vertices->colour.a = 0xff;
	vertices->u = 0.0f;
	vertices->v = v1;
	if (index) { }
	vertices++;
	vertices->x = x1;
	vertices->y = y2;
	vertices->z = position->z;
	vertices->rhw = 0.1f;
	vertices->colour.r = r;
	vertices->colour.g = g;
	vertices->colour.b = b;
	vertices->colour.a = 0xff;
	vertices->u = 1.0f;
	vertices->v = v1;
	vertices++;
	lens_buffer[type].vertices = vertices;
	lens_buffer[type].number_of_vertices += 4;
	lens_buffer[type].number_of_indices += 6;
}

// FUNCTION: 0x4473a0
void draw_3d_flare_lens_reflections(void)
{
	int loop;

	func_416a90(1);
	set_d3d_vertex_format(FLARE_VERTEX_FORMAT);
	set_vertex_shader(-1);
	set_pixel_shader(-1);
	set_d3d_texture_stage_state_without_flush(0, 0xb, 0);
	set_d3d_texture_stage_state_without_flush(0, 1, 4);
	set_d3d_texture_stage_state_without_flush(0, 2, 2);
	set_d3d_texture_stage_state_without_flush(0, 3, 0);
	set_d3d_texture_stage_state_without_flush(0, 4, 4);
	set_d3d_texture_stage_state_without_flush(0, 5, 2);
	set_d3d_texture_stage_state_without_flush(0, 6, 0);
	set_d3d_texture_stage_state_without_flush(1, 1, 1);
	set_d3d_texture_stage_state_without_flush(1, 4, 1);
	for (loop = 0; loop < NUMBER_OF_LENS_TEXTURES; loop++)
	{
		TEXTURE *texture;

		if (!lens_buffer[loop].number_of_indices)
			continue;
		texture = lens_textures[loop];
		if (!texture)
			continue;
		set_d3d_texture_without_flush(0, texture);
		set_d3d_stream(0, lens_buffer[loop].vertex_buffer, sizeof(FLARE_VERTEX));
		set_d3d_indices(lens_buffer[loop].index_buffer, 0);
		draw_d3d_triangle_list(0, lens_buffer[loop].number_of_vertices, 0, lens_buffer[loop].number_of_indices);
	}
}

// FUNCTION: 0x4474c0
float get_flare_occlusion(LIGHT_FLARE *flare, VECTOR *position, int slot)
{
	OCCLUSION_SLOT *occlusion = &occlusion_query_slots[slot];
	float visibility;

	if (occlusion->issued)
	{
		if (get_d3d_occlusion_query_result(occlusion->query, &occlusion->number_of_visible_pixels) == 0)
			occlusion->issued = 0;
	}
	if (!occlusion->issued)
	{
		begin_d3d_occlusion_query(occlusion->query);
		occlusion->number_of_pixels = draw_flare_occlusion_quads(flare, position);
		end_d3d_occlusion_query(occlusion->query);
		occlusion->issued = 1;
	}
	visibility = (float)occlusion->number_of_visible_pixels / (float)occlusion->number_of_pixels;
	return CLAMP(visibility, 0.0f, 1.0f);
}

// FUNCTION: 0x447580
void create_flare_occlusion_slots(void)
{
	int loop;

	memset(occlusion_query_slots, 0, sizeof(occlusion_query_slots));
	occlusion_vertex_buffer = create_d3d_vertex_buffer(6 * sizeof(FLARE_VERTEX), 0x208, FLARE_VERTEX_FORMAT, 0);
	for (loop = 0; loop < NUMBER_OF_OCCLUSION_SLOTS; loop++)
		occlusion_query_slots[loop].query = create_d3d_occlusion_query();
}

// FUNCTION: 0x4475d0
void destroy_flare_occlusion_slots(void)
{
	int loop;

	if (occlusion_vertex_buffer)
	{
		release_d3d_vertex_buffer(occlusion_vertex_buffer);
		occlusion_vertex_buffer = NULL;
	}
	for (loop = 0; loop < NUMBER_OF_OCCLUSION_SLOTS; loop++)
	{
		if (occlusion_query_slots[loop].query)
		{
			release_d3d_occlusion_query(occlusion_query_slots[loop].query);
			occlusion_query_slots[loop].query = NULL;
		}
	}
}

/* source uncertain: the texture coordinates and sample_height as locals */
// FUNCTION: 0x447620
int draw_flare_occlusion_quads(LIGHT_FLARE *flare, VECTOR *position)
{
	int number_of_pixels;
	float screen_width;
	float u0;
	float v0;
	float u1;
	float v1;
	float height;
	float width;
	float sample_height;
	FLARE_VERTEX *vertex;
	float screen_height;

	vertex = lock_d3d_vertex_buffer(occlusion_vertex_buffer, 0, 0, 1);
	number_of_pixels = 0;
	screen_width = (float)ceil(ui_viewport.x2 - ui_viewport.x1);
	screen_height = (float)ceil(ui_viewport.y2 - ui_viewport.y1);
	width = flare->sample_radius;
	sample_height = width;
	width *= screen_width * (1.0f / 640.0f);
	height = sample_height * (screen_height * (1.0f / 480.0f));
	number_of_pixels += width * height * 4.0f;
	u0 = 0.0f;
	v0 = 0.0f;
	u1 = 1.0f;
	v1 = 1.0f;
	vertex->x = position->x + width;
	vertex->y = position->y - height;
	vertex->z = position->z;
	vertex->rhw = position->w;
	vertex->colour.r = 0xff;
	vertex->colour.g = 0;
	vertex->colour.b = 0;
	vertex->colour.a = 0xff;
	vertex->u = u1;
	vertex->v = v0;
	vertex++;
	vertex->x = position->x - width;
	vertex->y = position->y - height;
	vertex->z = position->z;
	vertex->rhw = position->w;
	vertex->colour.r = 0xff;
	vertex->colour.g = 0;
	vertex->colour.b = 0;
	vertex->colour.a = 0xff;
	vertex->u = u0;
	vertex->v = v0;
	vertex++;
	vertex->x = position->x - width;
	vertex->y = position->y + height;
	vertex->z = position->z;
	vertex->rhw = position->w;
	vertex->colour.r = 0xff;
	vertex->colour.g = 0;
	vertex->colour.b = 0;
	vertex->colour.a = 0xff;
	vertex->u = u0;
	vertex->v = v1;
	vertex++;
	vertex->x = position->x + width;
	vertex->y = position->y - height;
	vertex->z = position->z;
	vertex->rhw = position->w;
	vertex->colour.r = 0xff;
	vertex->colour.g = 0;
	vertex->colour.b = 0;
	vertex->colour.a = 0xff;
	vertex->u = u1;
	vertex->v = v0;
	vertex++;
	vertex->x = position->x - width;
	vertex->y = position->y + height;
	vertex->z = position->z;
	vertex->rhw = position->w;
	vertex->colour.r = 0xff;
	vertex->colour.g = 0;
	vertex->colour.b = 0;
	vertex->colour.a = 0xff;
	vertex->u = u0;
	vertex->v = v1;
	vertex++;
	vertex->x = position->x + width;
	vertex->y = position->y + height;
	vertex->z = position->z;
	vertex->rhw = position->w;
	vertex->colour.r = 0xff;
	vertex->colour.g = 0;
	vertex->colour.b = 0;
	vertex->colour.a = 0xff;
	vertex->u = u0;
	vertex->v = v1;
	vertex++;
	number_of_occlusion_quads = 1;
	unlock_d3d_vertex_buffer(occlusion_vertex_buffer);
	set_d3d_stream(0, occlusion_vertex_buffer, sizeof(FLARE_VERTEX));
	set_d3d_render_state_without_flush(0x7, 1);
	set_d3d_render_state_without_flush(0xe, 0);
	set_d3d_render_state_without_flush(0x89, 0);
	set_d3d_render_state_without_flush(0x13, 2);
	set_d3d_render_state_without_flush(0x14, 1);
	set_d3d_render_state_without_flush(0x16, 1);
	set_d3d_render_state_without_flush(0xa8, 0);
	set_d3d_texture_stage_state_without_flush(0, 1, 3);
	set_d3d_texture_stage_state_without_flush(0, 4, 3);
	draw_d3d_primitives(4, 0, number_of_occlusion_quads * 2);
	set_d3d_render_state_without_flush(0x13, 2);
	set_d3d_render_state_without_flush(0x14, 2);
	set_d3d_texture_stage_state_without_flush(0, 1, 4);
	set_d3d_texture_stage_state_without_flush(0, 4, 4);
	set_d3d_render_state_without_flush(0xa8, 0xf);
	return number_of_pixels;
}

// FUNCTION: 0x447940
int get_free_flare_occlusion_slot(void)
{
	int loop;

	for (loop = 0; loop < NUMBER_OF_OCCLUSION_SLOTS; loop++)
	{
		if (!occlusion_query_slots[loop].used)
		{
			occlusion_query_slots[loop].used = 1;
			return loop;
		}
	}
#line 2205 "\modules5\3d\pc\3dflares.c"
	set_error_location(__FILE__, __LINE__, 0);
	error_printf("Not enough free flare occlusion slots");
	return -1;
}

// FUNCTION: 0x4479a0
void begin_3d_track_lights(TEXTURE *texture)
{
	number_of_track_lights = 0;
	total_flare_count = 0;
	track_light_tex = texture;
	get_3d_flare_vertices(0);
	viewport_half_width = (ui_viewport.x2 - ui_viewport.x1) * 0.5f;
	viewport_half_height = (ui_viewport.y2 - ui_viewport.y1) * 0.5f;
}

// FUNCTION: 0x447a00
void render_3d_track_lights(int number_of_lights, VECTOR *lights)
{
	VECTOR screen_position;
	int loop;

	for (loop = 0; loop < number_of_lights; loop++)
	{
		float size = lights[loop].w;

		if (get_3d_track_light_screen_position(&lights[loop], &screen_position, size))
			render_3d_track_light(&screen_position, size, &number_of_track_lights);
	}
}

// FUNCTION: 0x447a60
void end_3d_track_lights(void)
{
	flare_vertex_buffer_locked = 0;
	light_vertices = NULL;
	unlock_d3d_vertex_buffer(flare_vertex_buffer[vertex_buffer_index]);
	if (!number_of_track_lights)
		return;
	func_416a90(1);
	set_d3d_vertex_format(FLARE_VERTEX_FORMAT);
	set_vertex_shader(-1);
	set_pixel_shader(-1);
	set_d3d_render_state_without_flush(0x1b, 1);
	set_d3d_render_state_without_flush(0xf, 0);
	set_d3d_render_state_without_flush(0x13, 2);
	set_d3d_render_state_without_flush(0x14, 2);
	set_d3d_render_state_without_flush(0x16, 1);
	set_d3d_render_state_without_flush(0x88, 1);
	set_d3d_render_state_without_flush(0x89, 0);
	set_d3d_render_state_without_flush(0x1d, 0);
	set_d3d_render_state_without_flush(0x7, 1);
	set_d3d_render_state_without_flush(0xe, 0);
	set_d3d_stream(0, flare_vertex_buffer[vertex_buffer_index], sizeof(FLARE_VERTEX));
	set_d3d_texture_without_flush(0, track_light_tex);
	set_d3d_sampler_state_without_flush(0, 5, 2);
	set_d3d_sampler_state_without_flush(0, 6, 2);
	set_d3d_sampler_state_without_flush(0, 7, 0);
	set_d3d_texture_stage_state_without_flush(0, 0xb, 0);
	set_d3d_texture_stage_state_without_flush(0, 1, 4);
	set_d3d_texture_stage_state_without_flush(0, 2, 2);
	set_d3d_texture_stage_state_without_flush(0, 3, 0);
	set_d3d_texture_stage_state_without_flush(0, 4, 4);
	set_d3d_texture_stage_state_without_flush(0, 5, 2);
	set_d3d_texture_stage_state_without_flush(0, 6, 0);
	set_d3d_texture_stage_state_without_flush(1, 1, 1);
	set_d3d_texture_stage_state_without_flush(1, 4, 1);
	draw_d3d_primitives(4, 0, number_of_track_lights * 2);
	set_d3d_render_state_without_flush(0x7, 0);
	vertex_buffer_index++;
	if (vertex_buffer_index == NUMBER_OF_FLARE_BUFFERS)
		vertex_buffer_index = 0;
}
