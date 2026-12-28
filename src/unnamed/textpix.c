/* Object 57 (original file name unknown): the card's texture pixel formats, single pixels of locked textures and flat screen polygons.
   Names are ours. */

#include <stddef.h>
#include <rgb.h>
#include <vertex.h>
#include <d3dvert.h>

typedef struct
{
	int type;
	char pad_4[0x10 - 4];
	int paletted;
	int data_14;
	RGB_COLOUR *palette;		/* r and b the other way round */
} PIXEL_TEXTURE;

#define PIXEL_TEXTURE_OPAQUE 1
#define PIXEL_TEXTURE_ONE_BIT_ALPHA 2
#define PIXEL_TEXTURE_ALPHA 3

enum
{
	D3DFMT_R8G8B8 = 0x14,
	D3DFMT_A8R8G8B8 = 0x15,
	D3DFMT_X8R8G8B8 = 0x16,
	D3DFMT_R5G6B5 = 0x17,
	D3DFMT_X1R5G5B5 = 0x18,
	D3DFMT_A1R5G5B5 = 0x19,
	D3DFMT_A4R4G4B4 = 0x1a,
	D3DFMT_R3G3B2 = 0x1b,
	D3DFMT_A8 = 0x1c,
	D3DFMT_A8R3G3B2 = 0x1d,
	D3DFMT_X4R4G4B4 = 0x1e,
	D3DFMT_A8P8 = 0x28,
	D3DFMT_P8 = 0x29,
	D3DFMT_L8 = 0x32,
	D3DFMT_A8L8 = 0x33,
	D3DFMT_A4L4 = 0x34,
	D3DFMT_V8U8 = 0x3c,
	D3DFMT_L6V5U5 = 0x3d,
	D3DFMT_X8L8V8U8 = 0x3e,
	D3DFMT_D16 = 0x50,
	D3DFMT_UYVY = 0x59565955,
	D3DFMT_YUY2 = 0x32595559,
	D3DFMT_DXT1 = 0x31545844,
	D3DFMT_DXT2 = 0x32545844,
	D3DFMT_DXT3 = 0x33545844,
	D3DFMT_DXT4 = 0x34545844,
	D3DFMT_DXT5 = 0x35545844
};

extern int texture_formats[11];
extern RGB_COLOUR fog_specular_colour;
extern char *get_screen_data(void *surface);
extern int get_screen_pitch(void *surface);
extern D3D_VERTEX *allocate_triangle_vertices(VERTEX *list, int *count);
extern D3D_VERTEX *allocate_point_vertices(VERTEX *list, int *count);
extern void add_triangle_fan_indices(int number_of_vertices, D3D_VERTEX *vertices);
extern void add_point_indices(int number_of_vertices, D3D_VERTEX *vertices);

void set_palette_texture(PIXEL_TEXTURE *texture);
int get_opaque_pixel_16(RGB_COLOUR colour);
int get_opaque_pixel_32(RGB_COLOUR colour);
int get_one_bit_alpha_pixel_16(RGB_COLOUR colour);
int get_one_bit_alpha_pixel_32(RGB_COLOUR colour);
int get_alpha_pixel_16(RGB_COLOUR colour);
int get_alpha_pixel_32(RGB_COLOUR colour);

unsigned int opaque_format_r_mask;
int opaque_red_shift;
unsigned int opaque_format_g_mask;
int solid_green_shift;
unsigned int opaque_blue_mask;
int opaque_pixel_blue_shift;
unsigned int format5_red_mask;
int format5_red_shift;
unsigned int format5_green_bits;
int format_5_green_shift;
unsigned int blue_bit_mask_format_5;
int format5_texture_blue_shift;
unsigned int one_bit_alpha_red_mask;
int one_bit_alpha_red_bit_shift;
unsigned int one_bit_alpha_texture_green_mask;
int one_bit_alpha_green_bit_shift;
unsigned int one_bit_alpha_format_blue_bit_mask;
int alpha_1_bit_blue_shift;
unsigned int one_bit_alpha_alpha_mask;
unsigned int opaque_bytes_per_pixel;
unsigned int texture_format_5_bytes_per_pixel;
int one_bit_alpha_alpha_shift;
unsigned int one_bit_alpha_pixel_bytes;
unsigned int alpha_texture_red_bit_mask;
int alpha_pixel_red_shift;
unsigned int alpha_green_mask;
int alpha_g_shift;
unsigned int translucent_mask_blue;
int alpha_blue_shift;
unsigned int alpha_alpha_mask;
int alpha_shift_alpha;
unsigned int alpha_bytes;
unsigned short palette_pixels_16[256];
unsigned int palette_pixels_32[256];
int unused_palette_pixels[4]; /* nothing reads it */
PIXEL_TEXTURE *palette_texture = NULL;

