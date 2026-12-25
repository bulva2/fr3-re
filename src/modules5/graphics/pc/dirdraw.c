/* \modules5\graphics\pc\dirdraw.c: starting Direct3D, setting the display resolution, showing the finished frame, and what happens
when the device is lost. Names are ours. */

#include <string.h>
#include <math.h>
#include <windows.h>
#include <debug.h>
#include <dxerror.h>
#include <memalloc.h>
#include <safemem.h>
#include <maths.h>
#include <fpu.h>
#include <colour.h>
#include <winmain.h>
#include <vertex.h>
#include <d3dwrap.h>
#include <textsys.h>
#include <pshader.h>
#include <appset.h>

#define MAXIMUM_DEVICE_FUNCTIONS 32
#define MAXIMUM_DISPLAY_FORMATS 256
#define D3D_SDK_VERSION 31
#define D3DFMT_A8R8G8B8 21
#define D3DFMT_R5G6B5 23
#define D3DFMT_D24S8 75
#define D3DFMT_D16 80
#define D3DERR_DEVICELOST 0x88760868
#define D3DERR_DEVICENOTRESET 0x88760869

#define DISPLAY_WINDOWED 1
#define DISPLAY_FULLSCREEN 2

typedef struct D3D_OBJECT D3D_OBJECT;
typedef struct D3D_DEVICE D3D_DEVICE;
typedef struct D3D_SURFACE D3D_SURFACE;
typedef struct D3D_LEVEL_TEXTURE D3D_LEVEL_TEXTURE;
typedef struct D3D_CUBE_TEXTURE D3D_CUBE_TEXTURE;

typedef struct
{
	int width;
	int height;
	unsigned int refresh_rate;
	int format;
} DISPLAY_MODE;

/* D3DADAPTER_IDENTIFIER9 */
typedef struct
{
	char Driver[512];
	char Description[512];
	char x_400[0x4c];
} D3D_ADAPTER;

/* D3DPRESENT_PARAMETERS */
typedef struct
{
	unsigned int BackBufferWidth;
	unsigned int BackBufferHeight;
	int BackBufferFormat;
	unsigned int BackBufferCount;
	int MultiSampleType;
	unsigned int MultiSampleQuality;
	int SwapEffect;
	HWND hDeviceWindow;
	int Windowed;
	int EnableAutoDepthStencil;
	int AutoDepthStencilFormat;
	unsigned int Flags;
	unsigned int FullScreen_RefreshRateInHz;
	unsigned int PresentationInterval;
} D3D_PRESENT_PARAMETERS;

typedef struct
{
	int Pitch;
	unsigned char *pBits;
} D3D_LOCKED_RECT;

typedef struct
{
	int x_0[8];
} D3D_SURFACE_DESC;

typedef struct
{
	void *methods_0[2];
	long (__stdcall *Release)(D3D_OBJECT *d3d);
	void *methods_c;
	int (__stdcall *GetAdapterCount)(D3D_OBJECT *d3d);
	long (__stdcall *GetAdapterIdentifier)(D3D_OBJECT *d3d, int adapter, int flags, D3D_ADAPTER *identifier);
	int (__stdcall *GetAdapterModeCount)(D3D_OBJECT *d3d, int adapter, int format);
	long (__stdcall *EnumAdapterModes)(D3D_OBJECT *d3d, int adapter, int format, int mode, DISPLAY_MODE *display_mode);
	long (__stdcall *GetAdapterDisplayMode)(D3D_OBJECT *d3d, int adapter, DISPLAY_MODE *mode);
	void *methods_24[7];
	long (__stdcall *CreateDevice)(D3D_OBJECT *d3d, int adapter, int type, HWND window, int flags, D3D_PRESENT_PARAMETERS *present, D3D_DEVICE **device);
} D3D_OBJECT_VTBL;

struct D3D_OBJECT
{
	D3D_OBJECT_VTBL *lpVtbl;
};

typedef struct
{
	void *methods_0[3];
	long (__stdcall *TestCooperativeLevel)(D3D_DEVICE *device);
	void *methods_10[12];
	long (__stdcall *Reset)(D3D_DEVICE *device, D3D_PRESENT_PARAMETERS *present);
	long (__stdcall *Present)(D3D_DEVICE *device, void *source, void *destination, HWND window, void *region);
	void *methods_48[3];
	void (__stdcall *SetGammaRamp)(D3D_DEVICE *device, int swap_chain, int flags, void *ramp);
	void *methods_58[11];
	long (__stdcall *GetFrontBufferData)(D3D_DEVICE *device, int swap_chain, D3D_SURFACE *surface);
	void *methods_88[2];
	long (__stdcall *CreateOffscreenPlainSurface)(D3D_DEVICE *device, int width, int height, int format, int pool, D3D_SURFACE **surface, void *handle);
	void *methods_94[3];
	long (__stdcall *GetDepthStencilSurface)(D3D_DEVICE *device, D3D_SURFACE **surface);
	long (__stdcall *BeginScene)(D3D_DEVICE *device);
	long (__stdcall *EndScene)(D3D_DEVICE *device);
} D3D_DEVICE_VTBL;

struct D3D_DEVICE
{
	D3D_DEVICE_VTBL *lpVtbl;
};

typedef struct
{
	void *methods_0[12];
	long (__stdcall *GetDesc)(D3D_SURFACE *surface, D3D_SURFACE_DESC *description);
	long (__stdcall *LockRect)(D3D_SURFACE *surface, D3D_LOCKED_RECT *locked, void *rect, int flags);
	long (__stdcall *UnlockRect)(D3D_SURFACE *surface);
} D3D_SURFACE_VTBL;

struct D3D_SURFACE
{
	D3D_SURFACE_VTBL *lpVtbl;
};

typedef struct
{
	void *methods_0[18];
	long (__stdcall *GetSurfaceLevel)(D3D_LEVEL_TEXTURE *texture, int level, D3D_SURFACE **surface);
	long (__stdcall *LockRect)(D3D_LEVEL_TEXTURE *texture, int level, D3D_LOCKED_RECT *locked, void *rect, int flags);
	long (__stdcall *UnlockRect)(D3D_LEVEL_TEXTURE *texture, int level);
} D3D_LEVEL_TEXTURE_VTBL;

