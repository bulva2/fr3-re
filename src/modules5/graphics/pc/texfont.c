/* \modules5\graphics\pc\texfont.c: fonts drawn from textures. The characters of every font are in two files, one with a header for each font
   and one with kerning pairs and pictures; the tool function that writes them with GDI's fonts is still here. Function names are FR2's and
   TIR's, those of the image functions of the tool part are ours. */

#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <memalloc.h>
#include <safemem.h>
#include <safestr.h>
#include <files.h>
#include <filemem.h>
#include <debug.h>
#include <fpu.h>
#include <rgb.h>
#include <matrix.h>
#include <vertex.h>
#include <clip.h>
#include <winsize.h>
#include <winmain.h>
#include <gdi.h>
#include <texfont.h>

#define D3DRS_ALPHATESTENABLE 0xf
#define D3DRS_SRCBLEND 0x13
#define D3DRS_DESTBLEND 0x14
#define D3DRS_ZFUNC 0x17
#define D3DRS_ALPHAREF 0x18
#define D3DRS_ALPHAFUNC 0x19
#define D3DBLEND_SRCALPHA 5
#define D3DBLEND_INVSRCALPHA 6
#define D3DCMP_GREATEREQUAL 7
#define D3DCMP_ALWAYS 8
#define D3DSAMP_ADDRESSU 1
#define D3DSAMP_ADDRESSV 2
#define D3DSAMP_MAGFILTER 5
#define D3DSAMP_MINFILTER 6
#define D3DSAMP_MIPFILTER 7
#define D3DTADDRESS_WRAP 1
#define D3DTEXF_NONE 0
#define D3DTEXF_POINT 1
#define D3DTEXF_LINEAR 2

#define TEXTURE_FORMAT_RGBA 3

/* the size of a character's picture while a font is made */
#define FONT_IMAGE_SIZE 128

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

#define SET_VECTOR(v, a, b, c, d) ((v).x = (a), (v).y = (b), (v).z = (c), (v).w = (d))

/* render_mode of the text functions; names are ours */
#define TEXT_RENDER_DROP_SHADOW 1
#define TEXT_RENDER_BEVEL 2

typedef struct
{
	float weights[9];
	float divisor;
} IMAGE_FILTER;

extern int main_screen;
extern SCREEN *active_screen;						/* the current screen */
extern int d3d_scene_begun;							/* text is drawn at all (FR2: global_draw_text_flag) */
extern int d3d_texture_coordinates_exact;							/* set: a character's u2 has no extra pixel (d3d.c) */
extern int d3d_maximum_texture_height;							/* the largest texture */
extern int d3d_maximum_texture_width;
extern RGB_COLOUR current_font_colour;

extern int get_font_system_initialised(void);
extern FONT_TYPE *get_current_font(void);
extern FONT_TYPE *get_font_header_data(int font);
extern FONT_CHARACTER *get_font_character(int unicode_value);
extern int get_kerning_offset(wchar_t *ptr);
extern int get_screen_height(int screen);
extern float scale_x_to_screen(float x);
extern float scale_y_to_screen(float y);
extern SCREEN *create_texture_screen(int width, int height, int format_index, int levels);
extern int lock_screen(SCREEN *screen, int level);
extern int unlock_screen(SCREEN *screen, int level);
extern int set_active_screen(SCREEN *screen);
extern SCREEN *get_active_screen(void);
extern void fill_rectangle(int x1, int y1, int x2, int y2, RGB_COLOUR colour);
extern void put_pixel_colour(int x, int y, RGB_COLOUR colour);
extern SCREEN *textscrn_stub_4244c0(SCREEN *screen);
extern int generate_2d_outcode(float i, float j);
extern void set_d3d_gouraud_texture_shading(SCREEN *texture);
extern void set_d3d_alpha_fog_zbuffer(int alpha, int fog, int zbuffer, int zbuffer_write);
extern void set_d3d_render_state(int state, unsigned long value);
extern void set_d3d_sampler_state(int stage, int state, unsigned long value);
extern void draw_textured_flat_polygon(VERTEX *polygon, unsigned long colour, unsigned long specular);

void draw_character(VERTEX *quad, float dx, float dy, RGB_COLOUR colour, RGB_COLOUR specular);
void filter_image(unsigned char *dst, unsigned char *src, int width, int height, IMAGE_FILTER *filter);
void threshold_image(unsigned char *dst, unsigned char *src, int width, int height, unsigned char threshold);
void copy_image(unsigned char *dst, unsigned char *src, int width, int height);
void move_image(unsigned char *dst, unsigned char *src, int width, int height, int x_offset, int y_offset);
void overlay_image(unsigned char *dst, unsigned char *src, int width, int height);
void thicken_image(unsigned char *dst, unsigned char *src, int width, int height, int radius, unsigned char value);

static MEMORY_POOL font_system_memory_pool = NO_MEMORY_POOL;
static int font_loading_system_started = 0;

static char font_data_filename[256];
static char font_header_filename[256];
static wchar_t *font_character_set;
static int font_character_set_size;

// FUNCTION: 0x41e5a0
void initialise_font_system_platform(void)
{
	font_character_set_size = 0;
	font_character_set = NULL;
	font_system_memory_pool = create_memory_pool("Font System (PC)");
}

// FUNCTION: 0x41e5c0
void set_font_character_set(int size, wchar_t *characters)
{
	if (font_character_set_size || font_character_set)
	{
		font_character_set_size = 0;
		safe_free(font_system_memory_pool, font_character_set);
		font_character_set = NULL;
	}
	font_character_set_size = size;
	font_character_set = safe_malloc_aligned_memory(font_system_memory_pool, size * sizeof(wchar_t), 0);
	memcpy(font_character_set, characters, size * sizeof(wchar_t));
}

