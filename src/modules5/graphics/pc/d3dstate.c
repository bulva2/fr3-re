/* \modules5\graphics\pc\d3dstate.c: the render states, textures and materials of the Direct3D device. Setting one that already has
   the value is skipped; before a change the buffered triangles, points and lines are drawn. File name and some function names from FR2,
   the rest is ours. Original range 0x4154b0-0x416a96. */

#include <stddef.h>
#include <rgb.h>
#include <d3dvert.h>
#include <d3dwrap.h>
#include <pshader.h>
#include <d3dinfo.h>

#define NO_LIMIT -999
#define MAXIMUM_TEXTURE_STAGES 8
#define MAXIMUM_STREAMS 8
#define MAXIMUM_LIGHTS 8
#define D3D_VERTEX_FORMAT 0x142			/* XYZ, diffuse, one texture coordinate pair */
#define D3DCOLOR_ARGB(a, r, g, b) ((unsigned long)((((a) & 0xff) << 24) | (((r) & 0xff) << 16) | (((g) & 0xff) << 8) | ((b) & 0xff)))

typedef enum
{
	D3DRS_ZENABLE = 7,
	D3DRS_FILLMODE = 8,
	D3DRS_SHADEMODE = 9,
	D3DRS_ZWRITEENABLE = 0xe,
	D3DRS_ALPHATESTENABLE = 0xf,
	D3DRS_LASTPIXEL = 0x10,
	D3DRS_SRCBLEND = 0x13,
	D3DRS_DESTBLEND = 0x14,
	D3DRS_CULLMODE = 0x16,
	D3DRS_ZFUNC = 0x17,
	D3DRS_ALPHAREF = 0x18,
	D3DRS_ALPHAFUNC = 0x19,
	D3DRS_DITHERENABLE = 0x1a,
	D3DRS_ALPHABLENDENABLE = 0x1b,
	D3DRS_FOGENABLE = 0x1c,
	D3DRS_SPECULARENABLE = 0x1d,
	D3DRS_FOGCOLOR = 0x22,
	D3DRS_FOGTABLEMODE = 0x23,
	D3DRS_FOGSTART = 0x24,
	D3DRS_FOGEND = 0x25,
	D3DRS_FOGDENSITY = 0x26,
	D3DRS_RANGEFOGENABLE = 0x30,
	D3DRS_STENCILENABLE = 0x34,
	D3DRS_STENCILFAIL = 0x35,
	D3DRS_STENCILZFAIL = 0x36,
	D3DRS_STENCILPASS = 0x37,
	D3DRS_STENCILFUNC = 0x38,
	D3DRS_STENCILREF = 0x39,
	D3DRS_STENCILMASK = 0x3a,
	D3DRS_STENCILWRITEMASK = 0x3b,
	D3DRS_TEXTUREFACTOR = 0x3c,
	D3DRS_WRAP0 = 0x80,
	D3DRS_WRAP1 = 0x81,
	D3DRS_WRAP2 = 0x82,
	D3DRS_WRAP3 = 0x83,
	D3DRS_WRAP4 = 0x84,
	D3DRS_WRAP5 = 0x85,
	D3DRS_WRAP6 = 0x86,
	D3DRS_WRAP7 = 0x87,
	D3DRS_CLIPPING = 0x88,
	D3DRS_LIGHTING = 0x89,
	D3DRS_AMBIENT = 0x8b,
	D3DRS_FOGVERTEXMODE = 0x8c,
	D3DRS_COLORVERTEX = 0x8d,
	D3DRS_LOCALVIEWER = 0x8e,
	D3DRS_NORMALIZENORMALS = 0x8f,
	D3DRS_DIFFUSEMATERIALSOURCE = 0x91,
	D3DRS_SPECULARMATERIALSOURCE = 0x92,
	D3DRS_AMBIENTMATERIALSOURCE = 0x93,
	D3DRS_EMISSIVEMATERIALSOURCE = 0x94,
	D3DRS_VERTEXBLEND = 0x97,
	D3DRS_CLIPPLANEENABLE = 0x98,
	D3DRS_POINTSIZE = 0x9a,
	D3DRS_POINTSIZE_MIN = 0x9b,
	D3DRS_POINTSPRITEENABLE = 0x9c,
	D3DRS_POINTSCALEENABLE = 0x9d,
	D3DRS_POINTSCALE_A = 0x9e,
	D3DRS_POINTSCALE_B = 0x9f,
	D3DRS_POINTSCALE_C = 0xa0,
	D3DRS_MULTISAMPLEANTIALIAS = 0xa1,
	D3DRS_MULTISAMPLEMASK = 0xa2,
	D3DRS_PATCHEDGESTYLE = 0xa3,
	D3DRS_POINTSIZE_MAX = 0xa6,
	D3DRS_INDEXEDVERTEXBLENDENABLE = 0xa7,
	D3DRS_COLORWRITEENABLE = 0xa8,
	D3DRS_BLENDOP = 0xab
} D3DRENDERSTATETYPE;

typedef enum
{
	D3DTSS_COLOROP = 1,
	D3DTSS_COLORARG1 = 2,
	D3DTSS_COLORARG2 = 3,
	D3DTSS_ALPHAOP = 4,
	D3DTSS_ALPHAARG1 = 5,
	D3DTSS_ALPHAARG2 = 6,
	D3DTSS_BUMPENVMAT00 = 7,
	D3DTSS_BUMPENVMAT01 = 8,
	D3DTSS_BUMPENVMAT10 = 9,
	D3DTSS_BUMPENVMAT11 = 0xa,
	D3DTSS_TEXCOORDINDEX = 0xb,
	D3DTSS_BUMPENVLSCALE = 0x16,
	D3DTSS_BUMPENVLOFFSET = 0x17,
	D3DTSS_TEXTURETRANSFORMFLAGS = 0x18,
	D3DTSS_COLORARG0 = 0x1a,
	D3DTSS_ALPHAARG0 = 0x1b,
	D3DTSS_RESULTARG = 0x1c
} D3DTEXTURESTAGESTATETYPE;

typedef enum
{
	D3DSAMP_ADDRESSU = 1,
	D3DSAMP_ADDRESSV = 2,
	D3DSAMP_ADDRESSW = 3,
	D3DSAMP_BORDERCOLOR = 4,
	D3DSAMP_MAGFILTER = 5,
	D3DSAMP_MINFILTER = 6,
	D3DSAMP_MIPFILTER = 7,
	D3DSAMP_MIPMAPLODBIAS = 8,
	D3DSAMP_MAXMIPLEVEL = 9,
	D3DSAMP_MAXANISOTROPY = 0xa
} D3DSAMPLERSTATETYPE;

typedef struct
{
	float r;
	float g;
	float b;
	float a;
} D3DCOLORVALUE;

typedef struct
{
	D3DCOLORVALUE diffuse;
	D3DCOLORVALUE ambient;
	D3DCOLORVALUE specular;
	D3DCOLORVALUE emissive;
	float power;
} D3DMATERIAL9;