struct D3D_LEVEL_TEXTURE
{
	D3D_LEVEL_TEXTURE_VTBL *lpVtbl;
};

typedef struct
{
	void *methods_0[19];
	long (__stdcall *LockRect)(D3D_CUBE_TEXTURE *texture, int face, int level, D3D_LOCKED_RECT *locked, void *rect, int flags);
	long (__stdcall *UnlockRect)(D3D_CUBE_TEXTURE *texture, int face, int level);
} D3D_CUBE_TEXTURE_VTBL;

struct D3D_CUBE_TEXTURE
{
	D3D_CUBE_TEXTURE_VTBL *lpVtbl;
};

typedef struct
{
	D3D_OBJECT *d3d;
	D3D_DEVICE *device;
	D3D_SURFACE *front_buffer;
	D3D_SURFACE *back_buffer;
	D3D_SURFACE *zbuffer;
	D3D_SURFACE *target;
	D3D_SURFACE *target_zbuffer;
	D3D_LEVEL_TEXTURE *target_texture;
	int windowed;
	int x_24;
	int x_28;
	int mixed_vertex_processing;
	int back_buffer_alpha;
	int number_of_bits;
	int software_vertex_processing;
	int x_3c;
	int x_40;
	int adapter_format;
	int back_buffer_format;
	int device_lost;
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
	void (*lost_function)(void);
	void (*restore_function)(void);
} DEVICE_FUNCTIONS;

typedef struct
{
	int format;
	char *name;
} FORMAT_NAME;

extern FORMAT_NAME data_58c874[];
extern D3D_STATE data_5b36f0;
extern int data_58c968;
extern int close_requested;
extern D3D_OBJECT *(__stdcall *Direct3DCreate9_function)(int version);

extern int call_in_main_thread(int (*function)(LPARAM arg), LPARAM arg);
extern void func_417000(void);
extern void clear_psd_layers(void);
extern void read_d3d_capabilities(void);
extern void check_d3d_formats(void);
extern int get_d3d_format_number_of_bits(int format);
extern unsigned int func_4144f0(void);
extern int func_414a90(void);
extern void func_414b10(void);
extern void func_414b60(void);
extern void func_414f20(void);
extern void func_415e80(int a);
extern void func_415eb0(int a);
extern void func_418050(RGB_COLOUR colour);
extern void func_418a30(void);
extern void func_418a80(void);
extern void initialise_d3d_state(void);
extern void initialise_vertex_shaders(void);
extern void set_ui_viewport(float x1, float y1, float x2, float y2);
extern void set_d3d_alpha_fog_zbuffer(int alpha, int fog, int zbuffer, int zbuffer_write);
extern void set_d3d_flat_shading(void);
extern void set_d3d_texture(int stage, void *texture);
extern unsigned long get_d3d_render_state(int state);
extern void set_d3d_render_state_without_flush(int state, unsigned long value);
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, unsigned long value);
extern void set_d3d_sampler_state_without_flush(int stage, int state, unsigned long value);
extern void draw_flat_polygon(VERTEX *polygon, unsigned long colour, unsigned long specular);

MEMORY_POOL dirdraw_memory_pool = NO_MEMORY_POOL;
int number_of_device_functions = 0;
void (*device_lost_function)(void) = 0;
void (*device_restored_function)(void) = 0;
volatile int data_58c850 = 1;				/* the device is ready */
D3D_ADAPTER *display_adapters = 0;
DISPLAY_MODE *data_58c858 = 0;				/* the display modes */
D3D_SURFACE *synchronise_surfaces[2] = {0, 0};
int synchronise_index = 0;
int draw_screen_border = 0;
int dirdraw_initialised = 0;
unsigned short gamma_ramp[3][256];
DEVICE_FUNCTIONS device_callback_functions[MAXIMUM_DEVICE_FUNCTIONS];
D3D_PRESENT_PARAMETERS present_parameters;
int refresh_rate;
int number_of_modes;
HWND d3d_window;
int recreate_render_target;
int number_of_display_adapters;
int selected_display_mode;
int display_colour_depth;
int application_video_width;
int application_video_height;

extern void draw_textured_flat_polygon(VERTEX *polygon, unsigned long colour, unsigned long specular);
extern long __stdcall GetWindowLongA(HWND window, int index);
extern long __stdcall SetWindowLongA(HWND window, int index, long value);
extern HMENU __stdcall GetMenu(HWND window);
extern int __stdcall AdjustWindowRectEx(RECT *rect, unsigned long style, int menu, unsigned long ex_style);
extern int __stdcall SetWindowPos(HWND window, HWND after, int x, int y, int width, int height, unsigned int flags);
extern int __stdcall SystemParametersInfoA(unsigned int action, unsigned int param, void *data, unsigned int flags);
extern int __stdcall GetWindowRect(HWND window, RECT *rect);
extern void __stdcall Sleep(unsigned long time);
extern void *__stdcall SetCursor(void *cursor);

int initialise_direct3d(int unused);
void shutdown_dirdraw(void);
int flip_screen_colour(int a, int b, int c, RGB_COLOUR colour);
void release_screen_surfaces(void);
void restore_screen_surfaces(void);
int create_d3d_device(LPARAM arg);
int test_d3d_device(LPARAM arg);
void wait_for_d3d_device(void);
int reset_d3d_device(LPARAM arg);
void get_screen_surfaces(void);
void create_screen_target(void);
void release_screen_target(void);
void set_gamma_ramp(void);
void add_device_functions(void (*lost_function)(void), void (*restore_function)(void));
void call_device_functions(int lost);
void create_synchronise_surfaces(void);
void release_synchronise_surfaces(void);
void synchronise_with_gpu(void);

// FUNCTION: 0x4120b0
int initialise_dirdraw(int a)
{
	dirdraw_memory_pool = create_memory_pool("Dirdraw");
	memset(&data_5b36f0, 0, sizeof(data_5b36f0));
	initialise_graphics_colours();
	add_shutdown_function(shutdown_dirdraw);
	func_417000();
	clear_psd_layers();
	if (!initialise_direct3d(a))
		return 0;
	dirdraw_initialised = 1;
	read_d3d_capabilities();
	set_fpu_control_word();
	d3d_window = 0;
	return 1;
}

