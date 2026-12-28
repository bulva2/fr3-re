/* \modules5\3d\pc\3dobjtex.c: the textures of the 3d object databases, and the textures that the game draws into (environment maps,
   mirrors and shadows). Names are ours. Original range 0x441f80-0x443549. */

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <windows.h>
#include <memalloc.h>
#include <safemem.h>
#include <safestr.h>
#include <debug.h>
#include <rgb.h>
#include <undxtc.h>
#include <d3dinfo.h>
#include <textuser.h>
#include <math.h>

typedef int object_3d_id_number;

#define OBJECT_3D_ID_VALID(id) (((id) & 0xff) != 0xff && ((id) & 0xf00) != 0xf00 && ((id) & 0xf000) != 0xf000 && \
	((id) & 0xffff0000) != 0xffff0000)

#define MAXIMUM_3D_OBJECT_DATABASES 16
#define TEXTURE_HASH_SIZE 256
#define NUMBER_OF_ENVIRONMENT_TEXTURES 2
#define NUMBER_OF_MIRROR_TEXTURES 2
#define NUMBER_OF_SHADOW_TEXTURES 6

/* how the textures in a file are stored */
#define TEXTURE_DATA_24_BIT 1
#define TEXTURE_DATA_COMPRESSED 2

#define READ_INT(p) ((p) += 4, *(int *)((p) - 4))

/* known members only */
typedef struct
{
	int format;
	unsigned short width;
	unsigned short height;
	short unknown_8;
	unsigned short locked : 1;
	unsigned short unknown_a_1 : 8;
	unsigned short unknown_a_9 : 1;
	unsigned short unknown_a_10 : 1;
	unsigned short unknown_a_11 : 1;
	unsigned short unknown_a_12 : 1;
	unsigned short unknown_a_13 : 1;
	unsigned short mipmapped : 1;
	unsigned short unknown_a_15 : 1;
	char unknown_c[0x28];
	int unknown_34;
	int pitch;
	unsigned char *pixels;

} TEXTURE;

typedef struct
{
	unsigned short missing : 1;
	unsigned short unknown_0_1 : 3;
	unsigned short alpha : 1;
	unsigned short unknown_0_5 : 1;
	unsigned short unknown_0_6 : 1;
	unsigned short unknown_0_7 : 1;
	unsigned short reducible : 1;
	unsigned short unknown_0_9 : 1;
	unsigned short unknown_0_10 : 1;
	unsigned short bits_per_pixel_8 : 1;
	unsigned short unknown_0_12 : 2;
	unsigned short bits_per_pixel_4 : 1;
	unsigned short bits_per_pixel_16 : 1;
	unsigned short unknown_2;

} TEXTURE_FLAGS;

typedef struct
{
	TEXTURE_FLAGS flags;
	int small_palette;
	TEXTURE *texture;

} TEXTURE_INFORMATION;

typedef struct TEXTURE_NAME_HASH
{
	int hash;
	int index;
	struct TEXTURE_NAME_HASH *next;

} TEXTURE_NAME_HASH;

/* known members only */
typedef struct
{
	char unknown_0[0x48];
	void *indices;
	void *vertices;
	char unknown_50[8];

} OBJECT_3D_BUFFER;

typedef struct
{
	int loaded;
	char unknown_4[0x1c];
	OBJECT_3D_BUFFER *buffers;
	char unknown_24[0x54];
	int number_of_buffers;
	char unknown_7c[0x70];
	int number_of_palettes;
	int number_of_textures;
	int unknown_f4;
	TEXTURE **textures;
	int unknown_fc;
	TEXTURE_INFORMATION *texture_information;
	RGB_COLOUR **palettes;
	char **texture_names;
	TEXTURE_NAME_HASH *texture_name_hashes;
	TEXTURE_NAME_HASH **texture_hash_table;
	int unknown_114;

} OBJECT_3D_DATABASE;

typedef struct
{
	int number_of_textures;
	TEXTURE **textures;

} OBJECT_TEXTURES;

