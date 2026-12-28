/* What the graphics card can do: Direct3D's capabilities are read into flags, and one of the four renderers is chosen from them. Original
name and file unknown; names are ours, except Direct3D's. Original range 0x413ef0-0x414576. */

#include <d3dwrap.h>
#include <appset.h>
#include <d3dinfo.h>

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

extern D3D_PRESENT_PARAMETERS present_parameters;
extern int selected_display_mode;
extern DISPLAY_MODE *display_modes;

void select_renderer(void);

APPLICATION_SETTINGS application_settings;
int renderer_type = 0;						/* the renderer */
FORMAT_NAME display_format_names[] =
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

	d3d.windowed = 0;
	d3d.rendered_textures = 0;
	d3d.x_28 = 0;
	d3d.mixed_vertex_processing = 0;
	d3d.back_buffer_alpha = 0;
	d3d.software_vertex_processing = 0;
	d3d.compressed_textures = 0;
	d3d.shaders = 0;
	d3d.pixel_shaders = 0;
	d3d.pixel_shaders_2 = 0;
	d3d.hardware_transform = 0;
	d3d.colour_write = 0;
	d3d.alpha_flip = 0;
	d3d.destination_alpha = 0;
	d3d.windowed_alpha = 0;
	d3d.mip_filter = 0;
	d3d.render_to_argb = 0;
	d3d.large_textures = 0;
	d3d.simultaneous_textures = 0;
	d3d.depth_24_stencil_8 = 0;
	d3d.non_square_textures = 0;
	d3d.multiply_add = 0;
	d3d.three_textures = 0;
	d3d.blend_operation = 0;
	d3d.occlusion_query = 0;
	if (d3d.object->lpVtbl->GetDeviceCaps(d3d.object, application_settings.display_adapter, D3DDEVTYPE_HAL, &caps) >= 0)
	{
		if (caps.DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT)
		{
			d3d.hardware_transform = 1;
			if (D3DSHADER_VERSION_MAJOR(caps.VertexShaderVersion) >= 1 && D3DSHADER_VERSION_MAJOR(caps.PixelShaderVersion) >= 1)
				d3d.shaders = 1;
			if (D3DSHADER_VERSION_MAJOR(caps.PixelShaderVersion) >= 1)
				d3d.pixel_shaders = 1;
			if (D3DSHADER_VERSION_MAJOR(caps.PixelShaderVersion) >= 2)
				d3d.pixel_shaders_2 = 1;
		}
		if (caps.PrimitiveMiscCaps & D3DPMISCCAPS_BLENDOP)
			d3d.blend_operation = 1;
		if (caps.PrimitiveMiscCaps & D3DPMISCCAPS_COLORWRITEENABLE)
			d3d.colour_write = 1;
		if (caps.Caps3 & D3DCAPS3_ALPHA_FULLSCREEN_FLIP_OR_DISCARD)
			d3d.alpha_flip = 1;
		if (caps.TextureFilterCaps & D3DPTFILTERCAPS_MIPFPOINT)
			d3d.mip_filter = 1;
		d3d.non_square_textures = 1;
		if (caps.TextureCaps & D3DPTEXTURECAPS_SQUAREONLY)
			d3d.non_square_textures = 0;
		d3d.simultaneous_textures = caps.MaxSimultaneousTextures;
		d3d.multiply_add = 0;
		d3d.x_a8 = 0;
		if (caps.TextureOpCaps & D3DTEXOPCAPS_MULTIPLYADD)
		{
			d3d.multiply_add = 1;
			if (d3d.simultaneous_textures >= 3 && d3d.shaders)
				d3d.three_textures = 1;
		}
		d3d.maximum_texture_width = caps.MaxTextureWidth;
		d3d.maximum_texture_height = caps.MaxTextureHeight;
	}
	if (d3d.object->lpVtbl->GetAdapterDisplayMode(d3d.object, application_settings.display_adapter, &mode) >= 0)
		if (d3d.object->lpVtbl->CheckDeviceType(d3d.object, application_settings.display_adapter, D3DDEVTYPE_HAL, mode.Format, D3DFMT_A8R8G8B8, 1) >= 0)
			d3d.destination_alpha = 1;
	if (d3d.object->lpVtbl->CheckDeviceType(d3d.object, application_settings.display_adapter, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, D3DFMT_A8R8G8B8, 0) >= 0)
		d3d.windowed_alpha = 1;
	if (!d3d.alpha_flip)
	{
		d3d.windowed_alpha = d3d.alpha_flip;
		d3d.destination_alpha = d3d.alpha_flip;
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

	d3d.compressed_textures = 1;
	if (d3d.object->lpVtbl->CheckDeviceFormat(d3d.object, application_settings.display_adapter, D3DDEVTYPE_HAL, d3d.adapter_format, 0, D3DRTYPE_TEXTURE,
		D3DFMT_DXT1) < 0)
		d3d.compressed_textures = 0;
	if (d3d.object->lpVtbl->CheckDeviceFormat(d3d.object, application_settings.display_adapter, D3DDEVTYPE_HAL, d3d.adapter_format, 0, D3DRTYPE_TEXTURE,
		D3DFMT_DXT3) < 0)
		d3d.compressed_textures = 0;
	for (i = 0; display_format_names[i].format; i++)
		d3d.object->lpVtbl->CheckDeviceFormat(d3d.object, application_settings.display_adapter, D3DDEVTYPE_HAL, display_modes[selected_display_mode].format, 0,
			D3DRTYPE_TEXTURE, display_format_names[i].format);
	d3d.render_to_argb = d3d.object->lpVtbl->CheckDeviceFormat(d3d.object, application_settings.display_adapter, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8,
		D3DUSAGE_RENDERTARGET, D3DRTYPE_TEXTURE, D3DFMT_A8R8G8B8) >= 0;
	d3d.depth_16 = 0;
	d3d.depth_24_stencil_8 = 0;
	if (d3d.object->lpVtbl->CheckDepthStencilMatch(d3d.object, application_settings.display_adapter, D3DDEVTYPE_HAL, display_modes[selected_display_mode].format, present_parameters.BackBufferFormat,
		D3DFMT_D16) >= 0)
		d3d.depth_16 = 1;
	if (d3d.object->lpVtbl->CheckDepthStencilMatch(d3d.object, application_settings.display_adapter, D3DDEVTYPE_HAL, display_modes[selected_display_mode].format, present_parameters.BackBufferFormat,
		D3DFMT_D24S8) >= 0)
		d3d.depth_24_stencil_8 = 1;
	result = d3d.device->lpVtbl->CreateQuery(d3d.device, D3DQUERYTYPE_OCCLUSION, &query);
	if (result < 0)
		d3d.occlusion_query = 0;
	else
	{
		d3d.occlusion_query = 1;
		query->lpVtbl->Release(query);
	}
	if (!create_d3d_texture(47, 47, 1, 1, D3DFMT_X8R8G8B8, 0, &texture))
		d3d.odd_sized_textures = 0;
	else
	{
		d3d.odd_sized_textures = 1;
		release_d3d_texture(texture);
		texture = 0;
	}
	result = d3d.object->lpVtbl->CheckDeviceFormat(d3d.object, application_settings.display_adapter, D3DDEVTYPE_HAL, d3d.adapter_format,
		D3DUSAGE_RENDERTARGET, D3DRTYPE_TEXTURE, D3DFMT_R5G6B5);
	if (result < 0)
		result = d3d.object->lpVtbl->CheckDeviceFormat(d3d.object, application_settings.display_adapter, D3DDEVTYPE_HAL, d3d.adapter_format,
			D3DUSAGE_RENDERTARGET, D3DRTYPE_TEXTURE, D3DFMT_A8R8G8B8);
	if (result < 0 || d3d.object->lpVtbl->GetDeviceCaps(d3d.object, application_settings.display_adapter, D3DDEVTYPE_HAL, &caps) < 0)
		d3d.large_textures = 0;
	else if (caps.MaxTextureWidth == 256 && caps.MaxTextureHeight == 256)
		d3d.large_textures = 0;
	else
		d3d.large_textures = 1;
}

