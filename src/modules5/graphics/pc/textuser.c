/* Object 67 (probably \modules5\graphics\pc\textuser.c, FR2's file of create_texture_map): pictures copied into locked textures, halved
   first where the texture is smaller, and the functions that create textures. create_texture_map and install_texture are FR2's names. */

#include <stddef.h>
#include <d3dwrap.h>
#include <rgb.h>
#include <screen.h>
#include <textpix.h>
#include <textsys.h>
#include <d3dinfo.h>
#include <textuser.h>

#define D3DFMT_A8R8G8B8 0x15
#define D3DFMT_A1R5G5B5 0x19
#define D3DFMT_A4R4G4B4 0x1a
#define D3DFMT_P8 0x29
#define D3DFMT_DXT1 0x31545844
#define D3DFMT_DXT3 0x33545844

typedef struct
{
	int type;
	unsigned short width;
	unsigned short height;
	unsigned short bits_per_pixel;
	unsigned char flag_0:1;
	unsigned char loaded:1;
	unsigned char flag_2:1;
	unsigned char flag_3:1;
	unsigned char flag_4:1;
	unsigned char flag_5:1;
	unsigned char flag_6:1;
	unsigned char has_alpha:1;
	unsigned char flag_8:1;
	unsigned char pad_b:7;
	char pad_c[0x18 - 0xc];
	RGB_COLOUR *palette;
	void *texture;
} TEXTURE;

extern volatile int d3d_device_ready;
extern void wait_for_d3d_device(void);
extern TEXTURE *get_free_screen(void);
extern int get_screen_pitch(TEXTURE *texture);
extern char *get_screen_data(TEXTURE *texture);
extern int get_screen_lock_level(TEXTURE *texture);

/* These three lie between textsys.c's and tga.c's variables; textscrn.c could own them too. The names are ours. */
int halve_reducible_textures = 0;		/* 3dobjtex.c leaves out the largest level; nothing sets it */
int textuser_unused_value = 0;		/* never used */
unsigned char texture_buffer[512 * 512 * 4];

void halve_image_width(unsigned char *image, int width, int height, int bytes_per_pixel);
void halve_image_height(unsigned char *image, int width, int height, int bytes_per_pixel);

// FUNCTION: 0x4244d0
void install_rgb_image(unsigned char *image, int width, int height, TEXTURE *texture)
{
	int x;
	int y;
	int i;
	int repeat;
	int levels;
	int texture_width;
	int texture_height;
	unsigned int red;
	unsigned int green;
	unsigned int blue;

	if (width > height && !d3d.non_square_textures)
		repeat = width / height;
	else
		repeat = 1;
	levels = get_screen_lock_level(texture);
	texture_width = get_screen_width(texture);
	texture_height = get_screen_height(texture);
	texture_width >>= levels;
	texture_height >>= levels;
	while (width != texture_width)
	{
		halve_image_width(image, width, height, 3);
		width >>= 1;
	}
	while (height != texture_height)
	{
		halve_image_height(image, width, height, 3);
		height >>= 1;
	}
	if (texture_format_5_bytes_per_pixel <= 2)
	{
		char *pixels;
		int pitch;
		unsigned short pixel;

		pixels = get_screen_data(texture);
		pitch = get_screen_pitch(texture);
		for (y = 0; y < height; y++)
		{
			unsigned short *p = (unsigned short *)pixels;

			for (x = 0; x < width; x++)
			{
				red = *image++;
				green = *image++;
				blue = *image++;
				red <<= 24;
				green <<= 24;
				blue <<= 24;
				red &= format5_red_mask;
				green &= format5_green_bits;
				blue &= blue_bit_mask_format_5;
				red >>= format5_red_shift;
				green >>= format_5_green_shift;
				blue >>= format5_texture_blue_shift;
				pixel = red | green | blue;
				*p = pixel;
				for (i = 0; i < repeat; i++)
					p[i * pitch / 2] = pixel;
				p++;
			}
			pixels += repeat * pitch;
		}
	}
	else
	{
		char *pixels;
		int pitch;
		unsigned int pixel;

		pixels = get_screen_data(texture);
		pitch = get_screen_pitch(texture);
		for (y = 0; y < height; y++)
		{
			for (x = 0; x < width; x++)
			{
				red = *image++;
				green = *image++;
				blue = *image++;
				red <<= 24;
				green <<= 24;
				blue <<= 24;
				red &= format5_red_mask;
				green &= format5_green_bits;
				blue &= blue_bit_mask_format_5;
				red >>= format5_red_shift;
				green >>= format_5_green_shift;
				blue >>= format5_texture_blue_shift;
				pixel = red | green | blue;
				((unsigned int *)pixels)[x] = pixel;
				for (i = 0; i < repeat; i++)
					*(unsigned int *)&pixels[x * 4 + i * pitch] = pixel;
			}
			pixels += repeat * pitch;
		}
	}
}

