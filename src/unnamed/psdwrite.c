/* Object 61 (file name unknown): writes Photoshop files with run length encoded channels. FR2 has one such function,
   write_psd_file in psdread.c: its names where they fit, the others ours. */

#include <stdio.h>
#include <string.h>
#include <memalloc.h>
#include <safemem.h>
#include <files.h>
#include <rgb.h>
#include <screen.h>
#include <iffwrite.h>
#include <screens.h>

void initialise_psd_writer(void);
void write_screen_to_psd_file(const char *filename);
void write_24_bit_psd_file(const char *filename, int width, int height, int pitch, unsigned char *data);
void write_greyscale_psd_file(const char *filename, int width, int height, int pitch, unsigned char *data);

#define IMAGE_MODE_GREYSCALE 1
#define IMAGE_MODE_INDEXED 2
#define IMAGE_MODE_RGB 3

extern RGB_COLOUR psd_palette[256];

MEMORY_POOL psd_writer_memory_pool = NO_MEMORY_POOL;
unsigned short *red_channel_line_lengths;
unsigned short *green_channel_line_lengths;
unsigned short *blue_channel_line_lengths;
unsigned short *alpha_channel_line_lengths;
unsigned char *channel_compressed_data;
unsigned char *channel_line_data;

void write_32_bit_psd_file(const char *filename, int width, int height, int pitch, unsigned char *data);
int run_length_encode_data(unsigned char *source_data, unsigned char *result, int length);

// FUNCTION: 0x41c5f0
void initialise_psd_writer(void)
{
	psd_writer_memory_pool = create_memory_pool("PSD Writer");
}

// FUNCTION: 0x41c600
void write_screen_to_psd_file(const char *filename)
{
	write_32_bit_psd_file(filename, get_screen_width(main_screen), get_screen_height(main_screen), get_screen_pitch(main_screen),
		get_screen_data(main_screen));
}

// FUNCTION: 0x41c650
void write_32_bit_psd_file(const char *filename, int width, int height, int pitch, unsigned char *data)
{
	FILE *fp;
	int line_lengths_position;
	int length;
	int x;
	unsigned char *source_line;
	int y;
	unsigned char reserved[6];

	fp = safe_fopen(filename, "wb");
	red_channel_line_lengths = safe_malloc_aligned_memory(psd_writer_memory_pool, height * sizeof(unsigned short), 0);
	green_channel_line_lengths = safe_malloc_aligned_memory(psd_writer_memory_pool, height * sizeof(unsigned short), 0);
	blue_channel_line_lengths = safe_malloc_aligned_memory(psd_writer_memory_pool, height * sizeof(unsigned short), 0);
	alpha_channel_line_lengths = safe_malloc_aligned_memory(psd_writer_memory_pool, height * sizeof(unsigned short), 0);
	channel_compressed_data = safe_malloc_aligned_memory(psd_writer_memory_pool, width * 2, 0);
	channel_line_data = safe_malloc_aligned_memory(psd_writer_memory_pool, width, 0);
	safe_fwrite("8BPS", 4, 1, fp);
	write_big_endian_word(1, fp);
	memset(reserved, 0, sizeof(reserved));
	safe_fwrite(reserved, sizeof(reserved), 1, fp);
	write_big_endian_word(4, fp);
	write_big_endian_int(height, fp);
	write_big_endian_int(width, fp);
	write_big_endian_word(8, fp);
	write_big_endian_word(IMAGE_MODE_RGB, fp);
	write_big_endian_int(0, fp);
	write_big_endian_int(0, fp);
	write_big_endian_int(0, fp);
	write_big_endian_word(1, fp);
	line_lengths_position = ftell(fp);
	safe_fseek(fp, height * 4 * sizeof(unsigned short), SEEK_CUR);
	source_line = data;

	for (y = 0; y < height; y++)
	{
		for (x = 0; x < width; x++)
		{
			RGB_COLOUR pixel = ((RGB_COLOUR *)source_line)[x];

			channel_line_data[x] = pixel.r;
		}

		length = run_length_encode_data(channel_line_data, channel_compressed_data, width);
		red_channel_line_lengths[y] = length;
		safe_fwrite(channel_compressed_data, length, 1, fp);
		source_line += pitch;
	}

	source_line = data;

	for (y = 0; y < height; y++)
	{
		for (x = 0; x < width; x++)
		{
			RGB_COLOUR pixel = ((RGB_COLOUR *)source_line)[x];

			channel_line_data[x] = pixel.g;
		}

		length = run_length_encode_data(channel_line_data, channel_compressed_data, width);
		green_channel_line_lengths[y] = length;
		safe_fwrite(channel_compressed_data, length, 1, fp);
		source_line += pitch;
	}

	source_line = data;

	for (y = 0; y < height; y++)
	{
		for (x = 0; x < width; x++)
		{
			RGB_COLOUR pixel = ((RGB_COLOUR *)source_line)[x];

			channel_line_data[x] = pixel.b;
		}

		length = run_length_encode_data(channel_line_data, channel_compressed_data, width);
		blue_channel_line_lengths[y] = length;
		safe_fwrite(channel_compressed_data, length, 1, fp);
		source_line += pitch;
	}

	source_line = data;

	for (y = 0; y < height; y++)
	{
		for (x = 0; x < width; x++)
		{
			RGB_COLOUR pixel = ((RGB_COLOUR *)source_line)[x];

			channel_line_data[x] = pixel.a;
		}

		length = run_length_encode_data(channel_line_data, channel_compressed_data, width);
		alpha_channel_line_lengths[y] = length;
		safe_fwrite(channel_compressed_data, length, 1, fp);
		source_line += pitch;
	}

	safe_fseek(fp, line_lengths_position, SEEK_SET);

	for (y = 0; y < height; y++)
		write_big_endian_word(red_channel_line_lengths[y], fp);

	for (y = 0; y < height; y++)
		write_big_endian_word(green_channel_line_lengths[y], fp);

	for (y = 0; y < height; y++)
		write_big_endian_word(blue_channel_line_lengths[y], fp);

	for (y = 0; y < height; y++)
		write_big_endian_word(alpha_channel_line_lengths[y], fp);

	safe_fclose(fp);
	safe_free(psd_writer_memory_pool, red_channel_line_lengths);
	safe_free(psd_writer_memory_pool, green_channel_line_lengths);
	safe_free(psd_writer_memory_pool, blue_channel_line_lengths);
	safe_free(psd_writer_memory_pool, alpha_channel_line_lengths);
	safe_free(psd_writer_memory_pool, channel_compressed_data);
	safe_free(psd_writer_memory_pool, channel_line_data);
}

