/* \modules5\graphics\pc\texgraph.c: texture graphics, pictures of any size cut into textures. They are read from .psd files or from files
   prepared for the card (.dxg, .pag, .utg), one by one or from a collection of many graphics in one .pcg file, at once or in the background.
   Function names are FR2's, those of the collections are ours. */

#include <stddef.h>
#include <string.h>
#include <memalloc.h>
#include <safemem.h>
#include <safestr.h>
#include <files.h>
#include <filemem.h>
#include <mfile.h>
#include <debug.h>
#include <dxerror.h>
#include <rgb.h>
#include <matrix.h>
#include <vertex.h>
#include <clip.h>
#include <undxtc.h>
#include <mpegsimp.h>
#include <line.h>

#define D3DRS_ALPHATESTENABLE 0xf
#define D3DRS_CULLMODE 0x16
#define D3DRS_ALPHAREF 0x18
#define D3DRS_ALPHAFUNC 0x19
#define D3DRS_ALPHABLENDENABLE 0x1b
#define D3DCULL_NONE 1
#define D3DCULL_CCW 3
#define D3DCMP_ALWAYS 8

/* indices of texture_formats */
#define TEXTURE_FORMAT_RGB 1
#define TEXTURE_FORMAT_RGBA 3
#define TEXTURE_FORMAT_PSD_RGB 5

#define TEXTURE_GRAPHIC_ALIGNMENT 128
#define ALIGN_POINTER(p) ((unsigned char *)(((unsigned int)(p) + (TEXTURE_GRAPHIC_ALIGNMENT - 1)) & ~(TEXTURE_GRAPHIC_ALIGNMENT - 1)))

#define READ_INT(p) ((p) += 4, *(int *)((p) - 4))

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

/* the values of get_texture_graphic_source_virtual_dimensions' source_resolution; names are ours */
typedef enum
{
	SOURCE_RESOLUTION_INVALID,
	SOURCE_RESOLUTION_640_480,
	SOURCE_RESOLUTION_640_512,
	SOURCE_RESOLUTION_640_448,
	SOURCE_RESOLUTION_SCREEN
} SOURCE_RESOLUTION;

typedef struct
{
	int format_index;
	unsigned short width;
	unsigned short height;
	unsigned short bits_per_pixel;
	unsigned short locked : 1;
	unsigned short loaded : 1;
	unsigned short flag_2 : 1;
	unsigned short flag_3 : 1;
	unsigned short flag_4 : 1;
	unsigned short render_target : 1;
	unsigned short flag_6 : 1;
	unsigned short has_alpha : 1;
	unsigned short flags_8 : 8;
} SCREEN;

typedef struct
{
	float umax;
	float vmax;
	SCREEN *texture;
} TEXTURE_GRAPHIC_TEXTURE;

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
	int unknown_c;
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

typedef struct D3D_DEVICE D3D_DEVICE;

typedef struct
{
	void *methods_0[71];
	long (__stdcall *SetPaletteEntries)(D3D_DEVICE *device, unsigned int palette, void *entries);
	void *GetPaletteEntries;
	long (__stdcall *SetCurrentTexturePalette)(D3D_DEVICE *device, unsigned int palette);
} D3D_DEVICE_VTBL;

struct D3D_DEVICE
{
	D3D_DEVICE_VTBL *lpVtbl;
};

/* the Direct3D objects and what the card can do (dirdraw.c); known members only */
typedef struct
{
	void *d3d;
	D3D_DEVICE *device;
	char unknown_8[0x48];
	int compressed_textures;
	char unknown_54[0x38];
	int non_square_textures;
} D3D_STATE;

extern D3D_STATE data_5b36f0;
extern int main_screen;
extern SCREEN *data_58cf68;						/* the current screen */
extern int data_5b6694;							/* the largest texture */
extern int data_5b6698;
extern unsigned int active_screen_red_mask;				/* the pixel format of the current screen */
extern unsigned int active_screen_green_mask;
extern unsigned int active_screen_blue_mask;
extern unsigned int active_screen_alpha_mask;
extern int active_screen_red_shift;
extern int active_screen_green_shift;
extern int active_screen_blue_shift;
extern int active_screen_alpha_shift;
extern RGB_COLOUR psd_palette[256];

extern int strnicmp(const char *s1, const char *s2, size_t len);
extern void debug_printf(const char *format, ...);
extern void *safe_mopen_function(MEMORY_POOL pool, const char *filename, MEMORY_FILE *mfp, int alignment, int use_static);
extern void *safe_readonly_mopen(const char *filename);
extern int safe_readonly_mclose(void *data);
extern void *uncompress_preloaded_filedata(MEMORY_POOL pool, int *src, int src_size, int align, int unused);
extern void *add_asynchronous_file_load(MEMORY_POOL pool, const char *filename, int memory_file, void *location);
extern int is_asynchronous_file_load_finished(void *void_file);
extern void cancel_asynchronous_file_load(void *void_file);
extern unsigned char *load_psd_file_from_memory(MEMORY_POOL pool, unsigned char *psd_file, const char *filename, int *width_return,
	int *height_return, int *number_of_channels_return);
extern int get_screen_width(int screen);
extern int get_screen_height(int screen);
extern int func_418ad0(void);
extern float scale_x_to_screen(float x);
extern float func_418b40(float y);
extern SCREEN *func_417110(int width, int height, int format_index, int levels);
extern int func_417c90(SCREEN *screen);
extern int func_417d80(SCREEN *screen);
extern int func_417dc0(SCREEN *screen, int level);
extern int func_417f10(SCREEN *screen, int level);
extern int func_417f70(SCREEN *screen);
extern SCREEN *func_417f90(void);
extern int func_417fa0(SCREEN *screen);
extern unsigned char *func_417fb0(SCREEN *screen);
extern SCREEN *create_texture_map(int width, int height, int type, int levels, int allocate_image, RGB_COLOUR *palette);
extern SCREEN *create_dxt3_texture_map(int width, int height, int type, int levels);
extern SCREEN *create_paletted_texture_map(int width, int height, int type, int levels);
extern void install_rgbx_image(unsigned char *image, int width, int height, SCREEN *texture);
extern void install_alpha_image(unsigned char *image, int width, int height, SCREEN *texture);
extern void set_d3d_alpha_fog_zbuffer(int alpha, int fog, int zbuffer, int zbuffer_write);
extern void set_d3d_flat_texture_shading(SCREEN *texture);
extern void set_d3d_render_state(int state, unsigned long value);
extern void set_d3d_texture_stage_state(int stage, int state, unsigned long value);
extern void set_texture_clamp_mode(int stage, int wrap);
extern void set_d3d_texture_mipmap_filter(int on);
extern void set_d3d_texture_magnification_filter(int bilinear);
extern void set_d3d_texture_minification_filter(int bilinear);
extern void draw_textured_flat_polygon(VERTEX *polygon, unsigned long colour, unsigned long specular);

void set_texture_graphic_current_usage(unsigned int usage_flags);
void load_texture_graphic(TEXTURE_GRAPHIC *graphic);
void build_loaded_texture_graphic(TEXTURE_GRAPHIC *graphic, unsigned char *psd_file);
void build_preconstructed_loaded_texture_graphic(TEXTURE_GRAPHIC *graphic, unsigned char *data);
void unload_texture_graphic(TEXTURE_GRAPHIC *graphic);
void cancel_all_texture_graphic_asynchronous_loading(void);
void initialise_loaded_texture_graphic_collection(TEXTURE_GRAPHIC_COLLECTION *collection);
void load_texture_graphic_collection(TEXTURE_GRAPHIC_COLLECTION *collection);
void unload_texture_graphic_collection(TEXTURE_GRAPHIC_COLLECTION *collection);
TEXTURE_GRAPHIC_COLLECTION_ENTRY *find_texture_graphic_collection_entry(TEXTURE_GRAPHIC_COLLECTION *collection, char *name);
void build_texture_graphic_from_collection(TEXTURE_GRAPHIC *graphic);

int texture_graphic_load_enabled = 1;
TEXTURE_GRAPHIC *texture_graphic_list_head = NULL;
TEXTURE_GRAPHIC_COLLECTION *texture_graphic_collection_list_head = NULL;
void (*texture_graphic_destroyed_function)(TEXTURE_GRAPHIC *graphic) = NULL;
void (*texture_graphic_time_function)(float time) = NULL;
void (*texture_graphic_update_function)(void) = NULL;

unsigned int texture_graphic_current_usage_flags;

// FUNCTION: 0x420bc0
void set_texture_graphic_destroyed_function(void (*function)(TEXTURE_GRAPHIC *graphic))
{
	if (texture_graphic_destroyed_function)
	{
#line 62 "\modules5\graphics\pc\texgraph.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Trying to register more than one texture_graphic destroyed notify function");
	}
	texture_graphic_destroyed_function = function;
}