void get_pixel_format(int format, unsigned int *red_mask, int *red_shift, unsigned int *green_mask, int *green_shift, unsigned int *blue_mask,
	int *blue_shift, unsigned int *alpha_mask, int *alpha_shift, unsigned int *bytes_per_pixel);
extern double depth_multiplier;
extern double depth_add;

// FUNCTION: 0x41ad10
void plot_texture_pixel(PIXEL_TEXTURE *texture, int x, int y, int index, unsigned int alpha)
{
	if (texture->paletted)
	{
		char *pixels = get_screen_data(texture);
		int pitch = get_screen_pitch(texture);

		((unsigned char *)(pixels + pitch * y))[x] = index;
	}
	else
	{
		switch (texture->type)
		{
			case PIXEL_TEXTURE_OPAQUE:
				if (opaque_bytes_per_pixel <= 2)
				{
					char *pixels;
					int pitch;
					unsigned short *p;

					set_palette_texture(texture);
					pixels = get_screen_data(texture);
					pitch = get_screen_pitch(texture);
					p = (unsigned short *)(pixels + pitch * y) + x;
					*p = palette_pixels_16[index];
				}
				else
				{
					char *pixels;
					int pitch;
					unsigned int *p;

					set_palette_texture(texture);
					pixels = get_screen_data(texture);
					pitch = get_screen_pitch(texture);
					p = (unsigned int *)(pixels + pitch * y) + x;
					*p = palette_pixels_32[index];
				}
				break;
			case PIXEL_TEXTURE_ONE_BIT_ALPHA:
				if (one_bit_alpha_pixel_bytes <= 2)
				{
					char *pixels;
					int offset;
					unsigned short *p;
					unsigned short pixel;

					alpha <<= 24;
					set_palette_texture(texture);
					pixels = get_screen_data(texture);
					offset = y * get_screen_pitch(texture);
					pixel = palette_pixels_16[index];
					pixels += offset;
					p = (unsigned short *)pixels + x;
					alpha = (alpha & one_bit_alpha_alpha_mask) >> one_bit_alpha_alpha_shift;
					pixel |= alpha;
					*p = pixel;
				}
				else
				{
					char *pixels;
					int pitch;
					unsigned int *p;
					unsigned int pixel;

					alpha <<= 24;
					set_palette_texture(texture);
					pixels = get_screen_data(texture);
					pitch = get_screen_pitch(texture);
					p = (unsigned int *)(pixels + pitch * y) + x;
					pixel = palette_pixels_32[index];
					alpha = (alpha & one_bit_alpha_alpha_mask) >> one_bit_alpha_alpha_shift;
					*p = pixel | alpha;
				}
				break;
			case PIXEL_TEXTURE_ALPHA:
				if (alpha_bytes <= 2)
				{
					char *p;

					alpha <<= 24;
					set_palette_texture(texture);
					p = get_screen_data(texture);
					p += get_screen_pitch(texture) * y;
					p += x * sizeof(unsigned short);
					alpha = (alpha & alpha_alpha_mask) >> alpha_shift_alpha;
					*(unsigned short *)p = palette_pixels_16[index] | alpha;
				}
				else
				{
					char *pixels;
					int pitch;
					unsigned int *p;
					unsigned int pixel;

					alpha <<= 24;
					set_palette_texture(texture);
					pixels = get_screen_data(texture);
					pitch = get_screen_pitch(texture);
					p = (unsigned int *)(pixels + pitch * y) + x;
					pixel = palette_pixels_16[index];
					alpha = (alpha & alpha_alpha_mask) >> alpha_shift_alpha;
					*p = pixel | alpha;
				}
				break;
		}
	}
}

