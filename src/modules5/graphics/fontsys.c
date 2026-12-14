/* \modules5\graphics\fontsys.c - the font system: font table, current font and colours, character and kerning
   lookup, string measuring and word wrapping, and the draw_text family (virtual variants take 0..1 screen
   coordinates). Names and types from FR2's fontsys.c (same 28 functions, in another order); the memory pool,
   get_screen_width/height, scale_x_to_screen and get_font_height are ours. Original range 0x40de90-0x40e8f6. */

#include <string.h>
#include <wchar.h>
#include "../system/memalloc.h"
#include "../system/pc/safemem.h"
#include <debug.h>

typedef wchar_t wchar;

typedef struct
{
	unsigned int b : 8;
	unsigned int g : 8;
	unsigned int r : 8;
	unsigned int a : 8;
} rgb_colour;

extern rgb_colour current_font_colour;
extern rgb_colour current_font_shadow_colour;

typedef struct
{
	wchar first;
	wchar second;
	int offset;
} KERNING_PAIR;

typedef struct FONT_CHARACTER
{
	int unicode_value;
	unsigned char width;
	unsigned char height;
	unsigned char screen_index;
	unsigned char valid;
	int abcA;
	int abcB;
	int abcC;
	float u1;
	float v1;
	float u2;
	float v2;
	KERNING_PAIR *kerning_pairs;
	struct FONT_CHARACTER *succ;
} font_character;

typedef struct
{
	int loaded;
	int number_of_screens;
	void *screens;
	char *typename;
	int font_style;
	int font_height;
	int font_width;
	int font_baseline;
	int font_source_height;
	int font_source_width;
	int font_italics;
	float font_source_weight;
	int number_of_kerning_pairs;
	font_character *character_hash_table[32];
	KERNING_PAIR *kerning_pairs;
} font_type;

extern int get_screen_width(int screen);
extern int get_screen_height(int screen);
extern int main_screen;
extern rgb_colour default_font_colour;
extern rgb_colour default_font_shadow_colour;
extern void initialise_font_system_platform(void);
extern float scale_x_to_screen(float x);
extern float get_font_height(void);
extern float draw_text_function(wchar *text, float x, float y, int render_mode, int rotate, float rotation_origin_x,
	float rotation_origin_y, float angle, int scale, float scale_origin_x, float scale_origin_y, float scale_value);

int get_font_system_initialised(void);
int get_number_of_font_types(void);
void set_font_type(int font);
void set_font_colour(rgb_colour colour);
void set_font_shadow_colour(rgb_colour colour);
font_type *get_current_font(void);
font_character *get_font_character(int unicode_value);
int get_kerning_offset(wchar *ptr);
int get_text_width_limited_sub_string(wchar *sub_string, wchar *string, float max_width, wchar **next_ptr);
float get_font_sub_string_from_max_width(wchar *string, float max_width, wchar **next_string, int *valid_count);
float get_font_string_length(wchar *string);

static MEMORY_POOL font_memory_pool = NO_MEMORY_POOL;
static int number_of_font_types = 0;
static int font_system_initialised = 0;
static font_type *current_font = 0;
static int store_font_type = 0;
static int current_font_type = 0;

static font_type *fonts;
rgb_colour current_font_colour;
rgb_colour current_font_shadow_colour;
static rgb_colour store_font_colour;
static rgb_colour store_font_shadow_colour;

// FUNCTION: 0x40de90
void initialise_font_system(int font_count)
{
	font_memory_pool = create_memory_pool("Font System");
	number_of_font_types = font_count;
	fonts = safe_malloc_aligned_memory(font_memory_pool, number_of_font_types * sizeof(font_type), 0);
	memset(fonts, 0, number_of_font_types * sizeof(font_type));
	current_font = 0;
	current_font_type = 0;
	set_font_colour(default_font_colour);
	set_font_shadow_colour(default_font_shadow_colour);
	initialise_font_system_platform();
	font_system_initialised = 1;
}

// FUNCTION: 0x40df30
int get_font_system_initialised(void)
{
	return font_system_initialised;
}

// FUNCTION: 0x40df40
int get_number_of_font_types(void)
{
	return number_of_font_types;
}

// FUNCTION: 0x40df50
void set_font_type(int font)
{
	if (!get_font_system_initialised())
	{
#line 101 "\modules5\graphics\fontsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Font System Not Initialised");
	}
	if (font < 0 || font >= get_number_of_font_types())
	{
#line 106
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Font out of range: %d", font);
	}
	if (!fonts[font].loaded)
	{
#line 111
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Font Index %d Not Loaded", font);
	}
	current_font = &fonts[font];
	current_font_type = font;
}

// FUNCTION: 0x40e010
void set_font_colour(rgb_colour colour)
{
	current_font_colour = colour;
}

// FUNCTION: 0x40e020
void set_font_shadow_colour(rgb_colour colour)
{
	current_font_shadow_colour = colour;
}

// FUNCTION: 0x40e030
int get_font_type(void)
{
	return current_font_type;
}

