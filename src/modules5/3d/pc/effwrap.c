/* \modules5\3d\pc\effwrap.c: effects that draw the whole screen through textures (blur and the like), each with two render targets and
   a buffer of squares, one for every combination of source, target and pass. Names are ours. Original range 0x44e0b0-0x44f772. */

#include <string.h>
#include <math.h>
#include <debug.h>
#include <maths.h>
#include <rgb.h>
#include <pshader.h>
#include <d3dwrap.h>
#include <ui_sys.h>
#include <effwrap.h>

#define MAXIMUM_FULLSCREEN_EFFECTS 5
#define NUMBER_OF_EFFECT_QUADS 15
#define NUMBER_OF_EFFECT_TARGETS 2
#define EFFECT_VERTEX_FORMAT 0x144			/* D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1 */
#define D3DUSAGE_RENDERTARGET 1
#define D3DFMT_X8R8G8B8 0x16
#define D3DFMT_INDEX16 0x65

typedef struct D3D_DEVICE D3D_DEVICE;
typedef struct D3D_BUFFER D3D_BUFFER;
typedef struct D3D_TEXTURE D3D_TEXTURE;

/* the methods this file calls */
typedef struct
{
	void *methods_0[23];
	long (__stdcall *CreateTexture)(D3D_DEVICE *device, int width, int height, int levels, int usage, int format, int pool,
		D3D_TEXTURE **texture, void *handle);
} D3D_DEVICE_VTBL;

struct D3D_DEVICE
{
	D3D_DEVICE_VTBL *lpVtbl;
};

typedef struct
{
	void *methods_0[18];
	long (__stdcall *GetSurfaceLevel)(D3D_TEXTURE *texture, unsigned int level, D3D_TEXTURE **surface);
} D3D_TEXTURE_VTBL;

struct D3D_TEXTURE
{
	D3D_TEXTURE_VTBL *lpVtbl;
};

/* known members only */
typedef struct
{
	D3D_DEVICE *device;
	int unknown_4;
	void *back_buffer;
	void *zbuffer;
	void *screen_surface;
	void *screen_zbuffer;
	void *screen_texture;
	char unknown_1c[0x8c - 0x1c];
	int non_power_of_2_textures;
} D3D_STATE;

typedef struct
{
	char unknown_0[0x1c];
	D3D_TEXTURE *texture;
} TEXTURE;

typedef struct
{
	float x;
	float y;
	float z;
	float rhw;
	RGB_COLOUR colour;
	float u;
	float v;
} EFFECT_VERTEX;

typedef struct
{
	int in_use;
	int width;
	int height;
	int texture_width;
	int texture_height;
	int blur_size;
	int unknown_18;
	unsigned char alpha;
	float u_scale;
	float v_scale;
	int type;
	int vertex_shader;
	int pixel_shader;
	int vertex_shader_data;
	D3D_TEXTURE *textures[NUMBER_OF_EFFECT_TARGETS];
	D3D_TEXTURE *surfaces[NUMBER_OF_EFFECT_TARGETS];
	D3D_BUFFER *vertices;
	D3D_BUFFER *indices;
} FULLSCREEN_EFFECT;

/* which corners and texture coordinates a square has, and where it is in the buffers */
typedef struct
{
	int uses_shaders;
	int position;
	int uv;
	int first_vertex;
	int first_index;
} EFFECT_QUAD;

typedef struct
{
	int valid;
	float x1;
	float y1;
	float x2;
	float y2;
} EFFECT_RECTANGLE;

extern D3D_STATE data_5b36f4;

extern void create_screen_target(void);
extern void add_device_functions(void (*release)(void), void (*restore)(void));
extern TEXTURE *func_4182f0(void);
extern void func_418280(TEXTURE *texture);
extern void set_vertex_declaration(int a);
extern void set_vertex_shader(int a);
extern void func_416a90(int a);
extern void force_d3d_indices(D3D_BUFFER *indices, int base_vertex);
extern void force_d3d_stream(int stream, D3D_BUFFER *vertices, int vertex_size);
extern void set_d3d_vertex_format(int vertex_format);
extern void set_d3d_texture(int stage, void *texture);
extern int set_d3d_render_state_without_flush(int state, unsigned long value);
extern void set_d3d_sampler_state_without_flush(int stage, int state, unsigned long value);
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, unsigned long value);

void release_fullscreen_effects(void);
void restore_fullscreen_effects(void);
void build_fullscreen_effect_buffers(FULLSCREEN_EFFECT_HANDLE handle);

