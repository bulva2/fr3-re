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

/* The Direct3D objects; known members only. */
typedef struct
{
	D3D_DEVICE *device;
	void *data_4;
	void *surface;
	void *zbuffer;
	void *effect_surface;
	void *effect_zbuffer;
} D3D_OBJECTS;

typedef struct
{
	float x1;
	float y1;
	float x2;
	float y2;
} UI_VIEWPORT;

#define D3DCOLOR_ARGB(a, r, g, b) ((unsigned long)((((a) & 0xff) << 24) | (((r) & 0xff) << 16) | (((g) & 0xff) << 8) | ((b) & 0xff)))

extern D3D_OBJECTS data_5b36f4;
extern int data_58c850;
extern int data_58c968;
extern int data_58cfd4;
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
extern int func_414a90(void);
extern int func_414b10(void);
extern void func_414f20(void);
extern void func_424040(SCREEN *screen);
extern void func_424170(SCREEN *screen, int width, int height, int format_index, int levels, int render_target);
extern void func_424310(SCREEN *screen, int size, int format_index, int levels, int render_target);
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

SCREEN *func_4170c0(void);
int func_417c90(SCREEN *screen);
void func_417d00(void);
int func_417e50(SCREEN *screen, int face, int level);
int func_417eb0(SCREEN *screen, int face, int level);
unsigned char *func_417fb0(SCREEN *screen);
void func_4189f0(void);

int main_screen = 0;
SCREEN *data_58cf68 = NULL;
SCREEN *data_58cf6c = NULL;
int data_58cf70 = 2;

SCREEN data_5b73f0[MAX_SCREENS + 1];
unsigned char *lock_data;
int lock_pitch;
extern int active_screen_red_shift;
extern int active_screen_green_shift;
extern int active_screen_blue_shift;
extern unsigned int active_screen_green_mask;
extern int active_screen_alpha_shift;
extern unsigned int active_screen_red_mask;
extern unsigned int active_screen_blue_mask;
extern unsigned int active_screen_alpha_mask;

// FUNCTION: 0x417000
void func_417000(void)
{
	int i;

	for (i = 0; i < MAX_SCREENS; i++)
		data_5b73f0[i].loaded = 0;
	add_shutdown_function(func_4189f0);
}

// FUNCTION: 0x417030
SCREEN *func_417030(int width, int height, int flag)
{
	SCREEN *screen = func_4170c0();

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
	screen->bits_per_pixel = data_58cf70;
	screen->surface = create_d3d_surface(width, height, flag);
	screen->zbuffer = NULL;
	return screen;
}

// FUNCTION: 0x4170c0
SCREEN *func_4170c0(void)
{
	int i;

	for (i = 0; i < MAX_SCREENS; i++)
	{
		if (!data_5b73f0[i].loaded)
			return &data_5b73f0[i];
	}
#line 146 "\modules5\graphics\pc\screens.c"
	set_error_location(__FILE__, __LINE__, 0);
	error_printf("Unable to create a free screen");
	return NULL;
}

// FUNCTION: 0x417110
SCREEN *func_417110(int width, int height, int format_index, int levels)
{
	SCREEN *screen = func_4170c0();

	screen->width = width;
	screen->height = height;
	screen->locked = 0;
	screen->pitch = 0;
	screen->flag_2 = 0;
	screen->data = NULL;
	screen->loaded = 1;
	func_424170(screen, width, height, format_index, levels, 0);
	return screen;
}

// FUNCTION: 0x417160
SCREEN *func_417160(void *image, int width, int height, int bw)
{
	SCREEN *screen = func_4170c0();

	if (install_texture(screen, image, width, height, bw))
		return screen;
	return NULL;
}