// FUNCTION: 0x412120
int is_dirdraw_initialised(void)
{
	return dirdraw_initialised;
}

// FUNCTION: 0x412130
int initialise_direct3d(int unused)
{
	int formats[MAXIMUM_DISPLAY_FORMATS];
	int number_of_formats;
	int count;
	int loop;
	int mode;

	data_5b36f0.d3d = 0;
	data_5b36f0.device = 0;
	number_of_display_adapters = 0;
	display_adapters = 0;
	data_5b36f0.d3d = Direct3DCreate9_function(D3D_SDK_VERSION);
	if (!data_5b36f0.d3d)
	{
#line 282 "\modules5\graphics\pc\dirdraw.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to initialise Direct3d");
	}
	number_of_display_adapters = data_5b36f0.d3d->lpVtbl->GetAdapterCount(data_5b36f0.d3d);
	display_adapters = safe_malloc_aligned_memory(dirdraw_memory_pool, number_of_display_adapters * sizeof(D3D_ADAPTER), 0);
	for (loop = 0; loop < number_of_display_adapters; loop++)
	{
		if (data_5b36f0.d3d->lpVtbl->GetAdapterIdentifier(data_5b36f0.d3d, loop, 0, &display_adapters[loop]) < 0)
		{
#line 301 "\modules5\graphics\pc\dirdraw.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to get info on an adapter");
		}
	}
	{
		D3D_ADAPTER identifier;
		int number_of_adapters = data_5b36f0.d3d->lpVtbl->GetAdapterCount(data_5b36f0.d3d);

		for (loop = 0; loop < number_of_adapters; loop++)
		{
			if (data_5b36f0.d3d->lpVtbl->GetAdapterIdentifier(data_5b36f0.d3d, loop, 0, &identifier) < 0)
			{
				application_settings.display_adapter = 0;
				break;
			}
			if (strcmp(application_settings.display_adapter_name, identifier.Description) == 0)
			{
				application_settings.display_adapter = loop;
				break;
			}
		}
		if (loop == number_of_adapters)
			application_settings.display_adapter = 0;
	}
	number_of_formats = 0;
	formats[number_of_formats++] = 20;
	formats[number_of_formats++] = 21;
	formats[number_of_formats++] = 22;
	formats[number_of_formats++] = 23;
	formats[number_of_formats++] = 24;
	formats[number_of_formats++] = 25;
	formats[number_of_formats++] = 26;
	formats[number_of_formats++] = 29;
	formats[number_of_formats++] = 30;
	formats[number_of_formats++] = 31;
	formats[number_of_formats++] = 32;
	formats[number_of_formats++] = 33;
	formats[number_of_formats++] = 35;
	formats[number_of_formats++] = 36;
	number_of_modes = 0;
	for (loop = 0; loop < number_of_formats; loop++)
		number_of_modes += data_5b36f0.d3d->lpVtbl->GetAdapterModeCount(data_5b36f0.d3d, application_settings.display_adapter, formats[loop]);
	data_58c858 = safe_malloc_aligned_memory(dirdraw_memory_pool, number_of_modes * sizeof(DISPLAY_MODE), 0);
	count = 0;
	for (loop = 0; loop < number_of_formats; loop++)
	{
		int adapter_modes = data_5b36f0.d3d->lpVtbl->GetAdapterModeCount(data_5b36f0.d3d, application_settings.display_adapter, formats[loop]);

		for (mode = 0; mode < adapter_modes; mode++)
		{
			if (data_5b36f0.d3d->lpVtbl->EnumAdapterModes(data_5b36f0.d3d, application_settings.display_adapter, formats[loop], mode, &data_58c858[count]) < 0)
			{
#line 390 "\modules5\graphics\pc\dirdraw.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unable to get display mode from adapter");
			}
			count++;
		}
	}
	return 1;
}

// FUNCTION: 0x412460
void shutdown_dirdraw(void)
{
	if (data_5b36f0.target_zbuffer)
	{
		release_d3d_surface((struct D3D_TEXTURE *)data_5b36f0.target_zbuffer);
		data_5b36f0.target_zbuffer = 0;
	}
	release_screen_target();
	if (data_5b36f0.front_buffer)
	{
		release_d3d_surface((struct D3D_TEXTURE *)data_5b36f0.front_buffer);
		data_5b36f0.front_buffer = 0;
	}
	if (data_5b36f0.back_buffer)
	{
		release_d3d_surface((struct D3D_TEXTURE *)data_5b36f0.back_buffer);
		data_5b36f0.back_buffer = 0;
	}
	if (data_5b36f0.zbuffer)
	{
		release_d3d_surface((struct D3D_TEXTURE *)data_5b36f0.zbuffer);
		data_5b36f0.zbuffer = 0;
	}
	release_synchronise_surfaces();
	if (data_5b36f0.d3d)
	{
		long result = data_5b36f0.d3d->lpVtbl->Release(data_5b36f0.d3d);

		if (result < 0)
		{
#line 448 "\modules5\graphics\pc\dirdraw.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to release d3d8: %s", get_dx_error_name(result));
		}
		data_5b36f0.d3d = 0;
	}
}

// FUNCTION: 0x412540
void set_display_window(HWND window)
{
	d3d_window = window;
}

// FUNCTION: 0x412550
int lock_d3d_texture(D3D_LEVEL_TEXTURE *texture, int level, unsigned char **data, int *pitch)
{
	D3D_LOCKED_RECT locked;
	long result;

	*data = 0;
	*pitch = 0;
	result = texture->lpVtbl->LockRect(texture, level, &locked, 0, 0x800);
	if (result < 0)
	{
#line 487 "\modules5\graphics\pc\dirdraw.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("failed to lock surface: %s", get_dx_error_name(result));
		return 0;
	}
	if (!locked.pBits)
	{
#line 494 "\modules5\graphics\pc\dirdraw.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Locked surface, but got a NULL pointer..... odd....");
	}
	*data = locked.pBits;
	*pitch = locked.Pitch;
	return 1;
}

