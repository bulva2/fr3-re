/* \modules5\graphics\pc\texfont.c: fonts drawn from textures. Header name is ours; types are FR2's, in FR3's layout. */
#ifndef TEXFONT_H
#define TEXFONT_H

#include <stddef.h>
#include <memalloc.h>

typedef struct TEXTURE_STRUCT SCREEN;

typedef struct
{
	unsigned short first;
	unsigned short second;
	int offset;
} FONT_KERNING_PAIR;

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
	FONT_KERNING_PAIR *kerning_pairs;
	struct FONT_CHARACTER *succ;
} FONT_CHARACTER;

#define FONT_CHARACTER_HASH_TABLE_SIZE 32

typedef struct
{
	int loaded;
	int number_of_screens;
	SCREEN **screens;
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
	FONT_CHARACTER *character_hash_table[FONT_CHARACTER_HASH_TABLE_SIZE];
	FONT_KERNING_PAIR *kerning_pairs;
} FONT_TYPE;

/* a font in the header file; the kerning pairs and the characters are in the data file */
typedef struct
{
	char typename[128];
	int font_style;
	int number_of_characters;
	int font_character_maximum_width;
	int font_character_maximum_height;
	int font_source_height;
	int font_source_width;
	int font_italics;
	int number_of_kerning_pairs;
	float font_source_weight;
	int kerning_data_offset;
	int graphic_data_offset;
} FONT_DATABASE_HEADER;

typedef enum
{
	FONT_STYLE_INVALID,
	FONT_STYLE_NORMAL,
	FONT_STYLE_OUTLINE
} FONT_STYLES;

extern void begin_font_loading_system(char *header_filename, char *data_filename);
extern void end_font_loading_system(void);
extern void load_font(MEMORY_POOL pool, int font, char *typename, int font_style, int width, int height, float weight, int italics);
extern float get_font_height(void);
extern float get_font_height_virtual(void);

#endif