/* known members only */
typedef struct
{
	char unknown_0[0x7c];
	OBJECT_TEXTURES *textures;
	OBJECT_TEXTURES *more_textures;

} INSTANCE_3D;

/* known members only */
typedef struct
{
	int unknown_0;
	int number_of_textures;
	char unknown_8[0xc];
	TEXTURE **textures;

} TEXTURE_LIST;

int current_object_3d_envmap_width;
int current_object_3d_envmap_height;

extern int d3d_minimum_texture_width;
extern int d3d_maximum_texture_height;
extern int d3d_maximum_texture_width;
extern int d3d_minimum_texture_height;
extern OBJECT_3D_DATABASE object_3d_databases_array[MAXIMUM_3D_OBJECT_DATABASES];

extern void debug_printf(const char *format, ...);
extern int compute_texture_page_size(int bpp, int width, int height);
extern void add_device_functions(void (*release)(void), void (*restore)(void));
extern unsigned int get_renderer_type(void);
extern TEXTURE *create_render_target_screen(int width, int height, int format);
extern void destroy_screen(TEXTURE *texture);
extern int lock_screen(TEXTURE *texture, int level);
extern void unlock_screen(TEXTURE *texture, int level);
extern unsigned char *get_screen_data(TEXTURE *texture);
extern void clear_render_target(RGB_COLOUR colour);
extern void set_render_target(TEXTURE *texture);
extern TEXTURE *get_render_target(void);
extern void preload_d3d_texture(TEXTURE *texture);
extern void preload_d3d_vertex_buffer(void *vertices);
extern void preload_d3d_index_buffer(void *indices);
extern void install_rgb_image(unsigned char *image, int width, int height, TEXTURE *texture);
extern void install_rgbx_image(unsigned char *image, int width, int height, TEXTURE *texture);
extern void install_one_bit_alpha_image(unsigned char *image, int width, int height, TEXTURE *texture);
extern void install_alpha_image(unsigned char *image, int width, int height, TEXTURE *texture);
extern TEXTURE *create_texture_map(int width, int height, int format, int levels, int unused, RGB_COLOUR *palette);
extern TEXTURE *create_dxt_texture_map(int width, int height, int format, int levels);
extern OBJECT_3D_DATABASE *get_object_3d_database(object_3d_id_number id);
extern char *get_object_3d_texture_name_from_texture_ptr(TEXTURE *texture);
extern object_3d_id_number get_object_3d_texture_id_from_texture_ptr(TEXTURE *texture);
extern void initialise_3d_shadows(void);
extern void deinitialise_3d_shadows(void);

void clear_3d_shadow_textures(void);

FILE *texture_usage_file = NULL;
int texture_usage_verbose = 1;
TEXTURE *current_object_3d_specular_texture = NULL;
TEXTURE *envmap_texture[NUMBER_OF_ENVIRONMENT_TEXTURES];
TEXTURE *mirror_texture[NUMBER_OF_MIRROR_TEXTURES];
TEXTURE *shadow_texture[NUMBER_OF_SHADOW_TEXTURES];
TEXTURE *shadow_render_texture;
int current_object_3d_shadow_height;
int current_object_3d_mirror_width;
int shadows_allowed;
int current_object_3d_mirror_height;
int environment_maps_allowed;
int current_object_3d_shadow_width;