struct D3D_DEVICE;

/* the methods this file calls */
typedef struct
{
	void *unknown_0[41];
	long (__stdcall *BeginScene)(struct D3D_DEVICE *device);
	long (__stdcall *EndScene)(struct D3D_DEVICE *device);
	void *unknown_ac[6];
	long (__stdcall *SetMaterial)(struct D3D_DEVICE *device, D3DMATERIAL9 *material);
	void *unknown_c8[3];
	long (__stdcall *LightEnable)(struct D3D_DEVICE *device, unsigned long light, int enable);
	void *unknown_d8[3];
	long (__stdcall *SetRenderState)(struct D3D_DEVICE *device, int state, unsigned long value);
	long (__stdcall *GetRenderState)(struct D3D_DEVICE *device, int state, unsigned long *value);
	void *unknown_ec[6];
	long (__stdcall *SetTexture)(struct D3D_DEVICE *device, unsigned long stage, void *texture);
	long (__stdcall *GetTextureStageState)(struct D3D_DEVICE *device, unsigned long stage, int state, unsigned long *value);
	long (__stdcall *SetTextureStageState)(struct D3D_DEVICE *device, unsigned long stage, int state, unsigned long value);
	void *unknown_110;
	long (__stdcall *SetSamplerState)(struct D3D_DEVICE *device, unsigned long stage, int state, unsigned long value);
	void *unknown_118[19];
	long (__stdcall *SetFVF)(struct D3D_DEVICE *device, unsigned long format);
	void *unknown_168[10];
	long (__stdcall *SetStreamSource)(struct D3D_DEVICE *device, unsigned long stream, D3D_BUFFER *buffer, unsigned long offset, unsigned long stride);
	void *unknown_194[3];
	long (__stdcall *SetIndices)(struct D3D_DEVICE *device, D3D_BUFFER *indices);
} D3D_DEVICE_METHODS;

typedef struct D3D_DEVICE
{
	D3D_DEVICE_METHODS *lpVtbl;
} D3D_DEVICE;

/* known members only */
typedef struct
{
	char unknown_0[11];
	unsigned char unknown_b_0 : 3;
	unsigned char u_clamped : 1;
	unsigned char v_clamped : 1;
	unsigned char bilinear : 1;
	unsigned char mipmapped : 1;
	unsigned char cube_map : 1;
	char unknown_c[0x10];
	void *d3d_texture;
	int unknown_20[2];
	void *d3d_cube_texture;
} TEXTURE;

typedef struct
{
	int state;
	char *name;
	int minimum;
	int maximum;
} D3D_STATE_NAME;

typedef struct
{
	D3D_BUFFER *buffer;
	int stride;
} D3D_STREAM;

typedef struct
{
	D3D_BUFFER *buffer;
	int base_vertex;
} D3D_INDICES;

typedef struct
{
	void *texture;
	unsigned char mipmap_filter;
	unsigned char magnification_filter;
	unsigned char u_address;
	unsigned char v_address;
} D3D_TEXTURE_KEY;

int d3d_number_of_triangle_draws = 0;
int d3d_number_of_point_draws = 0;
int d3d_number_of_line_draws = 0;
int d3d_unread_statistic = 0;
int d3d_statistics_scene = 2;
int d3d_pipeline_type = 0;
int d3d_unread_alpha_flag = 0;
int d3d_lines_drawn_last = 0;