// FUNCTION: 0x41af30
void set_palette_texture(PIXEL_TEXTURE *texture)
{
	RGB_COLOUR colour_32;
	RGB_COLOUR colour_16;

	if (texture != palette_texture)
	{
		switch (texture->type)
		{
			case PIXEL_TEXTURE_OPAQUE:
				if (opaque_bytes_per_pixel <= 2)
				{
					int i;
					RGB_COLOUR colour;

					for (i = 0; i < 256; i++)
					{
						if (i == 0)
						{
							colour.r = 0;
							colour.g = 0;
							colour.b = 0;
						}
						else
						{
							colour.r = texture->palette[i].b;
							colour.g = texture->palette[i].g;
							colour.b = texture->palette[i].r;
						}
						{
							int pixel = get_opaque_pixel_16(colour);

							palette_pixels_16[i] = pixel;
						}
					}
				}
				else
				{
					int i;
					RGB_COLOUR colour;

					for (i = 0; i < 256; i++)
					{
						if (i == 0)
						{
							colour.r = 0;
							colour.g = 0;
							colour.b = 0;
						}
						else
						{
							colour.r = texture->palette[i].b;
							colour.g = texture->palette[i].g;
							colour.b = texture->palette[i].r;
						}
						{
							int pixel = get_opaque_pixel_32(colour);

							palette_pixels_32[i] = pixel;
						}
					}
				}
				break;
			case PIXEL_TEXTURE_ONE_BIT_ALPHA:
				if (one_bit_alpha_pixel_bytes <= 2)
				{
					int i;
					RGB_COLOUR colour;

					for (i = 0; i < 256; i++)
					{
						if (i == 0)
						{
							colour.r = 0;
							colour.g = 0;
							colour.b = 0;
						}
						else
						{
							colour.r = texture->palette[i].b;
							colour.g = texture->palette[i].g;
							colour.b = texture->palette[i].r;
						}
						{
							int pixel = get_one_bit_alpha_pixel_16(colour);

							palette_pixels_16[i] = pixel;
						}
					}
				}
				else
				{
					int i;
					RGB_COLOUR colour;

					for (i = 0; i < 256; i++)
					{
						if (i == 0)
						{
							colour.r = 0;
							colour.g = 0;
							colour.b = 0;
						}
						else
						{
							colour.r = texture->palette[i].b;
							colour.g = texture->palette[i].g;
							colour.b = texture->palette[i].r;
						}
						{
							int pixel = get_one_bit_alpha_pixel_32(colour);

							palette_pixels_32[i] = pixel;
						}
					}
				}
				break;
			case PIXEL_TEXTURE_ALPHA:
				if (alpha_bytes <= 2)
				{
					int i;

					for (i = 0; i < 256; i++)
					{
						if (i == 0)
						{
							colour_16.r = 0;
							colour_16.g = 0;
							colour_16.b = 0;
						}
						else
						{
							colour_16.r = texture->palette[i].b;
							colour_16.g = texture->palette[i].g;
							colour_16.b = texture->palette[i].r;
						}
						{
							int pixel = get_alpha_pixel_16(colour_16);

							palette_pixels_16[i] = pixel;
						}
					}
				}
				else
				{
					int i;

					for (i = 0; i < 256; i++)
					{
						if (i == 0)
						{
							colour_32.r = 0;
							colour_32.g = 0;
							colour_32.b = 0;
						}
						else
						{
							colour_32.r = texture->palette[i].b;
							colour_32.g = texture->palette[i].g;
							colour_32.b = texture->palette[i].r;
						}
						{
							int pixel = get_alpha_pixel_32(colour_32);

							palette_pixels_32[i] = pixel;
						}
					}
				}
				break;
		}

		palette_texture = texture;
	}
}

// FUNCTION: 0x41b190
int get_opaque_pixel_16(RGB_COLOUR colour)
{
	unsigned int red = colour.r << 24;
	unsigned int green = colour.g << 24;
	unsigned int blue = colour.b << 24;

	red &= opaque_format_r_mask;
	green &= opaque_format_g_mask;
	blue &= opaque_blue_mask;
	red >>= opaque_red_shift;
	green >>= solid_green_shift;
	blue >>= opaque_pixel_blue_shift;
	return (unsigned short)(red | green | blue);
}

