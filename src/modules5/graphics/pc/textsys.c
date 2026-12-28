/* \modules5\graphics\pc\textsys.c: texture format selection for the card. */

#include <string.h>
#include <debug.h>
#include <appset.h>
#include <d3dinfo.h>

typedef struct D3D_OBJECT D3D_OBJECT;

typedef struct
{
	void (*unknown[10])(void);
	int (__stdcall *CheckDeviceFormat)(D3D_OBJECT *device, int a, int b, int c, int d, int e, int f);
} TEXSYS_VTABLE;

struct D3D_OBJECT
{
	TEXSYS_VTABLE *lpVtbl;
};

extern void initialise_pixel_formats(void);
extern void *get_active_screen(void);
extern void *create_texture_map(int a, int b, int c, int d, int e, int f);
extern void set_active_screen(void *p);
extern int lock_screen(void *p, int flag);
extern int get_screen_pitch(void *p);
extern char *get_screen_data(void *p);
extern int get_screen_bytes_per_pixel(void *p);
extern void unlock_screen(void *p, int flag);

unsigned int unused_palette[256]; /* nothing reads it */
int textsys_state_11;
int textsys_state_10;
int texture_formats[11];

// FUNCTION: 0x423d60
int find_texture_formats(void)
{
	void *context;
	int stride;
	int stride2;
	int i;

	texture_formats[4] = d3d.back_buffer_format;
	texture_formats[0] = 0;
	texture_formats[6] = 0x1a;
	texture_formats[10] = 0x16;
	if (d3d.object->lpVtbl->CheckDeviceFormat(d3d.object, application_settings.display_adapter, 1, d3d.adapter_format, 0, 3, 0x16) < 0)
	{
		texture_formats[10] = 0x17;
		if (d3d.object->lpVtbl->CheckDeviceFormat(d3d.object, application_settings.display_adapter, 1, d3d.adapter_format, 0, 3, 0x17) < 0)
			texture_formats[10] = d3d.back_buffer_format;
	}
	switch (d3d.back_buffer_format)
	{
		case 0x14:
		case 0x15:
		case 0x16:
			texture_formats[1] = 0x16;
			texture_formats[5] = 0x16;
			texture_formats[2] = 0x19;
			texture_formats[3] = 0x15;
			texture_formats[7] = 0x15;
			texture_formats[8] = 0x15;
			texture_formats[9] = 0x15;
			break;
		default:
			texture_formats[1] = 0x17;
			texture_formats[5] = 0x17;
			texture_formats[2] = 0x19;
			texture_formats[3] = 0x1a;
			texture_formats[7] = 0x17;
			texture_formats[8] = 0x15;
			texture_formats[9] = 0x15;
			break;
	}
	initialise_pixel_formats();
	context = get_active_screen();
	textsys_state_11 = (int)create_texture_map(8, 8, 1, 1, 0, 0);
	*(unsigned char *)(textsys_state_11 + 0xb) &= 0x87;
	set_active_screen((void *)textsys_state_11);
	if (lock_screen((void *)textsys_state_11, 0))
	{
		char *pixels = get_screen_data((void *)textsys_state_11);
		int height;

		stride = get_screen_pitch((void *)textsys_state_11);
		height = get_screen_bytes_per_pixel((void *)textsys_state_11) * 8;

		for (i = 0; i < 8; i++)
		{
			memset(pixels, 0xff, height);
			pixels += stride;
		}
		unlock_screen((void *)textsys_state_11, 0);
	}
	textsys_state_10 = (int)create_texture_map(8, 8, 1, 1, 0, 0);
	*(unsigned char *)(textsys_state_10 + 0xb) &= 0x87;
	set_active_screen((void *)textsys_state_10);
	if (lock_screen((void *)textsys_state_10, 0))
	{
		char *pixels2 = get_screen_data((void *)textsys_state_10);
		int height2;

		stride2 = get_screen_pitch((void *)textsys_state_10);
		height2 = get_screen_bytes_per_pixel((void *)textsys_state_10) * 8;

		for (i = 0; i < 8; i++)
		{
			memset(pixels2, 0, height2);
			pixels2 += stride2;
		}
		unlock_screen((void *)textsys_state_10, 0);
	}
	set_active_screen(context);
	return 1;
}

// FUNCTION: 0x423fe0
int initialise_texture_system(void)
{
	int i;

	if (find_texture_formats())
	{
		for (i = 1; i < 11; i++)
			;
		return 1;
	}
#line 243 "\modules5\graphics\pc\textsys.c"
	set_error_location(__FILE__, __LINE__, 0);
	error_printf("Unable to find a suitable texture format on this card!");
	return 0;
}

// FUNCTION: 0x424030
int get_texture_d3d_texture(int *p)
{
	if (p)
		return p[7];
	return p;
}
