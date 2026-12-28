/* \modules5\3d\pc\3deffect.c: the effects drawn over a finished 3d scene: heat haze, depth of field, the bloom of bright surfaces, and the
   tinted copy of the screen that the screen transitions use. TIR's 3deffect.c is the PS2 version; the names are ours where it has none.
   Original range 0x44ad50-0x44d6d6. */

#include <stddef.h>
#include <math.h>
#include <debug.h>
#include <maths.h>
#include <random.h>
#include <colour.h>
#include <vector.h>
#include <vertex.h>
#include <winsize.h>
#include <pshader.h>
#include <d3dwrap.h>
#include <effwrap.h>
#include <3deffect.h>

#define PI 3.14159265358979323846
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define RANDOM_NUMBER() (random_number_seed = random_number_seed * 1103515245 + 12345, (random_number_seed >> 16) & 0x7fff)
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

#define HAZE_SINE_STEPS 27
#define HAZE_COSINE_STEPS 35
#define HAZE_ROWS 48
#define HAZE_COLUMN_WIDTH 16
#define HAZE_VERTEX_FORMAT 0x144			/* D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1 */
#define NUMBER_OF_BLOOM_LEVELS 4
#define NUMBER_OF_BLOOM_BUFFERS 4
#define BLOOM_QUADS 9
#define BLOOM_VERTEX_FORMAT 0x4c4			/* D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_SPECULAR | D3DFVF_TEX4 */
#define BLOOM_TEXTURE_SIZE 256

/* Direct3D 9's names */
#define D3DUSAGE_RENDERTARGET 1
#define D3DUSAGE_DYNAMIC_WRITEONLY 0x208
#define D3DPT_TRIANGLESTRIP 5
#define D3DFMT_A8R8G8B8 0x15
#define D3DFMT_X8R8G8B8 0x16
#define D3DFMT_R5G6B5 0x17
#define D3DRS_ZENABLE 7
#define D3DRS_SHADEMODE 9
#define D3DRS_ZWRITEENABLE 0xe
#define D3DRS_ALPHATESTENABLE 0xf
#define D3DRS_SRCBLEND 0x13
#define D3DRS_DESTBLEND 0x14
#define D3DRS_CULLMODE 0x16
#define D3DRS_ALPHABLENDENABLE 0x1b
#define D3DRS_SPECULARENABLE 0x1d
#define D3DRS_CLIPPING 0x88
#define D3DRS_LIGHTING 0x89
#define D3DRS_EMISSIVEMATERIALSOURCE 0x94
#define D3DBLEND_ONE 2
#define D3DBLEND_SRCALPHA 5
#define D3DBLEND_INVSRCALPHA 6
#define D3DSAMP_ADDRESSU 1
#define D3DSAMP_ADDRESSV 2
#define D3DSAMP_MAGFILTER 5
#define D3DSAMP_MINFILTER 6
#define D3DSAMP_MIPFILTER 7
#define D3DTADDRESS_CLAMP 3
#define D3DTEXF_NONE 0
#define D3DTEXF_POINT 1
#define D3DTEXF_LINEAR 2
#define D3DTSS_COLOROP 1
#define D3DTSS_COLORARG1 2
#define D3DTSS_COLORARG2 3
#define D3DTSS_ALPHAOP 4
#define D3DTSS_ALPHAARG1 5
#define D3DTSS_ALPHAARG2 6
#define D3DTSS_TEXCOORDINDEX 0xb
#define D3DTSS_COLORARG0 0x1a
#define D3DTOP_DISABLE 1
#define D3DTOP_SELECTARG1 2
#define D3DTOP_SELECTARG2 3
#define D3DTOP_MODULATE 4
#define D3DTOP_BLENDDIFFUSEALPHA 0xc
#define D3DTOP_MULTIPLYADD 0x19
#define D3DTA_DIFFUSE 0
#define D3DTA_CURRENT 1
#define D3DTA_TEXTURE 2
#define D3DTA_ALPHAREPLICATE 0x20

typedef struct D3D_BUFFER D3D_BUFFER;
typedef struct D3D_TEXTURE D3D_TEXTURE;

/* the method this file calls */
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
	void *device;
	void *front_buffer;
	void *back_buffer;
	void *zbuffer;
	void *screen_surface;
	void *screen_zbuffer;
	void *screen_texture;
	char unknown_1c[0x2c - 0x1c];
	int back_buffer_alpha;
	int number_of_bits;
	char unknown_34[0x54 - 0x34];
	int pixel_shaders;
	int pixel_shaders_2;
	int hardware_transform;
	int colour_write;
	char unknown_64[0x78 - 0x64];
	int simultaneous_textures;
	char unknown_7c[0x8c - 0x7c];
	int odd_sized_textures;
} D3D_STATE;

typedef struct
{
	int format_index;
	unsigned short width;
	unsigned short height;
	char unknown_8[0x1c - 8];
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
} HAZE_VERTEX;

typedef struct
{
	float u;
	float v;
} TEXTURE_COORDINATE;

typedef struct
{
	float x;
	float y;
	float z;
	float rhw;
	RGB_COLOUR colour;
	RGB_COLOUR specular;
	TEXTURE_COORDINATE uv[4];
} BLOOM_VERTEX;

FULLSCREEN_EFFECT_HANDLE screen_effect;
int screen_target_released;
float heat_haze_sine_table[HAZE_SINE_STEPS];
int heat_haze_texture_width;
int heat_haze_texture_height;
D3D_TEXTURE *haze_render_target_texture;
D3D_TEXTURE *haze_render_target_surface;
unsigned char heat_haze_alpha;

int active_3d_effects = 0;
int disabled_3d_effects = 0;
D3D_BUFFER *heat_haze_vertices = NULL;
int heat_haze_sine_index = 0;
int heat_haze_cosine_index = 0;
float heat_haze_sine_time = 0.0f;
float heat_haze_cosine_time = 0.0f;
float heat_haze_strength = 2.0f;
float heat_haze_depth = 25.0f;
D3D_TEXTURE *depth_of_field_surface = NULL;
D3D_TEXTURE *depth_of_field_texture = NULL;
float depth_of_field_depth = 150.0f;
int bloom_enabled = 1;
int bloom_width = 0;
int bloom_height = 0;

extern D3D_STATE data_5b36f4;
extern VECTOR pixel_shader_constants[];
extern void add_device_functions(void (*release)(void), void (*restore)(void));
extern int func_4144f0(void);
extern void create_screen_target(void);
extern void release_screen_target(void);
extern void draw_frame_buffer_animation(void);
extern TEXTURE *func_4182f0(void);
extern int func_418280(TEXTURE *screen);
extern void func_418050(RGB_COLOUR colour);
extern void func_414f20(void);
extern void func_416a90(int a);
extern void set_vertex_shader(int shader);
extern void set_pixel_shader_constants(int first_constant, int number_of_constants);
extern void set_d3d_vertex_format(int vertex_format);
extern void force_d3d_stream(int stream, D3D_BUFFER *vertices, int vertex_size);
extern void set_d3d_stream(int stream, D3D_BUFFER *vertices, int vertex_size);
extern void set_d3d_indices(D3D_BUFFER *indices, int base_vertex);
extern void set_d3d_texture(int stage, void *texture);
extern int set_d3d_render_state_without_flush(int state, unsigned long value);
extern void set_d3d_sampler_state_without_flush(int stage, int state, unsigned long value);
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, unsigned long value);
extern void set_d3d_alpha_fog_zbuffer(int alpha, int fog, int zbuffer, int zbuffer_write);
extern void draw_textured_flat_polygon(VERTEX *polygon, unsigned long colour, unsigned long specular);
extern void multiply_4d_matrix_vector(VECTOR *result, VIEWPOINT *m, VECTOR *v);