// FUNCTION: 0x4125f0
int unlock_d3d_texture(D3D_LEVEL_TEXTURE *texture, int level)
{
	long result = texture->lpVtbl->UnlockRect(texture, level);

	if (result < 0)
	{
#line 519 "\modules5\graphics\pc\dirdraw.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to unlock surface: %s", get_dx_error_name(result));
		return 0;
	}
	return 1;
}

// FUNCTION: 0x412640
int lock_d3d_surface(D3D_SURFACE *surface, unsigned char **data, int *pitch)
{
	D3D_LOCKED_RECT locked;
	long result;

	if (!surface)
	{
		if (!data_5b36f0.front_buffer)
			return 0;
		result = data_5b36f0.device->lpVtbl->GetFrontBufferData(data_5b36f0.device, 0, data_5b36f0.front_buffer);
		if (result < 0)
		{
#line 555 "\modules5\graphics\pc\dirdraw.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to get front buffer", get_dx_error_name(result));
		}
		surface = data_5b36f0.front_buffer;
	}
	*data = 0;
	*pitch = 0;
	result = surface->lpVtbl->LockRect(surface, &locked, 0, 0x8800);
	if (result < 0)
	{
#line 572 "\modules5\graphics\pc\dirdraw.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("failed to lock surface: %s", get_dx_error_name(result));
		return 0;
	}
	if (!locked.pBits)
	{
#line 579 "\modules5\graphics\pc\dirdraw.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Locked surface, but got a NULL pointer..... odd....");
	}
	*data = locked.pBits;
	*pitch = locked.Pitch;
	return 1;
}

// FUNCTION: 0x412740
int unlock_d3d_surface(D3D_SURFACE *surface)
{
	long result;

	if (!surface)
	{
		if (!data_5b36f0.front_buffer)
			return 0;
		surface = data_5b36f0.front_buffer;
	}
	result = surface->lpVtbl->UnlockRect(surface);
	if (result < 0)
	{
#line 615 "\modules5\graphics\pc\dirdraw.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to unlock surface: %s", get_dx_error_name(result));
		return 0;
	}
	return 1;
}

// FUNCTION: 0x4127a0
int lock_d3d_cube_texture(D3D_CUBE_TEXTURE *texture, int face, unsigned char **data, int *pitch)
{
	D3D_LOCKED_RECT locked;
	long result;

	*data = 0;
	*pitch = 0;
	result = texture->lpVtbl->LockRect(texture, face, 0, &locked, 0, 0);
	if (result < 0)
	{
#line 646 "\modules5\graphics\pc\dirdraw.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("failed to lock surface: %s", get_dx_error_name(result));
		return 0;
	}
	if (!locked.pBits)
	{
#line 653 "\modules5\graphics\pc\dirdraw.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Locked surface, but got a NULL pointer..... odd....");
	}
	*data = locked.pBits;
	*pitch = locked.Pitch;
	return 1;
}

// FUNCTION: 0x412840
int unlock_d3d_cube_texture(D3D_CUBE_TEXTURE *texture, int face)
{
	long result = texture->lpVtbl->UnlockRect(texture, face, 0);

	if (result < 0)
	{
#line 679 "\modules5\graphics\pc\dirdraw.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to unlock surface: %s", get_dx_error_name(result));
		return 0;
	}
	return 1;
}

// FUNCTION: 0x412890
int flip_screen(void)
{
	flip_screen_colour(0, 0, 0, sys_col_white);
	return 1;
}

#define DRAW_BORDER(x1, y1, x2, y2)	\
	polygon[0].i = x1;	\
	polygon[0].j = y1;	\
	polygon[1].i = x2;	\
	polygon[1].j = y1;	\
	polygon[2].i = x2;	\
	polygon[2].j = y2;	\
	polygon[3].i = x1;	\
	polygon[3].j = y2;	\
	draw_flat_polygon(polygon, *(unsigned long *)&border, *(unsigned long *)&specular);