// FUNCTION: 0x424790
void install_rgbx_image(unsigned char *image, int width, int height, TEXTURE *texture)
{
	int x;
	int y;
	int i;
	int repeat;
	int levels;
	int texture_width;
	int texture_height;
	unsigned int red;
	unsigned int green;
	unsigned int blue;

	if (width > height && !d3d.non_square_textures)
		repeat = width / height;
	else
		repeat = 1;
	levels = get_screen_lock_level(texture);
	texture_width = get_screen_width(texture);
	texture_height = get_screen_height(texture);
	texture_width >>= levels;
	texture_height >>= levels;
	while (width != texture_width)
	{
		halve_image_width(image, width, height, 4);
		width >>= 1;
	}
	while (height != texture_height)
	{
		halve_image_height(image, width, height, 4);
		height >>= 1;
	}
	if (texture_format_5_bytes_per_pixel <= 2)
	{
		char *pixels;
		int pitch;
		unsigned short pixel;

		pixels = get_screen_data(texture);
		pitch = get_screen_pitch(texture);
		for (y = 0; y < height; y++)
		{
			unsigned short *p = (unsigned short *)pixels;

			for (x = 0; x < width; x++)
			{
				red = *image++;
				green = *image++;
				blue = *image++;
				image++;
				red <<= 24;
				green <<= 24;
				blue <<= 24;
				red &= format5_red_mask;
				green &= format5_green_bits;
				blue &= blue_bit_mask_format_5;
				red >>= format5_red_shift;
				green >>= format_5_green_shift;
				blue >>= format5_texture_blue_shift;
				pixel = red | green | blue;
				*p = pixel;
				for (i = 0; i < repeat; i++)
					p[i * pitch / 2] = pixel;
				p++;
			}
			pixels += repeat * pitch;
		}
	}
	else
	{
		char *pixels;
		int pitch;
		unsigned int pixel;

		pixels = get_screen_data(texture);
		pitch = get_screen_pitch(texture);
		for (y = 0; y < height; y++)
		{
			for (x = 0; x < width; x++)
			{
				red = *image++;
				green = *image++;
				blue = *image++;
				image++;
				red <<= 24;
				green <<= 24;
				blue <<= 24;
				red &= format5_red_mask;
				green &= format5_green_bits;
				blue &= blue_bit_mask_format_5;
				red >>= format5_red_shift;
				green >>= format_5_green_shift;
				blue >>= format5_texture_blue_shift;
				pixel = red | green | blue;
				((unsigned int *)pixels)[x] = pixel;
				for (i = 0; i < repeat; i++)
					*(unsigned int *)&pixels[x * 4 + i * pitch] = pixel;
			}
			pixels += repeat * pitch;
		}
	}
}

// FUNCTION: 0x424a60
void install_one_bit_alpha_image(unsigned char *image, int width, int height, TEXTURE *texture)
{
	int x;
	int y;
	int i;
	int repeat;
	int levels;
	int texture_width;
	int texture_height;
	unsigned int red;
	unsigned int green;
	unsigned int blue;
	unsigned int alpha;

	if (width > height && !d3d.non_square_textures)
		repeat = width / height;
	else
		repeat = 1;
	levels = get_screen_lock_level(texture);
	texture_width = get_screen_width(texture);
	texture_height = get_screen_height(texture);
	texture_width >>= levels;
	texture_height >>= levels;
	while (width != texture_width)
	{
		halve_image_width(image, width, height, 4);
		width >>= 1;
	}
	while (height != texture_height)
	{
		halve_image_height(image, width, height, 4);
		height >>= 1;
	}
	if (one_bit_alpha_pixel_bytes <= 2)
	{
		char *pixels;
		int pitch;
		unsigned short pixel;

		pixels = get_screen_data(texture);
		pitch = get_screen_pitch(texture);
		for (y = 0; y < height; y++)
		{
			for (x = 0; x < width; x++)
			{
				red = *image++;
				green = *image++;
				blue = *image++;
				alpha = *image++;
				alpha = 255 - alpha;
				red <<= 24;
				green <<= 24;
				blue <<= 24;
				alpha <<= 24;
				red &= one_bit_alpha_red_mask;
				green &= one_bit_alpha_texture_green_mask;
				blue &= one_bit_alpha_format_blue_bit_mask;
				alpha &= one_bit_alpha_alpha_mask;
				red >>= one_bit_alpha_red_bit_shift;
				green >>= one_bit_alpha_green_bit_shift;
				blue >>= alpha_1_bit_blue_shift;
				alpha >>= one_bit_alpha_alpha_shift;
				pixel = red | green | blue | alpha;
				((unsigned short *)pixels)[x] = pixel;
				for (i = 0; i < repeat; i++)
					*(unsigned short *)&pixels[x * 2 + i * pitch] = pixel;
			}
			pixels += repeat * pitch;
		}
	}
	else
	{
		char *pixels;
		int pitch;
		unsigned int pixel;

		pixels = get_screen_data(texture);
		pitch = get_screen_pitch(texture);
		for (y = 0; y < height; y++)
		{
			for (x = 0; x < width; x++)
			{
				red = *image++;
				green = *image++;
				blue = *image++;
				alpha = *image++;
				alpha = 255 - alpha;
				red <<= 24;
				green <<= 24;
				blue <<= 24;
				alpha <<= 24;
				red &= one_bit_alpha_red_mask;
				green &= one_bit_alpha_texture_green_mask;
				blue &= one_bit_alpha_format_blue_bit_mask;
				alpha &= one_bit_alpha_alpha_mask;
				red >>= one_bit_alpha_red_bit_shift;
				green >>= one_bit_alpha_green_bit_shift;
				blue >>= alpha_1_bit_blue_shift;
				alpha >>= one_bit_alpha_alpha_shift;
				pixel = red | green | blue | alpha;
				((unsigned int *)pixels)[x] = pixel;
				for (i = 0; i < repeat; i++)
					*(unsigned int *)&pixels[x * 4 + i * pitch] = pixel;
			}
			pixels += repeat * pitch;
		}
	}
}

