/* Reads Photoshop files: an image and its layers, 8 bits per channel, run length encoded or not. Names from FR2's psdread.c. */

#include <string.h>
#include <debug.h>
#include <memalloc.h>
#include <safemem.h>
#include <filemem.h>
#include <rgb.h>
#include <iff.h>

#define MAX_PSD_LAYERS 16
#define MAX_PSD_CHANNELS 16

#define IMAGE_MODE_GREYSCALE 1
#define IMAGE_MODE_INDEXED 2
#define IMAGE_MODE_RGB 3

typedef struct
{
	int id;
	int length;
} PSD_CHANNEL_INFO;

typedef struct
{
	MEMORY_POOL pool;
	char name[256];
	int top;
	int left;
	int bottom;
	int right;
	int number_of_saved_channels;
	int number_of_channels;
	unsigned char *data;
	PSD_CHANNEL_INFO channel_info[MAX_PSD_CHANNELS];
} PSD_LAYER_INFO;

unsigned char *load_psd_file_from_memory(MEMORY_POOL pool, unsigned char *psd_file, const char *filename, int *width_return, int *height_return,
	int *number_of_channels_return);

RGB_COLOUR psd_palette[256];
PSD_LAYER_INFO psd_layers[MAX_PSD_LAYERS];
int number_of_psd_layers;

// FUNCTION: 0x41bd90
void clear_psd_layers(void)
{
	int current_layer;

	for (current_layer = 0; current_layer < MAX_PSD_LAYERS; current_layer++)
		psd_layers[current_layer].data = NULL;
}

// FUNCTION: 0x41bdb0
unsigned char *load_psd_file(MEMORY_POOL pool, const char *filename, int *width_return, int *height_return, int *number_of_channels_return)
{
	unsigned char *psd_file = load_file_to_memory(pool, filename, NULL, 0, 0);
	unsigned char *data = load_psd_file_from_memory(pool, psd_file, filename, width_return, height_return, number_of_channels_return);

	free_file_memory(pool, psd_file);
	return data;
}