// FUNCTION: 0x41e630
void begin_font_loading_system(char *header_filename, char *data_filename)
{
	safe_strcpy(font_header_filename, sizeof(font_header_filename), header_filename);
	safe_strcpy(font_data_filename, sizeof(font_data_filename), data_filename);
	font_loading_system_started = 1;
}

// FUNCTION: 0x41e670
void end_font_loading_system(void)
{
	font_loading_system_started = 0;
}

// FUNCTION: 0x41e680
void load_font(MEMORY_POOL pool, int font, char *typename, int font_style, int width, int height, float weight, int italics)
{
	int screen_index;
	int number_of_characters;
	int character_count;
	int font_offset;
	int x;
	int y;
	int count;
	int texture_width;
	int number_of_screens;
	int texture_height;
	int character_y;
	int character_x;
	int found;
	int kerning_count;
	int hash_value;
	SCREEN *screen;
	FONT_TYPE *new_font;
	RGB_COLOUR colour;
	int unicode_value;
	int character_width;
	int kerning_found;
	int character_height;
	FONT_CHARACTER *new_char;
	FONT_DATABASE_HEADER *header;
	FONT_DATABASE_HEADER *headers;
	FILE *data_file;
	SCREEN *previous_screen;
	unsigned char pixel;
	int finished;

	number_of_characters = 0;
	if (!get_font_system_initialised())
	{
#line 186 "\modules5\graphics\pc\texfont.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Font System Not Initialised");
	}
	new_font = get_font_header_data(font);
	memset(new_font, 0, sizeof(FONT_TYPE));
	new_font->loaded = 1;
	new_font->typename = safe_malloc_aligned_memory(font_system_memory_pool, strlen(typename) + 1, 0);
	safe_strcpy(new_font->typename, strlen(typename) + 1, typename);
	new_font->font_source_height = height;
	new_font->font_source_width = width;
	new_font->font_source_weight = weight;
	new_font->font_italics = italics;
	new_font->font_style = font_style;
	for (character_count = 0; character_count < FONT_CHARACTER_HASH_TABLE_SIZE; character_count++)
		new_font->character_hash_table[character_count] = NULL;

	found = 0;
	font_offset = -1;
	if (file_exists(font_header_filename))
	{
		int number_of_fonts;

		number_of_fonts = file_size(font_header_filename) / sizeof(FONT_DATABASE_HEADER);
		headers = load_file_to_memory(font_system_memory_pool, font_header_filename, NULL, 0, 0);
		for (count = 0; count < number_of_fonts; count++)
		{
			if (!stricmp(headers[count].typename, typename) && headers[count].font_source_height == height &&
				headers[count].font_source_width == width && (float)fabs(headers[count].font_source_weight - weight) < 0.001 &&
				headers[count].font_style == font_style && headers[count].font_italics == italics)
			{
				found = 1;
				font_offset = count;
				number_of_characters = headers[count].number_of_characters;
				break;
			}
		}
		free_file_memory(font_system_memory_pool, headers);
	}
	if (!found)
	{
#line 260 "\modules5\graphics\pc\texfont.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Font %s not found (Width %d, Height %d, Weight %f, Italics %d", typename, width, height, weight, italics);
	}

	headers = load_file_to_memory(font_system_memory_pool, font_header_filename, NULL, 0, 0);
	data_file = safe_fopen(font_data_filename, "rb");
	previous_screen = get_active_screen();
	header = &headers[font_offset];
	new_font->font_width = header->font_character_maximum_width;
	new_font->font_height = header->font_character_maximum_height;
	new_font->number_of_kerning_pairs = header->number_of_kerning_pairs;
	new_font->kerning_pairs = NULL;
	if (new_font->number_of_kerning_pairs)
	{
		new_font->kerning_pairs = safe_malloc_aligned_memory(font_system_memory_pool,
			new_font->number_of_kerning_pairs * sizeof(FONT_KERNING_PAIR), 0);
		safe_fseek(data_file, header->kerning_data_offset, SEEK_SET);
		safe_fread(new_font->kerning_pairs, sizeof(FONT_KERNING_PAIR), new_font->number_of_kerning_pairs, data_file);
	}

	texture_width = 16;
	texture_height = 16;
	finished = 0;
	while (!finished)
	{
		if ((texture_width / new_font->font_width) * (texture_height / new_font->font_height) >= number_of_characters)
			finished = 1;
		else if (texture_width > texture_height)
			texture_height *= 2;
		else
			texture_width += texture_width;
	}
	number_of_screens = 1;
	if (texture_width > d3d_maximum_texture_width || texture_height > d3d_maximum_texture_height)
	{
		texture_width = CLAMP(texture_width, 0, d3d_maximum_texture_width);
		texture_height = CLAMP(texture_height, 0, d3d_maximum_texture_height);
		number_of_screens = number_of_characters / ((texture_width / new_font->font_width) * (texture_height / new_font->font_height)) + 1;
	}
	new_font->screens = safe_malloc_aligned_memory(font_system_memory_pool, number_of_screens * sizeof(SCREEN *), 0);
	memset(new_font->screens, 0, number_of_screens * sizeof(SCREEN *));
	colour.r = 0xff;
	colour.g = 0xff;
	colour.b = 0xff;
	colour.a = 0;
	for (count = 0; count < number_of_screens; count++)
	{
		new_font->screens[count] = create_texture_screen(texture_width, texture_height, TEXTURE_FORMAT_RGBA, 0);
		set_active_screen(new_font->screens[count]);
		fill_rectangle(0, 0, texture_width - 1, texture_height - 1, colour);
	}

	x = 0;
	y = 0;
	screen_index = 0;
	safe_fseek(data_file, headers[font_offset].graphic_data_offset, SEEK_SET);
	for (character_count = 0; character_count < number_of_characters; character_count++)
	{
		float u;
		float v;

		safe_fread(&unicode_value, sizeof(int), 1, data_file);
		safe_fread(&character_width, sizeof(int), 1, data_file);
		safe_fread(&character_height, sizeof(int), 1, data_file);
		hash_value = unicode_value & (FONT_CHARACTER_HASH_TABLE_SIZE - 1);
		new_char = safe_malloc_aligned_memory(font_system_memory_pool, sizeof(FONT_CHARACTER), 0);
		new_char->succ = new_font->character_hash_table[hash_value];
		new_font->character_hash_table[hash_value] = new_char;
		new_char->unicode_value = unicode_value;
		safe_fread(&new_char->abcA, sizeof(int), 1, data_file);
		safe_fread(&new_char->abcB, sizeof(int), 1, data_file);
		safe_fread(&new_char->abcC, sizeof(int), 1, data_file);
		new_char->kerning_pairs = NULL;
		kerning_found = 0;
		kerning_count = 0;
		while (kerning_count < new_font->number_of_kerning_pairs)
		{
			if (new_font->kerning_pairs[kerning_count].first == unicode_value)
			{
				new_char->kerning_pairs = &new_font->kerning_pairs[kerning_count];
				kerning_found = 1;
				break;
			}
			kerning_count++;
		}
		if (kerning_found)
		{
			while (kerning_count < new_font->number_of_kerning_pairs && new_font->kerning_pairs[kerning_count].first == unicode_value)
				kerning_count++;
			while (kerning_count < new_font->number_of_kerning_pairs)
				kerning_count++;
		}
		if (unicode_value != ' ')
		{
			screen = new_font->screens[screen_index];
			set_active_screen(screen);
			lock_screen(active_screen, 0);
			for (character_y = 0; character_y < character_height; character_y++)
			{
				for (character_x = 0; character_x < character_width; character_x++)
				{
					if (font_style == FONT_STYLE_OUTLINE)
					{
						safe_fread(&pixel, 1, 1, data_file);
						if (pixel >= 0x80)
						{
							colour.a = 0xff;
							colour.r = (pixel - 128.0f) / 128.0f * 255.0f;
							colour.g = (pixel - 128.0f) / 128.0f * 255.0f;
							colour.b = (pixel - 128.0f) / 128.0f * 255.0f;
						}
						else
						{
							colour.r = 0;
							colour.g = 0;
							colour.b = 0;
							colour.a = pixel * 2;
						}
					}
					else
					{
						colour.r = 0xff;
						colour.g = 0xff;
						colour.b = 0xff;
						safe_fread(&colour.a, 1, 1, data_file);
					}
					put_pixel_colour(x + character_x, y + character_y, colour);
				}
			}
			unlock_screen(active_screen, 0);
		}
		u = (float)x / (float)texture_width;
		v = (float)y / (float)texture_height;
		u -= 1.0f / (texture_width * 2);
		v -= 1.0f / (texture_width * 2);
		new_char->width = character_width;
		new_char->height = character_height;
		new_char->screen_index = screen_index;
		new_char->u1 = u;
		new_char->v1 = v;
		new_char->valid = 1;
		if (d3d_texture_coordinates_exact)
		{
			new_char->u2 = u + (float)character_width / (float)texture_width;
			new_char->v2 = v + (float)character_height / (float)texture_height;
		}
		else
		{
			new_char->u2 = u + (character_width + 1.0f) / (float)texture_width;
			new_char->v2 = v + (float)character_height / (float)texture_height;
		}
		x += new_font->font_width;
		if (x + new_font->font_width > texture_width)
		{
			x = 0;
			y += new_font->font_height;
			if (y + new_font->font_height > texture_height)
			{
				y = 0;
				screen_index++;
			}
		}
	}
	set_active_screen(previous_screen);
	free_file_memory(font_system_memory_pool, headers);
	safe_fclose(data_file);
}