// FUNCTION: 0x420c00
void set_texture_graphic_time_function(void (*function)(float time))
{
	texture_graphic_time_function = function;
}

// FUNCTION: 0x420c10
void set_texture_graphic_update_function(void (*function)(void))
{
	texture_graphic_update_function = function;
}

// FUNCTION: 0x420c20
void draw_texture_graphic_function(float x1, float y1, float x2, float y2, int rotate, float rot_pos_x, float rot_pos_y, float angle,
	float aspect_ratio, int alpha_test_function, int alpha_test_value, TEXTURE_GRAPHIC *graphic, RGB_COLOUR colour)
{
	float x;
	long result;
	int texture_x;
	float start_y;
	VERTEX quad[4];
	float width;
	float height;
	RGB_COLOUR specular;
	VERTEX *polygon;
	float dy;
	float dx;
	int texture_index;
	VIEWPOINT transform;
	int texture_y;
	float start_x;
	float y;

	set_d3d_render_state(D3DRS_CULLMODE, D3DCULL_NONE);
	if (rotate)
	{
		VIEWPOINT rotation;
		float sine;
		VIEWPOINT translation1;
		VIEWPOINT scale2;
		float cosine;
		VIEWPOINT scale1;
		float ratio;
		float inverse_ratio;
		float screen_width;
		VIEWPOINT translation2;

		set_4d_identity_matrix(&translation1);
		set_4d_identity_matrix(&translation2);
		set_4d_identity_matrix(&rotation);
		set_4d_identity_matrix(&scale1);
		set_4d_identity_matrix(&scale2);
		get_sin_cos_pair(angle, &sine, &cosine);
		screen_width = get_screen_width(main_screen);
		ratio = get_screen_height(main_screen) * aspect_ratio / screen_width;
		inverse_ratio = 1.0f / ratio;
		translation1.position.x = -rot_pos_x;
		translation1.position.y = -rot_pos_y;
		translation1.position.z = 0.0f;
		translation1.position.w = 1.0f;
		translation2.position.x = rot_pos_x;
		translation2.position.y = rot_pos_y;
		translation2.position.z = 0.0f;
		translation2.position.w = 1.0f;
		scale1.yv.x = 0.0f;
		scale1.yv.y = inverse_ratio;
		scale1.yv.z = 0.0f;
		scale1.yv.w = 0.0f;
		scale2.yv.x = 0.0f;
		scale2.yv.y = ratio;
		scale2.yv.z = 0.0f;
		scale2.yv.w = 0.0f;
		rotation.xv.x = cosine;
		rotation.xv.y = sine;
		rotation.xv.z = 0.0f;
		rotation.xv.w = 0.0f;
		rotation.yv.x = -sine;
		rotation.yv.y = cosine;
		rotation.yv.z = 0.0f;
		rotation.yv.w = 0.0f;
		multiply_4d_matrix_matrix(&transform, &translation1, &scale1);
		multiply_4d_matrix_matrix(&transform, &transform, &rotation);
		multiply_4d_matrix_matrix(&transform, &transform, &scale2);
		multiply_4d_matrix_matrix(&transform, &transform, &translation2);
	}
	else
		set_4d_identity_matrix(&transform);
	x1 -= 0.5f;
	y1 -= 0.5f;
	x2 -= 0.5f;
	y2 -= 0.5f;
	start_x = x1;
	start_y = y1;
	width = x2 - x1;
	height = y2 - y1;
	dx = width / graphic->graphic_width * graphic->texture_width;
	dy = height / graphic->graphic_height * graphic->texture_height;
	if (alpha_test_function == D3DCMP_ALWAYS && (graphic->transparent || colour.a != 0xff))
		set_d3d_alpha_fog_zbuffer(1, 0, 0, 0);
	else
		set_d3d_alpha_fog_zbuffer(0, 0, 0, 0);
	set_d3d_texture_stage_state(0, 1, 4);
	set_d3d_texture_stage_state(0, 2, 2);
	set_d3d_texture_stage_state(0, 3, 0);
	set_d3d_texture_stage_state(0, 4, 4);
	set_d3d_texture_stage_state(0, 5, 2);
	set_d3d_texture_stage_state(0, 6, 0);
	set_d3d_texture_stage_state(1, 1, 1);
	set_d3d_texture_stage_state(1, 4, 1);
	if (alpha_test_function != D3DCMP_ALWAYS)
	{
		set_d3d_render_state(D3DRS_ALPHATESTENABLE, 1);
		set_d3d_render_state(D3DRS_ALPHAREF, alpha_test_value);
		set_d3d_render_state(D3DRS_ALPHAFUNC, alpha_test_function);
		set_d3d_render_state(D3DRS_ALPHABLENDENABLE, 0);
	}
	else
		set_d3d_render_state(D3DRS_ALPHATESTENABLE, 0);
	set_texture_clamp_mode(0, 0);
	set_d3d_texture_mipmap_filter(0);
	if (func_418ad0())
	{
		set_d3d_texture_magnification_filter(1);
		set_d3d_texture_minification_filter(1);
	}
	else
	{
		set_d3d_texture_magnification_filter(1);
		set_d3d_texture_minification_filter(1);
	}
	specular.r = 0;
	specular.g = 0;
	specular.b = 0;
	specular.a = 0xff;
	texture_index = 0;
	y = start_y;
	if (graphic->paletted)
	{
		result = data_5b36f0.device->lpVtbl->SetPaletteEntries(data_5b36f0.device, 0, graphic->palette);
		if (result < 0)
		{
#line 305 "\modules5\graphics\pc\texgraph.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to set palette entries: %s", get_dx_error_name(result));
		}
		result = data_5b36f0.device->lpVtbl->SetCurrentTexturePalette(data_5b36f0.device, 0);
		if (result < 0)
		{
#line 312 "\modules5\graphics\pc\texgraph.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to set texture palette index: %s", get_dx_error_name(result));
		}
	}
	for (texture_y = 0; texture_y < graphic->number_of_textures_high; texture_y++)
	{
		x = start_x;
		for (texture_x = 0; texture_x < graphic->number_of_textures_wide; texture_x++)
		{
			int or_code;
			VECTOR v2;
			VECTOR v4;
			VECTOR v3;
			int and_code;
			VECTOR v1;

			set_d3d_flat_texture_shading(graphic->textures[texture_index].texture);
			v1.x = x;
			v1.y = y;
			v1.z = 0.0f;
			v1.w = 1.0f;
			v2.x = x + dx * graphic->textures[texture_index].umax;
			v2.y = y;
			v2.z = 0.0f;
			v2.w = 1.0f;
			v3.x = x + dx * graphic->textures[texture_index].umax;
			v3.y = y + dy * graphic->textures[texture_index].vmax;
			v3.z = 0.0f;
			v3.w = 1.0f;
			v4.x = x;
			v4.y = y + dy * graphic->textures[texture_index].vmax;
			v4.z = 0.0f;
			v4.w = 1.0f;
			if (rotate)
			{
				multiply_4d_matrix_vector(&v1, &transform, &v1);
				multiply_4d_matrix_vector(&v2, &transform, &v2);
				multiply_4d_matrix_vector(&v3, &transform, &v3);
				multiply_4d_matrix_vector(&v4, &transform, &v4);
			}
			quad[0].i = v1.x;
			quad[0].j = v1.y;
			quad[0].u = 0.0f;
			quad[0].v = 0.0f;
			quad[1].i = v2.x;
			quad[1].j = v2.y;
			quad[1].u = graphic->textures[texture_index].umax;
			quad[1].v = 0.0f;
			quad[2].i = v3.x;
			quad[2].j = v3.y;
			quad[2].u = graphic->textures[texture_index].umax;
			quad[2].v = graphic->textures[texture_index].vmax;
			quad[3].i = v4.x;
			quad[3].j = v4.y;
			quad[3].u = 0.0f;
			quad[3].v = graphic->textures[texture_index].vmax;
			quad[0].z = 10.0f;
			quad[0].q = 0.1f;
			quad[1].z = 10.0f;
			quad[1].q = 0.1f;
			quad[2].z = 10.0f;
			quad[2].q = 0.1f;
			quad[3].z = 10.0f;
			quad[3].q = 0.1f;
			quad[0].next_vertex = &quad[1];
			quad[1].next_vertex = &quad[2];
			quad[2].next_vertex = &quad[3];
			quad[3].next_vertex = NULL;
			quad[0].outcode = generate_2d_outcode(quad[0].i, quad[0].j);
			quad[1].outcode = generate_2d_outcode(quad[1].i, quad[1].j);
			quad[2].outcode = generate_2d_outcode(quad[2].i, quad[2].j);
			quad[3].outcode = generate_2d_outcode(quad[3].i, quad[3].j);
			and_code = or_code = quad[0].outcode;
			or_code |= quad[1].outcode;
			and_code &= quad[1].outcode;
			or_code |= quad[2].outcode;
			and_code &= quad[2].outcode;
			or_code |= quad[3].outcode;
			and_code &= quad[3].outcode;
			if (!and_code)
			{
				if (or_code)
				{
					clip_3d_coord = 0;
					polygon = clip_3d_polygon(quad, or_code);
					if (polygon)
						draw_textured_flat_polygon(polygon, *(unsigned long *)&colour, *(unsigned long *)&specular);
				}
				else
					draw_textured_flat_polygon(quad, *(unsigned long *)&colour, *(unsigned long *)&specular);
			}
			texture_index++;
			x += dx;
		}
		y += dy;
	}
	set_d3d_render_state(D3DRS_CULLMODE, D3DCULL_CCW);
}