// FUNCTION: 0x41b200
int get_opaque_pixel_32(RGB_COLOUR colour)
{
	unsigned int red = colour.r << 24;
	unsigned int green = colour.g << 24;
	unsigned int blue = colour.b << 24;

	red &= opaque_format_r_mask;
	green &= opaque_format_g_mask;
	blue &= opaque_blue_mask;
	red >>= opaque_red_shift;
	green >>= solid_green_shift;
	blue >>= opaque_pixel_blue_shift;
	return red | green | blue;
}

// FUNCTION: 0x41b270
int get_one_bit_alpha_pixel_16(RGB_COLOUR colour)
{
	unsigned int red = colour.r << 24;
	unsigned int green = colour.g << 24;
	unsigned int blue = colour.b << 24;

	red &= one_bit_alpha_red_mask;
	green &= one_bit_alpha_texture_green_mask;
	blue &= one_bit_alpha_format_blue_bit_mask;
	red >>= one_bit_alpha_red_bit_shift;
	green >>= one_bit_alpha_green_bit_shift;
	blue >>= alpha_1_bit_blue_shift;
	return (unsigned short)(red | green | blue);
}

// FUNCTION: 0x41b2e0
int get_one_bit_alpha_pixel_32(RGB_COLOUR colour)
{
	unsigned int red = colour.r << 24;
	unsigned int green = colour.g << 24;
	unsigned int blue = colour.b << 24;

	red &= one_bit_alpha_red_mask;
	green &= one_bit_alpha_texture_green_mask;
	blue &= one_bit_alpha_format_blue_bit_mask;
	red >>= one_bit_alpha_red_bit_shift;
	green >>= one_bit_alpha_green_bit_shift;
	blue >>= alpha_1_bit_blue_shift;
	return red | green | blue;
}

// FUNCTION: 0x41b350
int get_alpha_pixel_16(RGB_COLOUR colour)
{
	unsigned int red = colour.r << 24;
	unsigned int green = colour.g << 24;
	unsigned int blue = colour.b << 24;

	red &= alpha_texture_red_bit_mask;
	green &= alpha_green_mask;
	blue &= translucent_mask_blue;
	red >>= alpha_pixel_red_shift;
	green >>= alpha_g_shift;
	blue >>= alpha_blue_shift;
	return (unsigned short)(red | green | blue);
}

// FUNCTION: 0x41b3c0
int get_alpha_pixel_32(RGB_COLOUR colour)
{
	unsigned int red = colour.r << 24;
	unsigned int green = colour.g << 24;
	unsigned int blue = colour.b << 24;

	red &= alpha_texture_red_bit_mask;
	green &= alpha_green_mask;
	blue &= translucent_mask_blue;
	red >>= alpha_pixel_red_shift;
	green >>= alpha_g_shift;
	blue >>= alpha_blue_shift;
	return red | green | blue;
}

// FUNCTION: 0x41b430
void initialise_pixel_formats(void)
{
	get_pixel_format(texture_formats[1], &opaque_format_r_mask, &opaque_red_shift, &opaque_format_g_mask, &solid_green_shift, &opaque_blue_mask, &opaque_pixel_blue_shift,
		NULL, NULL, &opaque_bytes_per_pixel);
	get_pixel_format(texture_formats[5], &format5_red_mask, &format5_red_shift, &format5_green_bits, &format_5_green_shift, &blue_bit_mask_format_5, &format5_texture_blue_shift,
		NULL, NULL, &texture_format_5_bytes_per_pixel);
	get_pixel_format(texture_formats[2], &one_bit_alpha_red_mask, &one_bit_alpha_red_bit_shift, &one_bit_alpha_texture_green_mask, &one_bit_alpha_green_bit_shift, &one_bit_alpha_format_blue_bit_mask, &alpha_1_bit_blue_shift,
		&one_bit_alpha_alpha_mask, &one_bit_alpha_alpha_shift, &one_bit_alpha_pixel_bytes);
	get_pixel_format(texture_formats[3], &alpha_texture_red_bit_mask, &alpha_pixel_red_shift, &alpha_green_mask, &alpha_g_shift, &translucent_mask_blue, &alpha_blue_shift,
		&alpha_alpha_mask, &alpha_shift_alpha, &alpha_bytes);
}

