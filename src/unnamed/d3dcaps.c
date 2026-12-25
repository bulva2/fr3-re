/* What the graphics card can do: Direct3D's capabilities are read into flags, and one of the four renderers is chosen from them. Original
name and file unknown; names are ours, except Direct3D's. Original range 0x413ef0-0x414576. */

#include <d3dwrap.h>
#include <appset.h>

typedef struct D3D_OBJECT D3D_OBJECT;
typedef struct D3D_DEVICE D3D_DEVICE;
typedef struct D3D_QUERY D3D_QUERY;

/* D3DCAPS9 */
typedef struct
{
	int DeviceType;
	unsigned int AdapterOrdinal;
	unsigned int Caps;
	unsigned int Caps2;
	unsigned int Caps3;
	unsigned int PresentationIntervals;
	unsigned int CursorCaps;
	unsigned int DevCaps;
	unsigned int PrimitiveMiscCaps;
	unsigned int RasterCaps;
	unsigned int ZCmpCaps;
	unsigned int SrcBlendCaps;
	unsigned int DestBlendCaps;
	unsigned int AlphaCmpCaps;
	unsigned int ShadeCaps;
	unsigned int TextureCaps;
	unsigned int TextureFilterCaps;
	unsigned int CubeTextureFilterCaps;
	unsigned int VolumeTextureFilterCaps;
	unsigned int TextureAddressCaps;
	unsigned int VolumeTextureAddressCaps;
	unsigned int LineCaps;
	int MaxTextureWidth;
	int MaxTextureHeight;
	unsigned int x_60[12];
	unsigned int TextureOpCaps;
	unsigned int MaxTextureBlendStages;
	int MaxSimultaneousTextures;
	unsigned int x_9c[10];
	unsigned int VertexShaderVersion;
	unsigned int MaxVertexShaderConst;
	unsigned int PixelShaderVersion;
	unsigned int x_d0[24];
} D3D_CAPS;

typedef struct
{
	unsigned int Width;
	unsigned int Height;
	unsigned int RefreshRate;
	int Format;
} D3D_DISPLAY_MODE;

typedef struct
{
	void *methods_0[8];
	long (__stdcall *GetAdapterDisplayMode)(D3D_OBJECT *d3d, int adapter, D3D_DISPLAY_MODE *mode);
	long (__stdcall *CheckDeviceType)(D3D_OBJECT *d3d, int adapter, int device_type, int display_format, int back_buffer_format,
		int windowed);
	long (__stdcall *CheckDeviceFormat)(D3D_OBJECT *d3d, int adapter, int device_type, int adapter_format, int usage, int resource_type,
		int format);
	void *methods_2c;
	long (__stdcall *CheckDepthStencilMatch)(D3D_OBJECT *d3d, int adapter, int device_type, int adapter_format, int target_format,
		int depth_format);
	void *methods_34;
	long (__stdcall *GetDeviceCaps)(D3D_OBJECT *d3d, int adapter, int device_type, D3D_CAPS *caps);
} D3D_OBJECT_VTBL;

struct D3D_OBJECT
{
	D3D_OBJECT_VTBL *lpVtbl;
};

typedef struct
{
	void *methods_0[2];
	unsigned long (__stdcall *Release)(D3D_QUERY *query);
} D3D_QUERY_VTBL;

struct D3D_QUERY
{
	D3D_QUERY_VTBL *lpVtbl;
};

typedef struct
{
	void *methods_0[118];
	long (__stdcall *CreateQuery)(D3D_DEVICE *device, int type, D3D_QUERY **query);
} D3D_DEVICE_VTBL;

struct D3D_DEVICE
{
	D3D_DEVICE_VTBL *lpVtbl;
};