EFFECT_QUAD effect_quads[NUMBER_OF_EFFECT_QUADS] =
{
	{0, 0, 0, 0, 0},
	{0, 0, 1, 4, 6},
	{0, 1, 0, 8, 12},
	{0, 1, 1, 12, 18},
	{0, 0, 3, 16, 24},
	{0, 0, 2, 20, 30},
	{1, 2, 0, 0, 0},
	{1, 2, 1, 4, 6},
	{1, 3, 1, 8, 12},
	{1, 4, 0, 12, 18},
	{1, 4, 1, 16, 24},
	{1, 5, 1, 20, 30},
	{1, 2, 0, 24, 36},
	{1, 2, 2, 28, 42},
	{1, 3, 2, 32, 48}
};
int fullscreen_effects_created = 0;
FULLSCREEN_EFFECT fullscreen_effects[MAXIMUM_FULLSCREEN_EFFECTS];

// FUNCTION: 0x44e0b0
void initialise_fullscreen_effects(void)
{
	memset(fullscreen_effects, 0, sizeof(fullscreen_effects));
	add_device_functions(release_fullscreen_effects, restore_fullscreen_effects);
}

// FUNCTION: 0x44e0e0
void release_fullscreen_effects(void)
{
	int i;

	for (i = 0; i < MAXIMUM_FULLSCREEN_EFFECTS; i++)
		if (fullscreen_effects[i].in_use)
		{
			release_d3d_texture(fullscreen_effects[i].textures[0]);
			release_d3d_texture(fullscreen_effects[i].textures[1]);
			release_d3d_surface(fullscreen_effects[i].surfaces[0]);
			release_d3d_surface(fullscreen_effects[i].surfaces[1]);
			fullscreen_effects[i].textures[0] = NULL;
			fullscreen_effects[i].textures[1] = NULL;
			fullscreen_effects[i].surfaces[0] = NULL;
			fullscreen_effects[i].surfaces[1] = NULL;
			release_d3d_vertex_buffer(fullscreen_effects[i].vertices);
			release_d3d_index_buffer(fullscreen_effects[i].indices);
			fullscreen_effects[i].vertices = NULL;
			fullscreen_effects[i].indices = NULL;
		}
}

// FUNCTION: 0x44e180
void restore_fullscreen_effects(void)
{
	unsigned int i;

	for (i = 0; i < MAXIMUM_FULLSCREEN_EFFECTS; i++)
		if (fullscreen_effects[i].in_use)
		{
			int width = fullscreen_effects[i].texture_width;
			int height = fullscreen_effects[i].texture_height;
			int index_length;
			FULLSCREEN_EFFECT_HANDLE handle;

			if (data_5b36f4.device->lpVtbl->CreateTexture(data_5b36f4.device, width, height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_X8R8G8B8, 0,
				&fullscreen_effects[i].textures[0], NULL) < 0)
			{
#line 373 "\modules5\3d\pc\effwrap.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Failed to create render target");
			}
			if (fullscreen_effects[i].textures[0]->lpVtbl->GetSurfaceLevel(fullscreen_effects[i].textures[0], 0, &fullscreen_effects[i].surfaces[0]) < 0)
			{
#line 379 "\modules5\3d\pc\effwrap.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Failed to get surface level for render target");
			}
			if (data_5b36f4.device->lpVtbl->CreateTexture(data_5b36f4.device, width, height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_X8R8G8B8, 0,
				&fullscreen_effects[i].textures[1], NULL) < 0)
			{
#line 385 "\modules5\3d\pc\effwrap.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Failed to create render target");
			}
			if (fullscreen_effects[i].textures[1]->lpVtbl->GetSurfaceLevel(fullscreen_effects[i].textures[1], 0, &fullscreen_effects[i].surfaces[1]) < 0)
			{
#line 391 "\modules5\3d\pc\effwrap.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Failed to get surface level for render target");
			}
			index_length = NUMBER_OF_EFFECT_QUADS * 6 * sizeof(unsigned short);
			fullscreen_effects[i].vertices = create_d3d_vertex_buffer(NUMBER_OF_EFFECT_QUADS * 4 * sizeof(EFFECT_VERTEX), 0x208, EFFECT_VERTEX_FORMAT, 0);
			if (!fullscreen_effects[i].vertices)
			{
#line 404 "\modules5\3d\pc\effwrap.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Failed to create fullscreen effect vertex buffer");
			}
			fullscreen_effects[i].indices = create_d3d_index_buffer(index_length, 8, D3DFMT_INDEX16, 1);
			if (!fullscreen_effects[i].indices)
			{
#line 410 "\modules5\3d\pc\effwrap.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Failed to create fullscreen effect index buffer");
			}
			handle.index = i;
			build_fullscreen_effect_buffers(handle);
		}
}

