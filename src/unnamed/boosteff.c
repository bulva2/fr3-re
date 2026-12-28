/* The full-screen effect of the boost ("3D Boost Effect"): rays that move out from the centre of the viewport and show a small copy
   of the screen. Original name and file unknown; names are ours. Original range 0x45ce10-0x45dabb. */

#include <math.h>
#include <memalloc.h>
#include <safemem.h>
#include <maths.h>
#include <pshader.h>
#include <d3dwrap.h>
#include <effwrap.h>
#include <ui_sys.h>
#include <winsize.h>
#include <d3dinfo.h>

#define PI 3.14159265359
#define NUMBER_OF_RAYS 32
#define NUMBER_OF_BUFFERS 3
#define NUMBER_OF_VERTICES 512
#define NUMBER_OF_QUADS (NUMBER_OF_VERTICES / 4)
#define VERTEX_FORMAT 0x144
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define SIGN(x) ((x) > 0.0f ? 1.0f : -1.0f)
#define RANDOM_NUMBER() (boost_random_seed = boost_random_seed * 1103515245 + 12345, (boost_random_seed >> 16) & 0x7fff)

typedef struct
{
	unsigned char b, g, r, a;
} BOOST_COLOUR;

/* one ray in the first quarter of the circle: the outer edge and the inner edge, -1 to 1 */
typedef struct
{
	float x1;
	float y1;
	float x2;
	float y2;
	float inner_x1;
	float inner_y1;
	float inner_x2;
	float inner_y2;
} BOOST_RAY;

typedef struct
{
	float x;
	float y;
	float z;
	float w;
	BOOST_COLOUR colour;
	float u;
	float v;
} BOOST_VERTEX;

extern int application_video_height;
extern int get_renderer_type(void);
extern void add_device_functions(void (*release)(void), void (*restore)(void));
extern void set_d3d_pipeline_type(int a);
extern void set_vertex_shader(int a);
extern void set_d3d_vertex_format(int vertex_format);
extern void set_d3d_alpha_fog_zbuffer(int a, int b, int c, int d);
extern void set_d3d_stream(int stream, struct D3D_BUFFER *vertices, int vertex_size);
extern void set_d3d_indices(struct D3D_BUFFER *indices, int base_vertex);
extern void set_d3d_texture(int stage, void *texture);
extern void set_d3d_render_state_without_flush(int state, unsigned long value);
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, unsigned long value);
extern void set_d3d_sampler_state_without_flush(int stage, int state, unsigned long value);

int boost_effect_created = 0;
int boost_effect_active = 0;
MEMORY_POOL boost_effect_pool = NO_MEMORY_POOL;
BOOST_RAY *boost_rays = 0;
int boost_random_seed = 1;
int boost_buffer_index = 0;
unsigned int boost_number_of_vertices = 0;
BOOST_VERTEX *boost_vertices = 0;

void *boost_effect_screen_texture;
void *boost_effect_target_surface;
int boost_max_vertices;
FULLSCREEN_EFFECT_HANDLE boost_effect;
float boost_texture_v_scale;
struct D3D_BUFFER *boost_effect_index_buffer;
float boost_effect_screen_x;
float boost_effect_screen_y;
float boost_effect_u_offset;
float boost_effect_v_offset;
float boost_effect_u_scale;
BOOST_COLOUR boost_rgba_colour;
struct D3D_BUFFER *boost_vertex_buffers[NUMBER_OF_BUFFERS];

void release_boost_surfaces(void);
void restore_boost_surfaces(void);
void create_boost_vertex_buffers(void);
void release_boost_vertex_buffers(void);
void initialise_boost_rays(void);
void shuffle_boost_rays(void);
void copy_boost_ray(BOOST_RAY *destination, BOOST_RAY *source);
void initialise_boost_ray(int index, float ray_angle);
void set_boost_render_states(void);
void add_boost_ray(int index, float width, float height, float alpha);
void add_boost_quad(BOOST_RAY *ray, float width, float height);
void draw_boost_screen(void);
void draw_boost_rays(void);