// FUNCTION: 0x421370
void draw_texture_graphic(float x1, float y1, float x2, float y2, TEXTURE_GRAPHIC *graphic, RGB_COLOUR colour)
{
	draw_texture_graphic_function(x1, y1, x2, y2, 0, 0.0f, 0.0f, 0.0f, 1.0f, D3DCMP_ALWAYS, 0, graphic, colour);
}

// FUNCTION: 0x4213b0
void draw_texture_graphic_virtual(float x1, float y1, float x2, float y2, TEXTURE_GRAPHIC *graphic, RGB_COLOUR colour)
{
	draw_texture_graphic_function(x1 * get_screen_width(main_screen), y1 * get_screen_height(main_screen), x2 * get_screen_width(main_screen),
		y2 * get_screen_height(main_screen), 0, 0.0f, 0.0f, 0.0f, 1.0f, D3DCMP_ALWAYS, 0, graphic, colour);
}

// FUNCTION: 0x421450
void draw_texture_graphic_alpha_test(float x1, float y1, float x2, float y2, int alpha_test_function, int alpha_test_value,
	TEXTURE_GRAPHIC *graphic, RGB_COLOUR colour)
{
	draw_texture_graphic_function(x1, y1, x2, y2, 0, 0.0f, 0.0f, 0.0f, 1.0f, alpha_test_function, alpha_test_value, graphic, colour);
}

// FUNCTION: 0x421490
void draw_texture_graphic_alpha_test_virtual(float x1, float y1, float x2, float y2, int alpha_test_function, int alpha_test_value,
	TEXTURE_GRAPHIC *graphic, RGB_COLOUR colour)
{
	draw_texture_graphic_function(x1 * get_screen_width(main_screen), y1 * get_screen_height(main_screen), x2 * get_screen_width(main_screen),
		y2 * get_screen_height(main_screen), 0, 0.0f, 0.0f, 0.0f, 1.0f, alpha_test_function, alpha_test_value, graphic, colour);
}

// FUNCTION: 0x421530
void draw_texture_graphic_rotated(float x1, float y1, float x2, float y2, float rot_pos_x, float rot_pos_y, float angle, float aspect_ratio,
	TEXTURE_GRAPHIC *graphic, RGB_COLOUR colour)
{
	draw_texture_graphic_function(x1, y1, x2, y2, 1, rot_pos_x, rot_pos_y, angle, aspect_ratio, D3DCMP_ALWAYS, 0, graphic, colour);
}

// FUNCTION: 0x421570
void draw_texture_graphic_rotated_virtual(float x1, float y1, float x2, float y2, float rot_pos_x, float rot_pos_y, float angle,
	float aspect_ratio, TEXTURE_GRAPHIC *graphic, RGB_COLOUR colour)
{
	draw_texture_graphic_function(x1 * get_screen_width(main_screen), y1 * get_screen_height(main_screen), x2 * get_screen_width(main_screen),
		y2 * get_screen_height(main_screen), 1, rot_pos_x * get_screen_width(main_screen), rot_pos_y * get_screen_height(main_screen), angle,
		aspect_ratio, D3DCMP_ALWAYS, 0, graphic, colour);
}

// FUNCTION: 0x421630
void set_texture_graphic_load_enabled(int load_enabled)
{
	texture_graphic_load_enabled = load_enabled;
	if (load_enabled)
		set_texture_graphic_current_usage(texture_graphic_current_usage_flags);
}

// FUNCTION: 0x421650
void set_texture_graphic_current_usage(unsigned int usage_flags)
{
	TEXTURE_GRAPHIC *graphic;
	TEXTURE_GRAPHIC_COLLECTION *collection;

	graphic = texture_graphic_list_head;
	while (graphic)
	{
		if (!(graphic->usage_flags & usage_flags))
		{
			if (graphic->load_type == TEXTURE_GRAPHIC_LOAD_ASYNCHRONOUS)
			{
				if (graphic->load_status == TEXTURE_GRAPHIC_LOAD_STATUS_LOADED)
				{
#line 557 "\modules5\graphics\pc\texgraph.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Trying to unload an asynchronous texture graphic with usage flag change\n\nGraphic filename: %s", graphic->filename);
				}
			}
			else
				unload_texture_graphic(graphic);
		}
		graphic = graphic->succ;
	}
	collection = texture_graphic_collection_list_head;
	while (collection)
	{
		if (!(collection->usage_flags & usage_flags))
		{
			if (collection->load_type == TEXTURE_GRAPHIC_LOAD_ASYNCHRONOUS)
			{
				if (collection->load_status == TEXTURE_GRAPHIC_LOAD_STATUS_LOADED)
				{
#line 583 "\modules5\graphics\pc\texgraph.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Trying to unload an asynchronous texture graphic collection with usage flag change\n\nCollection filename: %s",
						collection->filename);
				}
			}
			else
				unload_texture_graphic_collection(collection);
		}
		collection = collection->succ;
	}
	cancel_all_texture_graphic_asynchronous_loading();
	collection = texture_graphic_collection_list_head;
	while (collection)
	{
		if (collection->usage_flags & usage_flags)
		{
			if (collection->load_type == TEXTURE_GRAPHIC_LOAD_ASYNCHRONOUS)
			{
				if (collection->load_status == TEXTURE_GRAPHIC_LOAD_STATUS_UNLOADED)
				{
#line 611 "\modules5\graphics\pc\texgraph.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Trying to load an asynchronous texture graphic collection with usage flag change\n\nCollection filename: %s",
						collection->filename);
				}
			}
			else
				load_texture_graphic_collection(collection);
		}
		collection = collection->succ;
	}
	graphic = texture_graphic_list_head;
	while (graphic)
	{
		if (graphic->usage_flags & usage_flags)
		{
			switch (graphic->load_type)
			{
				case TEXTURE_GRAPHIC_LOAD_SYNCHRONOUS:
					load_texture_graphic(graphic);
					break;
				case TEXTURE_GRAPHIC_LOAD_ASYNCHRONOUS:
					if (graphic->load_status == TEXTURE_GRAPHIC_LOAD_STATUS_UNLOADED)
					{
#line 646 "\modules5\graphics\pc\texgraph.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("Trying to load an asynchronous texture graphic with usage flag change\n\nGraphic filename: %s", graphic->filename);
					}
					break;
				case TEXTURE_GRAPHIC_LOAD_COLLECTION:
					if (graphic->load_status != TEXTURE_GRAPHIC_LOAD_STATUS_LOADED && graphic->collection->load_status == TEXTURE_GRAPHIC_LOAD_STATUS_LOADED)
						build_texture_graphic_from_collection(graphic);
					break;
			}
		}
		graphic = graphic->succ;
	}
	texture_graphic_current_usage_flags = usage_flags;
}