// FUNCTION: 0x44e3c0
void deinitialise_fullscreen_effects(void)
{
	int i;
	FULLSCREEN_EFFECT_HANDLE handle;

	for (i = 0; i < MAXIMUM_FULLSCREEN_EFFECTS; i++)
	{
		handle.index = i;
		release_fullscreen_effect(handle);
	}
}

// FUNCTION: 0x44e3f0
FULLSCREEN_EFFECT_HANDLE create_fullscreen_effect(int width, int height, int unknown_18, int blur_size, unsigned char alpha, int type)
{
	int i;
	FULLSCREEN_EFFECT_HANDLE handle;
	D3D_TEXTURE *texture;
	int texture_width;
	int texture_height;
	float u_scale;
	float v_scale;
	int index_length;

	if (!data_5b36f4.screen_surface)
		create_screen_target();
	for (i = 0; i < MAXIMUM_FULLSCREEN_EFFECTS; i++)
		if (!fullscreen_effects[i].in_use)
		{
			handle.valid = 0;
			handle.index = i;
			fullscreen_effects[handle.index].in_use = 1;
			break;
		}
	if (i == MAXIMUM_FULLSCREEN_EFFECTS)
	{
#line 498 "\modules5\3d\pc\effwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Max number of fullscreen effects reached");
	}
	if (data_5b36f4.non_power_of_2_textures)
	{
		texture_width = width;
		texture_height = height;
	}
	else
	{
		texture_width = roundup_pow2(width);
		texture_height = roundup_pow2(height);
	}
	u_scale = (float)width / (float)texture_width;
	v_scale = (float)height / (float)texture_height;
	fullscreen_effects[handle.index].width = width;
	fullscreen_effects[handle.index].height = height;
	fullscreen_effects[handle.index].texture_width = texture_width;
	fullscreen_effects[handle.index].texture_height = texture_height;
	fullscreen_effects[handle.index].unknown_18 = unknown_18;
	fullscreen_effects[handle.index].type = type;
	fullscreen_effects[handle.index].vertex_shader = -1;
	fullscreen_effects[handle.index].pixel_shader = -1;
	fullscreen_effects[handle.index].blur_size = blur_size;
	fullscreen_effects[handle.index].alpha = alpha;
	fullscreen_effects[handle.index].u_scale = u_scale;
	fullscreen_effects[handle.index].v_scale = v_scale;
	if (data_5b36f4.device->lpVtbl->CreateTexture(data_5b36f4.device, texture_width, texture_height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_X8R8G8B8, 0,
		&fullscreen_effects[handle.index].textures[0], NULL) < 0)
	{
#line 548 "\modules5\3d\pc\effwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to create render target");
	}
	texture = fullscreen_effects[handle.index].textures[0];
	if (texture->lpVtbl->GetSurfaceLevel(texture, 0, &fullscreen_effects[handle.index].surfaces[0]) < 0)
	{
#line 554 "\modules5\3d\pc\effwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to get surface level for render target");
	}
	if (data_5b36f4.device->lpVtbl->CreateTexture(data_5b36f4.device, texture_width, texture_height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_X8R8G8B8, 0,
		&fullscreen_effects[handle.index].textures[1], NULL) < 0)
	{
#line 564 "\modules5\3d\pc\effwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to create render target");
	}
	texture = fullscreen_effects[handle.index].textures[1];
	if (texture->lpVtbl->GetSurfaceLevel(texture, 0, &fullscreen_effects[handle.index].surfaces[1]) < 0)
	{
#line 570 "\modules5\3d\pc\effwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to get surface level for render target");
	}
	index_length = NUMBER_OF_EFFECT_QUADS * 6 * sizeof(unsigned short);
	fullscreen_effects[handle.index].vertices = create_d3d_vertex_buffer(NUMBER_OF_EFFECT_QUADS * 4 * sizeof(EFFECT_VERTEX), 0x208, EFFECT_VERTEX_FORMAT, 0);
	if (!fullscreen_effects[handle.index].vertices)
	{
#line 583 "\modules5\3d\pc\effwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to create fullscreen effect vertex buffer");
	}
	fullscreen_effects[handle.index].indices = create_d3d_index_buffer(index_length, 8, D3DFMT_INDEX16, 1);
	if (!fullscreen_effects[handle.index].indices)
	{
#line 589 "\modules5\3d\pc\effwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to create fullscreen effect index buffer");
	}
	build_fullscreen_effect_buffers(handle);
	handle.valid = 1;
	fullscreen_effects_created = 1;
	return handle;
}