// FUNCTION: 0x41cb80
void write_24_bit_psd_file(const char *filename, int width, int height, int pitch, unsigned char *data)
{
	unsigned char reserved[6];
	unsigned char *graphic_data;
	FILE *fp = safe_fopen(filename, "wb");
	unsigned char *source_line;
	int length;
	int line_lengths_position;
	int x;
	int y;

	red_channel_line_lengths = safe_malloc_aligned_memory(psd_writer_memory_pool, height * sizeof(unsigned short), 0);
	green_channel_line_lengths = safe_malloc_aligned_memory(psd_writer_memory_pool, height * sizeof(unsigned short), 0);
	blue_channel_line_lengths = safe_malloc_aligned_memory(psd_writer_memory_pool, height * sizeof(unsigned short), 0);
	channel_compressed_data = safe_malloc_aligned_memory(psd_writer_memory_pool, width * 4, 0);
	channel_line_data = safe_malloc_aligned_memory(psd_writer_memory_pool, width, 0);
	safe_fwrite("8BPS", 4, 1, fp);
	write_big_endian_word(1, fp);
	memset(reserved, 0, sizeof(reserved));
	safe_fwrite(reserved, sizeof(reserved), 1, fp);
	write_big_endian_word(3, fp);
	write_big_endian_int(height, fp);
	write_big_endian_int(width, fp);
	write_big_endian_word(8, fp);
	write_big_endian_word(IMAGE_MODE_RGB, fp);
	write_big_endian_int(0, fp);
	write_big_endian_int(0, fp);
	write_big_endian_int(0, fp);
	write_big_endian_word(1, fp);
	line_lengths_position = ftell(fp);
	safe_fseek(fp, height * sizeof(unsigned short) * 3, SEEK_CUR);
	source_line = data;

	for (y = 0; y < height; y++)
	{
		graphic_data = source_line;

		for (x = 0; x < width; x++)
		{
			channel_line_data[x] = *graphic_data;
			graphic_data += 3;
		}

		length = run_length_encode_data(channel_line_data, channel_compressed_data, width);
		red_channel_line_lengths[y] = length;
		safe_fwrite(channel_compressed_data, length, 1, fp);
		source_line += pitch;
	}

	source_line = data + 1;

	for (y = 0; y < height; y++)
	{
		graphic_data = source_line;

		for (x = 0; x < width; x++)
		{
			channel_line_data[x] = *graphic_data;
			graphic_data += 3;
		}

		length = run_length_encode_data(channel_line_data, channel_compressed_data, width);
		green_channel_line_lengths[y] = length;
		safe_fwrite(channel_compressed_data, length, 1, fp);
		source_line += pitch;
	}

	source_line = data + 2;

	for (y = 0; y < height; y++)
	{
		graphic_data = source_line;

		for (x = 0; x < width; x++)
		{
			channel_line_data[x] = *graphic_data;
			graphic_data += 3;
		}

		length = run_length_encode_data(channel_line_data, channel_compressed_data, width);
		blue_channel_line_lengths[y] = length;
		safe_fwrite(channel_compressed_data, length, 1, fp);
		source_line += pitch;
	}

	safe_fseek(fp, line_lengths_position, SEEK_SET);

	for (y = 0; y < height; y++)
		write_big_endian_word(red_channel_line_lengths[y], fp);

	for (y = 0; y < height; y++)
		write_big_endian_word(green_channel_line_lengths[y], fp);

	for (y = 0; y < height; y++)
		write_big_endian_word(blue_channel_line_lengths[y], fp);

	safe_fclose(fp);
	safe_free(psd_writer_memory_pool, red_channel_line_lengths);
	safe_free(psd_writer_memory_pool, green_channel_line_lengths);
	safe_free(psd_writer_memory_pool, blue_channel_line_lengths);
	safe_free(psd_writer_memory_pool, channel_compressed_data);
	safe_free(psd_writer_memory_pool, channel_line_data);
}