/* source uncertain: the order of the declarations came from a search */
// FUNCTION: 0x4128b0
int flip_screen_colour(int a, int b, int c, RGB_COLOUR colour)
{
	unsigned long cull_mode;
	long result;

	if (draw_screen_border && func_414a90())
	{
		VERTEX polygon[4];
		RGB_COLOUR border;
		RGB_COLOUR specular;

		set_d3d_alpha_fog_zbuffer(1, 0, 0, 0);
		set_d3d_flat_shading();
		border.r = 0xff;
		border.g = 0;
		border.b = 0xff;
		border.a = 0x80;
		specular.r = 0;
		specular.g = 0;
		specular.b = 0;
		specular.a = 0xff;
		polygon[0].z = 10.0f;
		polygon[1].z = 10.0f;
		polygon[2].z = 10.0f;
		polygon[3].z = 10.0f;
		polygon[0].q = 0.1f;
		polygon[1].q = 0.1f;
		polygon[2].q = 0.1f;
		polygon[3].q = 0.1f;
		polygon[0].next_vertex = &polygon[1];
		polygon[1].next_vertex = &polygon[2];
		polygon[2].next_vertex = &polygon[3];
		polygon[3].next_vertex = 0;
		DRAW_BORDER(0.0f, 0.0f, application_video_width, application_video_height * 0.075f)
		DRAW_BORDER(0.0f, application_video_height - application_video_height * 0.075f, application_video_width, application_video_height)
		DRAW_BORDER(0.0f, application_video_height * 0.075f, application_video_width * 0.05f, application_video_height - application_video_height * 0.075f)
		DRAW_BORDER(application_video_width - application_video_width * 0.05f, application_video_height * 0.075f, application_video_width, application_video_height - application_video_height * 0.075f)
		func_414b10();
	}
	if (!data_5b36f0.d3d)
		return 0;
	func_414b60();
	func_415eb0(2);
	func_415e80(2);
	if (!data_58c850)
	{
		wait_for_d3d_device();
		return 0;
	}
	if (data_5b36f0.target_texture)
	{
		float u;
		RGB_COLOUR specular;
		float v;
		VERTEX polygon[4];
		float width;
		float height;

		if (data_5b36f0.odd_sized_textures)
		{
			u = 1.0f;
			v = 1.0f;
		}
		else
		{
			width = roundup_pow2(application_video_width);
			u = application_video_width / width;
			height = roundup_pow2(application_video_height);
			v = application_video_height / height;
		}
		if (!set_d3d_render_target(data_5b36f0.back_buffer, data_5b36f0.zbuffer))
			return 0;
		if (data_5b36f0.device->lpVtbl->BeginScene(data_5b36f0.device) < 0)
		{
			data_5b36f0.device->lpVtbl->EndScene(data_5b36f0.device);
			return 0;
		}
		data_58c968 = 1;
		set_d3d_alpha_fog_zbuffer(0, 0, 0, 0);
		specular.r = 0;
		specular.g = 0;
		specular.b = 0;
		specular.a = 0xff;
		width = application_video_width;
		height = application_video_height;
		polygon[0].i = -0.5f;
		polygon[0].j = -0.5f;
		polygon[0].z = 10.0f;
		polygon[0].q = 0.1f;
		polygon[0].u = 0.0f;
		polygon[0].v = 0.0f;
		polygon[0].next_vertex = &polygon[1];
		polygon[1].i = width + -0.5f;
		polygon[1].j = -0.5f;
		polygon[1].z = 10.0f;
		polygon[1].q = 0.1f;
		polygon[1].u = u;
		polygon[1].v = 0.0f;
		polygon[1].next_vertex = &polygon[2];
		polygon[2].i = polygon[1].i;
		polygon[2].j = height + -0.5f;
		polygon[2].z = 10.0f;
		polygon[2].q = 0.1f;
		polygon[2].u = u;
		polygon[2].v = v;
		polygon[2].next_vertex = &polygon[3];
		polygon[3].i = -0.5f;
		polygon[3].j = polygon[2].j;
		polygon[3].z = 10.0f;
		polygon[3].q = 0.1f;
		polygon[3].u = 0.0f;
		polygon[3].v = v;
		polygon[3].next_vertex = 0;
		set_d3d_texture(0, data_5b36f0.target_texture);
		set_d3d_render_state_without_flush(9, 1);
		cull_mode = get_d3d_render_state(8);
		set_d3d_render_state_without_flush(8, 3);
		set_d3d_texture_stage_state_without_flush(0, 1, 4);
		set_d3d_texture_stage_state_without_flush(1, 1, 1);
		set_d3d_sampler_state_without_flush(0, 1, 3);
		set_d3d_sampler_state_without_flush(0, 2, 3);
		set_d3d_sampler_state_without_flush(0, 7, 0);
		set_d3d_sampler_state_without_flush(0, 6, 1);
		set_d3d_sampler_state_without_flush(0, 5, 1);
		set_d3d_render_state_without_flush(137, 0);
		set_d3d_render_state_without_flush(148, 1);
		draw_textured_flat_polygon(polygon, *(unsigned long *)&colour, *(unsigned long *)&specular);
		func_414f20();
		set_d3d_render_state_without_flush(8, cull_mode);
		if (data_5b36f0.device->lpVtbl->EndScene(data_5b36f0.device) < 0)
			return 0;
		data_58c968 = 0;
		if (!set_d3d_render_target(data_5b36f0.target, data_5b36f0.target_zbuffer))
			return 0;
	}
	if (data_5b36f0.device->lpVtbl->BeginScene(data_5b36f0.device) >= 0)
	{
		data_58c968 = 1;
		synchronise_with_gpu();
		data_5b36f0.device->lpVtbl->EndScene(data_5b36f0.device);
		data_58c968 = 0;
	}
	Sleep(0);
	result = data_5b36f0.device->lpVtbl->Present(data_5b36f0.device, 0, 0, d3d_window, 0);
	if (result < 0)
	{
		if (result == D3DERR_DEVICELOST)
		{
			data_58c850 = 0;
			recreate_render_target = 0;
			SetCursor(0);
			initialise_d3d_state();
			release_screen_surfaces();
			data_5b36f0.device_lost = 1;
			if (device_lost_function)
				device_lost_function();
		}
		return 0;
	}
	return 1;
}

// FUNCTION: 0x412f10
void release_screen_surfaces(void)
{
	if (data_5b36f0.back_buffer)
	{
		release_d3d_surface((struct D3D_TEXTURE *)data_5b36f0.back_buffer);
		data_5b36f0.back_buffer = 0;
	}
	if (data_5b36f0.zbuffer)
	{
		release_d3d_surface((struct D3D_TEXTURE *)data_5b36f0.zbuffer);
		data_5b36f0.zbuffer = 0;
	}
	if (data_5b36f0.target)
	{
		release_d3d_surface((struct D3D_TEXTURE *)data_5b36f0.target);
		data_5b36f0.target = 0;
		recreate_render_target = 1;
	}
	if (data_5b36f0.target_zbuffer)
	{
		release_d3d_surface((struct D3D_TEXTURE *)data_5b36f0.target_zbuffer);
		data_5b36f0.target_zbuffer = 0;
	}
	if (data_5b36f0.target_texture)
	{
		release_d3d_texture((struct D3D_TEXTURE *)data_5b36f0.target_texture);
		data_5b36f0.target_texture = 0;
	}
	if (data_5b36f0.front_buffer)
	{
		release_d3d_surface((struct D3D_TEXTURE *)data_5b36f0.front_buffer);
		data_5b36f0.front_buffer = 0;
	}
	func_418a30();
	call_device_functions(1);
}

// FUNCTION: 0x412fe0
void restore_screen_surfaces(void)
{
	func_418a80();
	get_screen_surfaces();
	call_device_functions(0);
	if (recreate_render_target)
	{
		create_screen_target();
		recreate_render_target = 0;
	}
}

// FUNCTION: 0x413010
int get_display_format(void)
{
	int mode = selected_display_mode;

	return data_58c858[mode].format;
}

