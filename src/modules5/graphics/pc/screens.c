/* \modules5\graphics\pc\screens.c: the pool of screens (textures, render targets and cube maps), locking them, and filling or drawing
   rectangles of the current target. Names are ours. */

#include <stddef.h>
#include <math.h>
#include <debug.h>
#include <d3dwrap.h>
#include <matrix.h>
#include <rgb.h>
#include <textsys.h>
#include <vector.h>
#include <vertex.h>
#include <winmain.h>
#include <winsize.h>
#include <d3dinfo.h>

#define MAX_SCREENS 8192
#define CUBE_FACES 6

typedef struct
{
	int format_index;
	unsigned short width;
	unsigned short height;
	unsigned short bits_per_pixel;
	unsigned short locked : 1;
	unsigned short loaded : 1;
	unsigned short flag_2 : 1;
	unsigned short flag_3 : 1;
	unsigned short flag_4 : 1;
	unsigned short render_target : 1;
	unsigned short flag_6 : 1;
	unsigned short has_alpha : 1;
	unsigned short is_surface : 1;
	unsigned short unused : 6;
	unsigned short cube_map : 1;
	int data_c;
	int data_10;
	int format;
	void *palette;
	struct D3D_TEXTURE *texture;
	struct D3D_TEXTURE *surface;
	struct D3D_TEXTURE *zbuffer;
	void *cube_texture;
	int lock_level;
	int recreate;
	RGB_COLOUR colour;
	int pitch;
	unsigned char *data;
} SCREEN;

typedef struct D3D_DEVICE D3D_DEVICE;

typedef struct
{
	void *methods_0[43];
	long (__stdcall *Clear)(D3D_DEVICE *device, unsigned long count, void *rectangles, unsigned long flags, unsigned long colour, float z,
		unsigned long stencil);
} D3D_DEVICE_VTBL;

struct D3D_DEVICE
{
	D3D_DEVICE_VTBL *lpVtbl;
};

typedef struct
{
	float x1;
	float y1;
	float x2;
	float y2;
} UI_VIEWPORT;

#define D3DCOLOR_ARGB(a, r, g, b) ((unsigned long)((((a) & 0xff) << 24) | (((r) & 0xff) << 16) | (((g) & 0xff) << 8) | ((b) & 0xff)))

extern int d3d_device_ready;
extern int d3d_scene_begun;
extern int depth_compare_function;
extern UI_VIEWPORT ui_viewport;

extern int lock_d3d_texture(void *texture, int level, unsigned char **data, int *pitch);
extern int unlock_d3d_texture(void *texture, int level);
extern int lock_d3d_surface(void *surface, unsigned char **data, int *pitch);
extern int unlock_d3d_surface(void *surface);
extern int lock_d3d_cube_texture(void *texture, int face, unsigned char **data, int *pitch);
extern int unlock_d3d_cube_texture(void *texture, int face);
extern int get_display_format(void);
extern void *create_d3d_surface(int width, int height, int flag);
extern void free_d3d_surface(void *surface);
extern int begin_d3d_scene(void);
extern int end_d3d_scene(void);
extern void flush_current_triangle_slot(void);
extern void restore_texture_screen(SCREEN *screen);
extern void initialise_texture_screen(SCREEN *screen, int width, int height, int format_index, int levels, int render_target);
extern void initialise_cube_map_texture_screen(SCREEN *screen, int size, int format_index, int levels, int render_target);
extern int install_texture(SCREEN *screen, void *image, int image_width, int image_height, int bw);
extern void get_pixel_format(int format, unsigned int *red_mask, int *red_shift, unsigned int *green_mask, int *green_shift,
	unsigned int *blue_mask, int *blue_shift, unsigned int *alpha_mask, int *alpha_shift, unsigned int *bytes_per_pixel);
extern void draw_flat_polygon(VERTEX *polygon, unsigned long colour, unsigned long specular);
extern void draw_textured_flat_polygon(VERTEX *polygon, unsigned long colour, unsigned long specular);
extern void set_d3d_alpha_fog_zbuffer(int alpha, int fog, int zbuffer, int zbuffer_write);
extern void set_d3d_flat_shading(void);
extern void set_d3d_gouraud_shading(void);
extern void set_d3d_render_state(int state, unsigned long value);
extern int set_d3d_render_state_without_flush(int state, unsigned long value);
extern void set_d3d_texture(int stage, void *texture);
extern void set_d3d_texture_without_flush(int stage, void *texture);
extern void set_d3d_texture_stage_state(int stage, int state, unsigned long value);
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, unsigned long value);
extern void set_d3d_sampler_state(int stage, int state, unsigned long value);