// FUNCTION: 0x41cf60
void write_greyscale_psd_file(const char *filename, int width, int height, int pitch, unsigned char *data)
{
	FILE *fp;
	unsigned char reserved[6];
	int length;
	int y;
	int line_lengths_position;

	fp = safe_fopen(filename, "wb");
	red_channel_line_lengths = safe_malloc_aligned_memory(psd_writer_memory_pool, height * sizeof(unsigned short), 0);
	channel_compressed_data = safe_malloc_aligned_memory(psd_writer_memory_pool, width * 8, 0);
	channel_line_data = safe_malloc_aligned_memory(psd_writer_memory_pool, width, 0);
	safe_fwrite("8BPS", 4, 1, fp);
	write_big_endian_word(1, fp);
	memset(reserved, 0, sizeof(reserved));
	safe_fwrite(reserved, sizeof(reserved), 1, fp);
	write_big_endian_word(1, fp);
	write_big_endian_int(height, fp);
	write_big_endian_int(width, fp);
	write_big_endian_word(8, fp);
	write_big_endian_word(IMAGE_MODE_GREYSCALE, fp);
	write_big_endian_int(0, fp);
	write_big_endian_int(0, fp);
	write_big_endian_int(0, fp);
	write_big_endian_word(1, fp);
	line_lengths_position = ftell(fp);
	safe_fseek(fp, height * sizeof(unsigned short), SEEK_CUR);

	for (y = 0; y < height; y++)
	{
		int x;

		for (x = 0; x < width; x++)
			channel_line_data[x] = data[x];

		length = run_length_encode_data(channel_line_data, channel_compressed_data, width);
		red_channel_line_lengths[y] = length;
		safe_fwrite(channel_compressed_data, length, 1, fp);
		data += pitch;
	}

	safe_fseek(fp, line_lengths_position, SEEK_SET);

	for (y = 0; y < height; y++)
		write_big_endian_word(red_channel_line_lengths[y], fp);

	safe_fclose(fp);
	safe_free(psd_writer_memory_pool, red_channel_line_lengths);
	safe_free(psd_writer_memory_pool, channel_compressed_data);
	safe_free(psd_writer_memory_pool, channel_line_data);
}