typedef struct
{
	D3D_OBJECT *d3d;
	D3D_DEVICE *device;
	char x_4[0x1c - 0x4];
	int x_1c;
	int x_20;
	int x_24;
	int x_28;
	int x_2c;
	int x_30;
	int x_34;
	int x_38;
	int x_3c;
	int adapter_format;
	int x_44;
	int x_48;
	int compressed_textures;
	int shaders;
	int pixel_shaders;
	int pixel_shaders_2;
	int hardware_transform;
	int colour_write;
	int alpha_flip;
	int destination_alpha;
	int windowed_alpha;
	int mip_filter;
	int render_to_argb;
	int large_textures;
	int simultaneous_textures;
	int depth_24_stencil_8;
	int depth_16;
	int non_square_textures;
	int odd_sized_textures;
	int multiply_add;
	int three_textures;
	int maximum_texture_width;
	int maximum_texture_height;
	int blend_operation;
	int x_a4;
	int occlusion_query;
} D3D_STATE;

typedef struct
{
	int width;
	int height;
	int refresh_rate;
	int format;
} DISPLAY_MODE;

/* D3DPRESENT_PARAMETERS */
typedef struct
{
	unsigned int BackBufferWidth;
	unsigned int BackBufferHeight;
	int BackBufferFormat;
	int x_c[11];
} D3D_PRESENT_PARAMETERS;

typedef struct
{
	int format;
	char *name;
} FORMAT_NAME;

#define D3DDEVTYPE_HAL 1
#define D3DRTYPE_TEXTURE 3
#define D3DUSAGE_RENDERTARGET 1
#define D3DFMT_A8R8G8B8 21
#define D3DFMT_X8R8G8B8 22
#define D3DFMT_R5G6B5 23
#define D3DFMT_D24S8 75
#define D3DFMT_D16 80
#define D3DFMT_DXT1 0x31545844
#define D3DFMT_DXT3 0x33545844
#define D3DQUERYTYPE_OCCLUSION 9
#define D3DDEVCAPS_HWTRANSFORMANDLIGHT 0x10000
#define D3DPMISCCAPS_COLORWRITEENABLE 0x80
#define D3DPMISCCAPS_BLENDOP 0x800
#define D3DCAPS3_ALPHA_FULLSCREEN_FLIP_OR_DISCARD 0x20
#define D3DPTFILTERCAPS_MIPFPOINT 0x10000
#define D3DPTEXTURECAPS_SQUAREONLY 0x20
#define D3DTEXOPCAPS_MULTIPLYADD 0x1000000
#define D3DSHADER_VERSION_MAJOR(version) (((version) >> 8) & 0xff)

/* the four ways to draw 3D objects, 3dr_ffp1.c to 3dr_vps2.c */
enum
{
	RENDERER_FIXED_FUNCTION_1 = 1,
	RENDERER_FIXED_FUNCTION_2,
	RENDERER_SHADERS_1,
	RENDERER_SHADERS_2
};

extern D3D_STATE data_5b36f0;
extern D3D_PRESENT_PARAMETERS present_parameters;
extern int selected_display_mode;
extern DISPLAY_MODE *data_58c858;

void select_renderer(void);

int data_58c870 = 0;						/* the renderer */
FORMAT_NAME data_58c874[] =
{
	{20, "D3DFMT_R8G8B8"},
	{21, "D3DFMT_A8R8G8B8"},
	{22, "D3DFMT_X8R8G8B8"},
	{23, "D3DFMT_R5G6B5"},
	{24, "D3DFMT_X1R5G5B5"},
	{25, "D3DFMT_A1R5G5B5"},
	{26, "D3DFMT_A4R4G4B4"},
	{27, "D3DFMT_R3G3B2"},
	{28, "D3DFMT_A8"},
	{29, "D3DFMT_A8R3G3B2"},
	{30, "D3DFMT_X4R4G4B4"},
	{40, "D3DFMT_A8P8"},
	{41, "D3DFMT_P8"},
	{50, "D3DFMT_L8"},
	{51, "D3DFMT_A8L8"},
	{52, "D3DFMT_A4L4"},
	{60, "D3DFMT_V8U8"},
	{61, "D3DFMT_L6V5U5"},
	{62, "D3DFMT_X8L8V8U8"},
	{63, "D3DFMT_Q8W8V8U8"},
	{64, "D3DFMT_V16U16"},
	{1498831189, "D3DFMT_UYVY"},
	{844715353, "D3DFMT_YUY2"},
	{827611204, "D3DFMT_DXT1"},
	{844388420, "D3DFMT_DXT2"},
	{861165636, "D3DFMT_DXT3"},
	{877942852, "D3DFMT_DXT4"},
	{894720068, "D3DFMT_DXT5"},
	{0, "NO FORMAT"}
};

