/* \modules5\graphics\pc\textscrn.c: textures that can be rendered to (screens), with their own depth buffers.
   Names are ours. */

#include <debug.h>
#include <dxerror.h>
#include <textsys.h>

typedef struct D3D_TEXTURE D3D_TEXTURE;

typedef struct
{
	void (*unknown[18])(void);
	long (__stdcall *GetSurfaceLevel)(D3D_TEXTURE *texture, unsigned int level, void **surface);
} D3D_TEXTURE_VTBL;

struct D3D_TEXTURE
{
	D3D_TEXTURE_VTBL *lpVtbl;
};

typedef struct
{
	int format_index;
	unsigned short width;
	unsigned short height;
	unsigned short bits_per_pixel;
	unsigned char flags;
	char pad_b[0x10 - 0xb];
	int data_10;
	int format;
	int data_18;
	D3D_TEXTURE *texture;
	void *surface;
	void *zbuffer;
	void *cube_texture;
} TEXTURE_SCREEN;

#define TEXTURE_SCREEN_RENDER_TARGET 0x20

extern int data_5b3768;
extern int data_5b3774;
extern int data_5b3778;

extern int func_41e310(int size, int levels, int render_target, int format, int managed, void *texture);
extern int func_41e350(int width, int height, int levels, int render_target, int format, int managed, void *texture);
extern int func_41e3d0(int width, int height, int format, int multisample, void *zbuffer);
extern unsigned short get_texture_format_pixel_size(int format_index);

// FUNCTION: 0x424040
void func_424040(TEXTURE_SCREEN *screen)
{
	int depth_format;
	long result;

	if (!func_41e350(screen->width, screen->height, 0, 1, screen->format, 0, &screen->texture))
	{
#line 31 "\modules5\graphics\pc\textscrn.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to recreate texture: (%d, %d)", screen->width, screen->height);
	}
	depth_format = 0x50;
	if (data_5b3778)
	{
	}
	else if (data_5b3774)
		depth_format = 0x4b;
	else
	{
#line 57 "\modules5\graphics\pc\textscrn.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to find a suitable depth buffer format");
	}
	if (!func_41e3d0(screen->width, screen->height, depth_format, 0, &screen->zbuffer))
	{
#line 62 "\modules5\graphics\pc\textscrn.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to recreate zbuffer");
	}
	result = screen->texture->lpVtbl->GetSurfaceLevel(screen->texture, 0, &screen->surface);
	if (result < 0)
	{
#line 73 "\modules5\graphics\pc\textscrn.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to recreate zbuffer: %s", get_dx_error_name(result));
	}
}

// FUNCTION: 0x424170
void func_424170(TEXTURE_SCREEN *screen, int width, int height, int format_index, int levels, int render_target)
{
	int depth_format;
	long result;
	int target = 0;
	int managed = 1;
	int format = texture_formats[format_index];

	screen->format = format;
	if (render_target)
	{
		screen->flags |= TEXTURE_SCREEN_RENDER_TARGET;
		target = 1;
		managed = 0;
		switch (screen->format)
		{
			case 0x14:
			case 0x15:
			case 0x16:
				screen->format = 0x15;
				break;
		}
		if (!data_5b3768)
			screen->format = 0x17;
	}
	if (!func_41e350(width, height, levels, target, screen->format, managed, &screen->texture))
	{
#line 138 "\modules5\graphics\pc\textscrn.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to create texture: (%d, %d)", width, height);
	}
	screen->data_10 = 0;
	screen->format_index = format_index;
	screen->bits_per_pixel = get_texture_format_pixel_size(format_index);
	screen->flags &= 0xb7;
	if (!render_target)
		return;
	depth_format = 0x50;
	if (data_5b3778)
	{
	}
	else if (data_5b3774)
		depth_format = 0x4b;
	else
	{
#line 180 "\modules5\graphics\pc\textscrn.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to find a suitable depth buffer format");
	}
	if (!func_41e3d0(width, height, depth_format, 0, &screen->zbuffer))
	{
#line 185 "\modules5\graphics\pc\textscrn.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to create zbuffer");
	}
	result = screen->texture->lpVtbl->GetSurfaceLevel(screen->texture, 0, &screen->surface);
	if (result < 0)
	{
#line 196 "\modules5\graphics\pc\textscrn.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to create zbuffer: %s", get_dx_error_name(result));
	}
}

// FUNCTION: 0x424310
void func_424310(TEXTURE_SCREEN *screen, int size, int format_index, int levels, int render_target)
{
	int depth_format;
	int format;
	long result;
	int target = 0;
	int managed = 1;

	format = texture_formats[format_index];
	screen->format = format;
	if (render_target)
	{
		screen->flags |= TEXTURE_SCREEN_RENDER_TARGET;
		target = 1;
		managed = 0;
		switch (screen->format)
		{
			case 0x14:
			case 0x15:
			case 0x16:
				screen->format = 0x15;
				break;
		}
		if (!data_5b3768)
			screen->format = 0x17;
	}
	if (!func_41e310(size, levels, target, screen->format, managed, &screen->cube_texture))
	{
#line 265 "\modules5\graphics\pc\textscrn.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to create cubemap texture: (%d)", size);
	}
	screen->data_10 = 0;
	screen->format_index = format_index;
	screen->bits_per_pixel = get_texture_format_pixel_size(format_index);
	screen->flags &= 0xb7;
	/* a dead store: the original has one more line here (__LINE__), and this matches its registers */
	managed = format;
	if (!render_target)
		return;
	depth_format = 0x50;
	if (data_5b3778)
	{
	}
	else if (data_5b3774)
		depth_format = 0x4b;
	else
	{
#line 308 "\modules5\graphics\pc\textscrn.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to find a suitable depth buffer format");
	}
	if (!func_41e3d0(size, size, depth_format, 0, &screen->zbuffer))
	{
#line 313 "\modules5\graphics\pc\textscrn.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to create zbuffer");
	}
	/* Razorworks: the cube map's surface is taken from the 2D texture field */
	result = screen->texture->lpVtbl->GetSurfaceLevel(screen->texture, 0, &screen->surface);
	if (result < 0)
	{
#line 324 "\modules5\graphics\pc\textscrn.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to create zbuffer: %s", get_dx_error_name(result));
	}
}

// FUNCTION: 0x4244b0
void func_4244b0(void)
{
}

// FUNCTION: 0x4244c0
void func_4244c0(void)
{
}