// FUNCTION: 0x45ce10
void initialise_boost_effect(void)
{
	unsigned int loop;
	unsigned short *indices;
	int index;

	switch (get_renderer_type())
	{
		case 1:
		case 2:
			return;
	}
	if (!d3d.target)
		return;
	boost_effect_pool = create_memory_pool("3D Boost Effect");
	boost_rays = safe_malloc_aligned_memory(boost_effect_pool, NUMBER_OF_RAYS * sizeof(BOOST_RAY), 128);
	boost_effect_created = 1;
	initialise_boost_rays();
	boost_effect = create_fullscreen_effect(256, 256, 1, 1, 255, 1);
	get_fullscreen_effect_surface(boost_effect, EFFECT_SURFACE_1, &boost_effect_target_surface, &boost_effect_screen_texture);
	create_boost_vertex_buffers();
	boost_max_vertices = NUMBER_OF_VERTICES;
	boost_effect_index_buffer = create_d3d_index_buffer(NUMBER_OF_QUADS * 6 * sizeof(unsigned short), 8, 0x65, 1);
	indices = lock_d3d_index_buffer(boost_effect_index_buffer, 0, 0, 0);
	index = 0;
	for (loop = 0; loop < NUMBER_OF_QUADS; loop++)
	{
		*indices++ = index;
		*indices++ = index + 1;
		*indices++ = index + 2;
		*indices++ = index;
		*indices++ = index + 2;
		*indices++ = index + 3;
		index += 4;
	}
	unlock_d3d_index_buffer(boost_effect_index_buffer);
	add_device_functions(release_boost_surfaces, restore_boost_surfaces);
}

// FUNCTION: 0x45cf50
void release_boost_surfaces(void)
{
	release_boost_vertex_buffers();
	boost_effect_target_surface = 0;
	boost_effect_screen_texture = 0;
	boost_effect_active = 0;
}

// FUNCTION: 0x45cf70
void restore_boost_surfaces(void)
{
	create_boost_vertex_buffers();
	get_fullscreen_effect_surface(boost_effect, EFFECT_SURFACE_1, &boost_effect_target_surface, &boost_effect_screen_texture);
	boost_effect_active = 0;
}

// FUNCTION: 0x45cfa0
void deinitialise_boost_effect(void)
{
	if (!boost_effect_created)
		return;
	safe_free(boost_effect_pool, boost_rays);
	boost_effect_created = 0;
	release_fullscreen_effect(boost_effect);
	release_boost_vertex_buffers();
	release_d3d_index_buffer(boost_effect_index_buffer);
	boost_effect_index_buffer = 0;
}

// FUNCTION: 0x45cff0
void create_boost_vertex_buffers(void)
{
	int loop;

	for (loop = 0; loop < NUMBER_OF_BUFFERS; loop++)
		boost_vertex_buffers[loop] = create_d3d_vertex_buffer(NUMBER_OF_VERTICES * sizeof(BOOST_VERTEX), 0x208, VERTEX_FORMAT, 0);
}

// FUNCTION: 0x45d020
void release_boost_vertex_buffers(void)
{
	int loop;

	for (loop = 0; loop < NUMBER_OF_BUFFERS; loop++)
	{
		release_d3d_vertex_buffer(boost_vertex_buffers[loop]);
		boost_vertex_buffers[loop] = 0;
	}
}

// FUNCTION: 0x45d050
void initialise_boost_rays(void)
{
	int loop;

	for (loop = 0; loop < NUMBER_OF_RAYS; loop++)
		initialise_boost_ray(loop, loop * (1.0f / 31.0f) * 0.760854483f + 0.0122718466f);
	shuffle_boost_rays();
}

// FUNCTION: 0x45d090
void shuffle_boost_rays(void)
{
	int loop;

	for (loop = 0; loop < NUMBER_OF_RAYS; loop++)
	{
		int random = RANDOM_NUMBER() % NUMBER_OF_RAYS;
		BOOST_RAY *first = &boost_rays[loop];
		BOOST_RAY *second = &boost_rays[random];
		BOOST_RAY ray;

		copy_boost_ray(&ray, first);
		copy_boost_ray(first, second);
		copy_boost_ray(second, &ray);
	}
}