// FUNCTION: 0x417180
SCREEN *func_417180(int width, int height, int format_index)
{
	SCREEN *screen = func_4170c0();

	screen->width = width;
	screen->height = height;
	screen->locked = 0;
	screen->flag_2 = 0;
	screen->pitch = 0;
	screen->loaded = 1;
	screen->data = NULL;
	func_424170(screen, width, height, format_index, 1, 1);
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
SCREEN *func_4171d0(int size, int format_index)
{
	SCREEN *screen = func_4170c0();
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
	func_424310(screen, size, format_index, 1, 0);
	one = 1.0f;
	func_417e50(screen, 3, 0);
	pixels = (RGB_COLOUR *)func_417fb0(screen);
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
	func_417eb0(screen, 3, 0);
	func_417e50(screen, 2, 0);
	pixels = (RGB_COLOUR *)func_417fb0(screen);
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
	func_417eb0(screen, 2, 0);
	func_417e50(screen, 0, 0);
	pixels = (RGB_COLOUR *)func_417fb0(screen);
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
	func_417eb0(screen, 0, 0);
	func_417e50(screen, 1, 0);
	pixels = (RGB_COLOUR *)func_417fb0(screen);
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
	func_417eb0(screen, 1, 0);
	func_417e50(screen, 4, 0);
	pixels = (RGB_COLOUR *)func_417fb0(screen);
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
	func_417eb0(screen, 4, 0);
	func_417e50(screen, 5, 0);
	pixels = (RGB_COLOUR *)func_417fb0(screen);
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
	func_417eb0(screen, 5, 0);
	return screen;
}

// FUNCTION: 0x417c90
int func_417c90(SCREEN *screen)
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
void func_417d00(void)
{
	if (data_58cf68)
		get_pixel_format(texture_formats[data_58cf68->format_index], &active_screen_red_mask, &active_screen_red_shift, &active_screen_green_mask, &active_screen_green_shift, &active_screen_blue_mask,
			&active_screen_blue_shift, &active_screen_alpha_mask, &active_screen_alpha_shift, NULL);
	else
		get_pixel_format(get_display_format(), &active_screen_red_mask, &active_screen_red_shift, &active_screen_green_mask, &active_screen_green_shift, &active_screen_blue_mask, &active_screen_blue_shift, &active_screen_alpha_mask,
			&active_screen_alpha_shift, NULL);
}

// FUNCTION: 0x417d80
int func_417d80(SCREEN *screen)
{
	unsigned int bytes_per_pixel;

	get_pixel_format(texture_formats[data_58cf68->format_index], NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, &bytes_per_pixel);
	return bytes_per_pixel;
}

// FUNCTION: 0x417dc0
int func_417dc0(SCREEN *screen, int level)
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
int func_417e50(SCREEN *screen, int face, int level)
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
int func_417eb0(SCREEN *screen, int face, int level)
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
int func_417f10(SCREEN *screen, int level)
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
int func_417f70(SCREEN *screen)
{
	data_58cf68 = screen;
	if (!screen)
		return 1;
	func_417d00();
	return 1;
}

// FUNCTION: 0x417f90
SCREEN *func_417f90(void)
{
	return data_58cf68;
}

// FUNCTION: 0x417fa0
int func_417fa0(SCREEN *screen)
{
	if (screen)
		return screen->pitch;
	return lock_pitch;
}

// FUNCTION: 0x417fb0
unsigned char *func_417fb0(SCREEN *screen)
{
	if (screen)
		return screen->data;
	return lock_data;
}

// FUNCTION: 0x417fc0
int func_417fc0(SCREEN *screen)
{
	return screen->lock_level;
}

// FUNCTION: 0x417fd0
int func_417fd0(SCREEN *screen)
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
int func_418020(SCREEN *screen)
{
	if (screen)
		return screen->locked;
	return 0;
}

// FUNCTION: 0x418040
RGB_COLOUR func_418040(SCREEN *screen)
{
	return screen->colour;
}

// FUNCTION: 0x418050
void func_418050(RGB_COLOUR colour)
{
	if (!data_58c850 || (!data_58cf6c && data_58cf68))
		return;
	data_5b36f4.device->lpVtbl->Clear(data_5b36f4.device, 0, NULL, 1, D3DCOLOR_ARGB(0, colour.r, colour.g, colour.b), 1.0f, 0);
}

// FUNCTION: 0x4180d0
void func_4180d0(RGB_COLOUR colour)
{
	VERTEX vertices[4];
	RGB_COLOUR fill;
	RGB_COLOUR specular;

	if (data_58c850 && (data_58cf6c || !data_58cf68))
	{
		int height;
		int width;

		if (data_58cf6c)
		{
			width = data_58cf6c->width;
			height = data_58cf6c->height;
		}
		else
		{
			width = application_video_width;
			height = application_video_height;
		}
		if (func_414a90())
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
			func_414f20();
			set_d3d_render_state_without_flush(0xa8, 7);
			func_414b10();
		}
	}
}