// FUNCTION: 0x4217d0
TEXTURE_GRAPHIC *create_texture_graphic(MEMORY_POOL pool, char *filename, unsigned int usage_flags, int load_type)
{
	char dxg_filename[256];
	char pag_filename[256];
	char utg_filename[256];
	char *ptr;
	TEXTURE_GRAPHIC *graphic;

	safe_strcpy(dxg_filename, sizeof(dxg_filename), filename);
	safe_strcpy(pag_filename, sizeof(pag_filename), filename);
	safe_strcpy(utg_filename, sizeof(utg_filename), filename);
	ptr = dxg_filename + strlen(dxg_filename);
	while (*ptr != '.' && ptr > dxg_filename)
		ptr--;
	if (*ptr != '.')
	{
#line 712 "\modules5\graphics\pc\texgraph.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Trying to load a texture graphic without an extension: %s", filename);
	}
	ptr[1] = 'd';
	ptr[2] = 'x';
	ptr[3] = 'g';
	ptr = pag_filename + strlen(pag_filename);
	while (*ptr != '.' && ptr > pag_filename)
		ptr--;
	ptr[1] = 'p';
	ptr[2] = 'a';
	ptr[3] = 'g';
	ptr = utg_filename + strlen(utg_filename);
	while (*ptr != '.' && ptr > utg_filename)
		ptr--;
	ptr[1] = 'u';
	ptr[2] = 't';
	ptr[3] = 'g';
	if (file_exists(dxg_filename) || file_exists(pag_filename) || file_exists(utg_filename) || file_exists(filename))
	{
		graphic = safe_malloc_aligned_memory(pool, sizeof(TEXTURE_GRAPHIC), 0);
		memset(graphic, 0, sizeof(TEXTURE_GRAPHIC));
		graphic->pool = pool;
		if (file_exists(dxg_filename))
		{
			graphic->filename = safe_malloc_aligned_memory(pool, strlen(dxg_filename) + 1, 0);
			safe_strcpy(graphic->filename, 256, dxg_filename);
			graphic->preconstructed = 1;
			graphic->compressed_file = 1;
			graphic->compressed_textures = 1;
		}
		else if (file_exists(utg_filename))
		{
			graphic->filename = safe_malloc_aligned_memory(pool, strlen(utg_filename) + 1, 0);
			safe_strcpy(graphic->filename, 256, utg_filename);
			graphic->preconstructed = 1;
			graphic->compressed_file = 1;
			graphic->compressed_textures = 0;
		}
		else
		{
			graphic->filename = safe_malloc_aligned_memory(pool, strlen(filename) + 1, 0);
			graphic->compressed_file = 0;
			graphic->compressed_textures = 0;
			safe_strcpy(graphic->filename, 256, filename);
		}
		graphic->collection = NULL;
		graphic->usage_flags = usage_flags;
		graphic->load_type = load_type;
		graphic->load_status = TEXTURE_GRAPHIC_LOAD_STATUS_UNLOADED;
		if (texture_graphic_load_enabled && usage_flags & texture_graphic_current_usage_flags)
			load_texture_graphic(graphic);
		graphic->succ = texture_graphic_list_head;
		graphic->pred = NULL;
		if (texture_graphic_list_head)
			texture_graphic_list_head->pred = graphic;
		texture_graphic_list_head = graphic;
		return graphic;
	}
	return NULL;
}

// FUNCTION: 0x421ac0
void load_texture_graphic(TEXTURE_GRAPHIC *graphic)
{
	void *data;

	if (graphic->load_status == TEXTURE_GRAPHIC_LOAD_STATUS_UNLOADED)
	{
		if (get_movie_streaming_in_progress())
		{
#line 826 "\modules5\graphics\pc\texgraph.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to load a texture graphic when streaming a movie (%s)", graphic->filename);
		}
		if (!file_exists(graphic->filename))
		{
#line 831 "\modules5\graphics\pc\texgraph.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Could not find texture graphic file: %s", graphic->filename);
		}
		switch (graphic->load_type)
		{
			case TEXTURE_GRAPHIC_LOAD_SYNCHRONOUS:
				if (graphic->compressed_file)
					data = safe_mopen_function(graphic->pool, graphic->filename, NULL, 0, 0);
				else
					data = safe_readonly_mopen(graphic->filename);
				if (graphic->preconstructed)
					build_preconstructed_loaded_texture_graphic(graphic, data);
				else
					build_loaded_texture_graphic(graphic, data);
				if (graphic->compressed_file)
					free_file_memory(graphic->pool, data);
				else
					safe_readonly_mclose(data);
				graphic->load_status = TEXTURE_GRAPHIC_LOAD_STATUS_LOADED;
				break;
			case TEXTURE_GRAPHIC_LOAD_ASYNCHRONOUS:
				graphic->preconstructed_memory = safe_malloc_aligned_memory(graphic->pool, file_size(graphic->filename), 0);
				graphic->asynchronous_data = add_asynchronous_file_load(graphic->pool, graphic->filename, 0, graphic->preconstructed_memory);
				graphic->load_status = TEXTURE_GRAPHIC_LOAD_STATUS_WAITING_TO_LOAD;
				break;
			default:
#line 886 "\modules5\graphics\pc\texgraph.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unknown load type for texture graphic: %s", graphic->filename);
				break;
		}
	}
}