SCREEN *get_free_screen(void);
int destroy_screen(SCREEN *screen);
void set_active_screen_pixel_format(void);
int lock_cube_map_screen(SCREEN *screen, int face, int level);
int unlock_cube_map_screen(SCREEN *screen, int face, int level);
unsigned char *get_screen_data(SCREEN *screen);
void deinitialise_screens(void);

int main_screen = 0;
SCREEN *active_screen = NULL;
SCREEN *active_render_target = NULL;
int surface_bits_per_pixel = 2;

SCREEN unread_screen; /* nothing reads it */
SCREEN screens_array[MAX_SCREENS + 1];
extern unsigned char *lock_data;
extern int lock_pitch;
extern int active_screen_red_shift;
extern int active_screen_green_shift;
extern int active_screen_blue_shift;
extern unsigned int active_screen_green_mask;
extern int active_screen_alpha_shift;
extern unsigned int active_screen_red_mask;
extern unsigned int active_screen_blue_mask;
extern unsigned int active_screen_alpha_mask;

// FUNCTION: 0x417000
void initialise_screens(void)
{
	int i;

	for (i = 0; i < MAX_SCREENS; i++)
		screens_array[i].loaded = 0;
	add_shutdown_function(deinitialise_screens);
}

// FUNCTION: 0x417030
SCREEN *create_surface_screen(int width, int height, int flag)
{
	SCREEN *screen = get_free_screen();

	screen->width = width;
	screen->height = height;
	screen->locked = 0;
	screen->flag_2 = flag;
	screen->pitch = 0;
	screen->data = NULL;
	screen->recreate = 0;
	screen->texture = NULL;
	screen->flag_3 = 0;
	screen->flag_4 = 0;
	screen->flag_6 = 0;
	screen->loaded = 1;
	screen->is_surface = 1;
	screen->bits_per_pixel = surface_bits_per_pixel;
	screen->surface = create_d3d_surface(width, height, flag);
	screen->zbuffer = NULL;
	return screen;
}

// FUNCTION: 0x4170c0
SCREEN *get_free_screen(void)
{
	int i;

	for (i = 0; i < MAX_SCREENS; i++)
	{
		if (!screens_array[i].loaded)
			return &screens_array[i];
	}
#line 146 "\modules5\graphics\pc\screens.c"
	set_error_location(__FILE__, __LINE__, 0);
	error_printf("Unable to create a free screen");
	return NULL;
}

// FUNCTION: 0x417110
SCREEN *create_texture_screen(int width, int height, int format_index, int levels)
{
	SCREEN *screen = get_free_screen();

	screen->width = width;
	screen->height = height;
	screen->locked = 0;
	screen->pitch = 0;
	screen->flag_2 = 0;
	screen->data = NULL;
	screen->loaded = 1;
	initialise_texture_screen(screen, width, height, format_index, levels, 0);
	return screen;
}

// FUNCTION: 0x417160
SCREEN *create_image_texture_screen(void *image, int width, int height, int bw)
{
	SCREEN *screen = get_free_screen();

	if (install_texture(screen, image, width, height, bw))
		return screen;
	return NULL;
}

// FUNCTION: 0x417180
SCREEN *create_render_target_screen(int width, int height, int format_index)
{
	SCREEN *screen = get_free_screen();

	screen->width = width;
	screen->height = height;
	screen->locked = 0;
	screen->flag_2 = 0;
	screen->pitch = 0;
	screen->loaded = 1;
	screen->data = NULL;
	initialise_texture_screen(screen, width, height, format_index, 1, 1);
	return screen;
}

#define COORD(n) ((float)(n) * 2.0f / (float)size - 1.0f)
#define SET_NORMAL_PIXEL(pixel) \
	normal.x = temp.x; \
	normal.y = temp.y; \
	normal.z = temp.z; \
	normal.w = 1.0f; \
	vector_xyz_normalise_function(&normal, &normal); \
	temp.x = normal.x; \
	temp.y = normal.y; \
	temp.z = normal.z; \
	(pixel).r = (temp.x * 0.5f + 0.5f) * 255.0f; \
	(pixel).g = (temp.y * 0.5f + 0.5f) * 255.0f; \
	(pixel).b = (temp.z * 0.5f + 0.5f) * 255.0f; \
	(pixel).a = 0