// FUNCTION: 0x413030
int create_d3d_device(LPARAM arg)
{
	int flags;
	long result;

	if (data_5b36f0.shaders && data_5b36f0.hardware_transform)
	{
		switch (func_4144f0())
		{
			case 1:
			case 2:
				data_5b36f0.software_vertex_processing = 0;
				data_5b36f0.mixed_vertex_processing = 1;
				flags = 0x86;
				break;
			default:
				data_5b36f0.software_vertex_processing = 0;
				flags = 0x46;
				break;
		}
	}
	else if (data_5b36f0.shaders || data_5b36f0.hardware_transform)
	{
		data_5b36f0.software_vertex_processing = 0;
		data_5b36f0.mixed_vertex_processing = 1;
		flags = 0x86;
	}
	else
	{
		flags = 0x26;
		data_5b36f0.software_vertex_processing = 1;
	}
	result = data_5b36f0.d3d->lpVtbl->CreateDevice(data_5b36f0.d3d, application_settings.display_adapter, 1, main_window, flags, &present_parameters, &data_5b36f0.device);
	if (result < 0)
		return result;
	return result;
}

// FUNCTION: 0x413100
int test_d3d_device(LPARAM arg)
{
	return data_5b36f0.device->lpVtbl->TestCooperativeLevel(data_5b36f0.device);
}

// FUNCTION: 0x413110
void wait_for_d3d_device(void)
{
	long result;

	while ((result = call_in_main_thread(test_d3d_device, 0)) != D3DERR_DEVICENOTRESET)
	{
		if (close_requested)
			exit_application();
		Sleep(250);
	}
	if (result == D3DERR_DEVICENOTRESET)
	{
		result = call_in_main_thread(reset_d3d_device, 0);
		if (result < 0)
		{
#line 1410 "\modules5\graphics\pc\dirdraw.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to reset 3d device: %s", get_dx_error_name(result));
		}
		else
		{
			data_58c850 = 1;
			initialise_d3d_state();
			restore_screen_surfaces();
			if (device_restored_function)
				device_restored_function();
			data_5b36f0.device_lost = 0;
		}
	}
}

// FUNCTION: 0x4131c0
int reset_d3d_device(LPARAM arg)
{
	return data_5b36f0.device->lpVtbl->Reset(data_5b36f0.device, &present_parameters);
}

// FUNCTION: 0x4131e0
void get_screen_surfaces(void)
{
	D3D_SURFACE_DESC description;

	if (get_d3d_back_buffer(0, 0, &data_5b36f0.back_buffer))
		data_5b36f0.back_buffer->lpVtbl->GetDesc(data_5b36f0.back_buffer, &description);
	data_5b36f0.device->lpVtbl->GetDepthStencilSurface(data_5b36f0.device, &data_5b36f0.zbuffer);
}

/* source uncertain: the order of the declarations, and adapter_format set between the pointers that are cleared, came from a search */
// FUNCTION: 0x413230
int set_display_resolution(int width, int height, int number_of_bits, unsigned int window_status)
{
	long result;
	DISPLAY_MODE mode;
	int found;
	long style;
	unsigned int lowest;
	int windowed;
	unsigned int highest;
	int loop;
	DISPLAY_MODE *current;

	switch (window_status)
	{
		case DISPLAY_WINDOWED:
			windowed = 1;
			break;
		case DISPLAY_FULLSCREEN:
			windowed = 0;
			break;
		default:
#line 1528 "\modules5\graphics\pc\dirdraw.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown window status passed to set_display_resolution");
			break;
	}
	application_video_height = height;
	application_video_width = width;
	display_colour_depth = number_of_bits;
	data_5b36f0.windowed = windowed;
	set_ui_viewport(0.0f, 0.0f, (unsigned int)width - 0.001f, (unsigned int)height - 0.001f);
	if (!windowed)
	{
		style = GetWindowLongA(main_window, -16);
		style &= 0x7f39ffff;
		style |= 0x80000000;
		SetWindowLongA(main_window, -16, style);
	}
	else
	{
		RECT rect;
		RECT work;

		style = GetWindowLongA(main_window, -16);
		style &= 0x7f39ffff;
		style |= 0xc60000;
		SetWindowLongA(main_window, -16, style);
		rect.top = 0;
		rect.left = 0;
		rect.bottom = height;
		rect.right = width;
		AdjustWindowRectEx(&rect, GetWindowLongA(main_window, -16), GetMenu(main_window) != 0, GetWindowLongA(main_window, -20));
		SetWindowPos(main_window, 0, 0, 0, rect.right - rect.left, rect.bottom - rect.top, 0x16);
		SetWindowPos(main_window, (HWND)-2, 0, 0, 0, 0, 0x13);
		SystemParametersInfoA(0x30, 0, &work, 0);
		GetWindowRect(main_window, &rect);
		if (rect.left < work.left)
			rect.left = work.left;
		if (rect.top < work.top)
			rect.top = work.top;
		SetWindowPos(main_window, 0, rect.left, rect.top, 0, 0, 0x15);
	}
	result = data_5b36f0.d3d->lpVtbl->GetAdapterDisplayMode(data_5b36f0.d3d, 0, &mode);
	if (result < 0)
	{
#line 1634 "\modules5\graphics\pc\dirdraw.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to get displaymode of windows: %s", get_dx_error_name(result));
		return 0;
	}
	lowest = -1;
	highest = -1;
	if (windowed)
	{
		found = 0;
		for (loop = 0; loop < number_of_modes; loop++)
		{
			if (data_58c858[loop].format == mode.format)
			{
				found = 1;
				selected_display_mode = loop;
				break;
			}
		}
		if (found)
		{
			number_of_bits = get_d3d_format_number_of_bits(mode.format);
			if (!number_of_bits)
				found = 0;
		}
		display_colour_depth = number_of_bits;
	}
	else
	{
		found = 0;
		for (loop = 0; loop < number_of_modes; loop++)
		{
			if (data_58c858[loop].width == width && data_58c858[loop].height == height
				&& get_d3d_format_number_of_bits(data_58c858[loop].format) == number_of_bits)
			{
				selected_display_mode = loop;
				found = 1;
				if (lowest == -1 || (lowest != -1 && lowest > data_58c858[loop].refresh_rate))
					lowest = data_58c858[loop].refresh_rate;
				if (highest == -1 || (highest != -1 && highest < data_58c858[loop].refresh_rate))
					highest = data_58c858[loop].refresh_rate;
			}
		}
	}
	if (!found)
	{
#line 1704 "\modules5\graphics\pc\dirdraw.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to set display mode");
		return 0;
	}
	current = &data_58c858[selected_display_mode];
	data_5b36f0.back_buffer = 0;
	data_5b36f0.zbuffer = 0;
	data_5b36f0.front_buffer = 0;
	data_5b36f0.adapter_format = current->format;
	data_5b36f0.back_buffer_format = data_5b36f0.adapter_format;
	data_5b36f0.target = 0;
	data_5b36f0.target_zbuffer = 0;
	data_5b36f0.target_texture = 0;
	data_5b36f0.back_buffer_alpha = 0;
	data_5b36f0.number_of_bits = get_d3d_format_number_of_bits(data_5b36f0.adapter_format);
	if (data_5b36f0.colour_write)
	{
		if ((windowed && data_5b36f0.destination_alpha) || (!windowed && data_5b36f0.windowed_alpha))
		{
			if (number_of_bits > 16)
			{
				data_5b36f0.back_buffer_alpha = 1;
				data_5b36f0.back_buffer_format = D3DFMT_A8R8G8B8;
			}
		}
	}
	present_parameters.BackBufferWidth = width;
	present_parameters.BackBufferHeight = height;
	present_parameters.BackBufferFormat = data_5b36f0.back_buffer_format;
	present_parameters.BackBufferCount = 1;
	present_parameters.MultiSampleType = 0;
	if (windowed)
	{
		present_parameters.SwapEffect = 2;
		present_parameters.PresentationInterval = 0x80000000;
	}
	else
	{
		present_parameters.SwapEffect = !data_5b36f0.x_a4 + 1;
		present_parameters.PresentationInterval = 1;
	}
	present_parameters.hDeviceWindow = main_window;
	present_parameters.Windowed = windowed;
	present_parameters.EnableAutoDepthStencil = 1;
	present_parameters.AutoDepthStencilFormat = D3DFMT_D16;
	present_parameters.FullScreen_RefreshRateInHz = 0;
	present_parameters.Flags = 0;
	result = call_in_main_thread(create_d3d_device, 0);
	if (result < 0)
	{
#line 1784 "\modules5\graphics\pc\dirdraw.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to create the device: %s", get_dx_error_name(result));
		return 0;
	}
	if (windowed)
		refresh_rate = mode.refresh_rate;
	else
		refresh_rate = highest;
	check_d3d_formats();
	set_gamma_ramp();
	get_screen_surfaces();
	func_418050(sys_col_black);
	if (data_5b36f0.number_of_bits > 16 && data_5b36f0.colour_write)
	{
		switch (func_4144f0())
		{
			case 3:
			case 4:
				data_5b36f0.target_texture = 0;
				data_5b36f0.target = 0;
				data_5b36f0.target_zbuffer = 0;
				create_screen_target();
				break;
		}
	}
	data_5b36f0.device_lost = 0;
	create_synchronise_surfaces();
	add_device_functions(release_synchronise_surfaces, create_synchronise_surfaces);
	initialise_vertex_shaders();
	initialise_pixel_shaders();
	return 1;
}