// FUNCTION: 0x41be00
unsigned char *load_psd_file_from_memory(MEMORY_POOL pool, unsigned char *current_ptr, const char *filename, int *width_return, int *height_return,
	int *number_of_channels_return)
{
	char id_buffer[256];
	unsigned char *psd_file = current_ptr;
	unsigned char *data;
	int count;
	unsigned char *image_data;
	unsigned char *ptr;
	int current_channel;
	int width;
	int length;
	int height;
	int number_of_channels;
	int bits_per_channel;
	int image_mode;
	int compression;
	int version;
	int current_layer;

	for (current_layer = 0; current_layer < MAX_PSD_LAYERS; current_layer++)
	{
		if (psd_layers[current_layer].data)
		{
			safe_free(psd_layers[current_layer].pool, psd_layers[current_layer].data);
			psd_layers[current_layer].data = NULL;
		}
	}

	number_of_psd_layers = 0;
	id_buffer[4] = 0;
	memcpy(id_buffer, current_ptr, 4);
	current_ptr += 4;
	if (strcmp(id_buffer, "8BPS"))
	{
#line 118 "\modules5\graphics\pc\psdread.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("File not a photoshop psd format: %s", filename);
	}
	version = read_memory_big_endian_short(&current_ptr);
	if (version != 1)
	{
#line 129 "\modules5\graphics\pc\psdread.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("File not correct photoshop version: %s", filename);
	}
	current_ptr += 6;
	number_of_channels = read_memory_big_endian_short(&current_ptr);
	height = read_memory_big_endian_int(&current_ptr);
	width = read_memory_big_endian_int(&current_ptr);
	bits_per_channel = read_memory_big_endian_short(&current_ptr);
	image_mode = read_memory_big_endian_short(&current_ptr);
	if (bits_per_channel != 8)
	{
#line 154 "\modules5\graphics\pc\psdread.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unsupported number of bits per channel: %s", filename);
	}
	switch (image_mode)
	{
		case IMAGE_MODE_GREYSCALE:
		case IMAGE_MODE_INDEXED:
		case IMAGE_MODE_RGB:
			break;
		default:
#line 168 "\modules5\graphics\pc\psdread.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unsupported image mode: (%d) %s", image_mode, filename);
	}

	length = read_memory_big_endian_int(&current_ptr);
	if (image_mode == IMAGE_MODE_INDEXED)
	{
		memset(psd_palette, 0, sizeof(psd_palette));

		for (count = 0; count < 256; count++)
			psd_palette[count].r = *current_ptr++;

		for (count = 0; count < 256; count++)
			psd_palette[count].g = *current_ptr++;

		for (count = 0; count < 256; count++)
			psd_palette[count].b = *current_ptr++;
	}
	else
		current_ptr += length;
	length = read_memory_big_endian_int(&current_ptr);
	current_ptr += length;
	length = read_memory_big_endian_int(&current_ptr);
	if (length)
	{
		length = read_memory_big_endian_int(&current_ptr);
		if (length)
		{
			number_of_psd_layers = read_memory_big_endian_short(&current_ptr);
			if (number_of_psd_layers < 0)
				number_of_psd_layers = -number_of_psd_layers;

			for (current_layer = 0; current_layer < number_of_psd_layers; current_layer++)
			{
				int extra_data_length;
				int name_length;

				psd_layers[current_layer].pool = pool;
				psd_layers[current_layer].top = read_memory_big_endian_int(&current_ptr);
				psd_layers[current_layer].left = read_memory_big_endian_int(&current_ptr);
				psd_layers[current_layer].bottom = read_memory_big_endian_int(&current_ptr);
				psd_layers[current_layer].right = read_memory_big_endian_int(&current_ptr);
				psd_layers[current_layer].number_of_saved_channels = read_memory_big_endian_short(&current_ptr);

				for (current_channel = 0; current_channel < psd_layers[current_layer].number_of_saved_channels; current_channel++)
				{
					psd_layers[current_layer].channel_info[current_channel].id = read_memory_big_endian_short(&current_ptr);
					psd_layers[current_layer].channel_info[current_channel].length = read_memory_big_endian_int(&current_ptr);
				}

				memcpy(id_buffer, current_ptr, 4);
				current_ptr += 4;
				if (strcmp(id_buffer, "8BIM"))
				{
#line 274 "\modules5\graphics\pc\psdread.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("File not a photoshop multi-layered psd format: %s", filename);
				}
				memcpy(id_buffer, current_ptr, 4);
				current_ptr += 4;
				current_ptr += 4;
				extra_data_length = read_memory_big_endian_int(&current_ptr);
				length = read_memory_big_endian_int(&current_ptr);
				current_ptr += length;
				extra_data_length -= length + 4;
				length = read_memory_big_endian_int(&current_ptr);
				current_ptr += length;
				extra_data_length -= length + 4;
				length = *current_ptr++;
				if ((length + 1) % 4)
					name_length = length + (4 - (length + 1) % 4);
				else
					name_length = length;
				memcpy(psd_layers[current_layer].name, current_ptr, name_length);
				current_ptr += name_length;
				psd_layers[current_layer].name[name_length] = 0;
				extra_data_length -= name_length + 1;
				if (extra_data_length)
					current_ptr += extra_data_length;
			}

			for (current_layer = 0; current_layer < number_of_psd_layers; current_layer++)
			{
				int layer_channel;
				int number_of_real_channels = 0;
				int channel;

				for (channel = 0; channel < psd_layers[current_layer].number_of_saved_channels; channel++)
				{
					if (psd_layers[current_layer].channel_info[channel].id >= 0)
						number_of_real_channels++;
				}

				psd_layers[current_layer].number_of_channels = number_of_real_channels;
				data = safe_malloc_aligned_memory(pool, height * width * psd_layers[current_layer].number_of_channels, 0);

				for (layer_channel = 0; layer_channel < psd_layers[current_layer].number_of_saved_channels; layer_channel++)
				{
					int x;
					int y;
					int current_channel_id;
					int current_channel_data_length;

					compression = read_memory_big_endian_short(&current_ptr);
					if (compression)
					{
						current_channel_data_length = 0;

						for (y = 0; y < height; y++)
							current_channel_data_length += read_memory_big_endian_short(&current_ptr);
					}
					current_channel_id = psd_layers[current_layer].channel_info[layer_channel].id;
					if (current_channel_id < 0)
					{
						if (compression)
							current_ptr += current_channel_data_length;
						else
							current_ptr += width * height;
					}
					else
					{
						for (y = 0; y < height; y++)
						{
							ptr = &data[width * psd_layers[current_layer].number_of_channels * y + current_channel_id];
							if (compression)
							{
								int number_of_pixels_left = width;

								while (number_of_pixels_left > 0)
								{
									signed char run = *current_ptr++;
									int number_of_pixels_in_run = run;

									if (number_of_pixels_in_run >= 0)
									{
										for (count = 0; count <= number_of_pixels_in_run; count++)
										{
											unsigned char pixel_data = *current_ptr++;

											*ptr = pixel_data;
											ptr += psd_layers[current_layer].number_of_channels;
										}

										number_of_pixels_left -= number_of_pixels_in_run + 1;
									}
									else if (number_of_pixels_in_run != -128)
									{
										unsigned char pixel_data;

										number_of_pixels_in_run = -number_of_pixels_in_run;
										pixel_data = *current_ptr++;

										for (count = 0; count <= number_of_pixels_in_run; count++)
										{
											*ptr = pixel_data;
											ptr += psd_layers[current_layer].number_of_channels;
										}

										number_of_pixels_left -= number_of_pixels_in_run + 1;
									}
								}
							}
							else
							{
								for (x = 0; x < width; x++)
								{
									unsigned char pixel_data = *current_ptr++;

									*ptr = pixel_data;
									ptr += psd_layers[current_layer].number_of_channels;
								}
							}
						}
					}
				}

				psd_layers[current_layer].data = data;
			}
		}
		if ((current_ptr - psd_file) & 1)
			current_ptr++;
		length = read_memory_big_endian_int(&current_ptr);
		current_ptr += length;
	}
	compression = read_memory_big_endian_short(&current_ptr);
	image_data = safe_malloc_aligned_memory(pool, width * height * number_of_channels, 0);
	if (compression)
		current_ptr += height * 2 * number_of_channels;

	for (current_channel = 0; current_channel < number_of_channels; current_channel++)
	{
		int x;
		int y;

		for (y = 0; y < height; y++)
		{
			ptr = &image_data[width * number_of_channels * y + current_channel];
			if (compression)
			{
				int number_of_pixels_left = width;

				while (number_of_pixels_left > 0)
				{
					signed char run = *current_ptr++;
					int number_of_pixels_in_run = run;

					if (number_of_pixels_in_run >= 0)
					{
						for (count = 0; count <= number_of_pixels_in_run; count++)
						{
							unsigned char pixel_data = *current_ptr++;

							*ptr = pixel_data;
							ptr += number_of_channels;
						}

						number_of_pixels_left -= number_of_pixels_in_run + 1;
					}
					else if (number_of_pixels_in_run != -128)
					{
						unsigned char pixel_data;

						number_of_pixels_in_run = -number_of_pixels_in_run;
						pixel_data = *current_ptr++;

						for (count = 0; count <= number_of_pixels_in_run; count++)
						{
							*ptr = pixel_data;
							ptr += number_of_channels;
						}

						number_of_pixels_left -= number_of_pixels_in_run + 1;
					}
				}
			}
			else
			{
				for (x = 0; x < width; x++)
				{
					unsigned char pixel_data = *current_ptr++;

					*ptr = pixel_data;
					ptr += number_of_channels;
				}
			}
		}
	}

	*width_return = width;
	*height_return = height;
	*number_of_channels_return = number_of_channels;
	return image_data;
}