// FUNCTION: 0x41b520
void get_pixel_format(int format, unsigned int *red_mask, int *red_shift, unsigned int *green_mask, int *green_shift, unsigned int *blue_mask,
	int *blue_shift, unsigned int *alpha_mask, int *alpha_shift, unsigned int *bytes_per_pixel)
{
	unsigned int r_mask = 0;
	unsigned int g_mask = 0;
	unsigned int b_mask = 0;
	unsigned int a_mask = 0;
	int r_shift = 0;
	int g_shift = 0;
	int b_shift = 0;
	int a_shift = 0;
	int bytes;

	switch (format)
	{
		case D3DFMT_A8R8G8B8:
			a_mask = 0xff000000;
			a_shift = 0;
			r_mask = 0xff000000;
			r_shift = 8;
			g_mask = 0xff000000;
			g_shift = 16;
			b_mask = 0xff000000;
			b_shift = 24;
			bytes = 4;
			break;
		case D3DFMT_R5G6B5:
			r_mask = 0xf8000000;
			r_shift = 16;
			g_mask = 0xfc000000;
			g_shift = 21;
			b_mask = 0xf8000000;
			b_shift = 27;
			bytes = 2;
			break;
		case D3DFMT_A1R5G5B5:
			a_mask = 0x80000000;
			a_shift = 16;
			r_mask = 0xf8000000;
			r_shift = 17;
			g_mask = 0xf8000000;
			g_shift = 22;
			b_mask = 0xf8000000;
			b_shift = 27;
			bytes = 2;
			break;
		case D3DFMT_A4R4G4B4:
			a_mask = 0xf0000000;
			a_shift = 16;
			r_mask = 0xf0000000;
			r_shift = 20;
			g_mask = 0xf0000000;
			g_shift = 24;
			b_mask = 0xf0000000;
			b_shift = 28;
			bytes = 2;
			break;
		case D3DFMT_X8R8G8B8:
			r_mask = 0xff000000;
			r_shift = 8;
			g_mask = 0xff000000;
			g_shift = 16;
			b_mask = 0xff000000;
			b_shift = 24;
			bytes = 4;
			break;
	}

	if (alpha_mask)
		*alpha_mask = a_mask;
	if (alpha_shift)
		*alpha_shift = a_shift;
	if (red_mask)
		*red_mask = r_mask;
	if (red_shift)
		*red_shift = r_shift;
	if (green_mask)
		*green_mask = g_mask;
	if (green_shift)
		*green_shift = g_shift;
	if (blue_mask)
		*blue_mask = b_mask;
	if (blue_shift)
		*blue_shift = b_shift;
	if (bytes_per_pixel)
		*bytes_per_pixel = bytes;
}

// FUNCTION: 0x41b6b0
int get_texture_format_pixel_size(int format_index)
{
	switch (texture_formats[format_index])
	{
		case D3DFMT_R8G8B8:
			return 3;
		case D3DFMT_A8R8G8B8:
			return 4;
		case D3DFMT_X8R8G8B8:
			return 4;
		case D3DFMT_R5G6B5:
			return 2;
		case D3DFMT_X1R5G5B5:
			return 2;
		case D3DFMT_A1R5G5B5:
			return 2;
		case D3DFMT_A4R4G4B4:
			return 2;
		case D3DFMT_R3G3B2:
			return 1;
		case D3DFMT_A8:
			return 1;
		case D3DFMT_A8R3G3B2:
			return 2;
		case D3DFMT_X4R4G4B4:
			return 2;
		case D3DFMT_A8P8:
			return 2;
		case D3DFMT_P8:
			return 1;
		case D3DFMT_L8:
			return 1;
		case D3DFMT_A8L8:
			return 2;
		case D3DFMT_A4L4:
			return 1;
		case D3DFMT_V8U8:
			return 2;
		case D3DFMT_L6V5U5:
			return 2;
		case D3DFMT_X8L8V8U8:
			return 4;
		case D3DFMT_UYVY:
			return 2;
		case D3DFMT_YUY2:
			return 2;
		case D3DFMT_DXT1:
			return 2;
		case D3DFMT_DXT2:
			return 2;
		case D3DFMT_DXT3:
			return 2;
		case D3DFMT_DXT4:
			return 2;
		case D3DFMT_DXT5:
			return 2;
		case D3DFMT_D16:
			return 2;
	}

	return 0;
}