// FUNCTION: 0x41efd0
float draw_text_function(wchar_t *text, float x, float y, int render_mode, int rotate_text, float rotation_origin_x, float rotation_origin_y,
	float rotation_angle, int scale_text, float scale_origin_x, float scale_origin_y, float scale_value)
{
	VIEWPOINT transform;
	float char_start_x;
	float char_start_y;
	VIEWPOINT translation1;
	FONT_CHARACTER *character;
	RGB_COLOUR dark_colour;
	float text_yaxis_x;
	float text_yaxis_y;
	wchar_t *text_ptr;
	VIEWPOINT scale_matrix;
	VIEWPOINT rotation;
	VERTEX quad[4];
	float current_text_length;
	int loop_string;
	FONT_TYPE *current_font;
	float text_xaxis_x;
	float text_xaxis_y;
	RGB_COLOUR light_colour;
	VIEWPOINT translation2;
	RGB_COLOUR shadow_colour;
	RGB_COLOUR colour;
	RGB_COLOUR specular;

	if (d3d_scene_begun)
	{
		if (!text)
			return 0;
		if (!get_font_system_initialised())
		{
#line 671 "\modules5\graphics\pc\texfont.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Font System Not Initialised");
		}
		current_font = get_current_font();
		if (!scale_text)
		{
			int start_x;
			int start_y;

			float_to_int(x, &start_x);
			float_to_int(y, &start_y);
			char_start_x = start_x;
			char_start_y = start_y;
		}
		else
		{
			char_start_x = x;
			char_start_y = y;
		}
		current_text_length = 0.0f;
		text_xaxis_x = 1.0f;
		text_xaxis_y = 0.0f;
		text_yaxis_x = 0.0f;
		text_yaxis_y = 1.0f;
		text_ptr = text;
		colour.r = current_font_colour.r;
		colour.g = current_font_colour.g;
		colour.b = current_font_colour.b;
		colour.a = current_font_colour.a;
		shadow_colour.r = 0;
		shadow_colour.g = 0;
		shadow_colour.b = 0;
		shadow_colour.a = colour.a;
		specular.r = 0;
		specular.g = 0;
		specular.b = 0;
		specular.a = 0xff;
		light_colour.r = 0xff;
		light_colour.g = 0xff;
		light_colour.b = 0xff;
		light_colour.a = colour.a * 0.4f;
		dark_colour.r = 0;
		dark_colour.g = 0;
		dark_colour.b = 0;
		dark_colour.a = colour.a * 0.4f;
		set_4d_identity_matrix(&transform);
		if (rotate_text)
		{
			float sine;
			float cosine;

			get_sin_cos_pair(rotation_angle, &sine, &cosine);
			set_4d_identity_matrix(&translation1);
			set_4d_identity_matrix(&translation2);
			set_4d_identity_matrix(&rotation);
			translation1.position.x = -rotation_origin_x;
			translation1.position.y = -rotation_origin_y;
			translation1.position.z = 0.0f;
			translation1.position.w = 1.0f;
			translation2.position.x = rotation_origin_x;
			translation2.position.y = rotation_origin_y;
			translation2.position.z = 0.0f;
			translation2.position.w = 1.0f;
			rotation.xv.x = cosine;
			rotation.xv.y = sine;
			rotation.xv.z = 0.0f;
			rotation.xv.w = 0.0f;
			rotation.yv.x = -sine;
			rotation.yv.y = cosine;
			rotation.yv.z = 0.0f;
			rotation.yv.w = 0.0f;
			multiply_4d_matrix_matrix(&transform, &transform, &translation1);
			multiply_4d_matrix_matrix(&transform, &transform, &rotation);
			multiply_4d_matrix_matrix(&transform, &transform, &translation2);
		}
		if (scale_text)
		{
			set_4d_identity_matrix(&translation1);
			set_4d_identity_matrix(&translation2);
			set_4d_identity_matrix(&scale_matrix);
			translation1.position.x = -scale_origin_x;
			translation1.position.y = -scale_origin_y;
			translation1.position.z = 0.0f;
			translation1.position.w = 1.0f;
			translation2.position.x = scale_origin_x;
			translation2.position.y = scale_origin_y;
			translation2.position.z = 0.0f;
			translation2.position.w = 1.0f;
			scale_matrix.xv.x = scale_value;
			scale_matrix.xv.y = 0.0f;
			scale_matrix.xv.z = 0.0f;
			scale_matrix.xv.w = 0.0f;
			scale_matrix.yv.x = 0.0f;
			scale_matrix.yv.y = scale_value;
			scale_matrix.yv.z = 0.0f;
			scale_matrix.yv.w = 0.0f;
			multiply_4d_matrix_matrix(&transform, &transform, &translation1);
			multiply_4d_matrix_matrix(&transform, &transform, &scale_matrix);
			multiply_4d_matrix_matrix(&transform, &transform, &translation2);
		}
		set_d3d_gouraud_texture_shading(textscrn_stub_4244c0(current_font->screens[0]));
		set_d3d_alpha_fog_zbuffer(1, 0, 0, 0);
		set_d3d_render_state(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		set_d3d_render_state(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
		set_d3d_render_state(D3DRS_ZFUNC, D3DCMP_ALWAYS);
		set_d3d_render_state(D3DRS_ALPHATESTENABLE, 0);
		set_d3d_render_state(D3DRS_ALPHAREF, 1);
		set_d3d_render_state(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL);
		set_d3d_sampler_state(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
		set_d3d_sampler_state(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
		if (scale_text || rotate_text || application_video_width != 640 || application_video_height != 480)
		{
			set_d3d_sampler_state(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
			set_d3d_sampler_state(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
		}
		else
		{
			set_d3d_sampler_state(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
			set_d3d_sampler_state(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
		}
		set_d3d_sampler_state(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
		for (loop_string = wcslen(text); loop_string > 0; loop_string--)
		{
			VECTOR position;
			float char_x;
			float char_y;
			float x_offset;
			float y_offset;
			float y_axis_x;
			float y_axis_y;
			float font_height;

			if (*text_ptr == '\n' || *text_ptr == '\t')
				break;
			character = get_font_character(*text_ptr);
			if (!character || !character->valid)
				break;
			x_offset = scale_x_to_screen(character->abcA) + current_text_length;
			char_x = char_start_x + text_xaxis_x * x_offset;
			char_y = char_start_y + text_xaxis_y * x_offset;
			x_offset = scale_x_to_screen(character->width + 1.0f);
			y_offset = scale_y_to_screen(character->height);
			font_height = scale_y_to_screen(current_font->font_source_height);
			quad[0].u = character->u1;
			quad[0].v = character->v1;
			quad[0].q = 0.1f;
			quad[0].z = 100.0f;
			quad[1].u = character->u2;
			quad[1].v = character->v1;
			quad[1].q = 0.1f;
			quad[1].z = 100.0f;
			quad[2].u = character->u2;
			quad[2].v = character->v2;
			quad[2].q = 0.1f;
			quad[2].z = 100.0f;
			quad[3].u = character->u1;
			quad[3].v = character->v2;
			quad[3].q = 0.1f;
			quad[3].z = 100.0f;
			SET_VECTOR(position, char_x, char_y, 0.0f, 1.0f);
			multiply_4d_matrix_vector(&position, &transform, &position);
			quad[0].i = position.x;
			quad[0].j = position.y;
			SET_VECTOR(position, char_x + text_xaxis_x * x_offset, char_y + text_xaxis_y * x_offset, 0.0f, 1.0f);
			multiply_4d_matrix_vector(&position, &transform, &position);
			quad[1].i = position.x;
			quad[1].j = position.y;
			y_axis_x = text_yaxis_x * y_offset;
			y_axis_y = text_yaxis_y * y_offset;
			SET_VECTOR(position, char_x + text_xaxis_x * x_offset + y_axis_x, char_y + text_xaxis_y * x_offset + y_axis_y, 0.0f, 1.0f);
			multiply_4d_matrix_vector(&position, &transform, &position);
			quad[2].i = position.x;
			quad[2].j = position.y;
			SET_VECTOR(position, char_x + y_axis_x, char_y + y_axis_y, 0.0f, 1.0f);
			multiply_4d_matrix_vector(&position, &transform, &position);
			quad[3].i = position.x;
			quad[3].j = position.y;
			set_d3d_gouraud_texture_shading(textscrn_stub_4244c0(current_font->screens[character->screen_index]));
			if (render_mode == TEXT_RENDER_DROP_SHADOW)
				draw_character(quad, font_height * 0.06f, font_height * 0.06f, shadow_colour, specular);
			if (render_mode == TEXT_RENDER_BEVEL)
			{
				draw_character(quad, y_offset * 0.04f, y_offset * 0.05f, light_colour, specular);
				draw_character(quad, -(y_offset * 0.04f), -(y_offset * 0.05f), dark_colour, specular);
			}
			draw_character(quad, 0, 0, colour, specular);
			current_text_length += scale_x_to_screen(character->abcA + character->abcB + character->abcC + get_kerning_offset(text_ptr));
			text_ptr++;
		}
		return current_text_length;
	}
	return 0;
}

// FUNCTION: 0x41f850
void draw_character(VERTEX *quad, float dx, float dy, RGB_COLOUR colour, RGB_COLOUR specular)
{
	VERTEX vertices[4];
	int or_code;
	int and_code;
	VERTEX *polygon;

	vertices[0] = quad[0];
	vertices[1] = quad[1];
	vertices[2] = quad[2];
	vertices[3] = quad[3];
	vertices[0].next_vertex = &vertices[1];
	vertices[1].next_vertex = &vertices[2];
	vertices[2].next_vertex = &vertices[3];
	vertices[3].next_vertex = NULL;
	vertices[0].i += dx;
	vertices[0].j += dy;
	vertices[1].i += dx;
	vertices[1].j += dy;
	vertices[2].i += dx;
	vertices[2].j += dy;
	vertices[3].i += dx;
	vertices[3].j += dy;
	vertices[0].outcode = generate_2d_outcode(vertices[0].i, vertices[0].j);
	vertices[1].outcode = generate_2d_outcode(vertices[1].i, vertices[1].j);
	vertices[2].outcode = generate_2d_outcode(vertices[2].i, vertices[2].j);
	vertices[3].outcode = generate_2d_outcode(vertices[3].i, vertices[3].j);
	and_code = or_code = vertices[0].outcode;
	or_code |= vertices[1].outcode;
	and_code &= vertices[1].outcode;
	or_code |= vertices[2].outcode;
	and_code &= vertices[2].outcode;
	or_code |= vertices[3].outcode;
	and_code &= vertices[3].outcode;
	if (and_code)
		return;
	clip_3d_coord = 0;
	polygon = vertices;
	if (or_code)
		polygon = clip_3d_polygon(polygon, or_code);
	if (polygon)
		draw_textured_flat_polygon(polygon, *(unsigned long *)&colour, *(unsigned long *)&specular);
}

// FUNCTION: 0x41fa10
void create_font(char *typename, int font_style, int width, int height, float weight, int italics, int border)
{
	int row;
	int loop;
	int column;
	int x;
	int y;
	int image_x;
	int image_y;
	int x_offset;
	int y_offset;
	int found;
	int font_weight;
	GLYPHMETRICS glyph_metrics;
	MAT2 matrix;
	int offset;
	int maximum_width;
	int maximum_height;
	int extra_height;
	int number_of_kerning_pairs;
	int kerning_size;
	unsigned char *image;
	unsigned char *temporary_image;
	int kerning_data_size;
	unsigned char *outline_image;
	unsigned char *image_ptr;
	unsigned char *glyph_data;
	FILE *header_file;
	unsigned char *glyph_ptr;
	FILE *data_file;
	SCREEN *previous_screen;
	HDC dc;
	HGDIOBJ font;
	FONT_DATABASE_HEADER header;
	wchar_t wide_typename[32];
	char font_name[32];
	TEXTMETRICA text_metrics;
	ABC abc;

	font_weight = weight * 1000.0f;
	for (loop = 0; loop < (int)strlen(typename); loop++)
		wide_typename[loop] = typename[loop];
	wide_typename[loop] = 0;

	safe_strcpy(header.typename, sizeof(header.typename), typename);
	header.font_source_width = width;
	header.font_source_height = height;
	header.font_source_weight = weight;
	header.font_italics = italics;
	header.font_style = font_style;
	header.number_of_characters = font_character_set_size;
	if (file_exists(font_header_filename))
	{
		int number_of_fonts = file_size(font_header_filename) / sizeof(FONT_DATABASE_HEADER);
		FONT_DATABASE_HEADER *headers = load_file_to_memory(font_system_memory_pool, font_header_filename, NULL, 0, 0);

		for (loop = 0; loop < number_of_fonts; loop++)
		{
			if (!stricmp(headers[loop].typename, typename) && headers[loop].font_source_height == height &&
				headers[loop].font_source_width == width && headers[loop].font_source_weight == weight &&
				headers[loop].font_italics == italics)
			{
				free_file_memory(font_system_memory_pool, headers);
#line 1192 "\modules5\graphics\pc\texfont.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Creating a new font, but the font is already in the .dat files:\nTypeface: %s\nWidth: %d, Height: %d, Weight: %f, Italics: %d",
					typename, width, height, weight, italics);
				return;
			}
		}
		free_file_memory(font_system_memory_pool, headers);
		file_size(font_header_filename);
		header.kerning_data_offset = file_size(font_data_filename);
		header_file = safe_fopen(font_header_filename, "ab");
		data_file = safe_fopen(font_data_filename, "ab");
	}
	else
	{
		header.kerning_data_offset = 0;
		header_file = safe_fopen(font_header_filename, "wb");
		data_file = safe_fopen(font_data_filename, "wb");
	}

	image = safe_malloc_aligned_memory(font_system_memory_pool, FONT_IMAGE_SIZE * FONT_IMAGE_SIZE, 0);
	temporary_image = safe_malloc_aligned_memory(font_system_memory_pool, FONT_IMAGE_SIZE * FONT_IMAGE_SIZE, 0);
	outline_image = safe_malloc_aligned_memory(font_system_memory_pool, FONT_IMAGE_SIZE * FONT_IMAGE_SIZE, 0);
	previous_screen = get_active_screen();
	font = CreateFontW(height, width, 0, 0, font_weight, italics, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
		DEFAULT_QUALITY, VARIABLE_PITCH | FF_SCRIPT, wide_typename);
	if (!font)
	{
#line 1251 "\modules5\graphics\pc\texfont.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Create Font returned NULL (%d)", GetLastError());
	}
	dc = GetDC(main_window);
	SelectObject(dc, font);
	GetTextFaceW(dc, 32, wide_typename);
	ReleaseDC(main_window, dc);
	safe_strcpy(font_name, sizeof(font_name), typename);
	number_of_kerning_pairs = GetKerningPairsA(dc, 0, NULL);
	header.number_of_kerning_pairs = number_of_kerning_pairs;
	if (number_of_kerning_pairs)
	{
		KERNINGPAIR *kerning_pairs;

		kerning_size = number_of_kerning_pairs * sizeof(KERNINGPAIR);
		kerning_pairs = safe_malloc_aligned_memory(font_system_memory_pool, kerning_size, 0);
		GetKerningPairsA(dc, number_of_kerning_pairs, kerning_pairs);
		safe_fwrite(kerning_pairs, sizeof(KERNINGPAIR), number_of_kerning_pairs, data_file);
		safe_free(font_system_memory_pool, kerning_pairs);
	}

	maximum_width = 0;
	maximum_height = 0;
	for (loop = 0; loop < font_character_set_size; loop++)
	{
		int character_width;
		int character_height;
		int character;
		float value;
		int pixel;

		memset(image, 0, FONT_IMAGE_SIZE * FONT_IMAGE_SIZE);
		memset(temporary_image, 0, FONT_IMAGE_SIZE * FONT_IMAGE_SIZE);
		memset(outline_image, 0, FONT_IMAGE_SIZE * FONT_IMAGE_SIZE);
		if (font_character_set[loop] != ' ')
		{
			character = font_character_set[loop];
			dc = GetDC(main_window);
			SelectObject(dc, font);
			GetTextMetricsA(dc, &text_metrics);
			GetCharABCWidthsW(dc, character, character, &abc);
			matrix.eM11.fract = 0;
			matrix.eM11.value = 1;
			matrix.eM12.fract = 0;
			matrix.eM12.value = 0;
			matrix.eM21.fract = 0;
			matrix.eM21.value = 0;
			matrix.eM22.fract = 0;
			matrix.eM22.value = 1;
			memset(&glyph_metrics, 0, sizeof(glyph_metrics));
			glyph_data = safe_malloc_aligned_memory(font_system_memory_pool, FONT_IMAGE_SIZE * FONT_IMAGE_SIZE, 0);
			GetGlyphOutlineW(dc, character, GGO_GRAY8_BITMAP, &glyph_metrics, FONT_IMAGE_SIZE * FONT_IMAGE_SIZE, glyph_data, &matrix);
			ReleaseDC(main_window, dc);
			character_width = glyph_metrics.gmBlackBoxX;
			character_height = glyph_metrics.gmBlackBoxY;
			if (glyph_metrics.gmBlackBoxX & 3)
			{
				character_width = glyph_metrics.gmBlackBoxX & ~3;
				character_width += 4;
			}
			y_offset = text_metrics.tmAscent - glyph_metrics.gmptGlyphOrigin.y;
			glyph_ptr = glyph_data;
			if (y_offset < 0)
				y_offset = 0;
			found = 0;
			x_offset = 0;
			while (!found)
			{
				for (row = 0; row < character_height; row++)
				{
					if (glyph_data[row * character_width + x_offset])
					{
						found = 1;
						break;
					}
				}
				if (x_offset >= character_width)
				{
					x_offset = 1;
					found = 1;
				}
				else
					x_offset++;
			}
			x_offset--;
			x_offset = -x_offset;
			for (row = 0; row < character_height; row++)
			{
				image_y = row + y_offset;
				if (image_y >= 0 && image_y < FONT_IMAGE_SIZE)
				{
					for (column = 0; column < character_width; column++)
					{
						image_x = column + x_offset;
						if (image_x >= 0 && image_x < FONT_IMAGE_SIZE)
						{
							value = *glyph_ptr;
							value *= 255.0 / 65.0;
							float_to_int(value, &pixel);
							offset = image_y * FONT_IMAGE_SIZE + image_x;
							image_ptr = &image[offset];
							*image_ptr = pixel;
							glyph_ptr++;
						}
					}
				}
			}
			if (font_style == FONT_STYLE_OUTLINE)
			{
				IMAGE_FILTER filter;

				memset(outline_image, 0, FONT_IMAGE_SIZE * FONT_IMAGE_SIZE);
				move_image(outline_image, image, FONT_IMAGE_SIZE, FONT_IMAGE_SIZE, border + 1, border);
				threshold_image(outline_image, outline_image, FONT_IMAGE_SIZE, FONT_IMAGE_SIZE, 0x7f);
				filter.weights[0] = -1.0f;
				filter.weights[1] = -1.0f;
				filter.weights[2] = -1.0f;
				filter.weights[3] = -1.0f;
				filter.weights[4] = 8.0f;
				filter.weights[5] = -1.0f;
				filter.weights[6] = -1.0f;
				filter.weights[7] = -1.0f;
				filter.weights[8] = -1.0f;
				filter.divisor = 1.0f;
				filter_image(temporary_image, outline_image, FONT_IMAGE_SIZE, FONT_IMAGE_SIZE, &filter);
				memset(outline_image, 0, FONT_IMAGE_SIZE * FONT_IMAGE_SIZE);
				thicken_image(outline_image, temporary_image, FONT_IMAGE_SIZE, FONT_IMAGE_SIZE, border, 0x7f);
				memset(temporary_image, 0, FONT_IMAGE_SIZE * FONT_IMAGE_SIZE);
				copy_image(temporary_image, outline_image, FONT_IMAGE_SIZE, FONT_IMAGE_SIZE);
				threshold_image(outline_image, image, FONT_IMAGE_SIZE, FONT_IMAGE_SIZE, 0x7f);
				memset(image, 0, FONT_IMAGE_SIZE * FONT_IMAGE_SIZE);
				move_image(image, outline_image, FONT_IMAGE_SIZE, FONT_IMAGE_SIZE, border + 1, border);
				overlay_image(temporary_image, image, FONT_IMAGE_SIZE, FONT_IMAGE_SIZE);
				filter.weights[0] = 0.0f;
				filter.weights[1] = 1.0f;
				filter.weights[2] = 0.0f;
				filter.weights[3] = 1.0f;
				filter.weights[4] = 2.0f;
				filter.weights[5] = 1.0f;
				filter.weights[6] = 0.0f;
				filter.weights[7] = 1.0f;
				filter.weights[8] = 0.0f;
				filter.divisor = 6.0f;
				filter_image(image, temporary_image, FONT_IMAGE_SIZE, FONT_IMAGE_SIZE, &filter);
			}
			character_width = glyph_metrics.gmBlackBoxX;
			extra_height = y_offset + 1;
			character_height += extra_height;
			if (font_style == FONT_STYLE_OUTLINE)
			{
				character_width = glyph_metrics.gmBlackBoxX + (border * 2 + 1);
				character_height += border * 2;
			}
			safe_fwrite(&character, sizeof(int), 1, data_file);
			safe_fwrite(&character_width, sizeof(int), 1, data_file);
			safe_fwrite(&character_height, sizeof(int), 1, data_file);
			{
				int abcA = abc.abcA;
				int abcB = abc.abcB;
				int abcC = abc.abcC;

				if (font_style == FONT_STYLE_OUTLINE)
					abcB += (border + 1) >> 1;
				safe_fwrite(&abcA, sizeof(int), 1, data_file);
				safe_fwrite(&abcB, sizeof(int), 1, data_file);
				safe_fwrite(&abcC, sizeof(int), 1, data_file);
			}
			maximum_width = MAX(maximum_width, character_width);
			maximum_height = MAX(maximum_height, character_height);
			for (y = 0; y < character_height; y++)
			{
				for (x = 0; x < character_width; x++)
					safe_fwrite(&image[y * FONT_IMAGE_SIZE + x], 1, 1, data_file);
			}
		}
		else
		{
			dc = GetDC(main_window);
			SelectObject(dc, font);
			GetTextMetricsA(dc, &text_metrics);
			/* source uncertain: this test (an error check compiled out?) and the unused y_offset below have no code of their own */
			if (!GetCharABCWidthsA(dc, font_character_set[loop], font_character_set[loop], &abc))
			{
			}
			matrix.eM11.fract = 0;
			matrix.eM11.value = 1;
			matrix.eM12.fract = 0;
			matrix.eM12.value = 0;
			matrix.eM21.fract = 0;
			matrix.eM21.value = 0;
			matrix.eM22.fract = 0;
			matrix.eM22.value = 1;
			memset(&glyph_metrics, 0, sizeof(glyph_metrics));
			glyph_data = safe_malloc_aligned_memory(font_system_memory_pool, FONT_IMAGE_SIZE * FONT_IMAGE_SIZE, 0);
			GetGlyphOutlineW(dc, 'o', GGO_METRICS, &glyph_metrics, FONT_IMAGE_SIZE * FONT_IMAGE_SIZE, glyph_data, &matrix);
			ReleaseDC(main_window, dc);
			character_width = glyph_metrics.gmBlackBoxX;
			character_height = glyph_metrics.gmBlackBoxY;
			y_offset = text_metrics.tmAscent - glyph_metrics.gmptGlyphOrigin.y;
			character = font_character_set[loop];
			safe_fwrite(&character, sizeof(int), 1, data_file);
			safe_fwrite(&character_width, sizeof(int), 1, data_file);
			safe_fwrite(&character_height, sizeof(int), 1, data_file);
			{
				int abcA = abc.abcA;
				int abcB = abc.abcB;
				int abcC = abc.abcC;

				safe_fwrite(&abcA, sizeof(int), 1, data_file);
				safe_fwrite(&abcB, sizeof(int), 1, data_file);
				safe_fwrite(&abcC, sizeof(int), 1, data_file);
			}
			maximum_width = MAX(maximum_width, character_width);
			maximum_height = MAX(maximum_height, character_height);
		}
		safe_free(font_system_memory_pool, glyph_data);
	}

	header.font_character_maximum_width = maximum_width + 1;
	header.font_character_maximum_height = maximum_height + 1;
	kerning_data_size = number_of_kerning_pairs * sizeof(KERNINGPAIR);
	header.graphic_data_offset = header.kerning_data_offset + kerning_data_size;
	safe_fwrite(&header, sizeof(FONT_DATABASE_HEADER), 1, header_file);
	fflush(header_file);
	fflush(data_file);
	safe_fclose(header_file);
	safe_fclose(data_file);
	safe_free(font_system_memory_pool, image);
	safe_free(font_system_memory_pool, temporary_image);
	safe_free(font_system_memory_pool, outline_image);
	set_active_screen(previous_screen);
	dc = GetDC(main_window);
	SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
	ReleaseDC(main_window, dc);
	DeleteObject(font);
}

// FUNCTION: 0x420660
void filter_image(unsigned char *dst, unsigned char *src, int width, int height, IMAGE_FILTER *filter)
{
	int x;
	int y;
	float total;

	for (y = 1; y < height - 1; y++)
	{
		for (x = 1; x < width - 1; x++)
		{
			total = 0.0f;
			total += src[(y - 1) * width + x - 1] * filter->weights[0];
			total += src[(y - 1) * width + x] * filter->weights[1];
			total += src[(y - 1) * width + x + 1] * filter->weights[2];
			total += src[y * width + x - 1] * filter->weights[3];
			total += src[y * width + x] * filter->weights[4];
			total += src[y * width + x + 1] * filter->weights[5];
			total += src[(y + 1) * width + x - 1] * filter->weights[6];
			total += src[(y + 1) * width + x] * filter->weights[7];
			total += src[(y + 1) * width + x + 1] * filter->weights[8];
			total /= filter->divisor;
			dst[y * width + x] = total;
		}
	}
}

// FUNCTION: 0x4207e0
void threshold_image(unsigned char *dst, unsigned char *src, int width, int height, unsigned char threshold)
{
	int x;
	int y;
	unsigned char pixel;

	for (y = 0; y < height; y++)
	{
		for (x = 0; x < width; x++)
		{
			pixel = src[y * width + x];
			if (pixel >= threshold)
				pixel = 0xff;
			else
				pixel = 0;
			dst[y * width + x] = pixel;
		}
	}
}

// FUNCTION: 0x420850
void copy_image(unsigned char *dst, unsigned char *src, int width, int height)
{
	memcpy(dst, src, width * height);
}

// FUNCTION: 0x420870
void move_image(unsigned char *dst, unsigned char *src, int width, int height, int x_offset, int y_offset)
{
	int x;
	int y;
	int src_x;
	int src_y;
	unsigned char pixel;

	for (y = 0; y < height; y++)
	{
		src_y = y - y_offset;
		if (src_y >= 0 && src_y < height)
		{
			for (x = 0; x < width; x++)
			{
				src_x = x - x_offset;
				if (src_x >= 0 && src_x < width)
				{
					pixel = src[src_y * width + src_x];
					dst[y * width + x] = pixel;
				}
			}
		}
	}
}

// FUNCTION: 0x420910
void overlay_image(unsigned char *dst, unsigned char *src, int width, int height)
{
	int x;
	int y;
	unsigned char pixel;

	for (y = 0; y < height; y++)
	{
		for (x = 0; x < width; x++)
		{
			pixel = src[y * width + x];
			if (pixel > 0)
				dst[y * width + x] = pixel;
		}
	}
}

// FUNCTION: 0x420980
void thicken_image(unsigned char *dst, unsigned char *src, int width, int height, int radius, unsigned char value)
{
	int x;
	int y;
	int circle_x;
	int circle_y;
	int dx;
	int dy;
	int distance;
	unsigned char pixel;

	for (y = 0; y < height; y++)
	{
		for (x = 0; x < width; x++)
		{
			pixel = src[y * width + x];
			if (pixel >= 0x7f)
			{
				for (circle_y = y - radius; circle_y <= y + radius; circle_y++)
				{
					if (circle_y >= 0 && circle_y < height)
					{
						for (circle_x = x - radius; circle_x <= x + radius; circle_x++)
						{
							if (circle_x >= 0 && circle_x < width)
							{
								dx = abs(x - circle_x);
								dy = abs(y - circle_y);
								distance = dx * dx + dy * dy;
								if (distance <= radius * radius)
									dst[circle_y * width + circle_x] = value;
							}
						}
					}
				}
			}
		}
	}
}

// FUNCTION: 0x420b30
float get_font_height(void)
{
	FONT_TYPE *current_font = get_current_font();

	if (application_video_width != 640 || application_video_height != 480)
		return current_font->font_height * (application_video_height / 480.0f);
	return current_font->font_height;

}

// FUNCTION: 0x420b90
float get_font_height_virtual(void)
{
	return get_font_height() / get_screen_height(main_screen);
}