// FUNCTION: 0x45d110
void copy_boost_ray(BOOST_RAY *destination, BOOST_RAY *source)
{
	destination->x1 = source->x1;
	destination->y1 = source->y1;
	destination->x2 = source->x2;
	destination->y2 = source->y2;
	destination->inner_x1 = source->inner_x1;
	destination->inner_y1 = source->inner_y1;
	destination->inner_x2 = source->inner_x2;
	destination->inner_y2 = source->inner_y2;
}

// FUNCTION: 0x45d150
void initialise_boost_ray(int index, float ray_angle)
{
	BOOST_RAY *ray = &boost_rays[index];
	double angle = ray_angle;
	float ly2;
	float inverse_length;
	float lx1;
	float sum;
	float half_width;
	float direction_x;
	float ax1;
	float x2;
	float lx2;
	float y;
	float ay2;
	float y2;
	float ay1;
	float length;
	float direction_y;
	float x1;
	float ax2;
	float ly1;
	float side_x;
	float x;
	float y1;
	float side_y;

	if (angle >= PI / 4.0)
	{
		y = 1.0f;
		if (angle >= PI / 2.0)
			x = 0.0f;
		else
			x = 1.0f / (float)tan(angle);
	}
	else
	{
		x = 1.0f;
		y = (float)tan(angle);
	}
	sum = x * x + y * y;
	length = (float)sqrt(sum);
	inverse_length = 1.0f / length;
	direction_x = x * inverse_length;
	direction_y = y * inverse_length;
	half_width = 0.03125f;
	side_x = direction_y * half_width;
	side_y = -direction_x * half_width;
	ax1 = x;
	ax1 -= side_x;
	if (ax1 < 0.0f)
		x1 = 0.0f;
	else
	{
		if (ax1 > 1.0f)
			lx1 = 1.0f;
		else
			lx1 = ax1;
		x1 = lx1;
	}
	ray->x1 = x1;
	ay1 = y;
	ay1 -= side_y;
	if (ay1 < 0.0f)
		y1 = 0.0f;
	else
	{
		if (ay1 > 1.0f)
			ly1 = 1.0f;
		else
			ly1 = ay1;
		y1 = ly1;
	}
	ray->y1 = y1;
	ax2 = x;
	ax2 += side_x;
	if (ax2 < 0.0f)
		x2 = 0.0f;
	else
	{
		if (ax2 > 1.0f)
			lx2 = 1.0f;
		else
			lx2 = ax2;
		x2 = lx2;
	}
	ray->x2 = x2;
	ay2 = y;
	ay2 += side_y;
	if (ay2 < 0.0f)
		y2 = 0.0f;
	else
	{
		if (ay2 > 1.0f)
			ly2 = 1.0f;
		else
			ly2 = ay2;
		y2 = ly2;
	}
	ray->y2 = y2;
	if (index & 1)
	{
		ray->inner_x1 = ray->x1 * 0.1f;
		ray->inner_y1 = ray->y1 * 0.1f;
		ray->inner_x2 = ray->x2 * 0.1f;
		ray->inner_y2 = ray->y2 * 0.1f;
	}
	else
	{
		ray->inner_x1 = ray->x1 * 0.2f;
		ray->inner_y1 = ray->y1 * 0.2f;
		ray->inner_x2 = ray->x2 * 0.2f;
		ray->inner_y2 = ray->y2 * 0.2f;
	}
}