// FUNCTION: 0x44e790
void build_fullscreen_effect_buffers(FULLSCREEN_EFFECT_HANDLE handle)
{
	EFFECT_RECTANGLE positions[6];
	EFFECT_RECTANGLE uvs[4];
	EFFECT_VERTEX *vertices;
	unsigned short *indices;
	int i;
	int number_of_vertices;
	int number_of_indices;
	int vertex;
	int uses_shaders;
	float height;
	float pixel_height;
	float width;

	vertices = lock_d3d_vertex_buffer(fullscreen_effects[handle.index].vertices, 0, 0, 0);
	if (!vertices)
	{
#line 651 "\modules5\3d\pc\effwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to lock fullscreen effect vertex buffer");
	}
	indices = lock_d3d_index_buffer(fullscreen_effects[handle.index].indices, 0, 0, 0);
	if (!indices)
	{
#line 659 "\modules5\3d\pc\effwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to lock fullscreen effect index buffer");
	}
	if (fullscreen_effects[handle.index].type == 2 || fullscreen_effects[handle.index].type == 3)
		uses_shaders = 1;
	else
		uses_shaders = 0;
	for (i = 0; i < 6; i++)
		positions[i].valid = 0;
	for (i = 0; i < 4; i++)
		uvs[i].valid = 0;
	if (uses_shaders)
	{
		float pixel_width;

		width = (float)ceil(ui_viewport.x2 - ui_viewport.x1);
		height = (float)ceil(ui_viewport.y2 - ui_viewport.y1);
		pixel_width = -1.0f;
		pixel_width /= width;
		pixel_height = 1.0f / height;
		positions[2].x1 = -1.0f + pixel_width;
		positions[2].y1 = 1.0f + pixel_height;
		positions[2].x2 = fullscreen_effects[handle.index].u_scale * 2.0f - 1.0f + pixel_width;
		positions[2].y2 = 1.0f + fullscreen_effects[handle.index].v_scale * -2.0f + pixel_height;
		positions[2].valid = 1;
		positions[3].x1 = -1.0f + pixel_width;
		positions[3].y1 = 1.0f + pixel_height;
		positions[3].x2 = 1.0f + pixel_width;
		positions[3].y2 = -1.0f + pixel_height;
		positions[3].valid = 1;
		positions[4].x1 = -1.0f + pixel_width;
		positions[4].y1 = 1.0f + pixel_height;
		positions[4].x2 = fullscreen_effects[handle.index].u_scale * 2.0f / (float)fullscreen_effects[handle.index].blur_size - 1.0f + pixel_width;
		positions[4].y2 = 1.0f + fullscreen_effects[handle.index].v_scale * -2.0f / (float)fullscreen_effects[handle.index].blur_size + pixel_height;
		positions[4].valid = 1;
		positions[5].x1 = -1.0f + pixel_width;
		positions[5].y1 = 1.0f + pixel_height;
		positions[5].x2 = 2.0f / (float)fullscreen_effects[handle.index].blur_size - 1.0f + pixel_width;
		positions[5].y2 = 1.0f + -2.0f / (float)fullscreen_effects[handle.index].blur_size + pixel_height;
		positions[5].valid = 1;
	}
	else
	{
		positions[0].x1 = -0.5f;
		positions[0].y1 = -0.5f;
		positions[0].x2 = fullscreen_effects[handle.index].width - 0.5f;
		positions[0].y2 = fullscreen_effects[handle.index].height - 0.5f;
		positions[0].valid = 1;
		positions[1].x1 = -0.5f;
		positions[1].y1 = -0.5f;
		positions[1].x2 = fullscreen_effects[handle.index].width / (float)fullscreen_effects[handle.index].blur_size - 0.5f;
		positions[1].y2 = fullscreen_effects[handle.index].height / (float)fullscreen_effects[handle.index].blur_size - 0.5f;
		positions[1].valid = 1;
	}
	uvs[0].x1 = 0.0f;
	uvs[0].y1 = 0.0f;
	uvs[0].x2 = 1.0f;
	uvs[0].y2 = 1.0f;
	uvs[0].valid = 1;
	uvs[1].x1 = 0.0f;
	uvs[1].y1 = 0.0f;
	uvs[1].x2 = fullscreen_effects[handle.index].u_scale;
	uvs[1].y2 = fullscreen_effects[handle.index].v_scale;
	uvs[1].valid = 1;
	uvs[2].x1 = 0.0f;
	uvs[2].y1 = 0.0f;
	uvs[2].x2 = fullscreen_effects[handle.index].u_scale / (float)fullscreen_effects[handle.index].blur_size;
	uvs[2].y2 = fullscreen_effects[handle.index].v_scale / (float)fullscreen_effects[handle.index].blur_size;
	uvs[2].valid = 1;
	uvs[3].x1 = 0.0f;
	uvs[3].y1 = 0.0f;
	uvs[3].x2 = 1.0f / (float)fullscreen_effects[handle.index].blur_size;
	uvs[3].y2 = 1.0f / (float)fullscreen_effects[handle.index].blur_size;
	uvs[3].valid = 1;
	number_of_vertices = 0;
	for (i = 0; i < NUMBER_OF_EFFECT_QUADS; i++)
		if (effect_quads[i].uses_shaders == uses_shaders)
		{
			vertices[number_of_vertices].x = positions[effect_quads[i].position].x2;
			vertices[number_of_vertices].y = positions[effect_quads[i].position].y1;
			vertices[number_of_vertices].z = 0.1f;
			vertices[number_of_vertices].rhw = 1.0f;
			vertices[number_of_vertices].colour.r = 0xff;
			vertices[number_of_vertices].colour.g = 0xff;
			vertices[number_of_vertices].colour.b = 0xff;
			vertices[number_of_vertices].colour.a = fullscreen_effects[handle.index].alpha;
			vertices[number_of_vertices].u = uvs[effect_quads[i].uv].x2;
			vertices[number_of_vertices].v = uvs[effect_quads[i].uv].y1;
			number_of_vertices++;
			vertices[number_of_vertices].x = positions[effect_quads[i].position].x1;
			vertices[number_of_vertices].y = positions[effect_quads[i].position].y1;
			vertices[number_of_vertices].z = 0.1f;
			vertices[number_of_vertices].rhw = 1.0f;
			vertices[number_of_vertices].colour.r = 0xff;
			vertices[number_of_vertices].colour.g = 0xff;
			vertices[number_of_vertices].colour.b = 0xff;
			vertices[number_of_vertices].colour.a = fullscreen_effects[handle.index].alpha;
			vertices[number_of_vertices].u = uvs[effect_quads[i].uv].x1;
			vertices[number_of_vertices].v = uvs[effect_quads[i].uv].y1;
			number_of_vertices++;
			vertices[number_of_vertices].x = positions[effect_quads[i].position].x1;
			vertices[number_of_vertices].y = positions[effect_quads[i].position].y2;
			vertices[number_of_vertices].z = 0.1f;
			vertices[number_of_vertices].rhw = 1.0f;
			vertices[number_of_vertices].colour.r = 0xff;
			vertices[number_of_vertices].colour.g = 0xff;
			vertices[number_of_vertices].colour.b = 0xff;
			vertices[number_of_vertices].colour.a = fullscreen_effects[handle.index].alpha;
			vertices[number_of_vertices].u = uvs[effect_quads[i].uv].x1;
			vertices[number_of_vertices].v = uvs[effect_quads[i].uv].y2;
			number_of_vertices++;
			vertices[number_of_vertices].x = positions[effect_quads[i].position].x2;
			vertices[number_of_vertices].y = positions[effect_quads[i].position].y2;
			vertices[number_of_vertices].z = 0.1f;
			vertices[number_of_vertices].rhw = 1.0f;
			vertices[number_of_vertices].colour.r = 0xff;
			vertices[number_of_vertices].colour.g = 0xff;
			vertices[number_of_vertices].colour.b = 0xff;
			vertices[number_of_vertices].colour.a = fullscreen_effects[handle.index].alpha;
			vertices[number_of_vertices].u = uvs[effect_quads[i].uv].x2;
			vertices[number_of_vertices].v = uvs[effect_quads[i].uv].y2;
			number_of_vertices++;
		}
	vertex = 0;
	number_of_indices = 0;
	for (i = 0; i < NUMBER_OF_EFFECT_QUADS; i++)
	{
		indices[number_of_indices++] = vertex;
		indices[number_of_indices++] = vertex + 1;
		indices[number_of_indices++] = vertex + 2;
		indices[number_of_indices++] = vertex;
		indices[number_of_indices++] = vertex + 2;
		indices[number_of_indices++] = vertex + 3;
		vertex += 4;
	}
	unlock_d3d_vertex_buffer(fullscreen_effects[handle.index].vertices);
	unlock_d3d_index_buffer(fullscreen_effects[handle.index].indices);
}