// FUNCTION: 0x418280
int func_418280(SCREEN *screen)
{
	int result;

	if (!data_58c850)
		return 0;
	data_58cf6c = screen;
	if (screen)
		result = set_d3d_render_target(screen->surface, screen->zbuffer);
	else if (data_5b36f4.effect_surface)
		result = set_d3d_render_target(data_5b36f4.effect_surface, data_5b36f4.effect_zbuffer);
	else
		result = set_d3d_render_target(data_5b36f4.surface, data_5b36f4.zbuffer);
	if (!result)
	{
#line 1062 "\modules5\graphics\pc\screens.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to set render target");
	}
	return 0;
}

// FUNCTION: 0x4182f0
SCREEN *func_4182f0(void)
{
	return data_58cf6c;
}

// FUNCTION: 0x418300
void func_418300(int x1, int y1, int x2, int y2, RGB_COLOUR colour)
{
	if (data_58cf68 && data_58cf68->locked)
		return;
	if (data_58c968)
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
void func_418460(float x1, float y1, float x2, float y2, RGB_COLOUR colour, SCREEN *texture)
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
void func_418660(VECTOR *top_left, VECTOR *bottom_right, VECTOR *depth, RGB_COLOUR colour, SCREEN *texture)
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
	set_d3d_render_state_without_flush(0x17, data_58cfd4);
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
	func_414f20();
}

// FUNCTION: 0x4189f0
void func_4189f0(void)
{
	int i;

	for (i = MAX_SCREENS - 1; i >= 0; i--)
	{
		if (data_5b73f0[i].loaded)
		{
			data_5b73f0[i].flag_6 = 0;
			func_417c90(&data_5b73f0[i]);
		}
	}
}

// FUNCTION: 0x418a30
void func_418a30(void)
{
	int i;

	for (i = 0; i < MAX_SCREENS; i++)
	{
		if (data_5b73f0[i].loaded && data_5b73f0[i].render_target)
		{
			release_d3d_texture(data_5b73f0[i].texture);
			release_d3d_surface(data_5b73f0[i].surface);
			release_d3d_surface(data_5b73f0[i].zbuffer);
			data_5b73f0[i].recreate = 1;
		}
	}
}

// FUNCTION: 0x418a80
void func_418a80(void)
{
	int i;

	for (i = 0; i < MAX_SCREENS; i++)
	{
		if (data_5b73f0[i].recreate)
		{
			func_424040(&data_5b73f0[i]);
			data_5b73f0[i].recreate = 0;
		}
	}
}

// FUNCTION: 0x418ac0
int func_418ac0(void)
{
	return 2;
}

// FUNCTION: 0x418ad0
int func_418ad0(void)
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
float func_418b40(float y)
{
	float result;

	if (application_video_height != 480)
		result = application_video_height / 480.0f * y;
	else
		result = y;
	return result;
}

// FUNCTION: 0x418b90
float func_418b90(float x)
{
	float result;

	if (application_video_width != 640)
		result = x * 640.0f / application_video_width;
	else
		result = x;
	return result;
}

// FUNCTION: 0x418be0
float func_418be0(float y)
{
	float result;

	if (application_video_height != 480)
		result = y * 480.0f / application_video_height;
	else
		result = y;
	return result;
}

// FUNCTION: 0x418c30
int func_418c30(void)
{
	return 0;
}

// FUNCTION: 0x418c40
void func_418c40(void)
{
}
