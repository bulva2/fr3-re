/* \modules5\graphics\pc\texgraph.c: pictures of any size cut into textures. Header name is ours. */
#ifndef _TEXGRAPH_H
#define _TEXGRAPH_H

#include <memalloc.h>
#include <rgb.h>
#include <texture.h>

typedef enum
{
	TEXTURE_GRAPHIC_LOAD_INVALID,
	TEXTURE_GRAPHIC_LOAD_SYNCHRONOUS,
	TEXTURE_GRAPHIC_LOAD_ASYNCHRONOUS,
	TEXTURE_GRAPHIC_LOAD_COLLECTION		/* ours: FR2 has no collections */
} TEXTURE_GRAPHIC_LOAD_TYPE;

typedef enum
{
	TEXTURE_GRAPHIC_LOAD_STATUS_INVALID,
	TEXTURE_GRAPHIC_LOAD_STATUS_UNLOADED,
	TEXTURE_GRAPHIC_LOAD_STATUS_WAITING_TO_LOAD,
	TEXTURE_GRAPHIC_LOAD_STATUS_LOADING,
	TEXTURE_GRAPHIC_LOAD_STATUS_LOADED
} TEXTURE_GRAPHIC_LOAD_STATUS_TYPES;

typedef struct
{
	int offset;
	char name[8];
	int size;
} TEXTURE_GRAPHIC_COLLECTION_ENTRY;

/* the start of a .pcg file */
typedef struct
{
	int number_of_graphics;
	int year;
	unsigned char month;
	unsigned char day;
	unsigned char hour;
	unsigned char minute;
	int unread_c;
} TEXTURE_GRAPHIC_COLLECTION_HEADER;

typedef struct TEXTURE_GRAPHIC_COLLECTION
{
	char *filename;
	int number_of_graphics;
	TEXTURE_GRAPHIC_LOAD_TYPE load_type;
	TEXTURE_GRAPHIC_LOAD_STATUS_TYPES load_status;
	unsigned int usage_flags;
	MEMORY_POOL pool;
	void *preconstructed_memory;
	void *asynchronous_data;
	TEXTURE_GRAPHIC_COLLECTION_HEADER *data;
	TEXTURE_GRAPHIC_COLLECTION_ENTRY *entries;
	unsigned char *graphics_data;
	struct TEXTURE_GRAPHIC_COLLECTION *succ;
	struct TEXTURE_GRAPHIC_COLLECTION *pred;
} TEXTURE_GRAPHIC_COLLECTION;

typedef struct
{
	float umax;
	float vmax;
	SCREEN *texture;
} TEXTURE_GRAPHIC_TEXTURE;

typedef struct TEXTURE_GRAPHIC
{
	MEMORY_POOL pool;
	int number_of_textures;
	int number_of_textures_wide;
	int number_of_textures_high;
	int texture_width;
	int texture_height;
	int graphic_width;
	int graphic_height;
	int transparent;
	int preconstructed;
	int paletted;
	float umax;
	float vmax;
	char *filename;
	unsigned int usage_flags;
	TEXTURE_GRAPHIC_LOAD_TYPE load_type;
	TEXTURE_GRAPHIC_LOAD_STATUS_TYPES load_status;
	int compressed_file;
	int compressed_textures;
	void *preconstructed_memory;
	void *asynchronous_data;
	TEXTURE_GRAPHIC_COLLECTION *collection;
	struct TEXTURE_GRAPHIC *pred;
	struct TEXTURE_GRAPHIC *succ;
	void *palette;
	TEXTURE_GRAPHIC_TEXTURE *textures;
} TEXTURE_GRAPHIC;

extern void set_texture_graphic_time_function(void (*function)(float time));
extern void set_texture_graphic_update_function(void (*function)(void));
extern void draw_texture_graphic_virtual(float x1, float y1, float x2, float y2, TEXTURE_GRAPHIC *graphic, RGB_COLOUR colour);
extern void draw_texture_graphic_alpha_test_virtual(float x1, float y1, float x2, float y2, int alpha_test_function, int alpha_test_value,
	TEXTURE_GRAPHIC *graphic, RGB_COLOUR colour);
extern void draw_texture_graphic_rotated(float x1, float y1, float x2, float y2, float rot_pos_x, float rot_pos_y, float angle,
	float aspect_ratio, TEXTURE_GRAPHIC *graphic, RGB_COLOUR colour);
extern void set_texture_graphic_load_enabled(int load_enabled);
extern void set_texture_graphic_current_usage(unsigned int usage_flags);
extern void get_texture_graphic_source_virtual_dimensions(TEXTURE_GRAPHIC *graphic, float *width, float *height, int source_resolution);
extern void update_asynchronous_texture_graphic_system(void);

#endif