// FUNCTION: 0x44ede0
void release_fullscreen_effect(FULLSCREEN_EFFECT_HANDLE handle)
{
	release_d3d_texture(fullscreen_effects[handle.index].textures[0]);
	release_d3d_texture(fullscreen_effects[handle.index].textures[1]);
	release_d3d_surface(fullscreen_effects[handle.index].surfaces[0]);
	release_d3d_surface(fullscreen_effects[handle.index].surfaces[1]);
	release_d3d_vertex_buffer(fullscreen_effects[handle.index].vertices);
	release_d3d_index_buffer(fullscreen_effects[handle.index].indices);
	fullscreen_effects[handle.index].in_use = 0;
}

// FUNCTION: 0x44ee40
void set_fullscreen_effect_vertex_shader(FULLSCREEN_EFFECT_HANDLE handle, int vertex_shader, int vertex_shader_data)
{
	fullscreen_effects[handle.index].vertex_shader = vertex_shader;
	fullscreen_effects[handle.index].vertex_shader_data = vertex_shader_data;
}

// FUNCTION: 0x44ee60
void set_fullscreen_effect_pixel_shader(FULLSCREEN_EFFECT_HANDLE handle, int pixel_shader)
{
	fullscreen_effects[handle.index].pixel_shader = pixel_shader;
}