// FUNCTION: 0x441f80
void load_object_3d_textures(MEMORY_POOL pool, OBJECT_3D_DATABASE *database, void *void_data, unsigned int storage)
{
	unsigned char *data = void_data;
	int texture_names_size;
	int current_texture;
	int number_of_small_palettes;
	int count;
	int current_palette;
	char *texture_names;
	int number_of_large_palettes;
	int number_of_other_palettes;
	int bits_per_pixel;
	int index;
	int loop;

	database->unknown_f4 = 0;
	number_of_large_palettes = READ_INT(data);
	number_of_small_palettes = READ_INT(data);
	number_of_other_palettes = READ_INT(data);
	database->number_of_palettes = number_of_large_palettes + number_of_small_palettes;
	database->palettes = safe_malloc_aligned_memory(pool, database->number_of_palettes * sizeof(RGB_COLOUR *), 0);
	memset(database->palettes, 0, database->number_of_palettes * sizeof(RGB_COLOUR *));
	current_palette = 0;
	for (count = 0; count < number_of_large_palettes; count++)
	{
		database->palettes[current_palette] = safe_malloc_aligned_memory(pool, 256 * sizeof(RGB_COLOUR), 0);
		memcpy(database->palettes[current_palette], data, 256 * sizeof(RGB_COLOUR));
		data += 256 * sizeof(RGB_COLOUR);
		for (loop = 0; loop < 256; loop++)
			database->palettes[current_palette][loop].a = 4;
		current_palette++;
	}
	for (count = 0; count < number_of_small_palettes; count++)
	{
		database->palettes[current_palette] = safe_malloc_aligned_memory(pool, 16 * sizeof(RGB_COLOUR), 0);
		memcpy(database->palettes[current_palette], data, 16 * sizeof(RGB_COLOUR));
		data += 16 * sizeof(RGB_COLOUR);
		for (loop = 0; loop < 16; loop++)
			database->palettes[current_palette][loop].a = 4;
		current_palette++;
	}
	for (count = 0; count < number_of_other_palettes; count++)
		data += 256 * sizeof(RGB_COLOUR);
	database->number_of_textures = READ_INT(data);
	texture_names_size = READ_INT(data);
	database->textures = NULL;
	database->texture_information = NULL;
	database->texture_names = NULL;
	database->texture_name_hashes = NULL;
	database->texture_hash_table = NULL;
	if (!database->number_of_textures)
		return;
	texture_names = safe_malloc_aligned_memory(pool, texture_names_size, 0);
	database->textures = safe_malloc_aligned_memory(pool, database->number_of_textures * sizeof(TEXTURE *), 0);
	database->texture_information = safe_malloc_aligned_memory(pool, database->number_of_textures * sizeof(TEXTURE_INFORMATION), 0);
	database->texture_names = safe_malloc_aligned_memory(pool, database->number_of_textures * sizeof(char *), 0);
	database->texture_name_hashes = safe_malloc_aligned_memory(pool, database->number_of_textures * sizeof(TEXTURE_NAME_HASH), 0);
	database->texture_hash_table = safe_malloc_aligned_memory(pool, TEXTURE_HASH_SIZE * sizeof(TEXTURE_NAME_HASH *), 0);
	memset(database->texture_hash_table, 0, TEXTURE_HASH_SIZE * sizeof(TEXTURE_NAME_HASH *));
	for (current_texture = 0; current_texture < database->number_of_textures; current_texture++)
	{
		int f;
		TEXTURE_FLAGS flags;
		int length;
		int hash;

		f = READ_INT(data);
		*(int *)&flags = f;
		*(int *)&database->texture_information[current_texture].flags = f;
		database->texture_information[current_texture].small_palette = 0;
		database->texture_information[current_texture].texture = NULL;
		database->texture_names[current_texture] = texture_names;
		length = READ_INT(data);
		memcpy(database->texture_names[current_texture], data, length);
		data += length;
		texture_names += length;
		for (count = 0; count < length; count++)
			database->texture_names[current_texture][count] = toupper(database->texture_names[current_texture][count]);
		hash = strlen(database->texture_names[current_texture]);
		for (count = 0; count < (int)strlen(database->texture_names[current_texture]); count++)
		{
			hash += database->texture_names[current_texture][count];
			hash *= 2;
		}
		index = hash & 0xff;
		database->texture_name_hashes[current_texture].hash = hash;
		database->texture_name_hashes[current_texture].index = current_texture;
		database->texture_name_hashes[current_texture].next = database->texture_hash_table[index];
		database->texture_hash_table[index] = &database->texture_name_hashes[current_texture];
		if (flags.missing)
			database->textures[current_texture] = NULL;
		else
		{
			int texture_height;
			int height;
			int texture_format;
			int width;
			int levels;
			TEXTURE *texture;
			int texture_width;
			int level;
			int format;
			int palette;

			format = READ_INT(data);
			levels = READ_INT(data);
			{
				int unused = READ_INT(data);
			}
			width = READ_INT(data);
			height = READ_INT(data);
			palette = READ_INT(data);
			count = READ_INT(data);
			if (palette >= number_of_large_palettes && palette < number_of_large_palettes + number_of_small_palettes)
				database->texture_information[current_texture].small_palette = 1;
			if (format == 1)
				format = 5;
			texture_format = format;
			switch (storage)
			{
				case TEXTURE_DATA_24_BIT:
				{
					switch (format)
					{
						case 1:
						case 5:
							bits_per_pixel = 6;
							break;
						case 2:
						case 3:
							bits_per_pixel = 8;
							break;
						case 4:
							break;
					}
					break;
				}
				case TEXTURE_DATA_COMPRESSED:
				{
					if (flags.alpha)
					{
						switch (format)
						{
							case 1:
							case 5:
								bits_per_pixel = 6;
								break;
							case 2:
							case 3:
								bits_per_pixel = 8;
								break;
							case 4:
								break;
						}
					}
					else
					{
						switch (format)
						{
							case 1:
							case 2:
							case 5:
								bits_per_pixel = 1;
								break;
							case 3:
								bits_per_pixel = 2;
								break;
							case 4:
								break;
						}
					}
					break;
				}
			}
			if (halve_reducible_textures && flags.reducible && width > d3d_minimum_texture_width && height > d3d_minimum_texture_height)
			{
				data += width * height * bits_per_pixel / 2;
				width >>= 1;
				height >>= 1;
				levels--;
			}
			if (flags.reducible && (width > d3d_maximum_texture_width || height > d3d_maximum_texture_height))
			{
				while (width > d3d_maximum_texture_width || height > d3d_maximum_texture_height)
				{
					data += width * height * bits_per_pixel / 2;
					levels--;
					width >>= 1;
					height >>= 1;
				}
				texture_width = width;
				texture_height = height;
			}
			else
			{
				texture_width = width;
				texture_height = height;
				while (texture_width > d3d_maximum_texture_width || texture_height > d3d_maximum_texture_height)
				{
					texture_width >>= 1;
					texture_height >>= 1;
				}
			}
			if (storage == TEXTURE_DATA_COMPRESSED)
			{
				if (flags.alpha)
					texture = create_texture_map(texture_width, texture_height, texture_format, levels + 1, 0, database->palettes[0]);
				else if (d3d.compressed_textures)
					texture = create_dxt_texture_map(texture_width, texture_height, texture_format, levels + 1);
				else if (width != height && !d3d.non_square_textures)
					texture = create_texture_map(texture_width, texture_width, texture_format, levels + 1, 0, database->palettes[0]);
				else
					texture = create_texture_map(texture_width, texture_height, texture_format, levels + 1, 0, database->palettes[0]);
			}
			else
			{
				if (width != height && !d3d.non_square_textures)
					texture = create_texture_map(texture_width, texture_width, texture_format, levels + 1, 0, database->palettes[0]);
				else
					texture = create_texture_map(texture_width, texture_height, texture_format, levels + 1, 0, database->palettes[0]);
			}
			database->textures[current_texture] = texture;
			database->texture_information[current_texture].texture = texture;
			texture->unknown_a_9 = flags.unknown_0_10;
			texture->unknown_a_11 = flags.unknown_0_5;
			texture->unknown_a_12 = flags.unknown_0_6;
			texture->unknown_a_13 = flags.unknown_0_7;
			texture->mipmapped = flags.reducible;
			texture->unknown_34 = count;
			for (level = 0; level <= levels; level++)
			{
				if (level == 0 || d3d.mip_filter)
				{
					while (!lock_screen(texture, level))
						Sleep(100);
					switch (storage)
					{
						int size;

						case TEXTURE_DATA_24_BIT:
						{
							size = width * height * bits_per_pixel / 2;
							memcpy(texture_buffer, data, size);
							data += size;
							switch (format)
							{
								case 1:
								case 5:
									install_rgb_image(texture_buffer, width, height, texture);
									break;
								case 2:
									install_one_bit_alpha_image(texture_buffer, width, height, texture);
									break;
								case 3:
									install_alpha_image(texture_buffer, width, height, texture);
									break;
								case 4:
									break;
							}
							break;
						}
						case TEXTURE_DATA_COMPRESSED:
						{
							size = width * height * bits_per_pixel / 2;
							if (flags.alpha)
							{
								memcpy(texture_buffer, data, size);
								data += size;
								switch (format)
								{
									case 1:
									case 5:
										install_rgb_image(texture_buffer, width, height, texture);
										break;
									case 2:
										install_one_bit_alpha_image(texture_buffer, width, height, texture);
										break;
									case 3:
										install_alpha_image(texture_buffer, width, height, texture);
										break;
									case 4:
										break;
								}
							}
							else if (d3d.compressed_textures)
							{
								memcpy(get_screen_data(texture), data, size);
								data += size;
							}
							else
							{
								void *pixels;

								memcpy(texture_buffer, data, size);
								data += size;
								pixels = safe_malloc_aligned_memory(pool, width * height * sizeof(RGB_COLOUR), 0);
								switch (format)
								{
									case 1:
									case 5:
										decompress_dxt1_texture(width, height, texture_buffer, pixels);
										install_rgbx_image(pixels, width, height, texture);
										break;
									case 2:
										decompress_dxt1_texture(width, height, texture_buffer, pixels);
										install_one_bit_alpha_image(pixels, width, height, texture);
										break;
									case 3:
										decompress_dxt3_texture(width, height, texture_buffer, pixels);
										install_alpha_image(pixels, width, height, texture);
										break;
									case 4:
										break;
								}
								safe_free(pool, pixels);
							}
							break;
						}
					}
					unlock_screen(texture, level);
				}
				else
					data += width * height * bits_per_pixel / 2;
				width >>= 1;
				height >>= 1;
				texture_width >>= 1;
				texture_height >>= 1;
			}
		}
	}
}