// FUNCTION: 0x421c10
void build_loaded_texture_graphic(TEXTURE_GRAPHIC *graphic, unsigned char *psd_file)
{
	int texture_width;
	int width;
	int height;
	int number_of_channels;
	int x_index;
	int y_index;
	int x;
	int y;
	int texture_index;
	int i;
	int x_shift;
	unsigned char *ptr;
	int x_mask;
	int aspect;
	int y_shift;
	int finished;
	int line;
	int texture_height;
	unsigned char *data;
	int *pitches;
	SCREEN *old_screen;
	unsigned char **lines;
	int format;

	old_screen = func_417f90();
	data = load_psd_file_from_memory(graphic->pool, psd_file, graphic->filename, &width, &height, &number_of_channels);
	finished = 0;
	texture_width = 16;
	texture_height = 16;
	while (!finished)
	{
		if (texture_width >= data_5b6698 || texture_height >= data_5b6694)
			break;
		if (texture_width >= width && texture_height >= height)
			finished = 1;
		if (texture_width > texture_height)
		{
			aspect = texture_width / texture_height;
		}
		else
		{
			aspect = texture_height / texture_width;
		}
		if (aspect >= 8)
		{
			finished = 1;
			break;
		}
		if (texture_width < width)
			texture_width *= 2;
		if (texture_height < height)
			texture_height *= 2;
	}
	if (!data_5b36f0.non_square_textures && texture_width != texture_height)
	{
		texture_height = texture_width = texture_width > texture_height ? texture_width : texture_height;
	}
	graphic->texture_width = texture_width;
	graphic->texture_height = texture_height;
	graphic->graphic_width = width;
	graphic->graphic_height = height;
	graphic->number_of_textures_wide = width / graphic->texture_width;
	if (graphic->number_of_textures_wide * graphic->texture_width != width)
		graphic->number_of_textures_wide++;
	graphic->number_of_textures_high = height / graphic->texture_height;
	if (graphic->number_of_textures_high * graphic->texture_height != height)
		graphic->number_of_textures_high++;
	if (number_of_channels == 3 || number_of_channels == 1)
	{
		graphic->transparent = 0;
		format = TEXTURE_FORMAT_PSD_RGB;
	}
	else
	{
		graphic->transparent = 1;
		format = TEXTURE_FORMAT_RGBA;
	}
	x_shift = 0;
	i = graphic->texture_width;
	while (i != 1)
	{
		i >>= 1;
		x_shift++;
	}
	y_shift = 0;
	i = graphic->texture_height;
	while (i != 1)
	{
		i >>= 1;
		y_shift++;
	}
	x_mask = graphic->texture_width - 1;
	graphic->number_of_textures = graphic->number_of_textures_wide * graphic->number_of_textures_high;
	graphic->textures = safe_malloc_aligned_memory(graphic->pool, graphic->number_of_textures * sizeof(TEXTURE_GRAPHIC_TEXTURE), 0);
	texture_index = 0;
	for (y_index = 0; y_index < graphic->number_of_textures_high; y_index++)
	{
		for (x_index = 0; x_index < graphic->number_of_textures_wide; x_index++)
		{
			float umax;
			float vmax;

			umax = 1.0f;
			vmax = 1.0f;
			if (x_index == graphic->number_of_textures_wide - 1 && graphic->number_of_textures_wide * graphic->texture_width > graphic->graphic_width)
			{
				float remaining_width = graphic->graphic_width - (float)((graphic->number_of_textures_wide - 1) * graphic->texture_width);
				float texture_width = graphic->texture_width;

				umax = remaining_width / texture_width;
			}
			if (y_index == graphic->number_of_textures_high - 1 && graphic->number_of_textures_high * graphic->texture_height > graphic->graphic_height)
			{
				float remaining_height = graphic->graphic_height - (float)((graphic->number_of_textures_high - 1) * graphic->texture_height);
				float texture_height = graphic->texture_height;

				vmax = remaining_height / texture_height;
			}
			graphic->textures[texture_index].umax = umax;
			graphic->textures[texture_index].vmax = vmax;
			graphic->textures[texture_index].texture = func_417110(graphic->texture_width, graphic->texture_height, format, 0);
			graphic->textures[texture_index].texture->has_alpha = graphic->transparent;
			texture_index++;
		}
	}
	func_417f70(graphic->textures[0].texture);
	lines = safe_malloc_aligned_memory(graphic->pool, graphic->number_of_textures * sizeof(unsigned char *), 0);
	pitches = safe_malloc_aligned_memory(graphic->pool, graphic->number_of_textures * sizeof(int), 0);
	for (i = 0; i < graphic->number_of_textures; i++)
	{
		if (!func_417dc0(graphic->textures[i].texture, 0))
		{
#line 1134 "\modules5\graphics\pc\texgraph.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to lock screen during load_texture_graphic");
		}
		lines[i] = func_417fb0(graphic->textures[i].texture);
		pitches[i] = func_417fa0(graphic->textures[i].texture);
	}
	if (number_of_channels == 1)
	{
		ptr = data;
		if (func_417d80(data_58cf68) == 2)
		{
			for (y = 0; y < height; y++)
			{
				line = graphic->number_of_textures_wide * (y >> y_shift);
				for (x = 0; x < width; x++)
				{
					int tile;
					int pixel_x;
					unsigned int red;
					unsigned int green;
					unsigned int blue;
					unsigned short *pixels;

					tile = x >> x_shift;
					pixel_x = x & x_mask;
					pixels = (unsigned short *)lines[line + tile];
					red = psd_palette[*ptr].r << 24;
					green = psd_palette[*ptr].g << 24;
					blue = psd_palette[*ptr].b << 24;
					red &= active_screen_red_mask;
					green &= active_screen_green_mask;
					blue &= active_screen_blue_mask;
					red >>= active_screen_red_shift;
					green >>= active_screen_green_shift;
					blue >>= active_screen_blue_shift;
					ptr++;
					pixels[pixel_x] = red | green | blue;
				}
				for (i = 0; i < graphic->number_of_textures_wide; i++)
					lines[line + i] += pitches[line + i];
			}
		}
		else
		{
			for (y = 0; y < height; y++)
			{
				line = graphic->number_of_textures_wide * (y >> y_shift);
				for (x = 0; x < width; x++)
				{
					unsigned int red;
					unsigned int green;
					unsigned int blue;
					int tile;
					int pixel_x;
					unsigned int *pixels;

					tile = x >> x_shift;
					pixel_x = x & x_mask;
					pixels = (unsigned int *)lines[line + tile];
					red = psd_palette[*ptr].r << 24;
					green = psd_palette[*ptr].g << 24;
					blue = psd_palette[*ptr].b << 24;
					red &= active_screen_red_mask;
					green &= active_screen_green_mask;
					blue &= active_screen_blue_mask;
					red >>= active_screen_red_shift;
					green >>= active_screen_green_shift;
					blue >>= active_screen_blue_shift;
					ptr++;
					pixels[pixel_x] = red | green | blue;
				}
				for (i = 0; i < graphic->number_of_textures_wide; i++)
					lines[line + i] += pitches[line + i];
			}
		}
	}
	else if (number_of_channels == 2)
	{
		ptr = data;
		if (func_417d80(data_58cf68) == 2)
		{
			for (y = 0; y < height; y++)
			{
				line = graphic->number_of_textures_wide * (y >> y_shift);
				for (x = 0; x < width; x++)
				{
					unsigned int red;
					unsigned int green;
					unsigned int blue;
					unsigned int alpha;
					int tile;
					int pixel_x;
					unsigned short *pixels;

					tile = x >> x_shift;
					pixel_x = x & x_mask;
					pixels = (unsigned short *)lines[line + tile];
					red = psd_palette[*ptr].r << 24;
					green = psd_palette[*ptr].g << 24;
					blue = psd_palette[*ptr].b << 24;
					alpha = ptr[1] << 24;
					red &= active_screen_red_mask;
					green &= active_screen_green_mask;
					blue &= active_screen_blue_mask;
					alpha &= active_screen_alpha_mask;
					red >>= active_screen_red_shift;
					green >>= active_screen_green_shift;
					blue >>= active_screen_blue_shift;
					alpha >>= active_screen_alpha_shift;
					ptr += 2;
					pixels[pixel_x] = red | green | blue | alpha;
				}
				for (i = 0; i < graphic->number_of_textures_wide; i++)
					lines[line + i] += pitches[line + i];
			}
		}
		else
		{
			for (y = 0; y < height; y++)
			{
				line = graphic->number_of_textures_wide * (y >> y_shift);
				for (x = 0; x < width; x++)
				{
					unsigned int red;
					unsigned int green;
					unsigned int blue;
					unsigned int alpha;
					int tile;
					int pixel_x;
					unsigned int *pixels;

					tile = x >> x_shift;
					pixel_x = x & x_mask;
					pixels = (unsigned int *)lines[line + tile];
					red = psd_palette[*ptr].r << 24;
					green = psd_palette[*ptr].g << 24;
					blue = psd_palette[*ptr].b << 24;
					alpha = ptr[1] << 24;
					red &= active_screen_red_mask;
					green &= active_screen_green_mask;
					blue &= active_screen_blue_mask;
					alpha &= active_screen_alpha_mask;
					red >>= active_screen_red_shift;
					green >>= active_screen_green_shift;
					blue >>= active_screen_blue_shift;
					alpha >>= active_screen_alpha_shift;
					ptr += 2;
					pixels[pixel_x] = red | green | blue | alpha;
				}
				for (i = 0; i < graphic->number_of_textures_wide; i++)
					lines[line + i] += pitches[line + i];
			}
		}
	}
	else if (number_of_channels == 3)
	{
		ptr = data;
		if (func_417d80(data_58cf68) == 2)
		{
			for (y = 0; y < height; y++)
			{
				line = graphic->number_of_textures_wide * (y >> y_shift);
				for (x = 0; x < width; x++)
				{
					int tile;
					int pixel_x;
					unsigned int red;
					unsigned int green;
					unsigned int blue;
					unsigned short *pixels;

					tile = x >> x_shift;
					pixel_x = x & x_mask;
					pixels = (unsigned short *)lines[line + tile];
					red = ptr[0] << 24;
					green = ptr[1] << 24;
					blue = ptr[2] << 24;
					red &= active_screen_red_mask;
					green &= active_screen_green_mask;
					blue &= active_screen_blue_mask;
					red >>= active_screen_red_shift;
					green >>= active_screen_green_shift;
					blue >>= active_screen_blue_shift;
					ptr += 3;
					pixels[pixel_x] = red | green | blue;
				}
				for (i = 0; i < graphic->number_of_textures_wide; i++)
					lines[line + i] += pitches[line + i];
			}
		}
		else
		{
			for (y = 0; y < height; y++)
			{
				line = graphic->number_of_textures_wide * (y >> y_shift);
				for (x = 0; x < width; x++)
				{
					int tile;
					int pixel_x;
					unsigned int red;
					unsigned int green;
					unsigned int blue;
					unsigned int *pixels;

					tile = x >> x_shift;
					pixel_x = x & x_mask;
					pixels = (unsigned int *)lines[line + tile];
					red = ptr[0] << 24;
					green = ptr[1] << 24;
					blue = ptr[2] << 24;
					red &= active_screen_red_mask;
					green &= active_screen_green_mask;
					blue &= active_screen_blue_mask;
					red >>= active_screen_red_shift;
					green >>= active_screen_green_shift;
					blue >>= active_screen_blue_shift;
					ptr += 3;
					pixels[pixel_x] = red | green | blue;
				}
				for (i = 0; i < graphic->number_of_textures_wide; i++)
					lines[line + i] += pitches[line + i];
			}
		}
	}
	else if (number_of_channels == 4)
	{
		ptr = data;
		if (func_417d80(data_58cf68) == 2)
		{
			for (y = 0; y < height; y++)
			{
				line = graphic->number_of_textures_wide * (y >> y_shift);
				for (x = 0; x < width; x++)
				{
					int tile;
					int pixel_x;
					unsigned int red;
					unsigned int green;
					unsigned int blue;
					unsigned int alpha;
					unsigned short *pixels;

					tile = x >> x_shift;
					pixel_x = x & x_mask;
					pixels = (unsigned short *)lines[line + tile];
					red = ptr[0] << 24;
					green = ptr[1] << 24;
					blue = ptr[2] << 24;
					alpha = ptr[3] << 24;
					red &= active_screen_red_mask;
					green &= active_screen_green_mask;
					blue &= active_screen_blue_mask;
					alpha &= active_screen_alpha_mask;
					red >>= active_screen_red_shift;
					green >>= active_screen_green_shift;
					blue >>= active_screen_blue_shift;
					alpha >>= active_screen_alpha_shift;
					ptr += 4;
					pixels[pixel_x] = red | green | blue | alpha;
				}
				for (i = 0; i < graphic->number_of_textures_wide; i++)
					lines[line + i] += pitches[line + i];
			}
		}
		else
		{
			for (y = 0; y < height; y++)
			{
				line = graphic->number_of_textures_wide * (y >> y_shift);
				for (x = 0; x < width; x++)
				{
					int tile;
					int pixel_x;
					unsigned int red;
					unsigned int green;
					unsigned int blue;
					unsigned int alpha;
					unsigned int *pixels;

					tile = x >> x_shift;
					pixel_x = x & x_mask;
					pixels = (unsigned int *)lines[line + tile];
					red = ptr[0] << 24;
					green = ptr[1] << 24;
					blue = ptr[2] << 24;
					alpha = ptr[3] << 24;
					red &= active_screen_red_mask;
					green &= active_screen_green_mask;
					blue &= active_screen_blue_mask;
					alpha &= active_screen_alpha_mask;
					red >>= active_screen_red_shift;
					green >>= active_screen_green_shift;
					blue >>= active_screen_blue_shift;
					alpha >>= active_screen_alpha_shift;
					ptr += 4;
					pixels[pixel_x] = red | green | blue | alpha;
				}
				for (i = 0; i < graphic->number_of_textures_wide; i++)
					lines[line + i] += pitches[line + i];
			}
		}
	}
	else
	{
#line 1614 "\modules5\graphics\pc\texgraph.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to load a texture graphic: %s with %d channels", graphic->filename, number_of_channels);
	}
	for (i = 0; i < graphic->number_of_textures; i++)
		func_417f10(graphic->textures[i].texture, 0);
	safe_free(graphic->pool, lines);
	safe_free(graphic->pool, pitches);
	func_417f70(old_screen);
	safe_free(graphic->pool, data);
}