/* A cube map that holds the direction of each of its pixels as a colour. */
// FUNCTION: 0x4171d0
SCREEN *create_normalisation_cube_map_screen(int size, int format_index)
{
	SCREEN *screen = get_free_screen();
	float one;
	RGB_COLOUR *pixels;
	int row;
	VECTOR normal;
	float x;
	float y;
	float z;
	int column;

	screen->pitch = 0;
	screen->data = NULL;
	screen->cube_map = 1;
	screen->width = size;
	screen->locked = 0;
	screen->flag_2 = 0;
	screen->loaded = 1;
	screen->height = size;
	initialise_cube_map_texture_screen(screen, size, format_index, 1, 0);
	one = 1.0f;
	lock_cube_map_screen(screen, 3, 0);
	pixels = (RGB_COLOUR *)get_screen_data(screen);
	for (row = 0; row < size; row++)
	{
		for (column = 0; column < size; column++)
		{
			x = ((float)(column) * 2.0f / (float)size - 1.0f);
			y = -1.0f;
			z = ((float)(size - row) * 2.0f / (float)size - 1.0f);
			normal.x = x;
			normal.y = y;
			normal.z = z;
			normal.w = 1.0f;
			vector_xyz_normalise_function(&normal, &normal);
			x = normal.x;
			y = normal.y;
			z = normal.z;
			pixels[row * size + column].r = (unsigned char)(255.0f * (0.5f + 0.5f * x));
			pixels[row * size + column].g = (unsigned char)(255.0f * (0.5f + 0.5f * y));
			pixels[row * size + column].b = (unsigned char)(255.0f * (0.5f + 0.5f * z));
			pixels[row * size + column].a = 0;
		}
	}
	unlock_cube_map_screen(screen, 3, 0);
	lock_cube_map_screen(screen, 2, 0);
	pixels = (RGB_COLOUR *)get_screen_data(screen);
	for (row = 0; row < size; row++)
	{
		for (column = 0; column < size; column++)
		{
			x = ((float)(column) * 2.0f / (float)size - 1.0f);
			y = one;
			z = ((float)(row) * 2.0f / (float)size - 1.0f);
			normal.x = x;
			normal.y = y;
			normal.z = z;
			normal.w = 1.0f;
			vector_xyz_normalise_function(&normal, &normal);
			x = normal.x;
			y = normal.y;
			z = normal.z;
			pixels[row * size + column].r = (unsigned char)(255.0f * (0.5f + 0.5f * x));
			pixels[row * size + column].g = (unsigned char)(255.0f * (0.5f + 0.5f * y));
			pixels[row * size + column].b = (unsigned char)(255.0f * (0.5f + 0.5f * z));
			pixels[row * size + column].a = 0;
		}
	}
	unlock_cube_map_screen(screen, 2, 0);
	lock_cube_map_screen(screen, 0, 0);
	pixels = (RGB_COLOUR *)get_screen_data(screen);
	for (row = 0; row < size; row++)
	{
		for (column = 0; column < size; column++)
		{
			x = one;
			y = ((float)(size - row) * 2.0f / (float)size - 1.0f);
			z = ((float)(size - column) * 2.0f / (float)size - 1.0f);
			normal.x = x;
			normal.y = y;
			normal.z = z;
			normal.w = 1.0f;
			vector_xyz_normalise_function(&normal, &normal);
			x = normal.x;
			y = normal.y;
			z = normal.z;
			pixels[row * size + column].r = (unsigned char)(255.0f * (0.5f + 0.5f * x));
			pixels[row * size + column].g = (unsigned char)(255.0f * (0.5f + 0.5f * y));
			pixels[row * size + column].b = (unsigned char)(255.0f * (0.5f + 0.5f * z));
			pixels[row * size + column].a = 0;
		}
	}
	unlock_cube_map_screen(screen, 0, 0);
	lock_cube_map_screen(screen, 1, 0);
	pixels = (RGB_COLOUR *)get_screen_data(screen);
	for (row = 0; row < size; row++)
	{
		for (column = 0; column < size; column++)
		{
			x = -one;
			y = ((float)(size - row) * 2.0f / (float)size - 1.0f);
			z = ((float)(column) * 2.0f / (float)size - 1.0f);
			normal.x = x;
			normal.y = y;
			normal.z = z;
			normal.w = 1.0f;
			vector_xyz_normalise_function(&normal, &normal);
			x = normal.x;
			y = normal.y;
			z = normal.z;
			pixels[row * size + column].r = (unsigned char)(255.0f * (0.5f + 0.5f * x));
			pixels[row * size + column].g = (unsigned char)(255.0f * (0.5f + 0.5f * y));
			pixels[row * size + column].b = (unsigned char)(255.0f * (0.5f + 0.5f * z));
			pixels[row * size + column].a = 0;
		}
	}
	unlock_cube_map_screen(screen, 1, 0);
	lock_cube_map_screen(screen, 4, 0);
	pixels = (RGB_COLOUR *)get_screen_data(screen);
	for (row = 0; row < size; row++)
	{
		for (column = 0; column < size; column++)
		{
			x = ((float)(column) * 2.0f / (float)size - 1.0f);
			y = ((float)(size - row) * 2.0f / (float)size - 1.0f);
			z = one;
			normal.x = x;
			normal.y = y;
			normal.z = z;
			normal.w = 1.0f;
			vector_xyz_normalise_function(&normal, &normal);
			x = normal.x;
			y = normal.y;
			z = normal.z;
			pixels[row * size + column].r = (unsigned char)(255.0f * (0.5f + 0.5f * x));
			pixels[row * size + column].g = (unsigned char)(255.0f * (0.5f + 0.5f * y));
			pixels[row * size + column].b = (unsigned char)(255.0f * (0.5f + 0.5f * z));
			pixels[row * size + column].a = 0;
		}
	}
	unlock_cube_map_screen(screen, 4, 0);
	lock_cube_map_screen(screen, 5, 0);
	pixels = (RGB_COLOUR *)get_screen_data(screen);
	for (row = 0; row < size; row++)
	{
		for (column = 0; column < size; column++)
		{
			x = ((float)(size - column) * 2.0f / (float)size - 1.0f);
			y = ((float)(size - row) * 2.0f / (float)size - 1.0f);
			z = -one;
			normal.x = x;
			normal.y = y;
			normal.z = z;
			normal.w = 1.0f;
			vector_xyz_normalise_function(&normal, &normal);
			x = normal.x;
			y = normal.y;
			z = normal.z;
			pixels[row * size + column].r = (unsigned char)(255.0f * (0.5f + 0.5f * x));
			pixels[row * size + column].g = (unsigned char)(255.0f * (0.5f + 0.5f * y));
			pixels[row * size + column].b = (unsigned char)(255.0f * (0.5f + 0.5f * z));
			pixels[row * size + column].a = 0;
		}
	}
	unlock_cube_map_screen(screen, 5, 0);
	return screen;
}