// FUNCTION: 0x45d3d0
void set_boost_render_states(void)
{
	set_d3d_pipeline_type(1);
	set_d3d_vertex_format(VERTEX_FORMAT);
	set_vertex_shader(-1);
	set_pixel_shader(-1);
	set_d3d_alpha_fog_zbuffer(1, 0, 1, 0);
	set_d3d_render_state_without_flush(0x16, 1);
	set_d3d_render_state_without_flush(0x88, 1);
	set_d3d_render_state_without_flush(0x1d, 0);
	set_d3d_render_state_without_flush(0x1b, 1);
	set_d3d_render_state_without_flush(0xf, 0);
	set_d3d_render_state_without_flush(0x13, 5);
	set_d3d_render_state_without_flush(0x14, 6);
	set_d3d_render_state_without_flush(7, 0);
	set_d3d_render_state_without_flush(0x91, 1);
	set_d3d_render_state_without_flush(0x93, 1);
	set_d3d_render_state_without_flush(0x92, 1);
	set_d3d_render_state_without_flush(0x94, 1);
	set_d3d_texture_stage_state_without_flush(0, 1, 5);
	set_d3d_texture_stage_state_without_flush(0, 2, 2);
	set_d3d_texture_stage_state_without_flush(0, 3, 0);
	set_d3d_texture_stage_state_without_flush(0, 4, 4);
	set_d3d_texture_stage_state_without_flush(0, 5, 2);
	set_d3d_texture_stage_state_without_flush(0, 6, 0);
	set_d3d_sampler_state_without_flush(0, 5, 2);
	set_d3d_sampler_state_without_flush(0, 6, 2);
	set_d3d_sampler_state_without_flush(0, 1, 3);
	set_d3d_sampler_state_without_flush(0, 2, 3);
	set_d3d_texture_stage_state_without_flush(1, 1, 1);
	set_d3d_texture_stage_state_without_flush(1, 4, 1);
	set_d3d_texture(0, boost_effect_screen_texture);
}

/* Draws the rays of one viewport; time moves them, strength is how strong they are. */
/* source uncertain: only the height has a local of its own */
// FUNCTION: 0x45d590
void draw_boost_effect(float time, float strength)
{
	float inverse_width;
	float half_height;
	int loop;
	float half_width;
	float height;

	if (!boost_effect_created)
		return;
	set_boost_render_states();
	boost_effect_screen_x = (ui_viewport.x2 + ui_viewport.x1) * 0.5f;
	boost_effect_screen_y = (ui_viewport.y2 + ui_viewport.y1) * 0.5f;
	half_width = (ui_viewport.x2 - ui_viewport.x1);
	half_width *= 0.5f;
	height = (ui_viewport.y2 - ui_viewport.y1);
	half_height = height;
	half_height *= 0.5f;
	inverse_width = 1.0f / application_video_width;
	boost_effect_u_offset = ui_viewport.x1 * inverse_width;
	boost_effect_v_offset = ui_viewport.y1 * (1.0f / application_video_height);
	boost_effect_u_scale = (ui_viewport.x2 - ui_viewport.x1) * inverse_width;
	boost_texture_v_scale = height * (1.0f / application_video_height);
	boost_vertices = lock_d3d_vertex_buffer(boost_vertex_buffers[boost_buffer_index], 0, 0, 1);
	boost_number_of_vertices = 0;
	for (loop = 0; loop < NUMBER_OF_RAYS; loop++)
	{
		float alpha = frac(loop * 0.03125f + time);

		add_boost_ray(loop, half_width, half_height, alpha * strength);
	}
	unlock_d3d_vertex_buffer(boost_vertex_buffers[boost_buffer_index]);
	boost_vertices = 0;
	if (boost_number_of_vertices && boost_effect_active)
		draw_boost_rays();
	boost_buffer_index++;
	if (boost_buffer_index == NUMBER_OF_BUFFERS)
		boost_buffer_index = 0;
}

// FUNCTION: 0x45d720
void update_boost_effect_screen(void)
{
	if (!boost_effect_created)
		return;
	draw_boost_screen();
	boost_effect_active = 1;
}

/* Adds a ray to all four quarters of the circle. */
// FUNCTION: 0x45d740
void add_boost_ray(int index, float width, float height, float alpha)
{
	BOOST_RAY *ray = &boost_rays[index];
	float opacity;

	opacity = (1.0f - ray->y1 * ray->y1) * alpha;
	boost_rgba_colour.r = 134;
	boost_rgba_colour.g = 134;
	boost_rgba_colour.b = 134;
	boost_rgba_colour.a = opacity * 255.0f;
	if (boost_rgba_colour.a < 32)
		return;
	add_boost_quad(ray, width, height);
	add_boost_quad(ray, width, -height);
	add_boost_quad(ray, -width, height);
	add_boost_quad(ray, -width, -height);
}