// FUNCTION: 0x422c30
void build_preconstructed_loaded_texture_graphic(TEXTURE_GRAPHIC *graphic, unsigned char *data)
{
	int texture_index;
	int y;
	float texture_height;
	int size;
	int x;
	int format;
	float umax;
	float vmax;

	if (graphic->load_type == TEXTURE_GRAPHIC_LOAD_COLLECTION)
	{
		graphic->paletted = READ_INT(data);
		graphic->compressed_textures = READ_INT(data);
	}
	graphic->texture_width = READ_INT(data);
	graphic->texture_height = READ_INT(data);
	graphic->graphic_width = READ_INT(data);
	graphic->graphic_height = READ_INT(data);
	graphic->number_of_textures = READ_INT(data);
	graphic->number_of_textures_wide = READ_INT(data);
	graphic->number_of_textures_high = READ_INT(data);
	graphic->transparent = READ_INT(data);
	graphic->number_of_textures = graphic->number_of_textures_wide * graphic->number_of_textures_high;
	graphic->textures = safe_malloc_aligned_memory(graphic->pool, graphic->number_of_textures * sizeof(TEXTURE_GRAPHIC_TEXTURE), 0);
	texture_index = 0;
	for (y = 0; y < graphic->number_of_textures_high; y++)
	{
		float remaining_height;

		for (x = 0; x < graphic->number_of_textures_wide; x++)
		{
			float texture_width;

			umax = 1.0f;
			vmax = 1.0f;
			if (x == graphic->number_of_textures_wide - 1 && graphic->number_of_textures_wide * graphic->texture_width > graphic->graphic_width)
			{
				float remaining_width;

				remaining_width = graphic->graphic_width - (float)((graphic->number_of_textures_wide - 1) * graphic->texture_width);
				texture_width = graphic->texture_width;
				umax = remaining_width / texture_width;
			}
			if (y == graphic->number_of_textures_high - 1 && graphic->number_of_textures_high * graphic->texture_height > graphic->graphic_height)
			{
				remaining_height = graphic->graphic_height - (float)((graphic->number_of_textures_high - 1) * graphic->texture_height);
				texture_height = graphic->texture_height;
				vmax = remaining_height / texture_height;
			}
			graphic->textures[texture_index].umax = umax;
			graphic->textures[texture_index].vmax = vmax;
			texture_index++;
		}
	}
	if (graphic->paletted)
	{
		data = ALIGN_POINTER(data);
		graphic->palette = safe_malloc_aligned_memory(graphic->pool, 0x400, 0);
		memcpy(graphic->palette, data, 0x400);
		data += 0x400;
		texture_index = 0;
		for (y = 0; y < graphic->number_of_textures_high; y++)
		{
			int row;

			for (x = 0; x < graphic->number_of_textures_wide; x++)
			{
				unsigned char *destination;

				graphic->textures[texture_index].texture = create_paletted_texture_map(graphic->texture_width, graphic->texture_height, TEXTURE_FORMAT_RGB, 1);
				graphic->textures[texture_index].texture->has_alpha = graphic->transparent;
				data = ALIGN_POINTER(data);
				if (func_417dc0(graphic->textures[texture_index].texture, 0))
				{
					int pitch;

					destination = func_417fb0(graphic->textures[texture_index].texture);
					pitch = func_417fa0(graphic->textures[texture_index].texture);
					for (row = 0; row < graphic->texture_height; row++)
					{
						memcpy(destination, data, graphic->texture_width);
						destination += pitch;
						data += graphic->texture_width;
					}
					func_417f10(graphic->textures[texture_index].texture, 0);
				}
				else
					data += graphic->texture_width * graphic->texture_height;
				texture_index++;
			}
		}
	}
	else
	{
		format = TEXTURE_FORMAT_RGB;
		if (graphic->transparent)
			format = TEXTURE_FORMAT_RGBA;
		if (graphic->compressed_textures)
		{
			unsigned char *pixels;

			size = READ_INT(data);
			pixels = NULL;
			if (!data_5b36f0.compressed_textures)
				pixels = safe_malloc_aligned_memory(graphic->pool, graphic->texture_width * graphic->texture_height * 4, 0);
			texture_index = 0;
			for (y = 0; y < graphic->number_of_textures_high; y++)
			{
				for (x = 0; x < graphic->number_of_textures_wide; x++)
				{
					data = ALIGN_POINTER(data);
					if (data_5b36f0.compressed_textures)
					{
						graphic->textures[texture_index].texture = create_dxt3_texture_map(graphic->texture_width, graphic->texture_height, format, 1);
						if (func_417dc0(graphic->textures[texture_index].texture, 0))
						{
							memcpy(func_417fb0(graphic->textures[texture_index].texture), data, size);
							func_417f10(graphic->textures[texture_index].texture, 0);
						}
					}
					else
					{
						graphic->textures[texture_index].texture = create_texture_map(graphic->texture_width, graphic->texture_height, format, 1, 0, NULL);
						if (func_417dc0(graphic->textures[texture_index].texture, 0))
						{
							if (graphic->transparent)
							{
								decompress_dxt3_texture(graphic->texture_width, graphic->texture_height, data, pixels);
								install_alpha_image(pixels, graphic->texture_width, graphic->texture_height, graphic->textures[texture_index].texture);
							}
							else
							{
								decompress_dxt3_texture(graphic->texture_width, graphic->texture_height, data, pixels);
								install_rgbx_image(pixels, graphic->texture_width, graphic->texture_height, graphic->textures[texture_index].texture);
							}
							func_417f10(graphic->textures[texture_index].texture, 0);
						}
					}
					graphic->textures[texture_index].texture->has_alpha = graphic->transparent;
					data += size;
					texture_index++;
				}
			}
			if (pixels)
				safe_free(graphic->pool, pixels);
		}
		else
		{
			size = READ_INT(data);
			texture_index = 0;
			for (y = 0; y < graphic->number_of_textures_high; y++)
			{
				for (x = 0; x < graphic->number_of_textures_wide; x++)
				{
					graphic->textures[texture_index].texture = create_texture_map(graphic->texture_width, graphic->texture_height, format, 1, 0, NULL);
					data = ALIGN_POINTER(data);
					if (func_417dc0(graphic->textures[texture_index].texture, 0))
					{
						if (graphic->transparent)
							install_alpha_image(data, graphic->texture_width, graphic->texture_height, graphic->textures[texture_index].texture);
						else
							install_rgbx_image(data, graphic->texture_width, graphic->texture_height, graphic->textures[texture_index].texture);
						func_417f10(graphic->textures[texture_index].texture, 0);
					}
					graphic->textures[texture_index].texture->has_alpha = graphic->transparent;
					data += size;
					texture_index++;
				}
			}
		}
	}
}

// FUNCTION: 0x423350
void unload_texture_graphic(TEXTURE_GRAPHIC *graphic)
{
	int count;

	if (graphic->load_status == TEXTURE_GRAPHIC_LOAD_STATUS_LOADED)
	{
		for (count = 0; count < graphic->number_of_textures; count++)
		{
			if (graphic->textures[count].texture)
				func_417c90(graphic->textures[count].texture);
		}
		safe_free(graphic->pool, graphic->textures);
		graphic->textures = NULL;
		if (graphic->palette)
		{
			safe_free(graphic->pool, graphic->palette);
			graphic->palette = NULL;
		}
	}
	else if (graphic->load_type == TEXTURE_GRAPHIC_LOAD_ASYNCHRONOUS && graphic->asynchronous_data)
	{
		cancel_asynchronous_file_load(graphic->asynchronous_data);
		safe_free(graphic->pool, graphic->preconstructed_memory);
		graphic->preconstructed_memory = NULL;
		graphic->asynchronous_data = NULL;
	}
	graphic->load_status = TEXTURE_GRAPHIC_LOAD_STATUS_UNLOADED;
	graphic->number_of_textures = 0;
	graphic->number_of_textures_wide = 0;
	graphic->number_of_textures_high = 0;
}