D3D_STATE_NAME d3d_render_state_names[] =
{
	{ D3DRS_ZENABLE, "D3DRS_ZENABLE", 0, 2 },
	{ D3DRS_FILLMODE, "D3DRS_FILLMODE", 1, 3 },
	{ D3DRS_SHADEMODE, "D3DRS_SHADEMODE", 1, 3 },
	{ D3DRS_ZWRITEENABLE, "D3DRS_ZWRITEENABLE", 0, 1 },
	{ D3DRS_ALPHATESTENABLE, "D3DRS_ALPHATESTENABLE", 0, 1 },
	{ D3DRS_LASTPIXEL, "D3DRS_LASTPIXEL", 0, 1 },
	{ D3DRS_SRCBLEND, "D3DRS_SRCBLEND", 1, 0xd },
	{ D3DRS_DESTBLEND, "D3DRS_DESTBLEND", 1, 0xd },
	{ D3DRS_CULLMODE, "D3DRS_CULLMODE", 1, 3 },
	{ D3DRS_ZFUNC, "D3DRS_ZFUNC", 1, 8 },
	{ D3DRS_ALPHAREF, "D3DRS_ALPHAREF", 0, 0xff },
	{ D3DRS_ALPHAFUNC, "D3DRS_ALPHAFUNC", 1, 8 },
	{ D3DRS_DITHERENABLE, "D3DRS_DITHERENABLE", 0, 1 },
	{ D3DRS_ALPHABLENDENABLE, "D3DRS_ALPHABLENDENABLE", 0, 1 },
	{ D3DRS_FOGENABLE, "D3DRS_FOGENABLE", 0, 1 },
	{ D3DRS_SPECULARENABLE, "D3DRS_SPECULARENABLE", 0, 1 },
	{ D3DRS_FOGCOLOR, "D3DRS_FOGCOLOR", NO_LIMIT, NO_LIMIT },
	{ D3DRS_FOGTABLEMODE, "D3DRS_FOGTABLEMODE", 0, 3 },
	{ D3DRS_FOGSTART, "D3DRS_FOGSTART", NO_LIMIT, NO_LIMIT },
	{ D3DRS_FOGEND, "D3DRS_FOGEND", NO_LIMIT, NO_LIMIT },
	{ D3DRS_FOGDENSITY, "D3DRS_FOGDENSITY", NO_LIMIT, NO_LIMIT },
	{ D3DRS_RANGEFOGENABLE, "D3DRS_RANGEFOGENABLE", 0, 1 },
	{ D3DRS_STENCILENABLE, "D3DRS_STENCILENABLE", 0, 1 },
	{ D3DRS_STENCILFAIL, "D3DRS_STENCILFAIL", 1, 8 },
	{ D3DRS_STENCILZFAIL, "D3DRS_STENCILZFAIL", 1, 8 },
	{ D3DRS_STENCILPASS, "D3DRS_STENCILPASS", 1, 8 },
	{ D3DRS_STENCILFUNC, "D3DRS_STENCILFUNC", 1, 8 },
	{ D3DRS_STENCILREF, "D3DRS_STENCILREF", NO_LIMIT, NO_LIMIT },
	{ D3DRS_STENCILMASK, "D3DRS_STENCILMASK", NO_LIMIT, NO_LIMIT },
	{ D3DRS_STENCILWRITEMASK, "D3DRS_STENCILWRITEMASK", NO_LIMIT, NO_LIMIT },
	{ D3DRS_TEXTUREFACTOR, "D3DRS_TEXTUREFACTOR", NO_LIMIT, NO_LIMIT },
	{ D3DRS_WRAP0, "D3DRS_WRAP0", NO_LIMIT, NO_LIMIT },
	{ D3DRS_WRAP1, "D3DRS_WRAP1", NO_LIMIT, NO_LIMIT },
	{ D3DRS_WRAP2, "D3DRS_WRAP2", NO_LIMIT, NO_LIMIT },
	{ D3DRS_WRAP3, "D3DRS_WRAP3", NO_LIMIT, NO_LIMIT },
	{ D3DRS_WRAP4, "D3DRS_WRAP4", NO_LIMIT, NO_LIMIT },
	{ D3DRS_WRAP5, "D3DRS_WRAP5", NO_LIMIT, NO_LIMIT },
	{ D3DRS_WRAP6, "D3DRS_WRAP6", NO_LIMIT, NO_LIMIT },
	{ D3DRS_WRAP7, "D3DRS_WRAP7", NO_LIMIT, NO_LIMIT },
	{ D3DRS_CLIPPING, "D3DRS_CLIPPING", 0, 1 },
	{ D3DRS_LIGHTING, "D3DRS_LIGHTING", 0, 1 },
	{ D3DRS_AMBIENT, "D3DRS_AMBIENT", NO_LIMIT, NO_LIMIT },
	{ D3DRS_FOGVERTEXMODE, "D3DRS_FOGVERTEXMODE", 0, 3 },
	{ D3DRS_COLORVERTEX, "D3DRS_COLORVERTEX", 0, 1 },
	{ D3DRS_LOCALVIEWER, "D3DRS_LOCALVIEWER", 0, 1 },
	{ D3DRS_NORMALIZENORMALS, "D3DRS_NORMALIZENORMALS", 0, 1 },
	{ D3DRS_DIFFUSEMATERIALSOURCE, "D3DRS_DIFFUSEMATERIALSOURCE", 0, 2 },
	{ D3DRS_SPECULARMATERIALSOURCE, "D3DRS_SPECULARMATERIALSOURCE", 0, 2 },
	{ D3DRS_AMBIENTMATERIALSOURCE, "D3DRS_AMBIENTMATERIALSOURCE", 0, 2 },
	{ D3DRS_EMISSIVEMATERIALSOURCE, "D3DRS_EMISSIVEMATERIALSOURCE", 0, 2 },
	{ D3DRS_VERTEXBLEND, "D3DRS_VERTEXBLEND", 0, 0x100 },
	{ D3DRS_CLIPPLANEENABLE, "D3DRS_CLIPPLANEENABLE", NO_LIMIT, NO_LIMIT },
	{ D3DRS_POINTSIZE, "D3DRS_POINTSIZE", NO_LIMIT, NO_LIMIT },
	{ D3DRS_POINTSIZE_MIN, "D3DRS_POINTSIZE_MIN", NO_LIMIT, NO_LIMIT },
	{ D3DRS_POINTSPRITEENABLE, "D3DRS_POINTSPRITEENABLE", 0, 1 },
	{ D3DRS_POINTSCALEENABLE, "D3DRS_POINTSCALEENABLE", 0, 1 },
	{ D3DRS_POINTSCALE_A, "D3DRS_POINTSCALE_A", NO_LIMIT, NO_LIMIT },
	{ D3DRS_POINTSCALE_B, "D3DRS_POINTSCALE_B", NO_LIMIT, NO_LIMIT },
	{ D3DRS_POINTSCALE_C, "D3DRS_POINTSCALE_C", NO_LIMIT, NO_LIMIT },
	{ D3DRS_MULTISAMPLEANTIALIAS, "D3DRS_MULTISAMPLEANTIALIAS", 0, 1 },
	{ D3DRS_MULTISAMPLEMASK, "D3DRS_MULTISAMPLEMASK", NO_LIMIT, NO_LIMIT },
	{ D3DRS_PATCHEDGESTYLE, "D3DRS_PATCHEDGESTYLE", 0, 1 },
	{ D3DRS_POINTSIZE_MAX, "D3DRS_POINTSIZE_MAX", NO_LIMIT, NO_LIMIT },
	{ D3DRS_INDEXEDVERTEXBLENDENABLE, "D3DRS_INDEXEDVERTEXBLENDENABLE", 0, 1 },
	{ D3DRS_COLORWRITEENABLE, "D3DRS_COLORWRITEENABLE", NO_LIMIT, NO_LIMIT },
	{ D3DRS_BLENDOP, "D3DRS_BLENDOP", NO_LIMIT, NO_LIMIT }
};
int number_of_d3d_render_state_names = sizeof(d3d_render_state_names) / sizeof(D3D_STATE_NAME);

D3D_STATE_NAME d3d_texture_stage_state_names[] =
{
	{ D3DTSS_COLOROP, "D3DTSS_COLOROP", 1, 0x1a },
	{ D3DTSS_COLORARG0, "D3DTSS_COLORARG0", 0, 0x14 },
	{ D3DTSS_COLORARG1, "D3DTSS_COLORARG1", 0, 0x14 },
	{ D3DTSS_COLORARG2, "D3DTSS_COLORARG2", 0, 0x14 },
	{ D3DTSS_ALPHAOP, "D3DTSS_ALPHAOP", 1, 0x1a },
	{ D3DTSS_ALPHAARG0, "D3DTSS_ALPHAARG0", 0, 0x14 },
	{ D3DTSS_ALPHAARG1, "D3DTSS_ALPHAARG1", 0, 0x14 },
	{ D3DTSS_ALPHAARG2, "D3DTSS_ALPHAARG2", 0, 0x14 },
	{ D3DTSS_RESULTARG, "D3DTSS_RESULTARG", 0, 0x14 },
	{ D3DTSS_BUMPENVMAT00, "D3DTSS_BUMPENVMAT00", NO_LIMIT, NO_LIMIT },
	{ D3DTSS_BUMPENVMAT01, "D3DTSS_BUMPENVMAT01", NO_LIMIT, NO_LIMIT },
	{ D3DTSS_BUMPENVMAT10, "D3DTSS_BUMPENVMAT10", NO_LIMIT, NO_LIMIT },
	{ D3DTSS_BUMPENVMAT11, "D3DTSS_BUMPENVMAT11", NO_LIMIT, NO_LIMIT },
	{ D3DTSS_TEXCOORDINDEX, "D3DTSS_TEXCOORDINDEX", NO_LIMIT, NO_LIMIT },
	{ D3DTSS_BUMPENVLSCALE, "D3DTSS_BUMPENVLSCALE", NO_LIMIT, NO_LIMIT },
	{ D3DTSS_BUMPENVLOFFSET, "D3DTSS_BUMPENVLOFFSET", NO_LIMIT, NO_LIMIT },
	{ D3DTSS_TEXTURETRANSFORMFLAGS, "D3DTSS_TEXTURETRANSFORMFLAGS", 0, 0x100 }
};
int number_of_d3d_texture_stage_state_names = sizeof(d3d_texture_stage_state_names) / sizeof(D3D_STATE_NAME);