// FUNCTION: 0x417c90
int destroy_screen(SCREEN *screen)
{
	if (!screen->flag_6)
	{
		if (!screen->flag_3)
		{
			if (screen->surface)
			{
				free_d3d_surface(screen->surface);
				screen->surface = NULL;
			}
			if (screen->texture)
			{
				release_d3d_texture(screen->texture);
				screen->texture = NULL;
			}
			if (screen->zbuffer)
			{
				free_d3d_surface(screen->zbuffer);
				screen->zbuffer = NULL;
			}
		}
		screen->loaded = 0;
	}
	return 1;
}

// FUNCTION: 0x417d00
void set_active_screen_pixel_format(void)
{
	if (active_screen)
		get_pixel_format(texture_formats[active_screen->format_index], &active_screen_red_mask, &active_screen_red_shift, &active_screen_green_mask, &active_screen_green_shift, &active_screen_blue_mask,
			&active_screen_blue_shift, &active_screen_alpha_mask, &active_screen_alpha_shift, NULL);
	else
		get_pixel_format(get_display_format(), &active_screen_red_mask, &active_screen_red_shift, &active_screen_green_mask, &active_screen_green_shift, &active_screen_blue_mask, &active_screen_blue_shift, &active_screen_alpha_mask,
			&active_screen_alpha_shift, NULL);
}

// FUNCTION: 0x417d80
int get_screen_bytes_per_pixel(SCREEN *screen)
{
	unsigned int bytes_per_pixel;

	get_pixel_format(texture_formats[active_screen->format_index], NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, &bytes_per_pixel);
	return bytes_per_pixel;
}