// FUNCTION: 0x442ac0
void unload_object_3d_textures(MEMORY_POOL pool, OBJECT_3D_DATABASE *database)
{
	int count;

	for (count = 0; count < database->number_of_textures; count++)
	{
		if (database->texture_information[count].texture)
		{
			destroy_screen(database->texture_information[count].texture);
			database->texture_information[count].texture = NULL;
		}
		database->textures[count] = NULL;
		if (count == 0 && database->texture_names[count])
			safe_free(pool, database->texture_names[count]);
		database->texture_names[count] = NULL;
	}
	if (database->texture_hash_table)
	{
		safe_free(pool, database->texture_hash_table);
		database->texture_hash_table = NULL;
	}
	if (database->texture_name_hashes)
	{
		safe_free(pool, database->texture_name_hashes);
		database->texture_name_hashes = NULL;
	}
	if (database->texture_names)
	{
		safe_free(pool, database->texture_names);
		database->texture_names = NULL;
	}
	if (database->texture_information)
	{
		safe_free(pool, database->texture_information);
		database->texture_information = NULL;
	}
	if (database->textures)
	{
		safe_free(pool, database->textures);
		database->textures = NULL;
	}
	if (database->palettes)
	{
		for (count = 0; count < database->number_of_palettes; count++)
		{
			if (database->palettes[count])
			{
				safe_free(pool, database->palettes[count]);
				database->palettes[count] = NULL;
			}
		}
		safe_free(pool, database->palettes);
		database->palettes = NULL;
		database->number_of_palettes = 0;
	}
}