// FUNCTION: 0x424d70
void install_alpha_image(unsigned char *image, int width, int height, TEXTURE *texture)
{
	int x;
	int y;
	int i;
	int repeat;
	int levels;
	int texture_width;
	int texture_height;
	unsigned int red;
	unsigned int green;
	unsigned int blue;
	unsigned int alpha;

	if (width > height && !d3d.non_square_textures)
		repeat = width / height;
	else
		repeat = 1;
	levels = get_screen_lock_level(texture);
	texture_width = get_screen_width(texture);
	texture_height = get_screen_height(texture);
	texture_width >>= levels;
	texture_height >>= levels;
	while (width != texture_width)
	{
		halve_image_width(image, width, height, 4);
		width >>= 1;
	}
	while (height != texture_height)
	{
		halve_image_height(image, width, height, 4);
		height >>= 1;
	}
	if (alpha_bytes <= 2)
	{
		char *pixels;
		int pitch;
		unsigned short pixel;

		pixels = get_screen_data(texture);
		pitch = get_screen_pitch(texture);
		for (y = 0; y < height; y++)
		{
			for (x = 0; x < width; x++)
			{
				red = *image++;
				green = *image++;
				blue = *image++;
				alpha = *image++;
				alpha = 255 - alpha;
				red <<= 24;
				green <<= 24;
				blue <<= 24;
				alpha <<= 24;
				red &= alpha_texture_red_bit_mask;
				green &= alpha_green_mask;
				blue &= translucent_mask_blue;
				alpha &= alpha_alpha_mask;
				red >>= alpha_pixel_red_shift;
				green >>= alpha_g_shift;
				blue >>= alpha_blue_shift;
				alpha >>= alpha_shift_alpha;
				pixel = red | green | blue | alpha;
				((unsigned short *)pixels)[x] = pixel;
				for (i = 0; i < repeat; i++)
					*(unsigned short *)&pixels[x * 2 + i * pitch] = pixel;
			}
			pixels += repeat * pitch;
		}
	}
	else
	{
		char *pixels;
		int pitch;
		unsigned int pixel;

		pixels = get_screen_data(texture);
		pitch = get_screen_pitch(texture);
		for (y = 0; y < height; y++)
		{
			for (x = 0; x < width; x++)
			{
				red = *image++;
				green = *image++;
				blue = *image++;
				alpha = *image++;
				alpha = 255 - alpha;
				red <<= 24;
				green <<= 24;
				blue <<= 24;
				alpha <<= 24;
				red &= alpha_texture_red_bit_mask;
				green &= alpha_green_mask;
				blue &= translucent_mask_blue;
				alpha &= alpha_alpha_mask;
				red >>= alpha_pixel_red_shift;
				green >>= alpha_g_shift;
				blue >>= alpha_blue_shift;
				alpha >>= alpha_shift_alpha;
				pixel = red | green | blue | alpha;
				((unsigned int *)pixels)[x] = pixel;
				for (i = 0; i < repeat; i++)
					*(unsigned int *)&pixels[x * 4 + i * pitch] = pixel;
			}
			pixels += repeat * pitch;
		}
	}
}