// FUNCTION: 0x417dc0
int lock_screen(SCREEN *screen, int level)
{
	if (screen)
	{
		if (screen->is_surface)
		{
			if (lock_d3d_surface(screen->surface, &screen->data, &screen->pitch))
			{
				screen->lock_level = level;
				screen->locked = 1;
			}
		}
		else
		{
			if (lock_d3d_texture(screen->texture, level, &screen->data, &screen->pitch))
			{
				screen->lock_level = level;
				screen->locked = 1;
			}
		}
		return screen->locked;
	}
	return lock_d3d_surface(NULL, &lock_data, &lock_pitch);
}

// FUNCTION: 0x417e50
int lock_cube_map_screen(SCREEN *screen, int face, int level)
{
	if (screen)
	{
		if (screen->cube_map)
		{
			if (lock_d3d_cube_texture(screen->cube_texture, face, &screen->data, &screen->pitch))
			{
				screen->lock_level = level;
				screen->locked = 1;
			}
		}
		return screen->locked;
	}
	return lock_d3d_surface(NULL, &lock_data, &lock_pitch);
}

// FUNCTION: 0x417eb0
int unlock_cube_map_screen(SCREEN *screen, int face, int level)
{
	if (screen)
	{
		if (screen->cube_map)
		{
			if (unlock_d3d_cube_texture(screen->cube_texture, face))
			{
				screen->locked = 0;
				return 1;
			}
			return 0;
		}
		lock_data = NULL;
		lock_pitch = 0;
		return unlock_d3d_cube_texture(NULL, face);
	}
	lock_data = NULL;
	lock_pitch = 0;
	return unlock_d3d_surface(NULL);
}

// FUNCTION: 0x417f10
int unlock_screen(SCREEN *screen, int level)
{
	if (screen)
	{
		if (screen->is_surface)
		{
			if (unlock_d3d_surface(screen->surface))
			{
				screen->locked = 0;
				return 1;
			}
			return 0;
		}
		if (unlock_d3d_texture(screen->texture, level))
		{
			screen->locked = 0;
			return 1;
		}
		return 0;
	}
	lock_data = NULL;
	lock_pitch = 0;
	return unlock_d3d_surface(NULL);
}

// FUNCTION: 0x417f70
int set_active_screen(SCREEN *screen)
{
	active_screen = screen;
	if (!screen)
		return 1;
	set_active_screen_pixel_format();
	return 1;
}

// FUNCTION: 0x417f90
SCREEN *get_active_screen(void)
{
	return active_screen;
}

// FUNCTION: 0x417fa0
int get_screen_pitch(SCREEN *screen)
{
	if (screen)
		return screen->pitch;
	return lock_pitch;
}

// FUNCTION: 0x417fb0
unsigned char *get_screen_data(SCREEN *screen)
{
	if (screen)
		return screen->data;
	return lock_data;
}

// FUNCTION: 0x417fc0
int get_screen_lock_level(SCREEN *screen)
{
	return screen->lock_level;
}

// FUNCTION: 0x417fd0
int get_screen_bits_per_pixel(SCREEN *screen)
{
	return screen->bits_per_pixel;
}

// FUNCTION: 0x417fe0
int get_screen_width(SCREEN *screen)
{
	if (screen)
		return screen->width;
	return application_video_width;
}

// FUNCTION: 0x418000
int get_screen_height(SCREEN *screen)
{
	if (screen)
		return screen->height;
	return application_video_height;
}

// FUNCTION: 0x418020
int get_screen_locked(SCREEN *screen)
{
	if (screen)
		return screen->locked;
	return 0;
}

// FUNCTION: 0x418040
RGB_COLOUR get_screen_colour(SCREEN *screen)
{
	return screen->colour;
}

// FUNCTION: 0x418050
void clear_render_target(RGB_COLOUR colour)
{
	if (!d3d_device_ready || (!active_render_target && active_screen))
		return;
	d3d.device->lpVtbl->Clear(d3d.device, 0, NULL, 1, D3DCOLOR_ARGB(0, colour.r, colour.g, colour.b), 1.0f, 0);
}