// FUNCTION: 0x423410
void destroy_texture_graphic(TEXTURE_GRAPHIC *graphic)
{
	unload_texture_graphic(graphic);
	if (graphic->succ)
		graphic->succ->pred = graphic->pred;
	if (graphic->pred)
		graphic->pred->succ = graphic->succ;
	else
		texture_graphic_list_head = graphic->succ;
	if (texture_graphic_destroyed_function)
		texture_graphic_destroyed_function(graphic);
	safe_free(graphic->pool, graphic);
}

// FUNCTION: 0x423470
void get_texture_graphic_source_dimensions(TEXTURE_GRAPHIC *graphic, int *width, int *height)
{
	if (func_418ad0())
	{
		*width = scale_x_to_screen(graphic->graphic_width);
		*height = func_418b40(graphic->graphic_height);
	}
	else
	{
		*width = graphic->graphic_width;
		*height = graphic->graphic_height;
	}
}

// FUNCTION: 0x4234c0
void get_texture_graphic_source_float_dimensions(TEXTURE_GRAPHIC *graphic, float *width, float *height)
{
	if (func_418ad0())
	{
		*width = scale_x_to_screen(graphic->graphic_width);
		*height = func_418b40(graphic->graphic_height);
	}
	else
	{
		*width = graphic->graphic_width;
		*height = graphic->graphic_height;
	}
}

// FUNCTION: 0x423510
void get_texture_graphic_source_virtual_dimensions(TEXTURE_GRAPHIC *graphic, float *width, float *height, int source_resolution)
{
	float w;
	float h;

	switch (source_resolution)
	{
		case SOURCE_RESOLUTION_640_480:
			w = 640.0f;
			h = 480.0f;
			break;
		case SOURCE_RESOLUTION_640_448:
			w = 640.0f;
			h = 448.0f;
			break;
		case SOURCE_RESOLUTION_640_512:
			w = 640.0f;
			h = 512.0f;
			break;
		case SOURCE_RESOLUTION_SCREEN:
			w = get_screen_width(main_screen);
			h = get_screen_height(main_screen);
			break;
		default:
#line 2102 "\modules5\graphics\pc\texgraph.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid Source Resolution %d", source_resolution);
			w = 640.0f;
			h = 480.0f;
			break;
	}
	*width = graphic->graphic_width / w;
	*height = graphic->graphic_height / h;
}

// FUNCTION: 0x4235d0
int is_texture_graphic_currently_loaded(TEXTURE_GRAPHIC *graphic)
{
	return graphic->load_status == TEXTURE_GRAPHIC_LOAD_STATUS_LOADED;
}

// FUNCTION: 0x4235e0
void cancel_all_texture_graphic_asynchronous_loading(void)
{
	TEXTURE_GRAPHIC *graphic;
	TEXTURE_GRAPHIC_COLLECTION *collection;

	graphic = texture_graphic_list_head;
	while (graphic)
	{
		if (graphic->load_type == TEXTURE_GRAPHIC_LOAD_ASYNCHRONOUS && graphic->usage_flags & texture_graphic_current_usage_flags
			&& graphic->load_status != TEXTURE_GRAPHIC_LOAD_STATUS_LOADED && graphic->asynchronous_data)
		{
			cancel_asynchronous_file_load(graphic->asynchronous_data);
			graphic->asynchronous_data = NULL;
			safe_free(graphic->pool, graphic->preconstructed_memory);
			graphic->preconstructed_memory = NULL;
			graphic->load_status = TEXTURE_GRAPHIC_LOAD_STATUS_UNLOADED;
		}
		graphic = graphic->succ;
	}
	collection = texture_graphic_collection_list_head;
	while (collection)
	{
		if (collection->load_type == TEXTURE_GRAPHIC_LOAD_ASYNCHRONOUS && collection->usage_flags & texture_graphic_current_usage_flags
			&& collection->load_status != TEXTURE_GRAPHIC_LOAD_STATUS_LOADED && collection->asynchronous_data)
		{
			cancel_asynchronous_file_load(collection->asynchronous_data);
			collection->asynchronous_data = NULL;
			safe_free(collection->pool, collection->preconstructed_memory);
			collection->preconstructed_memory = NULL;
			collection->load_status = TEXTURE_GRAPHIC_LOAD_STATUS_UNLOADED;
		}
		collection = collection->succ;
	}
}

// FUNCTION: 0x4236a0
int all_texture_graphic_asynchronous_loading_finished(void)
{
	TEXTURE_GRAPHIC *graphic;
	TEXTURE_GRAPHIC_COLLECTION *collection;

	graphic = texture_graphic_list_head;
	while (graphic)
	{
		if (graphic->load_type == TEXTURE_GRAPHIC_LOAD_ASYNCHRONOUS && graphic->usage_flags & texture_graphic_current_usage_flags
			&& graphic->load_status != TEXTURE_GRAPHIC_LOAD_STATUS_LOADED)
			return 0;
		graphic = graphic->succ;
	}
	collection = texture_graphic_collection_list_head;
	while (collection)
	{
		if (collection->load_type == TEXTURE_GRAPHIC_LOAD_ASYNCHRONOUS && collection->usage_flags & texture_graphic_current_usage_flags
			&& collection->load_status != TEXTURE_GRAPHIC_LOAD_STATUS_LOADED)
			return 0;
		collection = collection->succ;
	}
	return 1;
}

// FUNCTION: 0x423710
void update_asynchronous_texture_graphic_system(void)
{
	TEXTURE_GRAPHIC *graphic;
	TEXTURE_GRAPHIC_COLLECTION *collection;
	void *uncompressed_data;

	graphic = texture_graphic_list_head;
	while (graphic)
	{
		switch (graphic->load_type)
		{
			case TEXTURE_GRAPHIC_LOAD_ASYNCHRONOUS:
				if (graphic->usage_flags & texture_graphic_current_usage_flags && graphic->load_status != TEXTURE_GRAPHIC_LOAD_STATUS_LOADED
					&& graphic->asynchronous_data && is_asynchronous_file_load_finished(graphic->asynchronous_data))
				{
					graphic->asynchronous_data = NULL;
					if (graphic->preconstructed)
					{
						if (graphic->compressed_file)
						{
							uncompressed_data = uncompress_preloaded_filedata(graphic->pool, graphic->preconstructed_memory, file_size(graphic->filename),
								TEXTURE_GRAPHIC_ALIGNMENT, 0);
							build_preconstructed_loaded_texture_graphic(graphic, uncompressed_data);
							safe_free(graphic->pool, uncompressed_data);
						}
						else
							build_preconstructed_loaded_texture_graphic(graphic, graphic->preconstructed_memory);
					}
					else
						build_loaded_texture_graphic(graphic, graphic->preconstructed_memory);
					safe_free(graphic->pool, graphic->preconstructed_memory);
					graphic->preconstructed_memory = NULL;
					graphic->load_status = TEXTURE_GRAPHIC_LOAD_STATUS_LOADED;
				}
				break;
			case TEXTURE_GRAPHIC_LOAD_COLLECTION:
				if (graphic->load_status != TEXTURE_GRAPHIC_LOAD_STATUS_LOADED && graphic->collection->load_status == TEXTURE_GRAPHIC_LOAD_STATUS_LOADED)
					build_texture_graphic_from_collection(graphic);
				break;
		}
		graphic = graphic->succ;
	}
	collection = texture_graphic_collection_list_head;
	while (collection)
	{
		if (collection->load_type == TEXTURE_GRAPHIC_LOAD_ASYNCHRONOUS && collection->usage_flags & texture_graphic_current_usage_flags
			&& collection->load_status != TEXTURE_GRAPHIC_LOAD_STATUS_LOADED && collection->asynchronous_data
			&& is_asynchronous_file_load_finished(collection->asynchronous_data))
		{
			collection->asynchronous_data = NULL;
			uncompressed_data = uncompress_preloaded_filedata(collection->pool, collection->preconstructed_memory, file_size(collection->filename),
				TEXTURE_GRAPHIC_ALIGNMENT, 0);
			safe_free(collection->pool, collection->preconstructed_memory);
			collection->preconstructed_memory = NULL;
			collection->data = uncompressed_data;
			collection->load_status = TEXTURE_GRAPHIC_LOAD_STATUS_LOADED;
			initialise_loaded_texture_graphic_collection(collection);
		}
		collection = collection->succ;
	}
}