// FUNCTION: 0x442c60
int get_object_3d_texture_has_small_palette(object_3d_id_number database_id, TEXTURE *texture)
{
	int loop;

	for (loop = 0; loop < MAXIMUM_3D_OBJECT_DATABASES; loop++)
	{
		if (object_3d_databases_array[loop].loaded)
		{
			int count;
			OBJECT_3D_DATABASE *database = &object_3d_databases_array[loop];

			for (count = 0; count < database->number_of_textures; count++)
			{
				if (database->textures[count] == texture)
					return database->texture_information[count].small_palette;
			}
		}
	}
#line 747 "\modules5\3d\pc\3dobjtex.c"
	set_error_location(__FILE__, __LINE__, 0);
	error_printf("Unable to find texture in 3d database");
	return 0;
}

// FUNCTION: 0x442ce0
void set_rendered_textures_allowed(int environment_maps, int shadows)
{
	environment_maps_allowed = environment_maps;
	shadows_allowed = shadows;
	d3d.rendered_textures = 0;
	if (environment_maps || shadows)
		d3d.rendered_textures = 1;
	if (!d3d.large_textures)
	{
		environment_maps_allowed = 0;
		shadows_allowed = 0;
	}
}

// FUNCTION: 0x442d30
void set_3d_current_specular_texture(TEXTURE *texture)
{
	current_object_3d_specular_texture = texture;
}