/* source uncertain: that the two flags are cleared by copying alpha_flip, which is 0 there, came from a search */
// FUNCTION: 0x413ef0
void read_d3d_capabilities(void)
{
	D3D_CAPS caps;
	D3D_DISPLAY_MODE mode;

	data_5b36f0.x_1c = 0;
	data_5b36f0.x_20 = 0;
	data_5b36f0.x_24 = 0;
	data_5b36f0.x_28 = 0;
	data_5b36f0.x_2c = 0;
	data_5b36f0.x_34 = 0;
	data_5b36f0.compressed_textures = 0;
	data_5b36f0.shaders = 0;
	data_5b36f0.pixel_shaders = 0;
	data_5b36f0.pixel_shaders_2 = 0;
	data_5b36f0.hardware_transform = 0;
	data_5b36f0.colour_write = 0;
	data_5b36f0.alpha_flip = 0;
	data_5b36f0.destination_alpha = 0;
	data_5b36f0.windowed_alpha = 0;
	data_5b36f0.mip_filter = 0;
	data_5b36f0.render_to_argb = 0;
	data_5b36f0.large_textures = 0;
	data_5b36f0.simultaneous_textures = 0;
	data_5b36f0.depth_24_stencil_8 = 0;
	data_5b36f0.non_square_textures = 0;
	data_5b36f0.multiply_add = 0;
	data_5b36f0.three_textures = 0;
	data_5b36f0.blend_operation = 0;
	data_5b36f0.occlusion_query = 0;
	if (data_5b36f0.d3d->lpVtbl->GetDeviceCaps(data_5b36f0.d3d, application_settings.display_adapter, D3DDEVTYPE_HAL, &caps) >= 0)
	{
		if (caps.DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT)
		{
			data_5b36f0.hardware_transform = 1;
			if (D3DSHADER_VERSION_MAJOR(caps.VertexShaderVersion) >= 1 && D3DSHADER_VERSION_MAJOR(caps.PixelShaderVersion) >= 1)
				data_5b36f0.shaders = 1;
			if (D3DSHADER_VERSION_MAJOR(caps.PixelShaderVersion) >= 1)
				data_5b36f0.pixel_shaders = 1;
			if (D3DSHADER_VERSION_MAJOR(caps.PixelShaderVersion) >= 2)
				data_5b36f0.pixel_shaders_2 = 1;
		}
		if (caps.PrimitiveMiscCaps & D3DPMISCCAPS_BLENDOP)
			data_5b36f0.blend_operation = 1;
		if (caps.PrimitiveMiscCaps & D3DPMISCCAPS_COLORWRITEENABLE)
			data_5b36f0.colour_write = 1;
		if (caps.Caps3 & D3DCAPS3_ALPHA_FULLSCREEN_FLIP_OR_DISCARD)
			data_5b36f0.alpha_flip = 1;
		if (caps.TextureFilterCaps & D3DPTFILTERCAPS_MIPFPOINT)
			data_5b36f0.mip_filter = 1;
		data_5b36f0.non_square_textures = 1;
		if (caps.TextureCaps & D3DPTEXTURECAPS_SQUAREONLY)
			data_5b36f0.non_square_textures = 0;
		data_5b36f0.simultaneous_textures = caps.MaxSimultaneousTextures;
		data_5b36f0.multiply_add = 0;
		data_5b36f0.x_a4 = 0;
		if (caps.TextureOpCaps & D3DTEXOPCAPS_MULTIPLYADD)
		{
			data_5b36f0.multiply_add = 1;
			if (data_5b36f0.simultaneous_textures >= 3 && data_5b36f0.shaders)
				data_5b36f0.three_textures = 1;
		}
		data_5b36f0.maximum_texture_width = caps.MaxTextureWidth;
		data_5b36f0.maximum_texture_height = caps.MaxTextureHeight;
	}
	if (data_5b36f0.d3d->lpVtbl->GetAdapterDisplayMode(data_5b36f0.d3d, application_settings.display_adapter, &mode) >= 0)
		if (data_5b36f0.d3d->lpVtbl->CheckDeviceType(data_5b36f0.d3d, application_settings.display_adapter, D3DDEVTYPE_HAL, mode.Format, D3DFMT_A8R8G8B8, 1) >= 0)
			data_5b36f0.destination_alpha = 1;
	if (data_5b36f0.d3d->lpVtbl->CheckDeviceType(data_5b36f0.d3d, application_settings.display_adapter, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, D3DFMT_A8R8G8B8, 0) >= 0)
		data_5b36f0.windowed_alpha = 1;
	if (!data_5b36f0.alpha_flip)
	{
		data_5b36f0.windowed_alpha = data_5b36f0.alpha_flip;
		data_5b36f0.destination_alpha = data_5b36f0.alpha_flip;
	}
	select_renderer();
}