// FUNCTION: 0x414450
void select_renderer(void)
{
	renderer_type = RENDERER_FIXED_FUNCTION_1;
	if (d3d.simultaneous_textures >= 2)
		renderer_type = RENDERER_FIXED_FUNCTION_2;
	if (d3d.simultaneous_textures >= 3 && d3d.pixel_shaders && d3d.shaders && d3d.multiply_add &&
		d3d.three_textures && d3d.colour_write)
		renderer_type = RENDERER_SHADERS_1;
	if (d3d.simultaneous_textures >= 3 && d3d.pixel_shaders && d3d.pixel_shaders_2 && d3d.shaders &&
		d3d.multiply_add && d3d.three_textures && d3d.colour_write)
		renderer_type = RENDERER_SHADERS_2;
}

// FUNCTION: 0x4144f0
int get_renderer_type(void)
{
	return renderer_type;
}

// FUNCTION: 0x414500
void set_rendered_textures_supported(int value)
{
	d3d.rendered_textures = value;
}

// FUNCTION: 0x414510
void set_d3d_unknown_28(int value)
{
	d3d.x_28 = value;
}

// FUNCTION: 0x414520
char *get_d3d_format_name(int format)
{
	int i;

	for (i = 0; display_format_names[i].format; i++)
		if (format == display_format_names[i].format)
			return display_format_names[i].name;
	return display_format_names[i].name;
}

// FUNCTION: 0x414550
char *get_network_player_name_setting(void)
{
	return application_settings.network_player_name;
}

// FUNCTION: 0x414560
int get_network_port_setting(void)
{
	return application_settings.network_port;
}

// FUNCTION: 0x414570
char *get_network_interface_setting(void)
{
	return application_settings.network_interface;
}