// FUNCTION: 0x442d40
TEXTURE *get_3d_current_specular_texture(void)
{
	return current_object_3d_specular_texture;
}

// FUNCTION: 0x442d50
void initialise_3d_environment_map_textures(int number_of_textures, int width, int height)
{
	int count;

	for (count = 0; count < number_of_textures; count++)
		envmap_texture[count] = NULL;
	if (d3d.rendered_textures && environment_maps_allowed && d3d.large_textures)
	{
		for (count = 0; count < number_of_textures; count++)
		{
			envmap_texture[count] = create_render_target_screen(width, height, 7);
			envmap_texture[count]->unknown_a_11 = 1;
			envmap_texture[count]->unknown_a_12 = 1;
			envmap_texture[count]->unknown_a_13 = 1;
			envmap_texture[count]->mipmapped = 0;
			envmap_texture[count]->unknown_a_9 = 1;
		}
	}
	current_object_3d_envmap_width = width;
	current_object_3d_envmap_height = height;
}

// FUNCTION: 0x442e10
void initialise_3d_mirror_textures(int number_of_textures, int width, int height)
{
	int count;

	for (count = 0; count < NUMBER_OF_MIRROR_TEXTURES; count++)
		mirror_texture[count] = NULL;
	if (d3d.large_textures)
	{
		for (count = 0; count < NUMBER_OF_MIRROR_TEXTURES; count++)
			mirror_texture[count] = create_render_target_screen(width, height, 4);
	}
	current_object_3d_mirror_width = width;
	current_object_3d_mirror_height = height;
}

// FUNCTION: 0x442e60
void initialise_3d_shadow_textures(int number_of_textures, int width, int height)
{
	int count;

	for (count = 0; count < number_of_textures; count++)
		shadow_texture[count] = NULL;
	if (shadows_allowed && d3d.large_textures)
	{
		current_object_3d_shadow_width = width;
		current_object_3d_shadow_height = height;
		switch (get_renderer_type())
		{
			case 3:
			case 4:
			{
				shadow_render_texture = create_render_target_screen(width * 2, height * 2, 9);
				shadow_render_texture->unknown_a_11 = 1;
				shadow_render_texture->unknown_a_12 = 1;
				shadow_render_texture->unknown_a_13 = 1;
				shadow_render_texture->mipmapped = 0;
				shadow_render_texture->unknown_a_9 = 0;
				break;
			}
		}
		for (count = 0; count < number_of_textures; count++)
		{
			shadow_texture[count] = create_render_target_screen(width, height, 9);
			shadow_texture[count]->unknown_a_11 = 1;
			shadow_texture[count]->unknown_a_12 = 1;
			shadow_texture[count]->unknown_a_13 = 1;
			shadow_texture[count]->mipmapped = 0;
			shadow_texture[count]->unknown_a_9 = 0;
		}
		clear_3d_shadow_textures();
		add_device_functions(NULL, clear_3d_shadow_textures);
		initialise_3d_shadows();
	}
}