// FUNCTION: 0x4180d0
void clear_render_target_alpha(RGB_COLOUR colour)
{
	VERTEX vertices[4];
	RGB_COLOUR fill;
	RGB_COLOUR specular;

	if (d3d_device_ready && (active_render_target || !active_screen))
	{
		int height;
		int width;

		if (active_render_target)
		{
			width = active_render_target->width;
			height = active_render_target->height;
		}
		else
		{
			width = application_video_width;
			height = application_video_height;
		}
		if (begin_d3d_scene())
		{
			set_d3d_alpha_fog_zbuffer(0, 0, 0, 0);
			set_d3d_gouraud_shading();
			set_d3d_render_state_without_flush(0xa8, 8);
			set_d3d_render_state_without_flush(0x1d, 0);
			set_d3d_render_state_without_flush(0xf, 0);
			set_d3d_render_state_without_flush(0x1b, 0);
			fill.r = 0xff;
			fill.g = 0;
			fill.b = 0xff;
			fill.a = 0;
			specular.r = 0;
			specular.g = 0;
			specular.b = 0;
			specular.a = 0xff;
			vertices[0].z = 10.0f;
			vertices[1].z = 10.0f;
			vertices[2].z = 10.0f;
			vertices[3].z = 10.0f;
			vertices[0].q = 0.1f;
			vertices[1].q = 0.1f;
			vertices[2].q = 0.1f;
			vertices[3].q = 0.1f;
			vertices[0].next_vertex = &vertices[1];
			vertices[1].next_vertex = &vertices[2];
			vertices[2].next_vertex = &vertices[3];
			vertices[3].next_vertex = NULL;
			vertices[0].i = -0.5f;
			vertices[0].j = -0.5f;
			vertices[1].i = width - 0.5f;
			vertices[1].j = -0.5f;
			vertices[2].i = width - 0.5f;
			vertices[2].j = height - 0.5f;
			vertices[3].i = -0.5f;
			vertices[3].j = height - 0.5f;
			draw_flat_polygon(vertices, *(unsigned long *)&fill, *(unsigned long *)&specular);
			flush_current_triangle_slot();
			set_d3d_render_state_without_flush(0xa8, 7);
			end_d3d_scene();
		}
	}
}

// FUNCTION: 0x418280
int set_render_target(SCREEN *screen)
{
	int result;

	if (!d3d_device_ready)
		return 0;
	active_render_target = screen;
	if (screen)
		result = set_d3d_render_target(screen->surface, screen->zbuffer);
	else if (d3d.target)
		result = set_d3d_render_target(d3d.target, d3d.target_zbuffer);
	else
		result = set_d3d_render_target(d3d.back_buffer, d3d.zbuffer);
	if (!result)
	{
#line 1062 "\modules5\graphics\pc\screens.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to set render target");
	}
	return 0;
}

// FUNCTION: 0x4182f0
SCREEN *get_render_target(void)
{
	return active_render_target;
}

// FUNCTION: 0x418300
void fill_rectangle(int x1, int y1, int x2, int y2, RGB_COLOUR colour)
{
	if (active_screen && active_screen->locked)
		return;
	if (d3d_scene_begun)
	{
		VERTEX vertices[4];
		RGB_COLOUR specular;

		set_d3d_flat_shading();
		if (colour.a != 0xff)
			set_d3d_alpha_fog_zbuffer(1, 0, 0, 0);
		else
			set_d3d_alpha_fog_zbuffer(0, 0, 0, 0);
		vertices[0].i = x1;
		vertices[0].j = y1;
		vertices[0].z = 10.0f;
		vertices[0].q = 0.1f;
		vertices[0].next_vertex = &vertices[1];
		vertices[1].i = x2;
		vertices[1].j = y1;
		vertices[1].z = 10.0f;
		vertices[1].q = 0.1f;
		vertices[1].next_vertex = &vertices[2];
		vertices[2].i = x2;
		vertices[2].j = y2;
		vertices[2].z = 10.0f;
		vertices[2].q = 0.1f;
		vertices[2].next_vertex = &vertices[3];
		vertices[3].i = x1;
		vertices[3].j = y2;
		vertices[3].z = 10.0f;
		vertices[3].q = 0.1f;
		vertices[3].next_vertex = NULL;
		specular.r = 0;
		specular.g = 0;
		specular.b = 0;
		specular.a = 0xff;
		draw_flat_polygon(vertices, *(unsigned long *)&colour, *(unsigned long *)&specular);
	}
}