// FUNCTION: 0x414190
void check_d3d_formats(void)
{
	struct D3D_TEXTURE *texture;
	D3D_QUERY *query;
	D3D_CAPS caps;
	long result;
	int i;

	data_5b36f0.compressed_textures = 1;
	if (data_5b36f0.d3d->lpVtbl->CheckDeviceFormat(data_5b36f0.d3d, application_settings.display_adapter, D3DDEVTYPE_HAL, data_5b36f0.adapter_format, 0, D3DRTYPE_TEXTURE,
		D3DFMT_DXT1) < 0)
		data_5b36f0.compressed_textures = 0;
	if (data_5b36f0.d3d->lpVtbl->CheckDeviceFormat(data_5b36f0.d3d, application_settings.display_adapter, D3DDEVTYPE_HAL, data_5b36f0.adapter_format, 0, D3DRTYPE_TEXTURE,
		D3DFMT_DXT3) < 0)
		data_5b36f0.compressed_textures = 0;
	for (i = 0; data_58c874[i].format; i++)
		data_5b36f0.d3d->lpVtbl->CheckDeviceFormat(data_5b36f0.d3d, application_settings.display_adapter, D3DDEVTYPE_HAL, data_58c858[selected_display_mode].format, 0,
			D3DRTYPE_TEXTURE, data_58c874[i].format);
	data_5b36f0.render_to_argb = data_5b36f0.d3d->lpVtbl->CheckDeviceFormat(data_5b36f0.d3d, application_settings.display_adapter, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8,
		D3DUSAGE_RENDERTARGET, D3DRTYPE_TEXTURE, D3DFMT_A8R8G8B8) >= 0;
	data_5b36f0.depth_16 = 0;
	data_5b36f0.depth_24_stencil_8 = 0;
	if (data_5b36f0.d3d->lpVtbl->CheckDepthStencilMatch(data_5b36f0.d3d, application_settings.display_adapter, D3DDEVTYPE_HAL, data_58c858[selected_display_mode].format, present_parameters.BackBufferFormat,
		D3DFMT_D16) >= 0)
		data_5b36f0.depth_16 = 1;
	if (data_5b36f0.d3d->lpVtbl->CheckDepthStencilMatch(data_5b36f0.d3d, application_settings.display_adapter, D3DDEVTYPE_HAL, data_58c858[selected_display_mode].format, present_parameters.BackBufferFormat,
		D3DFMT_D24S8) >= 0)
		data_5b36f0.depth_24_stencil_8 = 1;
	result = data_5b36f0.device->lpVtbl->CreateQuery(data_5b36f0.device, D3DQUERYTYPE_OCCLUSION, &query);
	if (result < 0)
		data_5b36f0.occlusion_query = 0;
	else
	{
		data_5b36f0.occlusion_query = 1;
		query->lpVtbl->Release(query);
	}
	if (!create_d3d_texture(47, 47, 1, 1, D3DFMT_X8R8G8B8, 0, &texture))
		data_5b36f0.odd_sized_textures = 0;
	else
	{
		data_5b36f0.odd_sized_textures = 1;
		release_d3d_texture(texture);
		texture = 0;
	}
	result = data_5b36f0.d3d->lpVtbl->CheckDeviceFormat(data_5b36f0.d3d, application_settings.display_adapter, D3DDEVTYPE_HAL, data_5b36f0.adapter_format,
		D3DUSAGE_RENDERTARGET, D3DRTYPE_TEXTURE, D3DFMT_R5G6B5);
	if (result < 0)
		result = data_5b36f0.d3d->lpVtbl->CheckDeviceFormat(data_5b36f0.d3d, application_settings.display_adapter, D3DDEVTYPE_HAL, data_5b36f0.adapter_format,
			D3DUSAGE_RENDERTARGET, D3DRTYPE_TEXTURE, D3DFMT_A8R8G8B8);
	if (result < 0 || data_5b36f0.d3d->lpVtbl->GetDeviceCaps(data_5b36f0.d3d, application_settings.display_adapter, D3DDEVTYPE_HAL, &caps) < 0)
		data_5b36f0.large_textures = 0;
	else if (caps.MaxTextureWidth == 256 && caps.MaxTextureHeight == 256)
		data_5b36f0.large_textures = 0;
	else
		data_5b36f0.large_textures = 1;
}