// FUNCTION: 0x41d1b0
void write_palettised_psd_file(const char *filename, int width, int height, int pitch, unsigned char *data)
{
	FILE *fp;
	unsigned char *source_line;
	int line_lengths_position;
	int length;
	int count;
	int x;
	int y;
	unsigned char reserved[6];

	fp = safe_fopen(filename, "wb");
	red_channel_line_lengths = safe_malloc_aligned_memory(psd_writer_memory_pool, height * sizeof(unsigned short), 0);
	green_channel_line_lengths = safe_malloc_aligned_memory(psd_writer_memory_pool, height * sizeof(unsigned short), 0);
	channel_compressed_data = safe_malloc_aligned_memory(psd_writer_memory_pool, width * 8, 0);
	channel_line_data = safe_malloc_aligned_memory(psd_writer_memory_pool, width, 0);
	safe_fwrite("8BPS", 4, 1, fp);
	write_big_endian_word(1, fp);
	memset(reserved, 0, sizeof(reserved));
	safe_fwrite(reserved, sizeof(reserved), 1, fp);
	write_big_endian_word(2, fp);
	write_big_endian_int(height, fp);
	write_big_endian_int(width, fp);
	write_big_endian_word(8, fp);
	write_big_endian_word(IMAGE_MODE_INDEXED, fp);
	write_big_endian_int(256 * 3, fp);

	for (count = 0; count < 256; count++)
		safe_fwrite(&psd_palette[count].r, 1, 1, fp);

	for (count = 0; count < 256; count++)
		safe_fwrite(&psd_palette[count].g, 1, 1, fp);

	for (count = 0; count < 256; count++)
		safe_fwrite(&psd_palette[count].b, 1, 1, fp);

	write_big_endian_int(0, fp);
	write_big_endian_int(0, fp);
	write_big_endian_word(1, fp);
	line_lengths_position = ftell(fp);
	safe_fseek(fp, height * 2 * sizeof(unsigned short), SEEK_CUR);
	source_line = data;

	for (y = 0; y < height; y++)
	{
		unsigned char *graphic_data = source_line;

		for (x = 0; x < width; x++)
		{
			channel_line_data[x] = *graphic_data;
			graphic_data += 2;
		}

		length = run_length_encode_data(channel_line_data, channel_compressed_data, width);
		red_channel_line_lengths[y] = length;
		safe_fwrite(channel_compressed_data, length, 1, fp);
		source_line += pitch;
	}

	source_line = data + 1;

	for (y = 0; y < height; y++)
	{
		unsigned char *graphic_data = source_line;

		for (x = 0; x < width; x++)
		{
			channel_line_data[x] = *graphic_data;
			graphic_data += 2;
		}

		length = run_length_encode_data(channel_line_data, channel_compressed_data, width);
		green_channel_line_lengths[y] = length;
		safe_fwrite(channel_compressed_data, length, 1, fp);
		source_line += pitch;
	}

	safe_fseek(fp, line_lengths_position, SEEK_SET);

	for (y = 0; y < height; y++)
		write_big_endian_word(red_channel_line_lengths[y], fp);

	for (y = 0; y < height; y++)
		write_big_endian_word(green_channel_line_lengths[y], fp);

	safe_fclose(fp);
	safe_free(psd_writer_memory_pool, red_channel_line_lengths);
	safe_free(psd_writer_memory_pool, green_channel_line_lengths);
	safe_free(psd_writer_memory_pool, channel_compressed_data);
	safe_free(psd_writer_memory_pool, channel_line_data);
}

// FUNCTION: 0x41d530
int run_length_encode_data(unsigned char *source_data, unsigned char *result, int length)
{
	int data_written = 0;

	while (length)
	{
		if (length == 1)
		{
			*result++ = 0;
			*result++ = source_data[0];
			data_written += 2;
			length = 0;
		}
		else if (length == 2)
		{
			if (source_data[0] == source_data[1])
			{
				*result++ = -1;
				*result++ = source_data[0];
				data_written += 2;
			}
			else
			{
				*result++ = 1;
				*result++ = source_data[0];
				*result++ = source_data[1];
				data_written += 3;
			}
			length = 0;
		}
		else if (source_data[0] == source_data[1])
		{
			int run_length = 2;

			while (run_length < length && run_length < 128 && source_data[run_length] == source_data[0])
				run_length++;

			*result++ = -(run_length - 1);
			*result++ = source_data[0];
			source_data += run_length;
			data_written += 2;
			length -= run_length;
		}
		else
		{
			int run_length = 2;
			int different = 0;
			int count;

			while (!different && run_length < length && run_length < 128)
			{
				if (source_data[run_length] != source_data[run_length - 1])
					run_length++;
				else
				{
					if (run_length < length - 1)
					{
						if (source_data[run_length + 1] == source_data[run_length])
						{
							run_length--;
							different = 1;
						}
						else
							run_length++;
					}
					else
					{
						run_length--;
						different = 1;
					}
				}
			}

			*result++ = run_length - 1;

			for (count = 0; count < run_length; count++)
				*result++ = source_data[count];

			source_data += run_length;
			data_written += run_length + 1;
			length -= run_length;
		}
	}

	return data_written;
}