D3D_TEXTURE *bloom_textures[NUMBER_OF_BLOOM_LEVELS];
D3D_TEXTURE *bloom_surfaces[NUMBER_OF_BLOOM_LEVELS];
D3D_BUFFER *bloom_vertices[NUMBER_OF_BLOOM_BUFFERS];
float heat_haze_u_offsets[HAZE_ROWS + 1];
float heat_haze_v_offsets[HAZE_ROWS + 1];
float heat_haze_cosine_table[HAZE_COSINE_STEPS];
float depth_of_field_strength;
int depth_of_field_texture_width;
int depth_of_field_texture_height;
FULLSCREEN_EFFECT_HANDLE pixel_shader_effect;
int bloom_vertex_buffer_index;

void release_3d_effect_textures(void);
void restore_3d_effect_textures(void);
void create_heat_haze_textures(void);
void release_heat_haze_textures(void);
void update_heat_haze(float delta_time);
void draw_heat_haze(void);
void create_depth_of_field_textures(void);
void release_depth_of_field_textures(void);
void draw_depth_of_field(float depth);
void create_bloom_textures(void);
void release_bloom_textures(void);
void set_bloom_quad(BLOOM_VERTEX *vertex, float width, float height, float offset, float u, float v, RGB_COLOUR colour, RGB_COLOUR specular);

// FUNCTION: 0x44ad50
void initialise_3d_special_effects_system(void)
{
	if (data_5b36f4.simultaneous_textures && data_5b36f4.hardware_transform && data_5b36f4.screen_surface)
	{
		screen_effect = create_fullscreen_effect(application_video_width, application_video_height, 0, 1, 0xff, 1);
		create_heat_haze_textures();
		create_depth_of_field_textures();
		create_bloom_textures();
		add_device_functions(release_3d_effect_textures, restore_3d_effect_textures);
	}
	else
	{
		disable_3d_effects(EFFECT_3D_HEAT_HAZE);
		disable_3d_effects(EFFECT_3D_DEPTH_OF_FIELD);
	}
}

// FUNCTION: 0x44add0
void deinitialise_3d_special_effects_system(void)
{
	release_heat_haze_textures();
	release_depth_of_field_textures();
}

/* Draws the active effects and, last, a screen transition. */
// FUNCTION: 0x44ade0
void draw_3d_special_effects(float delta_time)
{
	if (data_5b36f4.screen_surface)
	{
		if (active_3d_effects & EFFECT_3D_DEPTH_OF_FIELD)
			draw_depth_of_field(depth_of_field_depth);
		if (active_3d_effects & EFFECT_3D_HEAT_HAZE)
		{
			update_heat_haze(delta_time);
			draw_heat_haze();
		}
		draw_frame_buffer_animation();
		draw_fullscreen_effect(screen_effect, 0, 1, 0, 0, EFFECT_SURFACE_SCREEN, EFFECT_SURFACE_1, 0);
	}
}

/* Switches effects on, but not those that disable_3d_effects has disabled. */
// FUNCTION: 0x44ae50
void set_3d_effects_active(int effects)
{
	if (!data_5b36f4.simultaneous_textures || !data_5b36f4.hardware_transform)
		return;
	active_3d_effects |= effects;
	active_3d_effects &= ~disabled_3d_effects;
}

/* Switches effects off. */
// FUNCTION: 0x44ae90
void set_3d_effects_inactive(int effects)
{
	active_3d_effects &= ~effects;
}

/* Disables effects for good: the player's graphics options, or the card can't draw them. */
// FUNCTION: 0x44aeb0
void disable_3d_effects(int effects)
{
	disabled_3d_effects |= effects;
	set_3d_effects_inactive(effects);
}

// FUNCTION: 0x44aec0
void release_3d_effect_textures(void)
{
	release_heat_haze_textures();
	release_depth_of_field_textures();
	release_bloom_textures();
	if (!data_5b36f4.screen_surface && !data_5b36f4.screen_texture)
		screen_target_released = 0;
	else
	{
		screen_target_released = 1;
		release_screen_target();
	}
}

// FUNCTION: 0x44af00
void restore_3d_effect_textures(void)
{
	create_heat_haze_textures();
	create_depth_of_field_textures();
	create_bloom_textures();
	if (screen_target_released)
		create_screen_target();
	set_3d_effects_inactive(EFFECT_3D_HEAT_HAZE);
	set_3d_effects_inactive(EFFECT_3D_DEPTH_OF_FIELD);
}

// FUNCTION: 0x44af50
void create_heat_haze_textures(void)
{
	int loop;
	float angle;

	heat_haze_sine_index = 0;
	heat_haze_cosine_index = 0;
	heat_haze_sine_time = 0.0f;
	heat_haze_cosine_time = 0.0f;
	angle = 0.0f;
	for (loop = 0; loop < HAZE_SINE_STEPS; loop++)
	{
		heat_haze_sine_table[loop] = (float)sin(angle);
		angle += (float)(2.0 * PI / HAZE_SINE_STEPS);
	}
	angle = 0.0f;
	for (loop = 0; loop < HAZE_COSINE_STEPS; loop++)
	{
		heat_haze_cosine_table[loop] = (float)cos(angle);
		angle += (float)(2.0 * PI / HAZE_COSINE_STEPS);
	}
	heat_haze_vertices = create_d3d_vertex_buffer((application_video_width + HAZE_COLUMN_WIDTH - 1) / HAZE_COLUMN_WIDTH * (HAZE_ROWS + 1) * 6 * sizeof(HAZE_VERTEX),
		D3DUSAGE_DYNAMIC_WRITEONLY, HAZE_VERTEX_FORMAT, 0);
	if (data_5b36f4.odd_sized_textures)
	{
		heat_haze_texture_width = application_video_width;
		heat_haze_texture_height = application_video_height;
	}
	else
	{
		heat_haze_texture_width = roundup_pow2(application_video_width);
		heat_haze_texture_height = roundup_pow2(application_video_height);
	}
	if (!create_d3d_texture(heat_haze_texture_width, heat_haze_texture_height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_R5G6B5, 0, &haze_render_target_texture))
	{
#line 555 "\modules5\3d\pc\3deffect.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to create render target texture for special effects");
		haze_render_target_texture = NULL;
		haze_render_target_surface = NULL;
	}
	else if (haze_render_target_texture->lpVtbl->GetSurfaceLevel(haze_render_target_texture, 0, &haze_render_target_surface) < 0)
	{
		haze_render_target_texture = NULL;
		haze_render_target_surface = NULL;
	}
}