D3D_STATE_NAME d3d_sampler_state_names[] =
{
	{ D3DSAMP_ADDRESSU, "D3DTSS_ADDRESSU", 1, 5 },
	{ D3DSAMP_ADDRESSV, "D3DTSS_ADDRESSV", 1, 5 },
	{ D3DSAMP_BORDERCOLOR, "D3DTSS_BORDERCOLOR", NO_LIMIT, NO_LIMIT },
	{ D3DSAMP_MAGFILTER, "D3DTSS_MAGFILTER", 0, 5 },
	{ D3DSAMP_MINFILTER, "D3DTSS_MINFILTER", 0, 5 },
	{ D3DSAMP_MIPFILTER, "D3DTSS_MIPFILTER", 0, 5 },
	{ D3DSAMP_MIPMAPLODBIAS, "D3DTSS_MIPMAPLODBIAS", NO_LIMIT, NO_LIMIT },
	{ D3DSAMP_MAXMIPLEVEL, "D3DTSS_MAXMIPLEVEL", NO_LIMIT, NO_LIMIT },
	{ D3DSAMP_MAXANISOTROPY, "D3DTSS_MAXANISOTROPY", NO_LIMIT, NO_LIMIT }
};
int number_of_d3d_sampler_state_names = sizeof(d3d_sampler_state_names) / sizeof(D3D_STATE_NAME);

extern float fog_end;
extern RGB_COLOUR fog_colour;
extern float fog_minimum;
extern float fog_value;
extern int depth_compare_function;
extern int current_vertex_declaration;

void *textures[MAXIMUM_TEXTURE_STAGES];
unsigned long d3d_stage_states[MAXIMUM_TEXTURE_STAGES][32];
unsigned long current_sampler_states[MAXIMUM_TEXTURE_STAGES][32];
D3D_STREAM d3d_streams[MAXIMUM_STREAMS];
D3D_INDICES d3d_index_buffer;
unsigned long d3d_render_states[256];
int d3d_counter_1;
RGB_COLOUR emissive_colour;
int d3d_statistic_1;
int d3d_statistic_2;
int d3d_statistic_3;
int d3d_statistic_4;
int d3d_statistic_5;
RGB_COLOUR diffuse_colour;
RGB_COLOUR specular_colour;
int d3d_flushes;
int d3d_fvf;

extern void flush_current_triangle_slot(void);
extern void flush_current_point_slot(void);
extern void flush_current_line_slot(void);
extern void *get_texture_d3d_texture(TEXTURE *texture);
extern void set_vertex_shader(int a);

void force_d3d_indices(D3D_BUFFER *indices, int base_vertex);
void force_d3d_vertex_format(int vertex_format);
void force_d3d_stream(int stream, D3D_BUFFER *vertices, int vertex_size);
void force_d3d_render_state(int state, unsigned long value);
void force_d3d_float_render_state(int state, float value);
void force_d3d_texture(int stage, void *texture);
void force_d3d_sampler_state(int stage, int state, unsigned long value);
void force_d3d_texture_stage_state(int stage, int state, unsigned long value);
void set_d3d_vertex_format(int vertex_format);
void set_d3d_render_state(int state, unsigned long value);
void set_d3d_float_render_state(int state, float value);
void set_d3d_texture(int stage, void *texture);
void set_d3d_sampler_state(int stage, int state, unsigned long value);
void set_d3d_texture_stage_state(int stage, int state, unsigned long value);
void set_d3d_sampler_state_without_flush(int stage, int state, unsigned long value);
void set_d3d_pipeline_type(int a);