// FUNCTION: 0x418460
void draw_texture_rectangle(float x1, float y1, float x2, float y2, RGB_COLOUR colour, SCREEN *texture)
{
	VERTEX vertices[4];
	RGB_COLOUR specular;

	if (texture->has_alpha || colour.a < 0xff)
		set_d3d_alpha_fog_zbuffer(1, 0, 0, 0);
	else
		set_d3d_alpha_fog_zbuffer(0, 0, 0, 0);
	set_d3d_render_state(0xf, 0);
	set_d3d_texture_stage_state(0, 1, 4);
	set_d3d_texture_stage_state(0, 2, 2);
	set_d3d_texture_stage_state(0, 3, 0);
	set_d3d_texture_stage_state(0, 4, 4);
	set_d3d_texture_stage_state(0, 5, 2);
	set_d3d_texture_stage_state(0, 6, 0);
	set_d3d_sampler_state(0, 5, 2);
	set_d3d_sampler_state(0, 6, 2);
	set_d3d_sampler_state(0, 7, 0);
	set_d3d_texture(0, texture->texture);
	set_d3d_texture_stage_state(1, 1, 1);
	set_d3d_texture_stage_state(1, 4, 1);
	vertices[0].i = x1;
	vertices[0].j = y1;
	vertices[1].i = x2;
	vertices[1].j = y1;
	vertices[2].i = x2;
	vertices[2].j = y2;
	vertices[3].i = x1;
	vertices[3].j = y2;
	vertices[0].u = 0.0f;
	vertices[0].v = 0.0f;
	vertices[0].q = 0.1f;
	vertices[0].z = 10.0f;
	vertices[0].next_vertex = &vertices[1];
	vertices[1].u = 1.0f;
	vertices[1].v = 0.0f;
	vertices[1].q = 0.1f;
	vertices[1].z = 10.0f;
	vertices[1].next_vertex = &vertices[2];
	vertices[2].u = 1.0f;
	vertices[2].v = 1.0f;
	vertices[2].q = 0.1f;
	vertices[2].z = 10.0f;
	vertices[2].next_vertex = &vertices[3];
	vertices[3].u = 0.0f;
	vertices[3].v = 1.0f;
	vertices[3].q = 0.1f;
	vertices[3].z = 10.0f;
	vertices[3].next_vertex = NULL;
	specular.r = 0;
	specular.g = 0;
	specular.b = 0;
	specular.a = 0xff;
	draw_textured_flat_polygon(vertices, *(unsigned long *)&colour, *(unsigned long *)&specular);
}

// FUNCTION: 0x418660
void draw_3d_texture_rectangle(VECTOR *top_left, VECTOR *bottom_right, VECTOR *depth, RGB_COLOUR colour, SCREEN *texture)
{
	VIEWPOINT projection;
	VECTOR position[3];
	VERTEX vertices[4];
	RGB_COLOUR specular;
	int i;

	set_d3d_render_state_without_flush(0xf, 0);
	if (texture->has_alpha || colour.a < 0xff)
	{
		set_d3d_render_state_without_flush(0x1b, 1);
		set_d3d_render_state_without_flush(0x13, 5);
		set_d3d_render_state_without_flush(0x14, 6);
	}
	else
		set_d3d_render_state(0x1b, 0);
	set_d3d_render_state_without_flush(0x1c, 0);
	set_d3d_render_state_without_flush(0x1d, 0);
	set_d3d_render_state_without_flush(7, 1);
	set_d3d_render_state_without_flush(0x17, depth_compare_function);
	set_d3d_render_state_without_flush(0xe, 0);
	set_d3d_render_state_without_flush(0x16, 1);
	set_d3d_texture_without_flush(0, texture);
	set_d3d_texture_stage_state_without_flush(0, 1, 4);
	set_d3d_texture_stage_state_without_flush(0, 2, 2);
	set_d3d_texture_stage_state_without_flush(0, 3, 0);
	set_d3d_texture_stage_state_without_flush(0, 4, 4);
	set_d3d_texture_stage_state_without_flush(0, 5, 2);
	set_d3d_texture_stage_state_without_flush(0, 6, 0);
	set_d3d_texture_stage_state_without_flush(1, 1, 1);
	set_d3d_texture_stage_state_without_flush(1, 4, 1);
	get_d3d_projection_matrix(&projection);
	position[0] = *top_left;
	position[1] = *bottom_right;
	position[2] = *depth;
	for (i = 0; i < 3; i++)
	{
		VECTOR result;
		float one_over_w;
		float scale[2];
		float half_size[2];

		if (position[i].z < 1.0f)
			return;
		position[i].w = 1.0f;
		half_size[0] = (ui_viewport.x2 - ui_viewport.x1) * 0.5f;
		half_size[1] = (ui_viewport.y2 - ui_viewport.y1) * 0.5f;
		multiply_4d_matrix_vector(&result, &projection, &position[i]);
		one_over_w = 1.0f / result.w;
		scale[0] = one_over_w;
		scale[0] *= half_size[0];
		scale[1] = -half_size[1] * one_over_w;
		result.x *= scale[0];
		result.y *= scale[1];
		result.z *= one_over_w;
		result.w = one_over_w;
		result.x += half_size[0] + ui_viewport.x1;
		result.y += half_size[1] + ui_viewport.y1;
		position[i] = result;
	}
	vertices[0].i = position[0].x;
	vertices[0].u = 0.0f;
	vertices[0].j = position[0].y;
	vertices[0].v = 0.0f;
	vertices[0].q = position[2].w;
	vertices[0].z = position[2].z;
	vertices[1].i = position[1].x;
	vertices[1].u = 1.0f;
	vertices[1].j = position[0].y;
	vertices[1].v = 0.0f;
	vertices[1].q = position[2].w;
	vertices[1].z = position[2].z;
	vertices[2].i = position[1].x;
	vertices[2].u = 1.0f;
	vertices[2].j = position[1].y;
	vertices[2].v = 1.0f;
	vertices[2].q = position[2].w;
	vertices[2].z = position[2].z;
	vertices[3].i = position[0].x;
	vertices[3].u = 0.0f;
	vertices[3].j = position[1].y;
	vertices[3].v = 1.0f;
	vertices[3].q = position[2].w;
	vertices[3].z = position[2].z;
	vertices[0].next_vertex = &vertices[1];
	vertices[1].next_vertex = &vertices[2];
	vertices[2].next_vertex = &vertices[3];
	vertices[3].next_vertex = NULL;
	specular.r = 0;
	specular.g = 0;
	specular.b = 0;
	specular.a = 0;
	draw_textured_flat_polygon(vertices, *(unsigned long *)&colour, *(unsigned long *)&specular);
	flush_current_triangle_slot();
}