// FUNCTION: 0x41b7d0
void normalise_pixel_mask(unsigned int mask, unsigned int *mask_return, int *shift_return)
{
	int shift = 0;

	if (mask && !(mask & 0x80000000))
	{
		do
		{
			mask <<= 1;
			shift++;
		} while (!(mask & 0x80000000));
	}
	*shift_return = shift;
	*mask_return = mask;
}

// FUNCTION: 0x41b7f0
void draw_flat_polygon(VERTEX *polygon, unsigned long colour, unsigned long specular)
{
	VERTEX *vertex = polygon;
	int number_of_vertices;
	D3D_VERTEX *vertices = allocate_triangle_vertices(polygon, &number_of_vertices);
	D3D_VERTEX *destination = vertices;

	while (vertex)
	{
		*(int *)&destination->x = *(int *)&vertex->i;
		destination->y = vertex->j;
		destination->rhw = vertex->q;
		destination->z = vertex->q * depth_multiplier + depth_add;
		destination->diffuse = colour;
		destination->specular = specular;
		destination++;
		vertex = vertex->next_vertex;
	}
	add_triangle_fan_indices(number_of_vertices, vertices);
}

// FUNCTION: 0x41b860
void draw_vertex_list(VERTEX *polygon)
{
	VERTEX *vertex = polygon;
	int number_of_vertices;
	D3D_VERTEX *vertices = allocate_point_vertices(polygon, &number_of_vertices);
	D3D_VERTEX *destination = vertices;

	while (vertex)
	{
		destination->x = vertex->i;
		destination->y = vertex->j;
		destination->rhw = vertex->q;
		destination->u = vertex->u;
		destination->v = vertex->v;
		destination->z = vertex->q * depth_multiplier + depth_add;
		destination->diffuse = *(unsigned long *)&vertex->colour1;
		destination->specular = *(unsigned long *)&fog_specular_colour;
		destination++;
		vertex = vertex->next_vertex;
	}
	add_point_indices(number_of_vertices, vertices);
}

// FUNCTION: 0x41b8e0
void draw_textured_flat_polygon(VERTEX *polygon, unsigned long colour, unsigned long specular)
{
	VERTEX *vertex = polygon;
	int number_of_vertices;
	D3D_VERTEX *vertices = allocate_triangle_vertices(polygon, &number_of_vertices);
	D3D_VERTEX *destination = vertices;

	while (vertex)
	{
		*(int *)&destination->x = *(int *)&vertex->i;
		destination->y = vertex->j;
		destination->u = vertex->u;
		destination->v = vertex->v;
		destination->rhw = vertex->q;
		destination->z = vertex->q * depth_multiplier + depth_add;
		destination->diffuse = colour;
		destination->specular = specular;
		destination++;
		vertex = vertex->next_vertex;
	}
	add_triangle_fan_indices(number_of_vertices, vertices);
}

// FUNCTION: 0x41b960
void draw_shaded_textured_polygon(VERTEX *polygon)
{
	VERTEX *vertex = polygon;
	int number_of_vertices;
	D3D_VERTEX *vertices = allocate_triangle_vertices(polygon, &number_of_vertices);
	D3D_VERTEX *destination = vertices;

	while (vertex)
	{
		RGB_COLOUR specular = fog_specular_colour;

		specular.r = vertex->specular;
		specular.g = vertex->specular;
		specular.b = vertex->specular;
		*(int *)&destination->x = *(int *)&vertex->i;
		destination->y = vertex->j;
		destination->u = vertex->u;
		destination->v = vertex->v;
		destination->rhw = vertex->q;
		destination->z = vertex->q * depth_multiplier + depth_add;
		destination->diffuse = *(unsigned long *)&vertex->colour1;
		destination->specular = *(unsigned long *)&specular;
		destination++;
		vertex = vertex->next_vertex;
	}
	add_triangle_fan_indices(number_of_vertices, vertices);
}