// FUNCTION: 0x4154b0
void initialise_d3d_state(void)
{
	int count;
	float r;
	float g;
	float b;
	float a;
	D3DMATERIAL9 material;

	if (!d3d.device)
		return;

	d3d.device->lpVtbl->BeginScene(d3d.device);
	reset_d3d_light();
	force_d3d_render_state(D3DRS_VERTEXBLEND, 0);
	force_d3d_render_state(D3DRS_CLIPPLANEENABLE, 0);
	force_d3d_render_state(D3DRS_BLENDOP, 1);
	force_d3d_render_state(D3DRS_STENCILENABLE, 0);
	force_d3d_render_state(D3DRS_COLORVERTEX, 1);
	force_d3d_render_state(D3DRS_LASTPIXEL, 1);
	force_d3d_render_state(D3DRS_SHADEMODE, 2);
	force_d3d_render_state(D3DRS_FILLMODE, 3);
	force_d3d_render_state(D3DRS_DITHERENABLE, 1);
	force_d3d_render_state(D3DRS_SPECULARENABLE, 0);
	force_d3d_render_state(D3DRS_ALPHABLENDENABLE, 0);
	force_d3d_render_state(D3DRS_ALPHATESTENABLE, 1);
	force_d3d_render_state(D3DRS_ALPHAREF, 0xff);
	force_d3d_render_state(D3DRS_ALPHAFUNC, 7);
	force_d3d_render_state(D3DRS_SRCBLEND, 5);
	force_d3d_render_state(D3DRS_DESTBLEND, 6);
	force_d3d_render_state(D3DRS_CULLMODE, 3);
	force_d3d_render_state(D3DRS_FOGENABLE, 0);
	force_d3d_render_state(D3DRS_FOGTABLEMODE, 0);
	force_d3d_render_state(D3DRS_FOGVERTEXMODE, 0);
	force_d3d_render_state(D3DRS_RANGEFOGENABLE, 0);
	force_d3d_render_state(D3DRS_FOGCOLOR, D3DCOLOR_ARGB(0xff, fog_colour.r, fog_colour.g, fog_colour.b));
	force_d3d_float_render_state(D3DRS_FOGSTART, 0.0f);
	force_d3d_float_render_state(D3DRS_FOGDENSITY, 0.0f);
	force_d3d_float_render_state(D3DRS_FOGEND, 0.0f);
	force_d3d_render_state(D3DRS_ZENABLE, 1);
	force_d3d_render_state(D3DRS_ZWRITEENABLE, 1);
	force_d3d_render_state(D3DRS_ZFUNC, depth_compare_function);
	force_d3d_render_state(D3DRS_TEXTUREFACTOR, 0);
	force_d3d_render_state(D3DRS_STENCILFAIL, 1);
	force_d3d_render_state(D3DRS_STENCILFAIL, 1);
	force_d3d_render_state(D3DRS_STENCILZFAIL, 1);
	force_d3d_render_state(D3DRS_STENCILPASS, 1);
	force_d3d_render_state(D3DRS_STENCILFUNC, 8);
	force_d3d_render_state(D3DRS_STENCILMASK, -1);
	force_d3d_render_state(D3DRS_STENCILWRITEMASK, -1);
	force_d3d_float_render_state(D3DRS_POINTSIZE, 1.0f);
	force_d3d_float_render_state(D3DRS_POINTSCALE_A, 1.0f);
	force_d3d_render_state(D3DRS_MULTISAMPLEANTIALIAS, 1);
	force_d3d_render_state(D3DRS_MULTISAMPLEMASK, -1);
	force_d3d_float_render_state(D3DRS_POINTSIZE_MAX, 64.0f);

	for (count = 0; count < MAXIMUM_TEXTURE_STAGES; count++)
	{
		float lod_bias = 0.0f;

		force_d3d_texture(count, NULL);
		force_d3d_texture_stage_state(count, D3DTSS_COLOROP, 1);
		force_d3d_texture_stage_state(count, D3DTSS_COLORARG0, 1);
		force_d3d_texture_stage_state(count, D3DTSS_COLORARG1, 2);
		force_d3d_texture_stage_state(count, D3DTSS_COLORARG2, 0);
		force_d3d_texture_stage_state(count, D3DTSS_ALPHAOP, 1);
		force_d3d_texture_stage_state(count, D3DTSS_ALPHAARG0, 1);
		force_d3d_texture_stage_state(count, D3DTSS_ALPHAARG1, 2);
		force_d3d_texture_stage_state(count, D3DTSS_ALPHAARG2, 0);
		force_d3d_texture_stage_state(count, D3DTSS_BUMPENVMAT00, 0);
		force_d3d_texture_stage_state(count, D3DTSS_BUMPENVMAT01, 0);
		force_d3d_texture_stage_state(count, D3DTSS_BUMPENVMAT10, 0);
		force_d3d_texture_stage_state(count, D3DTSS_BUMPENVMAT11, 0);
		force_d3d_texture_stage_state(count, D3DTSS_TEXCOORDINDEX, count);
		force_d3d_sampler_state(count, D3DSAMP_ADDRESSU, 1);
		force_d3d_sampler_state(count, D3DSAMP_ADDRESSV, 1);
		force_d3d_sampler_state(count, D3DSAMP_ADDRESSW, 1);
		force_d3d_sampler_state(count, D3DSAMP_BORDERCOLOR, 0);
		force_d3d_sampler_state(count, D3DSAMP_MAGFILTER, 1);
		force_d3d_sampler_state(count, D3DSAMP_MINFILTER, 1);
		force_d3d_sampler_state(count, D3DSAMP_MIPFILTER, 0);
		force_d3d_sampler_state(count, D3DSAMP_MIPMAPLODBIAS, *(unsigned long *)&lod_bias);
		force_d3d_sampler_state(count, D3DSAMP_MAXMIPLEVEL, 0);
		force_d3d_sampler_state(count, D3DSAMP_MAXANISOTROPY, 1);
		force_d3d_texture_stage_state(count, D3DTSS_BUMPENVLSCALE, 0);
		force_d3d_texture_stage_state(count, D3DTSS_BUMPENVLOFFSET, 0);
		force_d3d_texture_stage_state(count, D3DTSS_RESULTARG, 1);
		force_d3d_texture_stage_state(count, D3DTSS_TEXTURETRANSFORMFLAGS, 0);
	}

	force_d3d_render_state(D3DRS_AMBIENT, 0);
	force_d3d_render_state(D3DRS_CLIPPING, 1);
	force_d3d_render_state(D3DRS_LIGHTING, 0);
	force_d3d_render_state(D3DRS_NORMALIZENORMALS, 0);
	force_d3d_render_state(D3DRS_LOCALVIEWER, 1);
	force_d3d_render_state(D3DRS_DIFFUSEMATERIALSOURCE, 0);
	force_d3d_render_state(D3DRS_AMBIENTMATERIALSOURCE, 0);
	force_d3d_render_state(D3DRS_SPECULARMATERIALSOURCE, 0);
	force_d3d_render_state(D3DRS_EMISSIVEMATERIALSOURCE, 0);

	if (d3d.colour_write)
		force_d3d_render_state(D3DRS_COLORWRITEENABLE, 7);
	else
		force_d3d_render_state(D3DRS_COLORWRITEENABLE, 0xf);

	force_d3d_indices(NULL, 0);
	set_d3d_pipeline_type(1);
	force_d3d_vertex_format(D3D_VERTEX_FORMAT);

	for (count = 0; count < MAXIMUM_STREAMS; count++)
		force_d3d_stream(count, NULL, 0);

	for (count = 0; count < MAXIMUM_LIGHTS; count++)
		d3d.device->lpVtbl->LightEnable(d3d.device, count, 0);

	r = diffuse_colour.r / 255.0f;
	g = diffuse_colour.g / 255.0f;
	b = diffuse_colour.b / 255.0f;
	a = diffuse_colour.a / 255.0f;
	material.diffuse.r = r;
	material.diffuse.g = g;
	material.diffuse.b = b;
	material.diffuse.a = a;
	material.ambient.r = r;
	material.ambient.g = g;
	material.ambient.b = b;
	material.ambient.a = a;
	r = emissive_colour.r / 255.0f;
	g = emissive_colour.g / 255.0f;
	b = emissive_colour.b / 255.0f;
	a = emissive_colour.a / 255.0f;
	material.emissive.r = r;
	material.emissive.g = g;
	material.emissive.b = b;
	material.emissive.a = a;
	r = specular_colour.r / 255.0f;
	g = specular_colour.g / 255.0f;
	b = specular_colour.b / 255.0f;
	material.specular.r = r;
	material.specular.g = g;
	material.specular.b = b;
	material.specular.a = 1.0f;
	material.power = specular_colour.a;
	d3d.device->lpVtbl->SetMaterial(d3d.device, &material);
	d3d.device->lpVtbl->EndScene(d3d.device);
}

/* source uncertain: the local copy of a parameter (also in the two material functions) only moves registers */
// FUNCTION: 0x415b30
void set_d3d_alpha_fog_zbuffer(int alpha, int fog, int zbuffer, int zbuffer_write)
{
	int zbuffer_value = zbuffer;
	if (alpha)
	{
		set_d3d_render_state(D3DRS_ALPHABLENDENABLE, 1);
		set_d3d_texture_stage_state(0, D3DTSS_ALPHAOP, 4);
		set_d3d_texture_stage_state(0, D3DTSS_ALPHAARG1, 2);
		set_d3d_texture_stage_state(0, D3DTSS_ALPHAARG2, 0);
		set_d3d_render_state(D3DRS_SRCBLEND, 5);
		set_d3d_render_state(D3DRS_DESTBLEND, 6);
	}
	else
		set_d3d_render_state(D3DRS_ALPHABLENDENABLE, 0);

	if (fog)
	{
		if (fog_value == 0.0f)
			fog_value = 1.0f;

		set_d3d_render_state(D3DRS_FOGENABLE, 1);
		set_d3d_render_state(D3DRS_FOGTABLEMODE, 0);
		set_d3d_render_state(D3DRS_FOGVERTEXMODE, 3);
		set_d3d_float_render_state(D3DRS_FOGSTART, fog_minimum);
		set_d3d_float_render_state(D3DRS_FOGEND, fog_end);
		set_d3d_float_render_state(D3DRS_FOGDENSITY, fog_value);
		set_d3d_render_state(D3DRS_FOGCOLOR, *(unsigned long *)&fog_colour);
	}
	else
		set_d3d_render_state(D3DRS_FOGENABLE, 0);

	if (zbuffer_value)
		set_d3d_render_state(D3DRS_ZENABLE, 1);
	else
		set_d3d_render_state(D3DRS_ZENABLE, 0);

	set_d3d_render_state(D3DRS_ZFUNC, depth_compare_function);

	if (zbuffer_write)
		set_d3d_render_state(D3DRS_ZWRITEENABLE, 1);
	else
		set_d3d_render_state(D3DRS_ZWRITEENABLE, 0);

	d3d_unread_alpha_flag = alpha;
}