// FUNCTION: 0x40e040
font_type *get_current_font(void)
{
	return current_font;
}

// FUNCTION: 0x40e050
font_type *get_font_header_data(int font)
{
	return &fonts[font];
}

// FUNCTION: 0x40e070
int get_font_type_loaded(int font)
{
	if (!get_font_system_initialised())
		return 0;
	return fonts[font].loaded;
}

// FUNCTION: 0x40e0a0
void save_current_font(void)
{
	store_font_type = current_font_type;
	store_font_colour = current_font_colour;
	store_font_shadow_colour = current_font_shadow_colour;
}

// FUNCTION: 0x40e0c0
void restore_current_font(void)
{
	set_font_type(store_font_type);
	set_font_colour(store_font_colour);
	set_font_shadow_colour(store_font_shadow_colour);
}

// FUNCTION: 0x40e0e0
font_character *get_font_character(int unicode_value)
{
	int hash_value;
	font_character *ptr;
	font_type *current_font = get_current_font();

	if (unicode_value == '~' || unicode_value == '|')
		unicode_value = ' ';
	hash_value = unicode_value & 31;
	ptr = current_font->character_hash_table[hash_value];
	while (ptr)
	{
		if (ptr->unicode_value == unicode_value)
			return ptr;
		ptr = ptr->succ;
	}
	if (ptr)
		return ptr;
	return get_font_character(0x25a1);
}

// FUNCTION: 0x40e130
int get_kerning_offset(wchar *ptr)
{
	font_character *character;
	int i;

	character = get_font_character(ptr[0]);
	if (!character || !character->kerning_pairs)
		return 0;
	for (i = 0; character->kerning_pairs[i].first == ptr[0]; i++)
	{
		if (character->kerning_pairs[i].second == ptr[1])
			return character->kerning_pairs[i].offset;
	}
	return 0;
}

// FUNCTION: 0x40e180
float draw_word_wrapped_text(wchar *string, float x1, float y1, float x2, float y2, int render_mode, int centre)
{
	static wchar sub_string[1024];
	int line_count;
	int ok;
	wchar *next_string;
	float x;
	float y;
	float length;
	float height;
	float centre_x;

	if (wcslen(string))
	{
		ok = get_text_width_limited_sub_string(sub_string, string, x2 - x1, &next_string);
		line_count = 0;
		while (ok)
		{
			line_count++;
			ok = get_text_width_limited_sub_string(sub_string, next_string, x2 - x1, &next_string);
		}
		if (line_count)
		{
			height = get_font_height();
			y = y1;
			ok = get_text_width_limited_sub_string(sub_string, string, x2 - x1, &next_string);
			while (ok)
			{
				centre_x = x1 + (x2 - x1) * 0.5f;
				length = get_font_string_length(sub_string);
				if (centre)
					x = centre_x - length * 0.5f;
				else
					x = x1;
				draw_text_function(sub_string, x, y, render_mode, 0, 0, 0, 0, 0, 0, 0, 0);
				y += height;
				ok = get_text_width_limited_sub_string(sub_string, next_string, x2 - x1, &next_string);
			}
			return y;
		}
	}
	return y1;
}

// FUNCTION: 0x40e2c0
int get_text_width_limited_sub_string(wchar *sub_string, wchar *string, float max_width, wchar **next_ptr)
{
	int valid_count;
	float width;

	if (!string || !*string)
		return 0;
	width = get_font_sub_string_from_max_width(string, max_width, next_ptr, &valid_count);
	if (valid_count > 0)
		wcsncpy(sub_string, string, valid_count);
	sub_string[valid_count] = 0;
	return 1;
}

// FUNCTION: 0x40e320
int get_text_tab_limited_sub_string(wchar *sub_string, wchar *string, wchar **next_ptr)
{
	wchar *s;
	wchar *d;

	if (!string || !*string)
		return 0;
	s = string;
	d = sub_string;
	*next_ptr = 0;
	while (*s != '\t')
	{
		if (!*s)
			goto done;
		*d++ = *s++;
	}
	*next_ptr = s + 1;
	*d = 0;
done:
	return 1;
}