// FUNCTION: 0x442f80
void deinitialise_3d_shadow_textures(void)
{
	int count;

	for (count = 0; count < NUMBER_OF_SHADOW_TEXTURES; count++)
	{
		if (shadow_texture[count])
		{
			destroy_screen(shadow_texture[count]);
			shadow_texture[count] = NULL;
		}
	}
	if (shadow_render_texture)
	{
		destroy_screen(shadow_render_texture);
		shadow_render_texture = NULL;
	}
	deinitialise_3d_shadows();
}

// FUNCTION: 0x442fe0
void clear_3d_shadow_textures(void)
{
	RGB_COLOUR colour;
	TEXTURE *render_target;
	int count;

	colour.r = 0;
	colour.g = 0;
	colour.b = 0;
	colour.a = 0;
	render_target = get_render_target();
	if (shadow_render_texture)
	{
		set_render_target(shadow_render_texture);
		clear_render_target(colour);
	}
	for (count = 0; count < NUMBER_OF_SHADOW_TEXTURES; count++)
	{
		if (shadow_texture[count])
		{
			set_render_target(shadow_texture[count]);
			clear_render_target(colour);
		}
	}
	set_render_target(render_target);
}

// FUNCTION: 0x443050
void begin_3d_render_textures_stub(void)
{
}

// FUNCTION: 0x443060
void end_3d_render_textures_stub(void)
{
}

// FUNCTION: 0x443070
TEXTURE *get_3d_environment_map_texture(int player_index)
{
	return envmap_texture[player_index];
}

// FUNCTION: 0x443080
TEXTURE *get_3d_mirror_texture(int player_index)
{
	return mirror_texture[player_index];
}

// FUNCTION: 0x443090
TEXTURE *get_3d_shadow_texture(int shadow_index)
{
	return shadow_texture[shadow_index];
}

// FUNCTION: 0x4430a0
TEXTURE *get_3d_shadow_render_texture(void)
{
	return shadow_render_texture;
}

// FUNCTION: 0x4430b0
void preload_instance_3d_textures(INSTANCE_3D *instance)
{
	int count;

	if (instance->textures)
	{
		for (count = 0; count < instance->textures->number_of_textures; count++)
			preload_d3d_texture(instance->textures->textures[count]);
	}
	if (instance->more_textures)
	{
		for (count = 0; count < instance->more_textures->number_of_textures; count++)
			preload_d3d_texture(instance->more_textures->textures[count]);
	}
}

// FUNCTION: 0x443120
void preload_object_3d_database_buffers(void)
{
	int loop;

	for (loop = 0; loop < MAXIMUM_3D_OBJECT_DATABASES; loop++)
	{
		OBJECT_3D_DATABASE *database = &object_3d_databases_array[loop];

		if (database->loaded)
		{
			int count;

			for (count = database->number_of_buffers - 1; count >= 0; count--)
			{
				OBJECT_3D_BUFFER *buffer = &database->buffers[count];

				if (buffer->vertices)
					preload_d3d_vertex_buffer(buffer->vertices);
				if (buffer->indices)
					preload_d3d_index_buffer(buffer->indices);
			}
		}
	}
}

// FUNCTION: 0x443190
void set_texture_usage_file(FILE *file, int verbose)
{
	texture_usage_file = file;
	texture_usage_verbose = verbose;
}