// FUNCTION: 0x415cc0
void set_d3d_lines_drawn_last(int a)
{
	d3d_lines_drawn_last = a;
}

// FUNCTION: 0x415cd0
void set_d3d_zbuffer_test(int on)
{
	if (on)
		set_d3d_render_state(D3DRS_ZFUNC, depth_compare_function);
	else
		set_d3d_render_state(D3DRS_ZFUNC, 8);
}

// FUNCTION: 0x415d00
void set_d3d_backface_culling(int on)
{
	if (on)
		set_d3d_render_state(D3DRS_CULLMODE, 3);
	else
		set_d3d_render_state(D3DRS_CULLMODE, 1);
}

// FUNCTION: 0x415d30
void set_texture_clamp_mode(int stage, int wrap)
{
	if (wrap)
	{
		set_d3d_sampler_state(stage, D3DSAMP_ADDRESSU, 1);
		set_d3d_sampler_state(stage, D3DSAMP_ADDRESSV, 1);
	}
	else
	{
		set_d3d_sampler_state(stage, D3DSAMP_ADDRESSU, 3);
		set_d3d_sampler_state(stage, D3DSAMP_ADDRESSV, 3);
	}
}

// FUNCTION: 0x415d80
void set_d3d_texture_filter(int bilinear)
{
	if (bilinear)
	{
		set_d3d_sampler_state(0, D3DSAMP_MAGFILTER, 2);
		set_d3d_sampler_state(0, D3DSAMP_MINFILTER, 2);
		set_d3d_sampler_state(0, D3DSAMP_MIPFILTER, 2);
	}
	else
	{
		set_d3d_sampler_state(0, D3DSAMP_MAGFILTER, 1);
		set_d3d_sampler_state(0, D3DSAMP_MINFILTER, 1);
		set_d3d_sampler_state(0, D3DSAMP_MIPFILTER, 0);
	}
}

// FUNCTION: 0x415df0
void set_d3d_texture_magnification_filter(int bilinear)
{
	if (bilinear)
		set_d3d_sampler_state(0, D3DSAMP_MAGFILTER, 2);
	else
		set_d3d_sampler_state(0, D3DSAMP_MAGFILTER, 1);
}

// FUNCTION: 0x415e20
void set_d3d_texture_minification_filter(int bilinear)
{
	if (bilinear)
		set_d3d_sampler_state(0, D3DSAMP_MINFILTER, 2);
	else
		set_d3d_sampler_state(0, D3DSAMP_MINFILTER, 1);
}

// FUNCTION: 0x415e50
void set_d3d_texture_mipmap_filter(int on)
{
	if (on)
		set_d3d_sampler_state(0, D3DSAMP_MIPFILTER, 1);
	else
		set_d3d_sampler_state(0, D3DSAMP_MIPFILTER, 0);
}

// FUNCTION: 0x415e80
void begin_d3d_statistics(int flag)
{
	if (flag == d3d_statistics_scene)
	{
		d3d_flushes = 0;
		d3d_counter_1 = 0;
		d3d_statistic_1 = 0;
		d3d_statistic_3 = 0;
		reset_d3d_counters();
	}
}

// FUNCTION: 0x415eb0
void end_d3d_statistics(int flag)
{
	if (flag == d3d_statistics_scene)
	{
		d3d_number_of_triangle_draws = 0;
		d3d_number_of_point_draws = 0;
		d3d_number_of_line_draws = 0;
	}
}

// FUNCTION: 0x415ee0
void set_d3d_material(unsigned long diffuse, unsigned long specular)
{
	unsigned long diffuse_value = diffuse;
	unsigned long specular_value = specular;
	float r;
	float g;
	float b;
	float a;
	D3DMATERIAL9 material;

	if (!(*(unsigned long *)&diffuse_colour == diffuse_value && *(unsigned long *)&specular_colour == specular_value && 0 == *(unsigned long *)&emissive_colour))
	{

	*(unsigned long *)&diffuse_colour = diffuse_value;
	emissive_colour.r = 0;
	emissive_colour.g = 0;
	emissive_colour.b = 0;
	emissive_colour.a = 0;
	r = diffuse_colour.r / 255.0f;
	g = diffuse_colour.g / 255.0f;
	b = diffuse_colour.b / 255.0f;
	a = diffuse_colour.a / 255.0f;
	*(unsigned long *)&specular_colour = specular_value;
	material.emissive.r = 0.0f;
	material.emissive.g = 0.0f;
	material.emissive.b = 0.0f;
	material.emissive.a = 0.0f;
	material.diffuse.r = r;
	material.diffuse.g = g;
	material.diffuse.b = b;
	material.diffuse.a = a;
	material.ambient.r = r;
	material.ambient.g = g;
	material.ambient.b = b;
	material.ambient.a = a;
	r = specular_colour.r / 255.0f;
	g = specular_colour.g / 255.0f;
	b = specular_colour.b / 255.0f;
	material.specular.r = r;
	material.specular.g = g;
	material.specular.b = b;
	material.specular.a = 1.0f;
	material.power = specular_colour.a;
	d3d.device->lpVtbl->SetMaterial(d3d.device, &material);
}

}

// FUNCTION: 0x416040
void set_d3d_emissive_material(RGB_COLOUR emissive)
{
	RGB_COLOUR emissive_value = emissive;
	D3DMATERIAL9 material;
	float g;
	float b;
	float a;
	float r;

	if (*(int *)&emissive_colour == *(int *)&emissive_value && 0 == *(int *)&diffuse_colour && 0 == *(int *)&specular_colour)
		return;

	emissive_colour = emissive_value;
	diffuse_colour.r = 0;
	diffuse_colour.g = 0;
	diffuse_colour.b = 0;
	diffuse_colour.a = 0;
	specular_colour.r = 0;
	specular_colour.g = 0;
	specular_colour.b = 0;
	specular_colour.a = 0;
	r = emissive_colour.r / 255.0f;
	g = emissive_colour.g / 255.0f;
	b = emissive_colour.b / 255.0f;
	a = emissive_colour.a / 255.0f;
	material.diffuse.r = 0.0f;
	material.diffuse.g = 0.0f;
	material.diffuse.b = 0.0f;
	material.diffuse.a = a;
	material.ambient.r = 0.0f;
	material.ambient.g = 0.0f;
	material.ambient.b = 0.0f;
	material.ambient.a = a;
	material.specular.r = 0.0f;
	material.specular.g = 0.0f;
	material.specular.b = 0.0f;
	material.specular.a = 0.0f;
	material.emissive.r = r;
	material.emissive.g = g;
	material.emissive.b = b;
	material.emissive.a = a;
	material.power = 10.0f;
	d3d.device->lpVtbl->SetMaterial(d3d.device, &material);
}