// FUNCTION: 0x40e380
float get_font_sub_string_from_max_width(wchar *string, float max_width, wchar **next_string, int *valid_count)
{
	float length;
	wchar *current_char;
	font_character *character;
	int count;

	if (!string)
		return 0;
	*next_string = string;
	length = 0;
	count = 0;
	current_char = string;
	*valid_count = 0;
	while (*current_char)
	{
		if (*current_char == '\t' || *current_char == '\n' || *current_char == '|')
		{
			current_char++;
			*next_string = current_char;
			*valid_count = count;
			return length;
		}
		if (*current_char == ' ')
		{
			*next_string = current_char + 1;
			*valid_count = count;
			character = get_font_character(*current_char);
		}
		else
			character = get_font_character(*current_char);
		if (!character || !character->valid)
		{
			current_char++;
			*next_string = current_char;
			*valid_count = count;
			break;
		}
		length += scale_x_to_screen(character->abcA + character->abcB + character->abcC +
			get_kerning_offset(current_char));
		count++;
		if (length > max_width && string != *next_string)
			return length;
		current_char++;
	}
	*next_string = 0;
	*valid_count = count;
	return length;
}
// FUNCTION: 0x40e470
float get_font_string_length(wchar *string)
{
	float length;
	wchar current_char;
	int index;
	int last_valid;
	font_character *character;

	if (!string)
		return 0;
	length = 0;
	last_valid = -1;
	index = 0;
	current_char = string[0];
	while (current_char)
	{
		if (current_char == '\n' || current_char == '\t')
			break;
		character = get_font_character(current_char);
		if (character)
		{
			if (!character->valid)
				break;
			last_valid = index;
			length += scale_x_to_screen(character->abcA + character->abcB + character->abcC +
				get_kerning_offset(&current_char));
		}
		index++;
		current_char = string[index];
	}
	if (last_valid != -1)
	{
		current_char = string[last_valid];
		character = get_font_character(current_char);
		length += scale_x_to_screen((float)character->width - character->abcB);
	}
	return length;
}

// FUNCTION: 0x40e550
float get_font_string_length_virtual(wchar *string)
{
	return get_font_string_length(string) / (float)get_screen_width(main_screen);
}

// FUNCTION: 0x40e580
float draw_text(wchar *text, float x, float y, int render_mode)
{
	return draw_text_function(text, x, y, render_mode, 0, 0, 0, 0, 0, 0, 0, 0);
}

// FUNCTION: 0x40e5b0
float draw_text_virtual(wchar *text, float x, float y, int render_mode)
{
	float length;

	x *= get_screen_width(main_screen);
	y *= get_screen_height(main_screen);
	length = draw_text_function(text, x, y, render_mode, 0, 0, 0, 0, 0, 0, 0, 0);
	length /= get_screen_width(main_screen);
	return length;
}

// FUNCTION: 0x40e630
float draw_rotated_text(wchar *text, float x, float y, int render_mode, float rotation_origin_x,
	float rotation_origin_y, float angle)
{
	return draw_text_function(text, x, y, render_mode, 1, rotation_origin_x, rotation_origin_y, angle, 0, 0, 0, 0);
}

// FUNCTION: 0x40e660
float draw_rotated_text_virtual(wchar *text, float x, float y, int render_mode, float rotation_origin_x,
	float rotation_origin_y, float angle)
{
	float length;

	x *= get_screen_width(main_screen);
	y *= get_screen_height(main_screen);
	rotation_origin_x *= get_screen_width(main_screen);
	rotation_origin_y *= get_screen_height(main_screen);
	length = draw_text_function(text, x, y, render_mode, 1, rotation_origin_x, rotation_origin_y, angle, 0, 0, 0, 0);
	length /= get_screen_width(main_screen);
	return length;
}

// FUNCTION: 0x40e710
float draw_scaled_text(wchar *text, float x, float y, int render_mode, float scale_origin_x, float scale_origin_y,
	float scale_value)
{
	return draw_text_function(text, x, y, render_mode, 0, 0, 0, 0, 1, scale_origin_x, scale_origin_y, scale_value);
}

// FUNCTION: 0x40e740
float draw_scaled_text_virtual(wchar *text, float x, float y, int render_mode, float scale_origin_x,
	float scale_origin_y, float scale_value)
{
	float length;

	x *= get_screen_width(main_screen);
	y *= get_screen_height(main_screen);
	scale_origin_x *= get_screen_width(main_screen);
	scale_origin_y *= get_screen_height(main_screen);
	length = draw_text_function(text, x, y, render_mode, 0, 0, 0, 0, 1, scale_origin_x, scale_origin_y, scale_value);
	length /= get_screen_width(main_screen);
	return length;
}

// FUNCTION: 0x40e7f0
float draw_rotated_scaled_text(wchar *text, float x, float y, int render_mode, float rotation_origin_x,
	float rotation_origin_y, float angle, float scale_origin_x, float scale_origin_y, float scale_value)
{
	return draw_text_function(text, x, y, render_mode, 1, rotation_origin_x, rotation_origin_y, angle, 1,
		scale_origin_x, scale_origin_y, scale_value);
}

// FUNCTION: 0x40e820
float draw_rotated_scaled_text_virtual(wchar *text, float x, float y, int render_mode, float rotation_origin_x,
	float rotation_origin_y, float angle, float scale_origin_x, float scale_origin_y, float scale_value)
{
	float length;

	x *= get_screen_width(main_screen);
	y *= get_screen_height(main_screen);
	scale_origin_x *= get_screen_width(main_screen);
	scale_origin_y *= get_screen_height(main_screen);
	rotation_origin_x *= get_screen_width(main_screen);
	rotation_origin_y *= get_screen_height(main_screen);
	length = draw_text_function(text, x, y, render_mode, 1, rotation_origin_x, rotation_origin_y, angle, 1,
		scale_origin_x, scale_origin_y, scale_value);
	length /= get_screen_width(main_screen);
	return length;
}