// FUNCTION: 0x4431c0
void report_texture_list_usage(TEXTURE_LIST *list, char *name, int offset)
{
	int usage = 0x2dc0;
	char line[2048];
	int limit;
	int pass;
	int total;
	int kilobytes;

	total = 0x4000 - (usage + offset);
	total *= 256;
	limit = total / 1024;
	for (pass = 0; pass < 2; pass++)
	{
		int count;

		for (count = list->number_of_textures - 1; count >= 0; count--)
		{
			TEXTURE *texture;
			int bits_per_pixel;
			object_3d_id_number id;
			unsigned int index;
			OBJECT_3D_DATABASE *database;
			int width;
			char *texture_name;
			int height;
			int mipmaps;
			int size;

			texture = list->textures[count];
			bits_per_pixel = 32;
			id = get_object_3d_texture_id_from_texture_ptr(texture);
			if (OBJECT_3D_ID_VALID(id))
			{
				database = get_object_3d_database(id);
				index = (unsigned int)id >> 16;
			}
			texture_name = get_object_3d_texture_name_from_texture_ptr(texture);
			switch (texture->format)
			{
				case 1:
				case 2:
				case 5:
				{
					bits_per_pixel = 8;
					if (database)
					{
						if (database->texture_information[index].small_palette)
							bits_per_pixel = 4;
						else if (database->texture_information[index].flags.bits_per_pixel_16)
							bits_per_pixel = 16;
						else if (database->texture_information[index].flags.bits_per_pixel_4)
							bits_per_pixel = 4;
						else if (database->texture_information[index].flags.bits_per_pixel_8)
							bits_per_pixel = 8;
					}
					if (bits_per_pixel == 4)
						usage++;
					else
						usage += 4;
					break;
				}
				case 3:
				case 4:
				case 6:
				{
					bits_per_pixel = 32;
					if (texture->format == 6)
						bits_per_pixel = 16;
					if (database)
					{
						if (database->texture_information[index].flags.bits_per_pixel_4)
							bits_per_pixel = 4;
						else if (database->texture_information[index].flags.bits_per_pixel_8)
							bits_per_pixel = 8;
					}
					if (bits_per_pixel == 4)
						usage++;
					else if (bits_per_pixel == 8)
						usage += 4;
					break;
				}
			}
			width = texture->width;
			height = texture->height;
			size = compute_texture_page_size(bits_per_pixel, width, height);
			if (texture->mipmapped)
			{
				int mipmap_height = height;
				int mipmap_width = width;

				mipmaps = 0;
				while (mipmap_width > 8 && mipmaps < 2)
				{
					mipmap_height >>= 1;
					mipmap_width >>= 1;
					size += compute_texture_page_size(bits_per_pixel, mipmap_width, mipmap_height);
					mipmaps++;
				}
			}
			usage += size;
			if (texture_usage_verbose)
				safe_sprintf(line, sizeof(line), "%.1fk -> %s - %dx%d BPP = %d Mipmaps = %d (PAGE SIZE: %d)", size * 256.0f / 1024.0f,
			texture_name, width, height, bits_per_pixel, mipmaps, size);
			else
				safe_sprintf(line, sizeof(line), "\t[%.1fk] %s", size * 256.0f / 1024.0f, texture_name);
			if (pass == 1 && texture_usage_file)
				fprintf(texture_usage_file, "%s\n", line);
		}
		if (pass == 0)
		{
			int total = usage - 0x2dc0;

			total *= 256;
			if (total)
			{
				int kilobytes = total / 1024;

				if (texture_usage_file)
					fprintf(texture_usage_file, "%s: Texture Usage %dKB (Limit %dKB)\n", name, kilobytes, limit);
				else
				{
#line 1417 "\modules5\3d\pc\3dobjtex.c"
					set_error_location(__FILE__, __LINE__, 0);
					debug_printf("%s: Texture Usage %dKB (Limit %dKB)", name, kilobytes, limit);
				}
			}
		}
		else if (texture_usage_file)
			fprintf(texture_usage_file, "\n");
	}
}