// FUNCTION: 0x414450
void select_renderer(void)
{
	data_58c870 = RENDERER_FIXED_FUNCTION_1;
	if (data_5b36f0.simultaneous_textures >= 2)
		data_58c870 = RENDERER_FIXED_FUNCTION_2;
	if (data_5b36f0.simultaneous_textures >= 3 && data_5b36f0.pixel_shaders && data_5b36f0.shaders && data_5b36f0.multiply_add &&
		data_5b36f0.three_textures && data_5b36f0.colour_write)
		data_58c870 = RENDERER_SHADERS_1;
	if (data_5b36f0.simultaneous_textures >= 3 && data_5b36f0.pixel_shaders && data_5b36f0.pixel_shaders_2 && data_5b36f0.shaders &&
		data_5b36f0.multiply_add && data_5b36f0.three_textures && data_5b36f0.colour_write)
		data_58c870 = RENDERER_SHADERS_2;
}

// FUNCTION: 0x4144f0
int func_4144f0(void)
{
	return data_58c870;
}

// FUNCTION: 0x414500
void func_414500(int value)
{
	data_5b36f0.x_20 = value;
}

// FUNCTION: 0x414510
void func_414510(int value)
{
	data_5b36f0.x_24 = value;
}

// FUNCTION: 0x414520
char *get_d3d_format_name(int format)
{
	int i;

	for (i = 0; data_58c874[i].format; i++)
		if (format == data_58c874[i].format)
			return data_58c874[i].name;
	return data_58c874[i].name;
}

// FUNCTION: 0x414550
char *func_414550(void)
{
	return application_settings.network_player_name;
}

// FUNCTION: 0x414560
int func_414560(void)
{
	return application_settings.network_port;
}

// FUNCTION: 0x414570
char *func_414570(void)
{
	return application_settings.network_interface;
}