// FUNCTION: 0x44b0d0
void release_heat_haze_textures(void)
{
	if (heat_haze_vertices)
	{
		release_d3d_vertex_buffer(heat_haze_vertices);
		heat_haze_vertices = NULL;
	}
	if (haze_render_target_texture)
	{
		release_d3d_texture(haze_render_target_texture);
		haze_render_target_texture = NULL;
	}
	if (haze_render_target_surface)
	{
		release_d3d_surface(haze_render_target_surface);
		haze_render_target_surface = NULL;
	}
}

// FUNCTION: 0x44b130
void update_heat_haze(float delta_time)
{
	float steps = delta_time * 150.0f;

	heat_haze_sine_time += steps;
	heat_haze_cosine_time += steps;
	if (heat_haze_sine_time >= (float)HAZE_SINE_STEPS)
		heat_haze_sine_time = 0.0f;
	if (heat_haze_cosine_time >= (float)HAZE_COSINE_STEPS)
		heat_haze_cosine_time = 0.0f;
	heat_haze_sine_index = heat_haze_sine_time;
	heat_haze_cosine_index = heat_haze_cosine_time;
}

/* Copies the screen into a strip of squares whose texture coordinates tremble by two waves and a random part, stronger further down, and
   draws the result over the scene from heat_haze_depth on. Every instruction matches, about 60 stack slots don't: the declarations' order isn't
   the original's yet. The integer comparison of `time` and `row = 0` before the other assignments come from the code. */