// FUNCTION: 0x44eea0
int draw_fullscreen_effect(FULLSCREEN_EFFECT_HANDLE handle, int alpha_blend, int set_states, int restore_target, int use_pixel_shader,
	int source, int target, int pass)
{
	int uses_shaders;
	int quad;
	TEXTURE *render_target;

	if (fullscreen_effects[handle.index].type == 2 || fullscreen_effects[handle.index].type == 3)
		uses_shaders = 1;
	else
		uses_shaders = 0;
	force_d3d_stream(0, fullscreen_effects[handle.index].vertices, sizeof(EFFECT_VERTEX));
	force_d3d_indices(fullscreen_effects[handle.index].indices, 0);
	switch (fullscreen_effects[handle.index].type)
	{
		case 1:
			func_416a90(1);
			set_d3d_vertex_format(EFFECT_VERTEX_FORMAT);
			set_vertex_shader(-1);
			set_pixel_shader(-1);
			break;
		case 2:
			func_416a90(2);
			set_vertex_shader(fullscreen_effects[handle.index].vertex_shader);
			set_vertex_declaration(fullscreen_effects[handle.index].vertex_shader_data);
			set_pixel_shader(-1);
			break;
		case 3:
			if (use_pixel_shader)
			{
				func_416a90(3);
				set_vertex_shader(fullscreen_effects[handle.index].vertex_shader);
				set_vertex_declaration(fullscreen_effects[handle.index].vertex_shader_data);
				set_pixel_shader(fullscreen_effects[handle.index].pixel_shader);
			}
			else
			{
				func_416a90(2);
				set_vertex_shader(fullscreen_effects[handle.index].vertex_shader);
				set_vertex_declaration(fullscreen_effects[handle.index].vertex_shader_data);
				set_pixel_shader(-1);
			}
			break;
		default:
			return 0;
	}
	if (set_states)
	{
		set_d3d_texture_stage_state_without_flush(0, 1, 4);
		set_d3d_texture_stage_state_without_flush(0, 2, 2);
		set_d3d_texture_stage_state_without_flush(0, 3, 0);
		set_d3d_texture_stage_state_without_flush(0, 4, 4);
		set_d3d_texture_stage_state_without_flush(0, 5, 2);
		set_d3d_texture_stage_state_without_flush(0, 6, 0);
		set_d3d_texture_stage_state_without_flush(1, 1, 1);
		set_d3d_texture_stage_state_without_flush(1, 4, 1);
	}
	if (pass == 0)
	{
		set_d3d_sampler_state_without_flush(0, 5, 1);
		set_d3d_sampler_state_without_flush(0, 6, 1);
		set_d3d_sampler_state_without_flush(0, 7, 0);
	}
	else
	{
		set_d3d_sampler_state_without_flush(0, 5, 2);
		set_d3d_sampler_state_without_flush(0, 6, 2);
		set_d3d_sampler_state_without_flush(0, 7, 0);
	}
	if (set_states)
	{
		set_d3d_sampler_state_without_flush(1, 5, 1);
		set_d3d_sampler_state_without_flush(1, 6, 1);
		set_d3d_sampler_state_without_flush(1, 7, 0);
		set_d3d_sampler_state_without_flush(2, 5, 1);
		set_d3d_sampler_state_without_flush(2, 6, 1);
		set_d3d_sampler_state_without_flush(2, 7, 0);
		set_d3d_sampler_state_without_flush(3, 5, 1);
		set_d3d_sampler_state_without_flush(3, 6, 1);
		set_d3d_sampler_state_without_flush(3, 7, 0);
		set_d3d_sampler_state_without_flush(0, 1, 3);
		set_d3d_sampler_state_without_flush(0, 2, 3);
	}
	set_d3d_render_state_without_flush(0x13, alpha_blend ? 5 : 2);
	set_d3d_render_state_without_flush(0x14, alpha_blend ? 6 : 1);
	set_d3d_render_state_without_flush(0x1b, alpha_blend);
	if (set_states)
	{
		set_d3d_render_state_without_flush(0x1d, 0);
		set_d3d_render_state_without_flush(0xf, 0);
		set_d3d_render_state_without_flush(0x16, 1);
		set_d3d_render_state_without_flush(0x89, 0);
		set_d3d_render_state_without_flush(0x88, 0);
	}
	switch (target)
	{
		case EFFECT_SURFACE_NONE:
			break;
		case EFFECT_SURFACE_SCREEN:
			render_target = func_4182f0();
			if (render_target)
				func_418280(render_target);
			else if (data_5b36f4.screen_surface)
			{
				if (!set_d3d_render_target(data_5b36f4.screen_surface, data_5b36f4.screen_zbuffer))
				{
#line 1100 "\modules5\3d\pc\effwrap.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Unable to SetRenderTarget to back buffer");
					return 0;
				}
			}
			else if (!set_d3d_render_target(data_5b36f4.back_buffer, data_5b36f4.zbuffer))
				return 0;
			break;
		case EFFECT_SURFACE_1:
			if (!set_d3d_render_target(fullscreen_effects[handle.index].surfaces[0], NULL))
				return 0;
			break;
		case EFFECT_SURFACE_2:
			if (!set_d3d_render_target(fullscreen_effects[handle.index].surfaces[1], NULL))
				return 0;
			break;
	}
	switch (source)
	{
		case EFFECT_SURFACE_NONE:
			break;
		case EFFECT_SURFACE_SCREEN:
			render_target = func_4182f0();
			if (render_target)
			{
				set_d3d_texture(0, render_target->texture);
				set_d3d_texture(1, render_target->texture);
				set_d3d_texture(2, render_target->texture);
				set_d3d_texture(3, render_target->texture);
			}
			else if (data_5b36f4.screen_texture)
			{
				set_d3d_texture(0, data_5b36f4.screen_texture);
				set_d3d_texture(1, data_5b36f4.screen_texture);
				set_d3d_texture(2, data_5b36f4.screen_texture);
				set_d3d_texture(3, data_5b36f4.screen_texture);
			}
			else
			{
#line 1187 "\modules5\3d\pc\effwrap.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("can't use the back buffer as a texture");
			}
			break;
		case EFFECT_SURFACE_1:
			set_d3d_texture(0, fullscreen_effects[handle.index].textures[0]);
			set_d3d_texture(1, fullscreen_effects[handle.index].textures[0]);
			set_d3d_texture(2, fullscreen_effects[handle.index].textures[0]);
			set_d3d_texture(3, fullscreen_effects[handle.index].textures[0]);
			break;
		case EFFECT_SURFACE_2:
			set_d3d_texture(0, fullscreen_effects[handle.index].textures[1]);
			set_d3d_texture(1, fullscreen_effects[handle.index].textures[1]);
			set_d3d_texture(2, fullscreen_effects[handle.index].textures[1]);
			set_d3d_texture(3, fullscreen_effects[handle.index].textures[1]);
			break;
		default:
			return 0;
	}
	if (uses_shaders)
	{
		switch (pass)
		{
			case 0:
				if (source == EFFECT_SURFACE_SCREEN)
					{
						quad = 6;
						draw_d3d_triangle_list(effect_quads[quad].first_vertex, 4, effect_quads[quad].first_index, 6);
					}
				else if (target == EFFECT_SURFACE_SCREEN)
					{
						quad = 8;
						draw_d3d_triangle_list(effect_quads[quad].first_vertex, 4, effect_quads[quad].first_index, 6);
					}
				else
					{
						quad = 7;
						draw_d3d_triangle_list(effect_quads[quad].first_vertex, 4, effect_quads[quad].first_index, 6);
					}
				break;
			case 1:
				if (source == EFFECT_SURFACE_SCREEN)
					{
						quad = 9;
						draw_d3d_triangle_list(effect_quads[quad].first_vertex, 4, effect_quads[quad].first_index, 6);
					}
				else if (target == EFFECT_SURFACE_SCREEN)
					{
						quad = 11;
						draw_d3d_triangle_list(effect_quads[quad].first_vertex, 4, effect_quads[quad].first_index, 6);
					}
				else
					{
						quad = 10;
						draw_d3d_triangle_list(effect_quads[quad].first_vertex, 4, effect_quads[quad].first_index, 6);
					}
				break;
			case 2:
				if (source == EFFECT_SURFACE_SCREEN)
					{
						quad = 12;
						draw_d3d_triangle_list(effect_quads[quad].first_vertex, 4, effect_quads[quad].first_index, 6);
					}
				else if (target == EFFECT_SURFACE_SCREEN)
					{
						quad = 14;
						draw_d3d_triangle_list(effect_quads[quad].first_vertex, 4, effect_quads[quad].first_index, 6);
					}
				else
					{
						quad = 13;
						draw_d3d_triangle_list(effect_quads[quad].first_vertex, 4, effect_quads[quad].first_index, 6);
					}
				break;
		}
	}
	else
	{
		switch (pass)
		{
			case 0:
				if (source == EFFECT_SURFACE_SCREEN)
					{
						quad = 0;
						draw_d3d_triangle_list(effect_quads[quad].first_vertex, 4, effect_quads[quad].first_index, 6);
					}
				else
					{
						quad = 1;
						draw_d3d_triangle_list(effect_quads[quad].first_vertex, 4, effect_quads[quad].first_index, 6);
					}
				break;
			case 1:
				if (source == EFFECT_SURFACE_SCREEN)
					{
						quad = 2;
						draw_d3d_triangle_list(effect_quads[quad].first_vertex, 4, effect_quads[quad].first_index, 6);
					}
				else
					{
						quad = 3;
						draw_d3d_triangle_list(effect_quads[quad].first_vertex, 4, effect_quads[quad].first_index, 6);
					}
				break;
			case 2:
				if (source == EFFECT_SURFACE_SCREEN)
					{
						quad = 4;
						draw_d3d_triangle_list(effect_quads[quad].first_vertex, 4, effect_quads[quad].first_index, 6);
					}
				else
					{
						quad = 5;
						draw_d3d_triangle_list(effect_quads[quad].first_vertex, 4, effect_quads[quad].first_index, 6);
					}
				break;
		}
	}
	set_d3d_texture(0, NULL);
	set_d3d_texture(1, NULL);
	set_d3d_texture(2, NULL);
	set_d3d_texture(3, NULL);
	if (restore_target)
	{
		render_target = func_4182f0();
		if (render_target)
			func_418280(render_target);
		else if (data_5b36f4.screen_surface)
		{
			if (!set_d3d_render_target(data_5b36f4.screen_surface, data_5b36f4.screen_zbuffer))
			{
#line 1392 "\modules5\3d\pc\effwrap.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unable to SetRenderTarget to back buffer");
				return 0;
			}
		}
		else if (!set_d3d_render_target(data_5b36f4.back_buffer, data_5b36f4.zbuffer))
			return 0;
	}
	return 1;
}

// FUNCTION: 0x44f730
void get_fullscreen_effect_surface(FULLSCREEN_EFFECT_HANDLE handle, int surface_type, void **surface, void **texture)
{
	switch (surface_type)
	{
		case EFFECT_SURFACE_1:
			*surface = fullscreen_effects[handle.index].surfaces[0];
			*texture = fullscreen_effects[handle.index].textures[0];
			break;
		case EFFECT_SURFACE_2:
			*surface = fullscreen_effects[handle.index].surfaces[1];
			*texture = fullscreen_effects[handle.index].textures[1];
			break;
	}
}