// FUNCTION: 0x45d7e0
void add_boost_quad(BOOST_RAY *ray, float width, float height)
{
	float sign_x;
	float sign_y;

	sign_x = SIGN(width);
	sign_y = SIGN(height);
	boost_vertices->x = ray->x1 * width + boost_effect_screen_x;
	boost_vertices->y = ray->y1 * height + boost_effect_screen_y;
	boost_vertices->z = 0.1f;
	boost_vertices->w = 0.1f;
	boost_vertices->colour = boost_rgba_colour;
	boost_vertices->u = (ray->x1 * sign_x + 1.0f) * 0.5f * boost_effect_u_scale + boost_effect_u_offset;
	boost_vertices->v = (ray->y1 * sign_y + 1.0f) * 0.5f * boost_texture_v_scale + boost_effect_v_offset;
	boost_vertices++;
	boost_number_of_vertices++;
	boost_vertices->x = ray->x2 * width + boost_effect_screen_x;
	boost_vertices->y = ray->y2 * height + boost_effect_screen_y;
	boost_vertices->z = 0.1f;
	boost_vertices->w = 0.1f;
	boost_vertices->colour = boost_rgba_colour;
	boost_vertices->u = (ray->x2 * sign_x + 1.0f) * 0.5f * boost_effect_u_scale + boost_effect_u_offset;
	boost_vertices->v = (ray->y2 * sign_y + 1.0f) * 0.5f * boost_texture_v_scale + boost_effect_v_offset;
	boost_vertices++;
	boost_number_of_vertices++;
	boost_vertices->x = ray->inner_x1 * width + boost_effect_screen_x;
	boost_vertices->y = ray->inner_y1 * height + boost_effect_screen_y;
	boost_vertices->z = 0.1f;
	boost_vertices->w = 0.1f;
	boost_vertices->colour = boost_rgba_colour;
	boost_vertices->colour.a = boost_rgba_colour.a >> 2;
	boost_vertices->u = (ray->inner_x1 * sign_x + 1.0f) * 0.5f * boost_effect_u_scale + boost_effect_u_offset;
	boost_vertices->v = (ray->inner_y1 * sign_y + 1.0f) * 0.5f * boost_texture_v_scale + boost_effect_v_offset;
	boost_vertices++;
	boost_number_of_vertices++;
	boost_vertices->x = ray->inner_x2 * width + boost_effect_screen_x;
	boost_vertices->y = ray->inner_y2 * height + boost_effect_screen_y;
	boost_vertices->z = 0.1f;
	boost_vertices->w = 0.1f;
	boost_vertices->colour = boost_rgba_colour;
	boost_vertices->colour.a = boost_rgba_colour.a >> 2;
	boost_vertices->u = (ray->inner_x2 * sign_x + 1.0f) * 0.5f * boost_effect_u_scale + boost_effect_u_offset;
	boost_vertices->v = (ray->inner_y2 * sign_y + 1.0f) * 0.5f * boost_texture_v_scale + boost_effect_v_offset;
	boost_vertices++;
	boost_number_of_vertices++;
}

/* Copies the screen into the effect's texture. */
// FUNCTION: 0x45da30
void draw_boost_screen(void)
{
	draw_fullscreen_effect(boost_effect, 0, 1, 1, 0, EFFECT_SURFACE_SCREEN, EFFECT_SURFACE_1, 0);
}

// FUNCTION: 0x45da60
void draw_boost_rays(void)
{
	set_d3d_stream(0, boost_vertex_buffers[boost_buffer_index], sizeof(BOOST_VERTEX));
	set_d3d_indices(boost_effect_index_buffer, 0);
	draw_d3d_triangle_list(0, boost_number_of_vertices, 0, boost_number_of_vertices / 4 * 6);
}

// FUNCTION: 0x45dab0
void stop_boost_effect(void)
{
	boost_effect_active = 0;
}