// FUNCTION: 0x44b1d0
void draw_heat_haze(void)
{
	float column_width;
	VIEWPOINT projection;
	int vertex;
	float previous_x;
	float x1;
	float next_y;
	float right_y_offset;
	float y1;
	float z;
	float float_height;
	float time;
	int height;
	RGB_COLOUR specular;
	float u2;
	float row_v;
	float left_u;
	float left_v;
	float previous_y;
	int cosine_index;
	TEXTURE *screen;
	float x2;
	float x;
	float row_height;
	int columns;
	int alpha;
	RGB_COLOUR colour;
	VECTOR position;
	HAZE_VERTEX *vertices;
	float left_x_offset;
	RGB_COLOUR vertex_colour;
	int row;
	float u;
	float texture_u;
	float column_u;
	float y;
	float rhw;
	int number_x;
	float u1;
	int sine_index;
	VECTOR screen_position;
	float v1;
	float texture_v;
	float v;
	float right_v;
	float left_y_offset;
	float right_u;
	VERTEX polygon[4];
	int loop;
	float right_x_offset;
	float next_x;
	float float_width;
	int width;
	float offset;

	if (!haze_render_target_surface)
		return;
	position.x = 0.0f;
	position.y = 0.0f;
	position.z = heat_haze_depth;
	position.w = 1.0f;
	get_d3d_projection_matrix(&projection);
	multiply_4d_matrix_vector(&screen_position, &projection, &position);
	rhw = 1.0f / screen_position.w;
	screen = func_4182f0();
	set_d3d_render_state_without_flush(D3DRS_LIGHTING, 0);
	set_d3d_render_state_without_flush(D3DRS_EMISSIVEMATERIALSOURCE, 1);
	set_d3d_sampler_state_without_flush(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
	set_d3d_sampler_state_without_flush(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
	set_d3d_sampler_state_without_flush(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
	set_d3d_sampler_state_without_flush(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
	set_d3d_sampler_state_without_flush(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
	set_d3d_texture_stage_state_without_flush(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
	set_d3d_texture_stage_state_without_flush(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	set_d3d_render_state_without_flush(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
	set_d3d_render_state_without_flush(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	set_d3d_render_state_without_flush(D3DRS_ALPHATESTENABLE, 0);
	set_d3d_alpha_fog_zbuffer(0, 0, 0, 0);
	if (!set_d3d_render_target(haze_render_target_surface, NULL))
		return;
	if (screen)
		set_d3d_texture(0, screen->texture);
	else if (data_5b36f4.screen_texture)
		set_d3d_texture(0, data_5b36f4.screen_texture);
	else
	{
#line 760 "\modules5\3d\pc\3deffect.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Can't use the back buffer as a texture");
	}
	x = 0.0f;
	y = 0.0f;
	if (data_5b36f4.odd_sized_textures)
	{
		width = application_video_width;
		height = application_video_height;
	}
	else
	{
		width = roundup_pow2(application_video_width);
		height = roundup_pow2(application_video_height);
	}
	alpha = 0xbe;
	heat_haze_alpha = alpha;
	z = 0.1f;
	columns = (width + HAZE_COLUMN_WIDTH - 1) / HAZE_COLUMN_WIDTH;
	column_width = HAZE_COLUMN_WIDTH;
	row_height = (height + HAZE_ROWS - 1) / HAZE_ROWS;
	u = 0.0f;
	v = 0.0f;
	column_u = HAZE_COLUMN_WIDTH;
	row_v = row_height;
	vertex_colour = sys_col_white;
	vertex_colour.a = alpha;
	sine_index = heat_haze_sine_index;
	cosine_index = heat_haze_cosine_index;
	for (loop = 0; loop <= HAZE_ROWS; loop++)
	{
		heat_haze_u_offsets[loop] = heat_haze_sine_table[sine_index];
		heat_haze_v_offsets[loop] = heat_haze_cosine_table[sine_index];		/* the original uses the wrong index here */
		sine_index++;
		if (sine_index >= HAZE_SINE_STEPS)
			sine_index = 0;
		cosine_index++;
		if (cosine_index >= HAZE_COSINE_STEPS)
			cosine_index = 0;
	}
	vertices = lock_d3d_vertex_buffer(heat_haze_vertices, 0, 0, 1);
	vertex = 0;
	for (loop = 0; loop < columns; loop++)
	{
		x1 = x;
		y1 = y;
		u1 = u;
		v1 = v;
		for (row = 0; row <= HAZE_ROWS; row++)
		{
			time = row * 3.0f / HAZE_ROWS;
			time = time < 1.0f ? time : 1.0f;
			previous_x = heat_haze_u_offsets[row];
			number_x = RANDOM_NUMBER();		/* source uncertain (docs/uncertain-matches.md): next_y below has no such local */
			next_x = (number_x - 0x4000) / 16384.0f * 0.5f + heat_haze_sine_table[sine_index];
			left_x_offset = time * previous_x * heat_haze_strength * 0.8f;
			right_x_offset = time * next_x * heat_haze_strength * 0.8f;
			sine_index++;
			if (sine_index >= HAZE_SINE_STEPS)
				sine_index = 0;
			previous_y = heat_haze_v_offsets[row];
			next_y = (RANDOM_NUMBER() - 0x4000) / 16384.0f * 0.5f + heat_haze_cosine_table[cosine_index];
			left_y_offset = time * previous_y * heat_haze_strength * 0.8f;
			right_y_offset = time * next_y * heat_haze_strength * 0.8f;
			cosine_index++;
			if (cosine_index >= HAZE_COSINE_STEPS)
				cosine_index = 0;
			left_u = u1 + left_x_offset;
			left_v = v1 + left_y_offset;
			u2 = u1 + column_u;
			right_u = u2 + right_x_offset;
			right_v = v1 + right_y_offset;
			left_u = MAX(left_u, 0.0f);
			left_v = CLAMP(left_v, 0.0f, (float)(height - 1));
			right_u = right_u < (float)(width - 1) ? right_u : (float)(width - 1);
			right_v = CLAMP(right_v, 0.0f, (float)(height - 1));
			vertices[vertex].x = x1;
			vertices[vertex].y = y1;
			vertices[vertex].z = z;
			vertices[vertex].rhw = 0.1f;
			vertices[vertex].u = left_u / width;
			vertices[vertex].v = left_v / height;
			vertices[vertex].colour = vertex_colour;
			vertex++;
			x2 = x1 + column_width;
			vertices[vertex].x = x2;
			vertices[vertex].y = y1;
			vertices[vertex].z = z;
			vertices[vertex].rhw = 0.1f;
			vertices[vertex].u = right_u / width;
			vertices[vertex].v = right_v / height;
			vertices[vertex].colour = vertex_colour;
			vertex++;
			heat_haze_u_offsets[row] = next_x;
			heat_haze_v_offsets[row] = next_y;
			y1 += row_height;
			v1 += row_v;
		}
		x += column_width;
		u += column_u;
	}
	unlock_d3d_vertex_buffer(heat_haze_vertices);
	force_d3d_stream(0, heat_haze_vertices, sizeof(HAZE_VERTEX));
	func_416a90(1);
	set_d3d_vertex_format(HAZE_VERTEX_FORMAT);
	set_vertex_shader(-1);
	set_pixel_shader(-1);
	draw_d3d_primitives(D3DPT_TRIANGLESTRIP, 0, columns * (HAZE_ROWS + 1) * 2 - 2);
	func_414f20();
	if (screen)
		func_418280(screen);
	else if (data_5b36f4.screen_surface)
	{
		if (!set_d3d_render_target(data_5b36f4.screen_surface, data_5b36f4.screen_zbuffer))
		{
#line 969 "\modules5\3d\pc\3deffect.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to SetRenderTarget to back buffer");
			return;
		}
	}
	else if (!set_d3d_render_target(data_5b36f4.back_buffer, data_5b36f4.zbuffer))
		return;
	set_d3d_alpha_fog_zbuffer(0, 0, 0, 0);
	float_width = width;
	float_height = height;
	colour.r = 0xff;
	colour.g = 0xff;
	colour.b = 0xff;
	colour.a = 0xff;
	specular.r = 0;
	specular.g = 0;
	specular.b = 0;
	specular.a = 0xff;
	offset = -0.5f;
	polygon[0].i = offset;
	polygon[0].j = offset;
	polygon[0].q = rhw;
	polygon[0].u = 0.0f;
	polygon[0].v = 0.0f;
	polygon[0].next_vertex = &polygon[1];
	polygon[1].i = float_width + offset;
	polygon[1].j = offset;
	polygon[1].q = rhw;
	polygon[1].u = 1.0f;
	polygon[1].v = 0.0f;
	polygon[1].next_vertex = &polygon[2];
	polygon[2].i = polygon[1].i;
	polygon[2].j = float_height + offset;
	polygon[2].q = rhw;
	polygon[2].u = 1.0f;
	polygon[2].v = 1.0f;
	polygon[2].next_vertex = &polygon[3];
	polygon[3].i = offset;
	polygon[3].j = polygon[2].j;
	polygon[3].q = rhw;
	polygon[3].u = 0.0f;
	polygon[3].v = 1.0f;
	polygon[3].next_vertex = NULL;
	set_d3d_render_state_without_flush(D3DRS_ALPHABLENDENABLE, 1);
	set_d3d_render_state_without_flush(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
	set_d3d_render_state_without_flush(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_ALPHAOP, D3DTOP_BLENDDIFFUSEALPHA);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_ALPHAARG1, D3DTA_CURRENT);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_ALPHAARG2, D3DTA_CURRENT);
	set_d3d_render_state_without_flush(D3DRS_ZENABLE, 1);
	texture_u = float_width / heat_haze_texture_width;
	texture_v = float_height / heat_haze_texture_height;
	polygon[0].u = 0.0f;
	polygon[0].v = 0.0f;
	polygon[1].u = texture_u;
	polygon[1].v = 0.0f;
	polygon[2].u = texture_u;
	polygon[2].v = texture_v;
	polygon[3].u = 0.0f;
	polygon[3].v = texture_v;
	colour.a = heat_haze_alpha;
	set_d3d_texture(0, haze_render_target_texture);
	draw_textured_flat_polygon(polygon, *(unsigned long *)&colour, *(unsigned long *)&specular);
	func_414f20();
}

/* The strength of the heat haze. */
// FUNCTION: 0x44bd00
void set_heat_haze_strength(float strength)
{
	heat_haze_strength = strength;
}

/* The distance behind which the heat haze is seen. */
// FUNCTION: 0x44bd10
void set_heat_haze_depth(float depth)
{
	heat_haze_depth = depth;
}

// FUNCTION: 0x44bd20
void create_depth_of_field_textures(void)
{
	int format;

	if (data_5b36f4.odd_sized_textures)
	{
		depth_of_field_texture_width = application_video_width / 2;
		depth_of_field_texture_height = application_video_height / 2;
	}
	else
	{
		depth_of_field_texture_width = roundup_pow2(application_video_width / 2);
		depth_of_field_texture_height = roundup_pow2(application_video_height / 2);
	}
	format = D3DFMT_R5G6B5;
	if (data_5b36f4.number_of_bits > 16)
		format = D3DFMT_X8R8G8B8;
	if (!create_d3d_texture(depth_of_field_texture_width, depth_of_field_texture_height, 1, D3DUSAGE_RENDERTARGET, format, 0, &depth_of_field_texture))
	{
		depth_of_field_texture = NULL;
		depth_of_field_surface = NULL;
	}
	else if (depth_of_field_texture->lpVtbl->GetSurfaceLevel(depth_of_field_texture, 0, &depth_of_field_surface) < 0)
	{
		depth_of_field_texture = NULL;
		depth_of_field_surface = NULL;
	}
}

// FUNCTION: 0x44bde0
void release_depth_of_field_textures(void)
{
	if (depth_of_field_texture)
	{
		release_d3d_texture(depth_of_field_texture);
		depth_of_field_texture = NULL;
	}
	if (depth_of_field_surface)
	{
		release_d3d_surface(depth_of_field_surface);
		depth_of_field_surface = NULL;
	}
}

/* The strength of the depth of field; the parameter isn't used. */
// FUNCTION: 0x44be30
void set_depth_of_field_strength(float strength)
{
	depth_of_field_strength = 1.0f;
}

/* The distance from which the picture is blurred; the parameter isn't used. */
// FUNCTION: 0x44be50
void set_depth_of_field_depth(float depth)
{
	depth_of_field_depth = 30.0f;
}

// FUNCTION: 0x44be70
void draw_depth_of_field(float depth)
{
	VERTEX polygon[4];
	VIEWPOINT projection;
	VECTOR screen_position;
	VECTOR position;
	RGB_COLOUR colour;
	RGB_COLOUR specular;
	TEXTURE *screen;
	float width;
	float height;
	float half_width;
	float half_height;
	float rhw;
	float offset;
	float u;
	float v;

	if (!depth_of_field_surface)
		return;
	screen = func_4182f0();
	position.x = 0.0f;
	position.y = 0.0f;
	position.z = depth;
	position.w = 1.0f;
	get_d3d_projection_matrix(&projection);
	multiply_4d_matrix_vector(&screen_position, &projection, &position);
	rhw = 1.0f / screen_position.w;
	if (screen)
	{
		width = screen->width;
		height = screen->height;
	}
	else if (data_5b36f4.odd_sized_textures)
	{
		width = application_video_width;
		height = application_video_height;
	}
	else
	{
		width = roundup_pow2(application_video_width);
		height = roundup_pow2(application_video_height);
	}
	if (!set_d3d_render_target(depth_of_field_surface, NULL))
	{
#line 1296 "\modules5\3d\pc\3deffect.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to SetRenderTarget to effects render target surface");
		return;
	}
	colour.r = 0xff;
	colour.g = 0xff;
	colour.b = 0xff;
	colour.a = 0xff;
	specular.r = 0;
	specular.g = 0;
	specular.b = 0;
	specular.a = 0xff;
	offset = -0.5f;
	half_width = width * 0.5f;
	half_height = height * 0.5f;
	polygon[0].i = offset;
	polygon[0].j = offset;
	polygon[0].q = rhw;
	polygon[0].u = 0.0f;
	polygon[0].v = 0.0f;
	polygon[0].next_vertex = &polygon[1];
	polygon[1].i = half_width + offset;
	polygon[1].j = offset;
	polygon[1].q = rhw;
	polygon[1].u = 1.0f;
	polygon[1].v = 0.0f;
	polygon[1].next_vertex = &polygon[2];
	polygon[2].i = polygon[1].i;
	polygon[2].j = half_height + offset;
	polygon[2].q = rhw;
	polygon[2].u = 1.0f;
	polygon[2].v = 1.0f;
	polygon[2].next_vertex = &polygon[3];
	polygon[3].i = offset;
	polygon[3].j = polygon[2].j;
	polygon[3].q = rhw;
	polygon[3].u = 0.0f;
	polygon[3].v = 1.0f;
	polygon[3].next_vertex = NULL;
	if (screen)
		set_d3d_texture(0, screen->texture);
	else if (data_5b36f4.screen_texture)
		set_d3d_texture(0, data_5b36f4.screen_texture);
	else
	{
		set_d3d_render_target(data_5b36f4.back_buffer, data_5b36f4.zbuffer);
		return;
	}
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
	set_d3d_texture_stage_state_without_flush(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
	set_d3d_texture_stage_state_without_flush(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	set_d3d_sampler_state_without_flush(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
	set_d3d_sampler_state_without_flush(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
	set_d3d_sampler_state_without_flush(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
	set_d3d_sampler_state_without_flush(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
	set_d3d_sampler_state_without_flush(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
	set_d3d_render_state_without_flush(D3DRS_ALPHATESTENABLE, 0);
	set_d3d_alpha_fog_zbuffer(0, 0, 0, 0);
	set_d3d_render_state_without_flush(D3DRS_ALPHATESTENABLE, 0);
	set_d3d_render_state_without_flush(D3DRS_SPECULARENABLE, 0);
	draw_textured_flat_polygon(polygon, *(unsigned long *)&colour, *(unsigned long *)&specular);
	func_414f20();
	if (screen)
		func_418280(screen);
	else if (data_5b36f4.screen_surface)
	{
		if (!set_d3d_render_target(data_5b36f4.screen_surface, data_5b36f4.screen_zbuffer))
		{
#line 1425 "\modules5\3d\pc\3deffect.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to SetRenderTarget to back buffer");
			return;
		}
	}
	else if (!set_d3d_render_target(data_5b36f4.back_buffer, data_5b36f4.zbuffer))
		return;
	polygon[1].i = width + offset;
	polygon[2].i = polygon[1].i;
	polygon[2].j = height + offset;
	polygon[3].j = polygon[2].j;
	u = width * 0.5f / depth_of_field_texture_width;
	v = height * 0.5f / depth_of_field_texture_height;
	polygon[0].u = 0.0f;
	polygon[0].v = 0.0f;
	polygon[1].u = u;
	polygon[1].v = 0.0f;
	polygon[2].u = u;
	polygon[2].v = v;
	polygon[3].u = 0.0f;
	polygon[3].v = v;
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_ALPHAOP, D3DTOP_BLENDDIFFUSEALPHA);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_ALPHAARG1, D3DTA_CURRENT);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_ALPHAARG2, D3DTA_CURRENT);
	set_d3d_texture_stage_state_without_flush(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
	set_d3d_texture_stage_state_without_flush(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	set_d3d_alpha_fog_zbuffer(0, 0, 1, 1);
	set_d3d_texture(0, depth_of_field_texture);
	if (screen)
		colour.a = 0xff;
	else
		colour.a = 0x96;
	draw_textured_flat_polygon(polygon, *(unsigned long *)&colour, *(unsigned long *)&specular);
	func_414f20();
	polygon[0].x += 0.2f;
	polygon[1].x += 0.2f;
	polygon[2].x += 0.2f;
	polygon[3].x += 0.2f;
	polygon[0].y += 0.2f;
	polygon[1].y += 0.2f;
	polygon[2].y += 0.2f;
	polygon[3].y += 0.2f;
	draw_textured_flat_polygon(polygon, *(unsigned long *)&colour, *(unsigned long *)&specular);
	func_414f20();
	set_d3d_render_state_without_flush(D3DRS_ALPHATESTENABLE, 1);
}

/* A full screen effect with a pixel shader. Nothing calls it. */
// FUNCTION: 0x44c490
void create_shader_effect(void)
{
	if (data_5b36f4.pixel_shaders && data_5b36f4.odd_sized_textures)
	{
		pixel_shader_effect = create_fullscreen_effect(640, 480, 1, 4, 0x80, 3);
		set_fullscreen_effect_vertex_shader(pixel_shader_effect, 14, 6);
		set_fullscreen_effect_pixel_shader(pixel_shader_effect, 0);
		pixel_shader_constants[2].x = 0.0f;
		pixel_shader_constants[2].y = 0.0f;
		pixel_shader_constants[2].z = 0.0f;
		pixel_shader_constants[2].w = 1.0f;
		set_pixel_shader_constants(2, 1);
		pixel_shader_constants[3].x = 0.25f;
		pixel_shader_constants[3].y = 0.25f;
		pixel_shader_constants[3].z = 0.25f;
		pixel_shader_constants[3].w = 1.0f;
		set_pixel_shader_constants(3, 1);
	}
}

// FUNCTION: 0x44c550
void draw_shader_effect(float strength)
{
}

/* Draws the screen on itself in a colour. Without rectangles it stays as it is; `source` is the part that is stretched over the whole
   screen, `offset` where the whole picture is drawn, `destination` a part that is drawn in its own place. */
// FUNCTION: 0x44c560
void draw_screen_copy(SCREEN_RECTANGLE *source, SCREEN_RECTANGLE *offset, SCREEN_RECTANGLE *destination, RGB_COLOUR colour)
{
	float u1;
	RGB_COLOUR specular;
	float y2;
	float width;
	TEXTURE *screen;
	void *surface;
	float v1;
	int alpha_blend = colour.a < 0xff;
	float y1;
	float x2;
	float x1;
	void *texture;
	float v2;
	float u2;
	float rhw;
	float height;
	VERTEX polygon[4];

	get_fullscreen_effect_surface(screen_effect, EFFECT_SURFACE_1, &surface, &texture);
	screen = func_4182f0();
	if (screen)
	{
		width = screen->width;
		height = screen->height;
	}
	else if (data_5b36f4.odd_sized_textures)
	{
		width = application_video_width;
		height = application_video_height;
	}
	else
	{
		width = roundup_pow2(application_video_width);
		height = roundup_pow2(application_video_height);
	}
	rhw = 0.1f;
	if (source)
	{
		u1 = source->x1 * (1.0f / width);
		v1 = source->y1 * (1.0f / height);
		u2 = source->x2 * (1.0f / width);
		v2 = source->y2 * (1.0f / height);
	}
	else
	{
		u1 = 0.0f;
		v1 = 0.0f;
		u2 = 1.0f;
		v2 = 1.0f;
	}
	if (offset)
	{
		x1 = offset->x1;
		y1 = offset->y1;
		x2 = offset->x2;
		y2 = offset->y2;
	}
	else
	{
		x1 = 0.0f;
		y1 = 0.0f;
		x2 = width;
		y2 = height;
	}
	if (destination)
	{
		x1 = destination->x1;
		x2 = destination->x2;
		y1 = destination->y1;
		y2 = destination->y2;
		u1 = x1 * (1.0f / width);
		u2 = x2 * (1.0f / width);
		v1 = y1 * (1.0f / height);
		v2 = y2 * (1.0f / height);
	}
	specular.r = 0;
	specular.g = 0;
	specular.b = 0;
	specular.a = 0xff;
	polygon[0].i = x1 + -0.5f;
	polygon[0].j = y1 + -0.5f;
	polygon[0].q = rhw;
	polygon[0].u = u1;
	polygon[0].v = v1;
	polygon[0].next_vertex = &polygon[1];
	polygon[1].i = x2 + -0.5f;
	polygon[1].j = polygon[0].j;
	polygon[1].q = rhw;
	polygon[1].u = u2;
	polygon[1].v = v1;
	polygon[1].next_vertex = &polygon[2];
	polygon[2].i = polygon[1].i;
	polygon[2].j = y2 + -0.5f;
	polygon[2].q = rhw;
	polygon[2].u = u2;
	polygon[2].v = v2;
	polygon[2].next_vertex = &polygon[3];
	polygon[3].i = polygon[0].i;
	polygon[3].j = polygon[2].j;
	polygon[3].q = rhw;
	polygon[3].u = u1;
	polygon[3].v = v2;
	polygon[3].next_vertex = NULL;
	if (screen)
		set_d3d_texture(0, screen->texture);
	else if (data_5b36f4.screen_texture)
		set_d3d_texture(0, data_5b36f4.screen_texture);
	else
	{
#line 1844 "\modules5\3d\pc\3deffect.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Can't use the back buffer as a texture");
	}
	if (!set_d3d_render_target(surface, NULL))
	{
#line 1854 "\modules5\3d\pc\3deffect.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to set render target");
	}
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
	set_d3d_texture_stage_state_without_flush(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
	set_d3d_texture_stage_state_without_flush(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	set_d3d_sampler_state_without_flush(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
	set_d3d_sampler_state_without_flush(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
	set_d3d_sampler_state_without_flush(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
	set_d3d_sampler_state_without_flush(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
	set_d3d_sampler_state_without_flush(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
	set_d3d_render_state_without_flush(D3DRS_ALPHATESTENABLE, 0);
	set_d3d_alpha_fog_zbuffer(alpha_blend, 0, 0, 0);
	set_d3d_render_state_without_flush(D3DRS_ALPHATESTENABLE, 0);
	set_d3d_render_state_without_flush(D3DRS_SPECULARENABLE, 0);
	draw_textured_flat_polygon(polygon, *(unsigned long *)&colour, *(unsigned long *)&specular);
	func_414f20();
	draw_fullscreen_effect(screen_effect, 0, 1, 1, 0, EFFECT_SURFACE_1, EFFECT_SURFACE_SCREEN, 0);
}

/* Clears the copy of the screen that draw_screen_copy draws with. */
// FUNCTION: 0x44c990
void clear_screen_copy(RGB_COLOUR colour)
{
	void *surface;
	void *texture;
	TEXTURE *screen;

	get_fullscreen_effect_surface(screen_effect, EFFECT_SURFACE_1, &surface, &texture);
	if (!set_d3d_render_target(surface, NULL))
	{
#line 1923 "\modules5\3d\pc\3deffect.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to set render target");
	}
	func_418050(colour);
	screen = func_4182f0();
	if (screen)
		func_418280(screen);
	else if (data_5b36f4.screen_surface)
	{
		if (!set_d3d_render_target(data_5b36f4.screen_surface, data_5b36f4.screen_zbuffer))
		{
#line 1948 "\modules5\3d\pc\3deffect.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to SetRenderTarget to back buffer");
		}
	}
	else
		set_d3d_render_target(data_5b36f4.back_buffer, data_5b36f4.zbuffer);
}

/* Switches the bloom on; it takes effect when the textures are created. */
// FUNCTION: 0x44ca60
void enable_bloom(void)
{
	bloom_enabled = 1;
}

/* Switches the bloom off. */
// FUNCTION: 0x44ca70
void disable_bloom(void)
{
	bloom_enabled = 0;
}

// FUNCTION: 0x44ca80
void create_bloom_textures(void)
{
	if (!bloom_enabled || !data_5b36f4.back_buffer_alpha || !data_5b36f4.colour_write)
		return;
	switch (func_4144f0())
	{
		int level;

		case 3:
		case 4:
			bloom_enabled = 1;
			bloom_width = BLOOM_TEXTURE_SIZE;
			bloom_height = BLOOM_TEXTURE_SIZE;
			for (level = 0; level < NUMBER_OF_BLOOM_LEVELS; level++)
			{
				int width = bloom_width >> level;
				int height = bloom_height >> level;

				if (!create_d3d_texture(width, height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, 0, &bloom_textures[level]))
				{
#line 2044 "\modules5\3d\pc\3deffect.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Failed to create render target texture for specular bloom effect");
				}
				else
					bloom_textures[level]->lpVtbl->GetSurfaceLevel(bloom_textures[level], 0, &bloom_surfaces[level]);
			}
			bloom_vertex_buffer_index = 0;
			for (level = 0; level < NUMBER_OF_BLOOM_BUFFERS; level++)
				bloom_vertices[level] = create_d3d_vertex_buffer(BLOOM_QUADS * 4 * sizeof(BLOOM_VERTEX), D3DUSAGE_DYNAMIC_WRITEONLY, BLOOM_VERTEX_FORMAT, 0);
			break;
		default:
			bloom_enabled = 0;
			break;
	}
}

// FUNCTION: 0x44cbc0
void release_bloom_textures(void)
{
	if (bloom_enabled)
	{
		int level;

		for (level = 0; level < NUMBER_OF_BLOOM_LEVELS; level++)
		{
			if (bloom_textures[level])
			{
				release_d3d_texture(bloom_textures[level]);
				bloom_textures[level] = NULL;
			}
			if (bloom_surfaces[level])
			{
				release_d3d_surface(bloom_surfaces[level]);
				bloom_surfaces[level] = NULL;
			}
		}
		for (level = 0; level < NUMBER_OF_BLOOM_BUFFERS; level++)
			if (bloom_vertices[level])
			{
				release_d3d_vertex_buffer(bloom_vertices[level]);
				bloom_vertices[level] = NULL;
			}
	}
}

/* The bloom of bright surfaces: the picture, scaled by its alpha, is made smaller in four steps and added up again on the way back. */
// FUNCTION: 0x44cc40
void draw_bloom(RGB_COLOUR bloom_colour)
{
	int last_quad;
	RGB_COLOUR colour;
	TEXTURE *screen;
	int up_quads[NUMBER_OF_BLOOM_LEVELS];
	RGB_COLOUR specular;
	float target_width;
	int level;
	float target_height;
	float height;
	BLOOM_VERTEX *vertices;
	float source_height;
	int down_quads[NUMBER_OF_BLOOM_LEVELS];
	float width;
	float u;
	int vertex;
	float v;
	float source_width;
	int stage;

	screen = func_4182f0();
	if (!bloom_enabled || !bloom_surfaces[0] || (!screen && !data_5b36f4.screen_texture))
		return;
	if (screen)
	{
		width = screen->width;
		height = screen->height;
	}
	else if (data_5b36f4.odd_sized_textures)
	{
		width = application_video_width;
		height = application_video_height;
	}
	else
	{
		width = roundup_pow2(application_video_width);
		height = roundup_pow2(application_video_height);
	}
	vertices = lock_d3d_vertex_buffer(bloom_vertices[bloom_vertex_buffer_index], 0, 0, 1);
	vertex = 0;
	for (level = 0; level < NUMBER_OF_BLOOM_LEVELS; level++)
	{
		if (level == 0)
		{
			source_width = width;
			source_height = height;
		}
		else
		{
			source_width = bloom_width >> (level - 1);
			source_height = bloom_height >> (level - 1);
		}
		u = 1.0f / source_width;
		target_width = bloom_width >> level;
		v = 1.0f / source_height;
		target_height = bloom_height >> level;
		colour.r = 0x40;
		colour.g = 0x40;
		colour.b = 0x40;
		colour.a = 0xc0;
		specular.r = 0;
		specular.g = 0;
		specular.b = 0;
		specular.a = 0xff;
		down_quads[level] = vertex;
		set_bloom_quad(&vertices[vertex], target_width, target_height, -0.5f, u, v, colour, specular);
		vertex += 4;
	}
	for (level = NUMBER_OF_BLOOM_LEVELS - 1; level > 0; level--)
	{
		source_width = bloom_width >> level;
		source_height = bloom_height >> level;
		u = 0.5f / source_width;
		v = 0.5f / source_height;
		target_width = bloom_width >> (level - 1);
		target_height = bloom_height >> (level - 1);
		colour.r = 0x38;
		colour.g = 0x38;
		colour.b = 0x38;
		colour.a = 0x30;
		specular.r = 0;
		specular.g = 0;
		specular.b = 0;
		specular.a = 0xff;
		up_quads[level] = vertex;
		set_bloom_quad(&vertices[vertex], target_width, target_height, -0.5f, u, v, colour, specular);
		vertex += 4;
	}
	colour.r = bloom_colour.r;
	colour.g = bloom_colour.g;
	colour.b = bloom_colour.b;
	colour.a = 0xff;
	specular.r = 0;
	specular.g = 0;
	specular.b = 0;
	specular.a = 0xff;
	last_quad = vertex;
	set_bloom_quad(&vertices[last_quad], width, height, -0.5f, 0.0f, 0.0f, colour, specular);
	unlock_d3d_vertex_buffer(bloom_vertices[bloom_vertex_buffer_index]);
	set_d3d_render_state_without_flush(D3DRS_LIGHTING, 0);
	set_d3d_render_state_without_flush(D3DRS_CLIPPING, 0);
	set_d3d_render_state_without_flush(D3DRS_SHADEMODE, 2);
	set_d3d_render_state_without_flush(D3DRS_CULLMODE, 1);
	set_d3d_render_state_without_flush(D3DRS_ZENABLE, 0);
	set_d3d_render_state_without_flush(D3DRS_ZWRITEENABLE, 0);
	set_d3d_render_state_without_flush(D3DRS_SPECULARENABLE, 0);
	set_d3d_render_state_without_flush(D3DRS_ALPHATESTENABLE, 0);
	set_d3d_stream(0, bloom_vertices[bloom_vertex_buffer_index], sizeof(BLOOM_VERTEX));
	set_d3d_indices(NULL, 0);
	func_416a90(1);
	set_d3d_vertex_format(BLOOM_VERTEX_FORMAT);
	set_vertex_shader(-1);
	set_pixel_shader(-1);
	set_d3d_render_state_without_flush(D3DRS_ALPHABLENDENABLE, 0);
	for (level = 0; level < NUMBER_OF_BLOOM_LEVELS; level++)
	{
		if (level == 0)
		{
			if (screen)
			{
				set_d3d_texture(0, screen->texture);
				set_d3d_texture(1, screen->texture);
				set_d3d_texture(2, screen->texture);
				set_d3d_texture(3, screen->texture);
			}
			else
			{
				set_d3d_texture(0, data_5b36f4.screen_texture);
				set_d3d_texture(1, data_5b36f4.screen_texture);
				set_d3d_texture(2, data_5b36f4.screen_texture);
				set_d3d_texture(3, data_5b36f4.screen_texture);
			}
		}
		else
		{
			set_d3d_texture(0, bloom_textures[level - 1]);
			set_d3d_texture(1, bloom_textures[level - 1]);
			set_d3d_texture(2, bloom_textures[level - 1]);
			set_d3d_texture(3, bloom_textures[level - 1]);
		}
		if (!set_d3d_render_target(bloom_surfaces[level], NULL))
		{
#line 2361 "\modules5\3d\pc\3deffect.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to SetRenderTarget to effects render target surface");
			return;
		}
		for (stage = 0; stage < 4; stage++)
		{
			set_d3d_texture_stage_state_without_flush(stage, D3DTSS_TEXCOORDINDEX, stage);
			if (level == 0)
				set_d3d_texture_stage_state_without_flush(stage, D3DTSS_COLORARG1, D3DTA_TEXTURE | D3DTA_ALPHAREPLICATE);
			else
				set_d3d_texture_stage_state_without_flush(stage, D3DTSS_COLORARG1, D3DTA_TEXTURE);
			set_d3d_texture_stage_state_without_flush(stage, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
			set_d3d_texture_stage_state_without_flush(stage, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
			set_d3d_texture_stage_state_without_flush(stage, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
			set_d3d_texture_stage_state_without_flush(stage, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
			if (stage == 0)
				set_d3d_texture_stage_state_without_flush(stage, D3DTSS_COLOROP, D3DTOP_MODULATE);
			else
			{
				set_d3d_texture_stage_state_without_flush(stage, D3DTSS_COLOROP, D3DTOP_MULTIPLYADD);
				set_d3d_texture_stage_state_without_flush(stage, D3DTSS_COLORARG0, D3DTA_CURRENT);
			}
			set_d3d_sampler_state_without_flush(stage, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
			set_d3d_sampler_state_without_flush(stage, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
			set_d3d_sampler_state_without_flush(stage, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
			set_d3d_sampler_state_without_flush(stage, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
			set_d3d_sampler_state_without_flush(stage, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
		}
		set_d3d_texture_stage_state_without_flush(4, D3DTSS_COLOROP, D3DTOP_DISABLE);
		set_d3d_texture_stage_state_without_flush(4, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
		draw_d3d_primitives(D3DPT_TRIANGLESTRIP, down_quads[level], 2);
	}
	set_d3d_render_state_without_flush(D3DRS_ALPHABLENDENABLE, 1);
	set_d3d_render_state_without_flush(D3DRS_SRCBLEND, D3DBLEND_ONE);
	set_d3d_render_state_without_flush(D3DRS_DESTBLEND, D3DBLEND_SRCALPHA);
	for (level = NUMBER_OF_BLOOM_LEVELS - 1; level > 0; level--)
	{
		set_d3d_texture(0, bloom_textures[level]);
		set_d3d_texture(1, bloom_textures[level]);
		set_d3d_texture(2, bloom_textures[level]);
		set_d3d_texture(3, bloom_textures[level]);
		if (!set_d3d_render_target(bloom_surfaces[level - 1], NULL))
		{
#line 2441 "\modules5\3d\pc\3deffect.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to SetRenderTarget to effects render target surface");
			return;
		}
		for (stage = 0; stage < 4; stage++)
		{
			set_d3d_texture_stage_state_without_flush(stage, D3DTSS_TEXCOORDINDEX, stage);
			set_d3d_texture_stage_state_without_flush(stage, D3DTSS_COLORARG0, D3DTA_CURRENT);
			set_d3d_texture_stage_state_without_flush(stage, D3DTSS_COLORARG1, D3DTA_TEXTURE);
			set_d3d_texture_stage_state_without_flush(stage, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
			set_d3d_texture_stage_state_without_flush(stage, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
			set_d3d_texture_stage_state_without_flush(stage, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
			set_d3d_texture_stage_state_without_flush(stage, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
			if (stage == 0)
				set_d3d_texture_stage_state_without_flush(stage, D3DTSS_COLOROP, D3DTOP_MODULATE);
			else
				set_d3d_texture_stage_state_without_flush(stage, D3DTSS_COLOROP, D3DTOP_MULTIPLYADD);
			set_d3d_sampler_state_without_flush(stage, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
			set_d3d_sampler_state_without_flush(stage, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
			set_d3d_sampler_state_without_flush(stage, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
			set_d3d_sampler_state_without_flush(stage, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
			set_d3d_sampler_state_without_flush(stage, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
		}
		set_d3d_texture_stage_state_without_flush(4, D3DTSS_COLOROP, D3DTOP_DISABLE);
		set_d3d_texture_stage_state_without_flush(4, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
		draw_d3d_primitives(D3DPT_TRIANGLESTRIP, up_quads[level], 2);
	}
	if (screen)
		func_418280(screen);
	else if (data_5b36f4.screen_surface)
	{
		if (!set_d3d_render_target(data_5b36f4.screen_surface, data_5b36f4.screen_zbuffer))
		{
#line 2502 "\modules5\3d\pc\3deffect.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to SetRenderTarget to back buffer");
			return;
		}
	}
	else if (!set_d3d_render_target(data_5b36f4.back_buffer, data_5b36f4.zbuffer))
		return;
	set_d3d_texture(0, bloom_textures[0]);
	set_d3d_texture(1, NULL);
	set_d3d_texture(2, NULL);
	set_d3d_texture(3, NULL);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
	set_d3d_texture_stage_state_without_flush(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
	set_d3d_texture_stage_state_without_flush(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	set_d3d_render_state_without_flush(D3DRS_ALPHABLENDENABLE, 1);
	set_d3d_render_state_without_flush(D3DRS_SRCBLEND, D3DBLEND_ONE);
	set_d3d_render_state_without_flush(D3DRS_DESTBLEND, D3DBLEND_ONE);
	draw_d3d_primitives(D3DPT_TRIANGLESTRIP, last_quad, 2);
	set_d3d_render_state_without_flush(D3DRS_ALPHATESTENABLE, 1);
	set_d3d_render_state_without_flush(D3DRS_ALPHABLENDENABLE, 0);
	set_d3d_texture(0, NULL);
	bloom_vertex_buffer_index++;
	while (bloom_vertex_buffer_index >= NUMBER_OF_BLOOM_BUFFERS)
		bloom_vertex_buffer_index -= NUMBER_OF_BLOOM_BUFFERS;
}

/* A square over the whole target, with the four texture coordinates one step (u, v) away from each corner. */
// FUNCTION: 0x44d5d0
void set_bloom_quad(BLOOM_VERTEX *vertex, float width, float height, float offset, float u, float v, RGB_COLOUR colour, RGB_COLOUR specular)
{
	int loop;
	float top_v;
	float y2;
	float y1;
	float x1 = offset;
	float left_u;
	float x2;
	float right_u;

	y1 = offset;
	x2 = width + offset;
	y2 = height + offset;
	top_v = 1.0f - v;
	left_u = 1.0f - u;
	right_u = 1.0f + u;
	for (loop = 0; loop < 4; loop++, vertex++)
	{
		float negative;

		vertex->z = 10.0f;
		vertex->rhw = 0.1f;
		vertex->colour = colour;
		vertex->specular = specular;
		if (loop & 1)
		{
			vertex->x = x2;
			vertex->uv[0].u = left_u;
			vertex->uv[1].u = right_u;
			vertex->uv[2].u = left_u;
			vertex->uv[3].u = right_u;
		}
		else
		{
			vertex->x = x1;
			negative = -u;
			vertex->uv[0].u = negative;
			vertex->uv[1].u = u;
			vertex->uv[2].u = negative;
			vertex->uv[3].u = u;
		}
		if (loop & 2)
		{
			vertex->y = y2;
			vertex->uv[0].v = top_v;
			vertex->uv[1].v = top_v;
			vertex->uv[2].v = 1.0f + v;
			vertex->uv[3].v = 1.0f + v;
		}
		else
		{
			vertex->y = y1;
			negative = -v;
			vertex->uv[0].v = negative;
			vertex->uv[1].v = negative;
			vertex->uv[2].v = v;
			vertex->uv[3].v = v;
		}
	}
}