// FUNCTION: 0x4189f0
void deinitialise_screens(void)
{
	int i;

	for (i = MAX_SCREENS - 1; i >= 0; i--)
	{
		if (screens_array[i].loaded)
		{
			screens_array[i].flag_6 = 0;
			destroy_screen(&screens_array[i]);
		}
	}
}

// FUNCTION: 0x418a30
void release_render_target_screens(void)
{
	int i;

	for (i = 0; i < MAX_SCREENS; i++)
	{
		if (screens_array[i].loaded && screens_array[i].render_target)
		{
			release_d3d_texture(screens_array[i].texture);
			release_d3d_surface(screens_array[i].surface);
			release_d3d_surface(screens_array[i].zbuffer);
			screens_array[i].recreate = 1;
		}
	}
}

// FUNCTION: 0x418a80
void restore_render_target_screens(void)
{
	int i;

	for (i = 0; i < MAX_SCREENS; i++)
	{
		if (screens_array[i].recreate)
		{
			restore_texture_screen(&screens_array[i]);
			screens_array[i].recreate = 0;
		}
	}
}

// FUNCTION: 0x418ac0
int screens_stub_418ac0(void)
{
	return 2;
}

// FUNCTION: 0x418ad0
int get_screen_scaled(void)
{
	return application_video_width != 640;
}

// FUNCTION: 0x418af0
float scale_x_to_screen(float x)
{
	float result;

	if (application_video_width != 640)
		result = application_video_width / 640.0f * x;
	else
		result = x;
	return result;
}

// FUNCTION: 0x418b40
float scale_y_to_screen(float y)
{
	float result;

	if (application_video_height != 480)
		result = application_video_height / 480.0f * y;
	else
		result = y;
	return result;
}

// FUNCTION: 0x418b90
float scale_x_from_screen(float x)
{
	float result;

	if (application_video_width != 640)
		result = x * 640.0f / application_video_width;
	else
		result = x;
	return result;
}

// FUNCTION: 0x418be0
float scale_y_from_screen(float y)
{
	float result;

	if (application_video_height != 480)
		result = y * 480.0f / application_video_height;
	else
		result = y;
	return result;
}

// FUNCTION: 0x418c30
int get_default_widescreen_mode(void)
{
	return 0;
}

// FUNCTION: 0x418c40
void screens_stub_418c40(void)
{
}