// FUNCTION: 0x4137f0
void resize_display(int width, int height)
{
	release_screen_surfaces();
	application_video_width = width;
	application_video_height = height;
	present_parameters.BackBufferWidth = width;
	present_parameters.BackBufferHeight = height;
	call_in_main_thread(reset_d3d_device, 0);
	initialise_d3d_state();
	restore_screen_surfaces();
}

/* source uncertain: the order of the declarations came from a search */
// FUNCTION: 0x413830
void create_screen_target(void)
{
	int width;
	int height;
	int zbuffer_format;
	int created;
	int format;

	if (data_5b36f0.odd_sized_textures)
	{
		width = application_video_width;
		height = application_video_height;
	}
	else
	{
		width = roundup_pow2(application_video_width);
		height = roundup_pow2(application_video_height);
	}
	created = 0;
	zbuffer_format = D3DFMT_D16;
	format = D3DFMT_R5G6B5;
	if (data_5b36f0.number_of_bits > 16)
	{
		zbuffer_format = D3DFMT_D24S8;
		format = D3DFMT_A8R8G8B8;
	}
	if (create_d3d_texture(width, height, 1, 1, format, 0, &data_5b36f0.target_texture)
		&& data_5b36f0.target_texture->lpVtbl->GetSurfaceLevel(data_5b36f0.target_texture, 0, &data_5b36f0.target) >= 0
		&& create_d3d_zbuffer(width, height, zbuffer_format, 0, &data_5b36f0.target_zbuffer))
		created = 1;
	if ((created && !set_d3d_render_target(data_5b36f0.target, data_5b36f0.target_zbuffer)) || !created)
	{
		if (data_5b36f0.target_zbuffer)
		{
			release_d3d_surface((struct D3D_TEXTURE *)data_5b36f0.target_zbuffer);
			data_5b36f0.target_zbuffer = 0;
		}
		if (data_5b36f0.target)
		{
			release_d3d_surface((struct D3D_TEXTURE *)data_5b36f0.target);
			data_5b36f0.target = 0;
		}
		if (data_5b36f0.target_texture)
		{
			release_d3d_texture((struct D3D_TEXTURE *)data_5b36f0.target_texture);
			data_5b36f0.target_texture = 0;
		}
		data_5b36f0.destination_alpha = 0;
		data_5b36f0.windowed_alpha = 0;
		data_5b36f0.colour_write = 0;
		data_5b36f0.alpha_flip = 0;
	}
	else
	{
		data_5b36f0.back_buffer_format = format;
		if (data_5b36f0.number_of_bits > 16)
			data_5b36f0.back_buffer_alpha = 1;
		else
			data_5b36f0.back_buffer_alpha = 0;
	}
}

// FUNCTION: 0x4139e0
void release_screen_target(void)
{
	if (data_5b36f0.target)
	{
		release_d3d_surface((struct D3D_TEXTURE *)data_5b36f0.target);
		data_5b36f0.target = 0;
	}
	if (data_5b36f0.target_texture)
	{
		release_d3d_texture((struct D3D_TEXTURE *)data_5b36f0.target_texture);
		data_5b36f0.target_texture = 0;
	}
}

// FUNCTION: 0x413a30
int get_display_refresh_rate(void)
{
	return refresh_rate;
}

