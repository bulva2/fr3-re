/* Object 68 (file name unknown): loads an uncompressed TGA file into memory, turning bottom-up images the right way up.
   Names ours. */

#include <stdio.h>
#include <memalloc.h>
#include <safemem.h>
#include <files.h>

typedef struct
{
	unsigned char id_length;
	unsigned char colour_map_type;
	unsigned char image_type;
	unsigned char colour_map_depth;
	unsigned char pixel_depth;
	unsigned char descriptor;
	unsigned short colour_map_start;
	unsigned short colour_map_length;
	unsigned short x_origin;
	unsigned short y_origin;
	unsigned short width;
	unsigned short height;
} TGA_HEADER;

extern int is_valid_memory_pool(MEMORY_POOL handle);

MEMORY_POOL tga_memory_pool = NO_MEMORY_POOL;
unsigned char tga_palette[256][4];

// FUNCTION: 0x425400
unsigned char *load_tga_file(char *filename, int *width, int *height, int *bytes_per_pixel)
{
	TGA_HEADER header;
	FILE *file;
	unsigned char *data;
	int top_down;
	int i;
	int size;

	if (!is_valid_memory_pool(tga_memory_pool))
		tga_memory_pool = create_memory_pool("TGA File Loading System");
	file = safe_fopen(filename, "rb");
	safe_fread(&header.id_length, 1, 1, file);
	safe_fread(&header.colour_map_type, 1, 1, file);
	safe_fread(&header.image_type, 1, 1, file);
	safe_fread(&header.colour_map_start, 2, 1, file);
	safe_fread(&header.colour_map_length, 2, 1, file);
	safe_fread(&header.colour_map_depth, 1, 1, file);
	safe_fread(&header.x_origin, 2, 1, file);
	safe_fread(&header.y_origin, 2, 1, file);
	safe_fread(&header.width, 2, 1, file);
	safe_fread(&header.height, 2, 1, file);
	*width = header.width;
	*height = header.height;
	safe_fread(&header.pixel_depth, 1, 1, file);
	*bytes_per_pixel = header.pixel_depth / 8;
	safe_fread(&header.descriptor, 1, 1, file);
	top_down = 0;
	if (header.descriptor & 0x20)
		top_down = 1;
	if (header.id_length)
		safe_fseek(file, header.id_length, SEEK_CUR);
	if (header.colour_map_type)
	{
		for (i = 0; i < header.colour_map_length; i++)
		{
			safe_fread(&tga_palette[i][2], 1, 1, file);
			safe_fread(&tga_palette[i][1], 1, 1, file);
			safe_fread(&tga_palette[i][0], 1, 1, file);
		}
	}
	size = header.width * header.height * (header.pixel_depth / 8);
	data = safe_malloc_aligned_memory(tga_memory_pool, size, 0);
	safe_fread(data, 1, size, file);
	if (!top_down)
	{
		unsigned char *flipped;
		unsigned char *src;
		unsigned char *dst;
		int row;

		flipped = safe_malloc_aligned_memory(tga_memory_pool, size, 0);
		dst = flipped + header.width * header.height * (header.pixel_depth / 8) - header.pixel_depth / 8 * header.width;
		src = data;

		for (row = 0; row < header.height; row++)
		{
			for (i = 0; i < header.width * header.pixel_depth / 8; i++)
				dst[i] = src[i];
			dst -= header.pixel_depth / 8 * header.width;
			src += header.pixel_depth / 8 * header.width;
		}
		safe_free(tga_memory_pool, data);
		data = flipped;
	}
	safe_fclose(file);
	return data;
}