// FUNCTION: 0x4238a0
SCREEN *get_texture_graphic_screen(TEXTURE_GRAPHIC *graphic)
{
	if (graphic->number_of_textures <= 0 || graphic->number_of_textures > 1)
		return NULL;
	return graphic->textures[0].texture;
}

// FUNCTION: 0x4238c0
TEXTURE_GRAPHIC_COLLECTION *create_texture_graphic_collection(MEMORY_POOL pool, char *name, unsigned int usage_flags, int load_type)
{
	char filename[256];
	TEXTURE_GRAPHIC_COLLECTION *collection;
	int length;

	safe_sprintf(filename, sizeof(filename), "%s.pcg", name);
	collection = safe_malloc_aligned_memory(pool, sizeof(TEXTURE_GRAPHIC_COLLECTION), 0);
	memset(collection, 0, sizeof(TEXTURE_GRAPHIC_COLLECTION));
	collection->pool = pool;
	length = strlen(filename) + 1;
	collection->filename = safe_malloc_aligned_memory(pool, length, 0);
	safe_strcpy(collection->filename, length, filename);
	collection->load_status = TEXTURE_GRAPHIC_LOAD_STATUS_UNLOADED;
	collection->load_type = load_type;
	collection->usage_flags = usage_flags;
	if (texture_graphic_load_enabled && usage_flags & texture_graphic_current_usage_flags)
		load_texture_graphic_collection(collection);
	collection->succ = texture_graphic_collection_list_head;
	collection->pred = NULL;
	if (texture_graphic_collection_list_head)
		texture_graphic_collection_list_head->pred = collection;
	texture_graphic_collection_list_head = collection;
	return collection;
}

// FUNCTION: 0x4239b0
void initialise_loaded_texture_graphic_collection(TEXTURE_GRAPHIC_COLLECTION *collection)
{
	int year;
	unsigned char minute;
	unsigned char month;
	TEXTURE_GRAPHIC_COLLECTION_HEADER *header;
	unsigned char day;
	unsigned char hour;

	header = collection->data;
	collection->number_of_graphics = header->number_of_graphics;
	year = header->year;
	month = header->month;
	day = header->day;
	hour = header->hour;
	minute = header->minute;
#line 2490 "\modules5\graphics\pc\texgraph.c"
	set_error_location(__FILE__, __LINE__, 0);
	debug_printf("Loaded Graphic Collection %s created at %02d:%02d on %02d-%02d-%02d", collection->filename, hour, minute, day, month, year);
	collection->entries = (TEXTURE_GRAPHIC_COLLECTION_ENTRY *)((unsigned int)collection->data + sizeof(TEXTURE_GRAPHIC_COLLECTION_HEADER));
	collection->graphics_data = ALIGN_POINTER((TEXTURE_GRAPHIC_COLLECTION_ENTRY *)((unsigned int)collection->data + sizeof(TEXTURE_GRAPHIC_COLLECTION_HEADER)) + collection->number_of_graphics);
}

// FUNCTION: 0x423a50
void load_texture_graphic_collection(TEXTURE_GRAPHIC_COLLECTION *collection)
{
	if (collection->load_status == TEXTURE_GRAPHIC_LOAD_STATUS_UNLOADED)
	{
		switch (collection->load_type)
		{
			case TEXTURE_GRAPHIC_LOAD_SYNCHRONOUS:
				collection->data = safe_mopen_function(collection->pool, collection->filename, NULL, TEXTURE_GRAPHIC_ALIGNMENT, 0);
				collection->load_status = TEXTURE_GRAPHIC_LOAD_STATUS_LOADED;
				initialise_loaded_texture_graphic_collection(collection);
				break;
			case TEXTURE_GRAPHIC_LOAD_ASYNCHRONOUS:
				collection->preconstructed_memory = safe_malloc_aligned_memory(collection->pool, file_size(collection->filename), TEXTURE_GRAPHIC_ALIGNMENT);
				collection->asynchronous_data = add_asynchronous_file_load(collection->pool, collection->filename, 0, collection->preconstructed_memory);
				collection->load_status = TEXTURE_GRAPHIC_LOAD_STATUS_WAITING_TO_LOAD;
				break;
			default:
#line 2538 "\modules5\graphics\pc\texgraph.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Invalid load type %d for texture graphic collection %s", collection->load_type, collection->filename);
				break;
		}
	}
}

// FUNCTION: 0x423b00
void unload_texture_graphic_collection(TEXTURE_GRAPHIC_COLLECTION *collection)
{
	if (collection->load_status == TEXTURE_GRAPHIC_LOAD_STATUS_LOADED)
	{
		switch (collection->load_type)
		{
			case TEXTURE_GRAPHIC_LOAD_SYNCHRONOUS:
				collection->load_status = TEXTURE_GRAPHIC_LOAD_STATUS_UNLOADED;
				free_file_memory(collection->pool, collection->data);
				collection->data = NULL;
				break;
			case TEXTURE_GRAPHIC_LOAD_ASYNCHRONOUS:
				safe_free(collection->pool, collection->data);
				collection->data = NULL;
				break;
		}
	}
	else if (collection->load_type == TEXTURE_GRAPHIC_LOAD_ASYNCHRONOUS && collection->asynchronous_data)
	{
		cancel_asynchronous_file_load(collection->asynchronous_data);
		safe_free(collection->pool, collection->preconstructed_memory);
		collection->asynchronous_data = NULL;
		collection->preconstructed_memory = NULL;
		collection->data = NULL;
		collection->load_status = TEXTURE_GRAPHIC_LOAD_STATUS_UNLOADED;
	}
}

// FUNCTION: 0x423b90
void destroy_texture_graphic_collection(TEXTURE_GRAPHIC_COLLECTION *collection)
{
	if (collection->load_status == TEXTURE_GRAPHIC_LOAD_STATUS_LOADED)
		unload_texture_graphic_collection(collection);
	if (collection->succ)
		collection->succ->pred = collection->pred;
	if (collection->pred)
		collection->pred->succ = collection->succ;
	else
		texture_graphic_collection_list_head = collection->succ;
	safe_free(collection->pool, collection->filename);
	safe_free(collection->pool, collection);
}

// FUNCTION: 0x423be0
TEXTURE_GRAPHIC_COLLECTION_ENTRY *find_texture_graphic_collection_entry(TEXTURE_GRAPHIC_COLLECTION *collection, char *name)
{
	int count;

	for (count = 0; count < collection->number_of_graphics; count++)
	{
		TEXTURE_GRAPHIC_COLLECTION_ENTRY *entry = &collection->entries[count];

		if (strnicmp(name, entry->name, sizeof(entry->name)) == 0)
			return entry;
	}
	return NULL;
}

// FUNCTION: 0x423c40
TEXTURE_GRAPHIC *create_texture_graphic_from_collection(MEMORY_POOL pool, TEXTURE_GRAPHIC_COLLECTION *collection, char *filename)
{
	TEXTURE_GRAPHIC *graphic;
	int length;

	graphic = safe_malloc_aligned_memory(pool, sizeof(TEXTURE_GRAPHIC), 0);
	memset(graphic, 0, sizeof(TEXTURE_GRAPHIC));
	graphic->pool = pool;
	length = strlen(filename) + 1;
	graphic->filename = safe_malloc_aligned_memory(pool, length, 0);
	safe_strcpy(graphic->filename, length, filename);
	graphic->load_type = TEXTURE_GRAPHIC_LOAD_COLLECTION;
	graphic->load_status = TEXTURE_GRAPHIC_LOAD_STATUS_UNLOADED;
	graphic->collection = collection;
	graphic->usage_flags = collection->usage_flags;
	if (collection->load_status == TEXTURE_GRAPHIC_LOAD_STATUS_LOADED)
		build_texture_graphic_from_collection(graphic);
	graphic->succ = texture_graphic_list_head;
	graphic->pred = NULL;
	if (texture_graphic_list_head)
		texture_graphic_list_head->pred = graphic;
	texture_graphic_list_head = graphic;
	return graphic;
}

// FUNCTION: 0x423d00
void build_texture_graphic_from_collection(TEXTURE_GRAPHIC *graphic)
{
	TEXTURE_GRAPHIC_COLLECTION *collection = graphic->collection;
	TEXTURE_GRAPHIC_COLLECTION_ENTRY *entry = find_texture_graphic_collection_entry(collection, graphic->filename);
	unsigned char *data;

	if (!entry)
	{
#line 2760 "\modules5\graphics\pc\texgraph.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Collection %s does not contain graphic %s", collection->filename, graphic->filename);
	}
	data = collection->graphics_data;
	data += entry->offset;
	build_preconstructed_loaded_texture_graphic(graphic, data);
	graphic->load_status = TEXTURE_GRAPHIC_LOAD_STATUS_LOADED;
}