/* Drops every second column of a picture, in place. */
// FUNCTION: 0x425080
void halve_image_width(unsigned char *image, int width, int height, int bytes_per_pixel)
{
	unsigned char *destination = image;
	int y;

	for (y = 0; y < height; y++)
	{
		int x;

		for (x = 0; x < width; x++)
		{
			if (!(x & 1))
			{
				int i;

				for (i = 0; i < bytes_per_pixel; i++)
				{
					unsigned char c = image[i];

					destination[i] = c;
				}
				destination += bytes_per_pixel;
			}
			image += bytes_per_pixel;
		}
	}
}

/* Drops every second row of a picture, in place. */
// FUNCTION: 0x4250f0
void halve_image_height(unsigned char *image, int width, int height, int bytes_per_pixel)
{
	unsigned char *destination = image;
	int y;

	for (y = 0; y < height; y++)
	{
		int x;

		for (x = 0; x < width; x++)
		{
			if (!(y & 1))
			{
				int i;

				for (i = 0; i < bytes_per_pixel; i++)
				{
					unsigned char c = image[i];

					destination[i] = c;
				}
				destination += bytes_per_pixel;
			}
			image += bytes_per_pixel;
		}
	}
}

// FUNCTION: 0x425160
TEXTURE *create_texture_map(int width, int height, int type, int levels, int allocate_image, RGB_COLOUR *palette)
{
	TEXTURE *texture = get_free_screen();

	texture->type = type;
	texture->width = width;
	texture->height = height;
	texture->flag_8 = 0;
	if (!d3d_device_ready)
		wait_for_d3d_device();
	if (!d3d.mip_filter)
		levels = 1;
	create_d3d_texture(width, height, levels, 0, texture_formats[type], 1, &texture->texture);
	texture->has_alpha = 0;
	switch (texture_formats[type])
	{
		case D3DFMT_A8R8G8B8:
		case D3DFMT_A1R5G5B5:
		case D3DFMT_A4R4G4B4:
			texture->has_alpha = 1;
			break;
	}
	texture->loaded = 1;
	texture->palette = palette;
	texture->flag_6 = 0;
	texture->flag_3 = 0;
	return texture;
}

// FUNCTION: 0x425210
TEXTURE *create_dxt3_texture_map(int width, int height, int type, int levels)
{
	TEXTURE *texture = get_free_screen();

	texture->type = type;
	texture->width = width;
	texture->height = height;
	texture->flag_8 = 0;
	create_d3d_texture(width, height, levels, 0, D3DFMT_DXT3, 1, &texture->texture);
	texture->has_alpha = 0;
	switch (texture_formats[type])
	{
		case D3DFMT_A8R8G8B8:
		case D3DFMT_A1R5G5B5:
		case D3DFMT_A4R4G4B4:
		case D3DFMT_DXT3:
			texture->has_alpha = 1;
			break;
	}
	texture->loaded = 1;
	texture->palette = NULL;
	texture->flag_6 = 0;
	texture->flag_3 = 0;
	return texture;
}

// FUNCTION: 0x4252c0
TEXTURE *create_dxt_texture_map(int width, int height, int type, int levels)
{
	TEXTURE *texture = get_free_screen();
	int format;

	texture->type = type;
	texture->width = width;
	texture->height = height;
	texture->flag_8 = 0;
	switch (type)
	{
		case 1:
		case 2:
		case 4:
		case 5:
		default:
			format = D3DFMT_DXT1;
			break;
		case 3:
			format = D3DFMT_DXT3;
			break;
	}
	create_d3d_texture(width, height, levels, 0, format, 1, &texture->texture);
	texture->has_alpha = 0;
	switch (texture_formats[type])
	{
		case D3DFMT_A8R8G8B8:
		case D3DFMT_A1R5G5B5:
		case D3DFMT_A4R4G4B4:
		case D3DFMT_DXT3:
			texture->has_alpha = 1;
			break;
	}
	texture->loaded = 1;
	texture->palette = NULL;
	texture->flag_6 = 0;
	texture->flag_3 = 0;
	return texture;
}

// FUNCTION: 0x425360
TEXTURE *create_paletted_texture_map(int width, int height, int type, int levels)
{
	TEXTURE *texture = get_free_screen();

	texture->type = type;
	texture->width = width;
	texture->height = height;
	texture->flag_8 = 0;
	create_d3d_texture(width, height, levels, 0, D3DFMT_P8, 1, &texture->texture);
	texture->has_alpha = 0;
	switch (texture_formats[type])
	{
		case D3DFMT_A8R8G8B8:
		case D3DFMT_A1R5G5B5:
		case D3DFMT_A4R4G4B4:
		case D3DFMT_DXT3:
			texture->has_alpha = 1;
			break;
	}
	texture->loaded = 1;
	texture->palette = NULL;
	texture->flag_6 = 0;
	texture->flag_3 = 0;
	return texture;
}

/* Does nothing on the PC. */
// FUNCTION: 0x4253f0
int install_texture(TEXTURE *texture, void *image, int image_width, int image_height, int bw)
{
	return 1;
}