// FUNCTION: 0x413a40
void set_gamma_ramp(void)
{
	int loop;

	for (loop = 0; loop < 256; loop++)
	{
		int value = pow(loop / 255.0, 1.0 / 1.2222222) * 255.0;

		value |= value << 8;
		gamma_ramp[0][loop] = value;
		gamma_ramp[1][loop] = value;
		gamma_ramp[2][loop] = value;
	}
	data_5b36f0.device->lpVtbl->SetGammaRamp(data_5b36f0.device, 0, 0, gamma_ramp);
}

// FUNCTION: 0x413ad0
D3D_SURFACE *create_d3d_surface(int width, int height, int flag)
{
	D3D_SURFACE *surface;

	if (data_5b36f0.device->lpVtbl->CreateOffscreenPlainSurface(data_5b36f0.device, width, height, texture_formats[4], 3, &surface, 0) < 0)
		return 0;
	return surface;
}

// FUNCTION: 0x413b10
int free_d3d_surface(void *surface)
{
	return release_d3d_surface(surface) != 0;
}

// FUNCTION: 0x413b20
void add_device_functions(void (*lost_function)(void), void (*restore_function)(void))
{
	int loop;

	for (loop = 0; loop < number_of_device_functions; loop++)
	{
		if ((lost_function == device_callback_functions[loop].lost_function && lost_function)
			|| (restore_function == device_callback_functions[loop].restore_function && restore_function))
		{
#line 2126 "\modules5\graphics\pc\dirdraw.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Registering same function for focus loss/gain twice");
			return;
		}
	}
	device_callback_functions[number_of_device_functions].lost_function = lost_function;
	device_callback_functions[number_of_device_functions].restore_function = restore_function;
	number_of_device_functions++;
}

// FUNCTION: 0x413ba0
void call_device_functions(int lost)
{
	int loop;

	for (loop = 0; loop < number_of_device_functions; loop++)
	{
		if (lost)
		{
			if (device_callback_functions[loop].lost_function)
				device_callback_functions[loop].lost_function();
		}
		else
		{
			if (device_callback_functions[loop].restore_function)
				device_callback_functions[loop].restore_function();
		}
	}
}

// FUNCTION: 0x413bf0
void set_device_lost_function(void (*function)(void))
{
	device_lost_function = function;
}

// FUNCTION: 0x413c00
void set_device_restored_function(void (*function)(void))
{
	device_restored_function = function;
}

// FUNCTION: 0x413c10
char *get_d3d_format_type_name(int format)
{
	int i;

	for (i = 0; data_58c874[i].format; i++)
		if (format == data_58c874[i].format)
			return data_58c874[i].name;
	return data_58c874[i].name;
}

// FUNCTION: 0x413c40
void create_synchronise_surfaces(void)
{
	if (data_5b36f0.x_40)
		return;
	if (!create_d3d_render_target(16, 16, data_5b36f0.back_buffer_format, 0, 1, &synchronise_surfaces[0]))
	{
		synchronise_surfaces[0] = 0;
		synchronise_surfaces[1] = 0;
		return;
	}
	if (!create_d3d_render_target(16, 16, data_5b36f0.back_buffer_format, 0, 1, &synchronise_surfaces[1]))
	{
		synchronise_surfaces[0] = 0;
		synchronise_surfaces[1] = 0;
	}
}

// FUNCTION: 0x413cb0
void release_synchronise_surfaces(void)
{
	if (data_5b36f0.x_40)
		return;
	if (synchronise_surfaces[0])
	{
		release_d3d_surface((struct D3D_TEXTURE *)synchronise_surfaces[0]);
		synchronise_surfaces[0] = 0;
	}
	if (synchronise_surfaces[1])
	{
		release_d3d_surface((struct D3D_TEXTURE *)synchronise_surfaces[1]);
		synchronise_surfaces[1] = 0;
	}
}

// FUNCTION: 0x413d10
void synchronise_with_gpu(void)
{
	VERTEX polygon[3];
	RGB_COLOUR colour;
	D3D_LOCKED_RECT locked;
	RGB_COLOUR specular;
	long result;
	int index;

	if (data_5b36f0.x_40 || !synchronise_surfaces[0] || !synchronise_surfaces[1])
		return;
	colour.r = 0xff;
	colour.g = 0xff;
	colour.b = 0xff;
	colour.a = 0xff;
	specular.r = 0xff;
	specular.g = 0xff;
	specular.b = 0xff;
	specular.a = 0xff;
	polygon[0].i = 0.0f;
	polygon[0].j = 0.0f;
	polygon[0].next_vertex = &polygon[1];
	polygon[1].i = 32.0f;
	polygon[1].j = 0.0f;
	polygon[1].next_vertex = &polygon[2];
	polygon[2].i = 32.0f;
	polygon[2].j = 32.0f;
	polygon[2].next_vertex = 0;
	index = synchronise_index;
	if (!set_d3d_render_target(synchronise_surfaces[index], 0))
		return;
	draw_flat_polygon(polygon, *(unsigned long *)&colour, *(unsigned long *)&specular);
	func_414f20();
	if (synchronise_surfaces[1 - synchronise_index]->lpVtbl->LockRect(synchronise_surfaces[1 - synchronise_index], &locked, 0, 0) < 0)
		return;
	result = synchronise_surfaces[1 - synchronise_index]->lpVtbl->UnlockRect(synchronise_surfaces[1 - synchronise_index]);
	if (result < 0)
	{
#line 2384 "\modules5\graphics\pc\dirdraw.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to unlock surface when attempting to synchronise with the GPU (0x%lx)", result);
	}
	if (data_5b36f0.target)
	{
		if (!set_d3d_render_target(data_5b36f0.target, data_5b36f0.target_zbuffer))
			return;
	}
	else
	{
		if (!set_d3d_render_target(data_5b36f0.back_buffer, data_5b36f0.zbuffer))
			return;
	}
	synchronise_index = 1 - synchronise_index;
}

// FUNCTION: 0x413e80
void show_screen_border(void)
{
	draw_screen_border = 1;
}

// FUNCTION: 0x413e90
void hide_screen_border(void)
{
	draw_screen_border = 0;
}
