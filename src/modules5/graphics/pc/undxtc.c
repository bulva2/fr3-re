/* \modules5\graphics\pc\undxtc.c: unpacking DXT1 and DXT3 textures into 32-bit pixels. Follows NVIDIA's sample decoder
   (its error message is still here), whose names it takes. */

#include <debug.h>
#include <undxtc.h>

typedef struct
{
	unsigned short blue : 5;
	unsigned short green : 6;
	unsigned short red : 5;
} COLOUR_565;

typedef struct
{
	unsigned char r;
	unsigned char g;
	unsigned char b;
	unsigned char a;
} COLOUR_8888;

typedef struct
{
	unsigned short colour_0;
	unsigned short colour_1;
	unsigned char row[4];
} DXT_COLOUR_BLOCK;

typedef struct
{
	unsigned short row[4];
} DXT_ALPHA_BLOCK_EXPLICIT;

// FUNCTION: 0x428950
void get_colour_block_colours(DXT_COLOUR_BLOCK *block, COLOUR_8888 *colours)
{
	COLOUR_565 *colour = (COLOUR_565 *)&block->colour_0;

	colours[0].a = 0;
	colours[0].r = colour->red;
	colours[0].r <<= 3;
	colours[0].g = colour->green;
	colours[0].g <<= 2;
	colours[0].b = colour->blue;
	colours[0].b <<= 3;
	colour = (COLOUR_565 *)&block->colour_1;
	colours[1].a = 0;
	colours[1].r = colour->red;
	colours[1].r <<= 3;
	colours[1].g = colour->green;
	colours[1].g <<= 2;
	colours[1].b = colour->blue;
	colours[1].b <<= 3;
	if (block->colour_0 > block->colour_1)
	{
		colours[2].r = (colours[1].r + colours[0].r * 2) / 3;
		colours[2].g = (colours[1].g + colours[0].g * 2) / 3;
		colours[2].b = (colours[1].b + colours[0].b * 2) / 3;
		colours[2].a = 0;
		colours[3].r = (colours[1].r * 2 + colours[0].r) / 3;
		colours[3].g = (colours[1].g * 2 + colours[0].g) / 3;
		colours[3].b = (colours[1].b * 2 + colours[0].b) / 3;
		colours[3].a = 0;
	}
	else
	{
		colours[2].r = (colours[0].r + colours[1].r) / 2;
		colours[2].g = (colours[0].g + colours[1].g) / 2;
		colours[2].b = (colours[0].b + colours[1].b) / 2;
		colours[2].a = 0;
		colours[3] = colours[0];
		colours[3].a = 255;
	}
}

// FUNCTION: 0x428ae0
void decode_colour_block(unsigned long *pixel, DXT_COLOUR_BLOCK *block, int width, unsigned long *colours)
{
	int row;
	unsigned long bits;
	unsigned long masks[4] = {0x03, 0x0c, 0x30, 0xc0};
	int shift[4] = {0, 2, 4, 6};

	for (row = 0; row < 4; row++, pixel += width - 4)
	{
		int n;

		for (n = 0; n < 4; n++)
		{
			bits = block->row[row] & masks[n];
			bits >>= shift[n];
			switch (bits)
			{
				case 0:
				case 1:
				case 2:
				case 3:
					*pixel = colours[bits];
					break;
				default:
#line 238 "\modules5\graphics\pc\undxtc.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Your logic is jacked! bits == 0x%x\n", bits);
					break;
			}

			pixel++;
		}
	}
}

// FUNCTION: 0x428bb0
void decode_alpha_explicit(unsigned long *pixel, DXT_ALPHA_BLOCK_EXPLICIT *block, int width, unsigned long alpha_zero)
{
	int row;
	int n;
	unsigned short alpha;
	COLOUR_8888 colour;

	colour.b = colour.g = colour.r = 0;

	for (row = 0; row < 4; row++, pixel += width - 4)
	{
		alpha = block->row[row];

		for (n = 0; n < 4; n++)
		{
			*pixel &= alpha_zero;
			colour.a = alpha & 0xf;
			colour.a = colour.a | (colour.a << 4);
			colour.a = 255 - colour.a;
			*pixel |= *(unsigned long *)&colour;
			alpha >>= 4;
			pixel++;
		}
	}
}

// FUNCTION: 0x428c20
void decompress_dxt1_texture(int width, int height, void *data, void *pixels)
{
	int i;
	int j;
	int y_blocks;
	int x_blocks;
	COLOUR_8888 colours[4];

	x_blocks = width / 4;
	y_blocks = height / 4;

	for (j = 0; j < y_blocks; j++)
	{
		DXT_COLOUR_BLOCK *block = (DXT_COLOUR_BLOCK *)((unsigned long)data + j * x_blocks * 8);

		for (i = 0; i < x_blocks; i++)
		{
			unsigned long *pixel;

			get_colour_block_colours(block, colours);
			pixel = (unsigned long *)((unsigned long)pixels + i * 16 + j * 4 * width * 4);
			decode_colour_block(pixel, block, width, (unsigned long *)colours);
			block++;
		}
	}
}

// FUNCTION: 0x428d00
void decompress_dxt3_texture(int width, int height, void *data, void *pixels)
{
	int y_blocks;
	int j;
	unsigned long alpha_zero;
	DXT_COLOUR_BLOCK *block;
	int i;
	DXT_ALPHA_BLOCK_EXPLICIT *alpha_block;
	COLOUR_8888 colours[4];
	int x_blocks = width / 4;
	unsigned long image;

	y_blocks = height / 4;
	colours[0].r = 255;
	colours[0].g = 255;
	colours[0].b = 255;
	colours[0].a = 0;
	alpha_zero = *(unsigned long *)&colours[0];
	image = (unsigned long)pixels;

	for (j = 0; j < y_blocks; j++)
	{
		block = (DXT_COLOUR_BLOCK *)((unsigned long)data + j * x_blocks * 16);

		for (i = 0; i < x_blocks; i++)
		{
			unsigned long *pixel;

			alpha_block = (DXT_ALPHA_BLOCK_EXPLICIT *)block;
			block++;
			get_colour_block_colours(block, colours);
			pixel = (unsigned long *)(image + i * 16 + j * 4 * width * 4);
			decode_colour_block(pixel, block, width, (unsigned long *)colours);
			decode_alpha_explicit(pixel, alpha_block, width, alpha_zero);
			block++;
		}
	}
}