// FUNCTION: 0x416160
void set_d3d_flat_shading(void)
{
	set_d3d_texture(0, NULL);
	set_d3d_texture_stage_state(0, D3DTSS_COLOROP, 1);
	set_d3d_texture_stage_state(0, D3DTSS_ALPHAOP, 1);
	set_d3d_render_state(D3DRS_SHADEMODE, 1);
}

// FUNCTION: 0x4161a0
void set_d3d_gouraud_shading(void)
{
	set_d3d_texture_stage_state(0, D3DTSS_COLOROP, 1);
	set_d3d_texture(0, NULL);
	set_d3d_render_state(D3DRS_SHADEMODE, 2);
}

// FUNCTION: 0x4161d0
void set_d3d_flat_texture_shading(TEXTURE *texture)
{
	set_d3d_texture(0, get_texture_d3d_texture(texture));
	set_d3d_texture_stage_state(0, D3DTSS_COLOROP, 4);
	set_d3d_texture_stage_state(0, D3DTSS_COLORARG1, 2);
	set_d3d_texture_stage_state(0, D3DTSS_COLORARG2, 0);
	set_d3d_texture_stage_state(0, D3DTSS_ALPHAOP, 4);
	set_d3d_texture_stage_state(0, D3DTSS_ALPHAARG1, 2);
	set_d3d_texture_stage_state(0, D3DTSS_ALPHAARG2, 0);
	set_d3d_texture_stage_state(1, D3DTSS_COLOROP, 1);
	set_d3d_texture_stage_state(1, D3DTSS_ALPHAOP, 1);
	set_d3d_pipeline_type(1);
	set_d3d_vertex_format(D3D_VERTEX_FORMAT);
	set_vertex_shader(-1);
	set_pixel_shader(-1);
	set_d3d_render_state(D3DRS_SHADEMODE, 1);
}

// FUNCTION: 0x4162a0
void set_d3d_gouraud_texture_shading(TEXTURE *texture)
{
	set_d3d_texture(0, get_texture_d3d_texture(texture));
	set_d3d_texture_stage_state(0, D3DTSS_COLOROP, 4);
	set_d3d_render_state(D3DRS_SHADEMODE, 2);
}

// FUNCTION: 0x4162e0
void force_d3d_indices(D3D_BUFFER *indices, int base_vertex)
{
	d3d_index_buffer.buffer = indices;
	d3d_index_buffer.base_vertex = base_vertex;
	d3d.device->lpVtbl->SetIndices(d3d.device, indices);
}

// FUNCTION: 0x416300
void force_d3d_vertex_format(int vertex_format)
{
	d3d_fvf = vertex_format;
	current_vertex_declaration = -1;
	d3d.device->lpVtbl->SetFVF(d3d.device, vertex_format);
}

// FUNCTION: 0x416330
void force_d3d_stream(int stream, D3D_BUFFER *vertices, int vertex_size)
{
	d3d_streams[stream].buffer = vertices;
	d3d_streams[stream].stride = vertex_size;
	d3d.device->lpVtbl->SetStreamSource(d3d.device, stream, vertices, 0, vertex_size);
}

// FUNCTION: 0x416360
void force_d3d_render_state(int state, unsigned long value)
{
	d3d_render_states[state] = value;
	flush_current_triangle_slot();
	flush_current_point_slot();
	flush_current_line_slot();
	d3d.device->lpVtbl->SetRenderState(d3d.device, state, value);
}

// FUNCTION: 0x416390
void force_d3d_float_render_state(int state, float value)
{
	d3d_render_states[state] = *(unsigned long *)&value;
	flush_current_triangle_slot();
	flush_current_point_slot();
	flush_current_line_slot();
	d3d.device->lpVtbl->SetRenderState(d3d.device, state, *(unsigned long *)&value);
}

// FUNCTION: 0x4163d0
void force_d3d_texture(int stage, void *texture)
{
	textures[stage] = texture;
	flush_current_triangle_slot();
	flush_current_point_slot();
	flush_current_line_slot();
	d3d.device->lpVtbl->SetTexture(d3d.device, stage, texture);
}

// FUNCTION: 0x416400
void force_d3d_sampler_state(int stage, int state, unsigned long value)
{
	flush_current_triangle_slot();
	flush_current_point_slot();
	flush_current_line_slot();
	d3d.device->lpVtbl->SetSamplerState(d3d.device, stage, state, value);
	current_sampler_states[stage][state] = value;
}

// FUNCTION: 0x416440
void force_d3d_texture_stage_state(int stage, int state, unsigned long value)
{
	flush_current_triangle_slot();
	flush_current_point_slot();
	flush_current_line_slot();
	d3d.device->lpVtbl->SetTextureStageState(d3d.device, stage, state, value);
	d3d_stage_states[stage][state] = value;
}

// FUNCTION: 0x416480
void set_d3d_indices(D3D_BUFFER *indices, int base_vertex)
{
	if (indices == d3d_index_buffer.buffer && base_vertex == d3d_index_buffer.base_vertex)
		return;

	d3d_index_buffer.buffer = indices;
	d3d_index_buffer.base_vertex = base_vertex;
	d3d.device->lpVtbl->SetIndices(d3d.device, indices);
}

// FUNCTION: 0x4164b0
void set_d3d_vertex_format(int vertex_format)
{
	if (vertex_format == d3d_fvf)
		return;

	d3d_fvf = vertex_format;
	current_vertex_declaration = -1;
	d3d.device->lpVtbl->SetFVF(d3d.device, vertex_format);
}

// FUNCTION: 0x4164e0
void set_d3d_stream(int stream, D3D_BUFFER *vertices, int vertex_size)
{
	if (vertices == d3d_streams[stream].buffer && vertex_size == d3d_streams[stream].stride)
		return;

	d3d_streams[stream].buffer = vertices;
	d3d_streams[stream].stride = vertex_size;
	d3d.device->lpVtbl->SetStreamSource(d3d.device, stream, vertices, 0, vertex_size);
}

// FUNCTION: 0x416530
void set_d3d_render_state(int state, unsigned long value)
{
	if (value == d3d_render_states[state])
		return;

	flush_current_triangle_slot();
	flush_current_point_slot();
	flush_current_line_slot();
	d3d.device->lpVtbl->SetRenderState(d3d.device, state, value);
	d3d_render_states[state] = value;
}

// FUNCTION: 0x416580
void set_d3d_float_render_state(int state, float value)
{
	if (d3d_render_states[state] == *(unsigned long *)&value)
		return;

	flush_current_triangle_slot();
	flush_current_point_slot();
	flush_current_line_slot();
	d3d.device->lpVtbl->SetRenderState(d3d.device, state, *(unsigned long *)&value);
	d3d_render_states[state] = *(unsigned long *)&value;
}

// FUNCTION: 0x4165e0
void set_d3d_texture(int stage, void *texture)
{
	if (texture == textures[stage])
		return;

	flush_current_triangle_slot();
	flush_current_point_slot();
	flush_current_line_slot();
	d3d.device->lpVtbl->SetTexture(d3d.device, stage, texture);
	textures[stage] = texture;
}

// FUNCTION: 0x416630
void set_d3d_sampler_state(int stage, int state, unsigned long value)
{
	if (value == current_sampler_states[stage][state])
		return;

	flush_current_triangle_slot();
	flush_current_point_slot();
	flush_current_line_slot();
	d3d.device->lpVtbl->SetSamplerState(d3d.device, stage, state, value);
	current_sampler_states[stage][state] = value;
}

// FUNCTION: 0x416680
void set_d3d_texture_stage_state(int stage, int state, unsigned long value)
{
	if (value == d3d_stage_states[stage][state])
		return;

	flush_current_triangle_slot();
	flush_current_point_slot();
	flush_current_line_slot();
	d3d.device->lpVtbl->SetTextureStageState(d3d.device, stage, state, value);
	d3d_stage_states[stage][state] = value;
}

// FUNCTION: 0x4166d0
int set_d3d_render_state_without_flush(int state, unsigned long value)
{
	if (value == d3d_render_states[state])
		return 0;

	d3d.device->lpVtbl->SetRenderState(d3d.device, state, value);
	d3d_render_states[state] = value;
	return 1;
}

// FUNCTION: 0x416710
void set_d3d_float_render_state_without_flush(int state, float value)
{
	if (d3d_render_states[state] == *(unsigned long *)&value)
		return;

	d3d.device->lpVtbl->SetRenderState(d3d.device, state, *(unsigned long *)&value);
	d3d_render_states[state] = *(unsigned long *)&value;
}

// FUNCTION: 0x416760
void set_d3d_texture_without_flush(int stage, TEXTURE *texture)
{
	void *d3d_texture;

	if (texture->cube_map)
		d3d_texture = texture->d3d_cube_texture;
	else
		d3d_texture = texture->d3d_texture;

	if (d3d_texture != textures[stage])
	{
		int v_address;
		int filter;
		int mipmap_filter;
		int u_address;

		d3d.device->lpVtbl->SetTexture(d3d.device, stage, d3d_texture);
		textures[stage] = d3d_texture;
		u_address = texture->u_clamped ? 3 : 1;
		v_address = texture->v_clamped ? 3 : 1;
		filter = texture->bilinear ? 2 : 1;
		mipmap_filter = texture->mipmapped ? 2 : 0;
		set_d3d_sampler_state_without_flush(stage, D3DSAMP_ADDRESSU, u_address);
		set_d3d_sampler_state_without_flush(stage, D3DSAMP_ADDRESSV, v_address);
		set_d3d_sampler_state_without_flush(stage, D3DSAMP_MAGFILTER, filter);
		set_d3d_sampler_state_without_flush(stage, D3DSAMP_MINFILTER, filter);
		set_d3d_sampler_state_without_flush(stage, D3DSAMP_MIPFILTER, mipmap_filter);
	}
}

// FUNCTION: 0x416860
void set_d3d_sampler_state_without_flush(int stage, int state, unsigned long value)
{
	if (value == current_sampler_states[stage][state])
		return;

	d3d.device->lpVtbl->SetSamplerState(d3d.device, stage, state, value);
	current_sampler_states[stage][state] = value;
}

// FUNCTION: 0x4168a0
void set_d3d_texture_stage_state_without_flush(int stage, int state, unsigned long value)
{
	if (value == d3d_stage_states[stage][state])
		return;

	d3d.device->lpVtbl->SetTextureStageState(d3d.device, stage, state, value);
	d3d_stage_states[stage][state] = value;
}

// FUNCTION: 0x4168e0
unsigned long get_d3d_render_state(int state)
{
	unsigned long value;

	d3d.device->lpVtbl->GetRenderState(d3d.device, state, &value);
	return value;
}

// FUNCTION: 0x416910
void get_d3d_texture_key(D3D_TEXTURE_KEY *key)
{
	if (d3d_stage_states[0][D3DTSS_COLOROP] == 1)
	{
		key->texture = NULL;
		*(int *)&key->mipmap_filter = 0;
	}
	else
	{
		key->texture = textures[0];
		key->mipmap_filter = (unsigned char)current_sampler_states[0][D3DSAMP_MIPFILTER];
		key->magnification_filter = (unsigned char)current_sampler_states[0][D3DSAMP_MAGFILTER];
		key->u_address = (unsigned char)current_sampler_states[0][D3DSAMP_ADDRESSU];
		key->v_address = (unsigned char)current_sampler_states[0][D3DSAMP_ADDRESSV];
	}
}

// FUNCTION: 0x416960
void triangle_indices_added_stub(void)
{
}

// FUNCTION: 0x416970
void point_indices_added_stub(void)
{
}

// FUNCTION: 0x416980
void line_indices_added_stub(void)
{
}

// FUNCTION: 0x416990
char *get_d3d_render_state_name(int state)
{
	int count;

	for (count = 0; count < number_of_d3d_render_state_names; count++)
	{
		if (d3d_render_state_names[count].state == state)
			return d3d_render_state_names[count].name;
	}

	return NULL;
}

// FUNCTION: 0x4169c0
char *get_d3d_texture_stage_state_name(int state)
{
	int count;

	for (count = 0; count < number_of_d3d_texture_stage_state_names; count++)
	{
		if (d3d_texture_stage_state_names[count].state == state)
			return d3d_texture_stage_state_names[count].name;
	}

	return NULL;
}

// FUNCTION: 0x4169f0
char *get_d3d_sampler_state_name(int state)
{
	int count;

	for (count = 0; count < number_of_d3d_sampler_state_names; count++)
	{
		if (d3d_sampler_state_names[count].state == state)
			return d3d_sampler_state_names[count].name;
	}

	return NULL;
}

// FUNCTION: 0x416a20
void read_d3d_states(void)
{
	int stage;
	int count;
	int state;

	for (count = 0; count < sizeof(d3d_render_state_names) / sizeof(D3D_STATE_NAME); count++)
	{
		unsigned long value;

		state = d3d_render_state_names[count].state;
		d3d.device->lpVtbl->GetRenderState(d3d.device, state, &value);
	}

	for (stage = 0; stage < 4; stage++)
	{
		for (count = 0; count < sizeof(d3d_texture_stage_state_names) / sizeof(D3D_STATE_NAME); count++)
		{
			unsigned long value;

			state = d3d_texture_stage_state_names[count].state;
			d3d.device->lpVtbl->GetTextureStageState(d3d.device, stage, state, &value);
		}
	}
}

// FUNCTION: 0x416a90
void set_d3d_pipeline_type(int a)
{
	d3d_pipeline_type = a;
}
