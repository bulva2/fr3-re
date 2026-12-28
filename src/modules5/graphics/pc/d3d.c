/* \modules5\graphics\pc\d3d.c: setting up and shutting down the Direct3D 9 device state, its vertex and index buffer
   pools and the scene begin/end calls. Names are ours. */

#include <string.h>
#include <debug.h>
#include <dxerror.h>
#include <winmain.h>
#include <winsize.h>
#include <d3dwrap.h>
#include <d3dinfo.h>
#include <gamepool.h>
#include <d3dvert.h>

typedef struct
{
	char pad_0[0x1c];
	unsigned long DevCaps;
	char pad_20[0x58 - 0x20];
	unsigned long MaxTextureWidth;
	unsigned long MaxTextureHeight;
	char pad_60[0x130 - 0x60];
} D3DCAPS9;

typedef struct
{
	unsigned long X;
	unsigned long Y;
	unsigned long Width;
	unsigned long Height;
	float MinZ;
	float MaxZ;
} D3DVIEWPORT9;

typedef struct D3D_DEVICE D3D_DEVICE;

typedef struct
{
	void *methods_0[2];
	unsigned long (__stdcall *Release)(D3D_DEVICE *device);
	void *methods_3[4];
	long (__stdcall *GetDeviceCaps)(D3D_DEVICE *device, D3DCAPS9 *caps);
	void *methods_8[33];
	long (__stdcall *BeginScene)(D3D_DEVICE *device);
	long (__stdcall *EndScene)(D3D_DEVICE *device);
	void *methods_43[4];
	long (__stdcall *SetViewport)(D3D_DEVICE *device, D3DVIEWPORT9 *viewport);
} D3D_DEVICE_VTBL;

struct D3D_DEVICE
{
	D3D_DEVICE_VTBL *lpVtbl;
};

D3D_INFO d3d;
D3D_BUFFER_SLOT triangle_slots[128];
D3D_BUFFER_SLOT point_slots[128];
D3D_BUFFER_SLOT line_slots[16];
D3D_BUFFER_SLOT *triangle_slot;
D3D_BUFFER_SLOT *point_slot;
D3D_BUFFER_SLOT *line_slot;
D3D_BUFFER *unused_vertex_buffer;
int unused_d3d_9;		/* nothing uses the variables called unused */
int unused_d3d_8;
int unused_d3d_5;
int unused_d3d_4;
int points_drawn;		/* cleared for every scene, never read; the names are a guess */
int d3d_texture_coordinates_exact;		/* no half pixel taken off, texfont.c */
int d3d_texture_video_memory;
int d3d_minimum_texture_width;
int unused_d3d_53;
int d3d_maximum_texture_height;
int d3d_maximum_texture_width;
int unused_d3d_63;
int d3d_minimum_texture_height;
int unused_d3d_138;
int triangles_drawn;
int unused_d3d_39;

extern int d3d_device_ready;

extern void reset_d3d_buffer_slots(void);
extern void flush_current_triangle_slot(void);
extern void flush_current_line_slot(void);
extern void flush_all_d3d_buffer_slots(void);
extern void initialise_d3d_state(void);
extern void set_d3d_alpha_fog_zbuffer(int a, int b, int c, int d);

int d3d_ignore_dev_caps_flag = 0;
int d3d_initialised = 0;
int d3d_state_initialised = 0;
int d3d_scene_begun = 0;
int d3d_unread_value = 0;
int d3d_unread_dev_caps_flag = 1;
int d3d_triangle_slot_halves_swapped = 0;

int initialise_d3d_viewport_and_caps(void);
void destroy_d3d_buffer_slots(void);
void create_d3d_buffer_slots(void);
void read_d3d_texture_caps(D3DCAPS9 *caps);
void deinitialise_d3d(void);

// FUNCTION: 0x414580
int initialise_d3d(void)
{
	add_shutdown_function(deinitialise_d3d);
	initialise_d3d_viewport_and_caps();
	create_d3d_buffer_slots();
	return 1;
}

// FUNCTION: 0x4145a0
void set_d3d_unread_value(int value)
{
	d3d_unread_value = value;
}

// FUNCTION: 0x4145b0
int d3d_stub_4145b0(void)
{
	return 0;
}

// FUNCTION: 0x4145c0
int initialise_d3d_viewport_and_caps(void)
{
	D3DVIEWPORT9 viewport;
	D3DCAPS9 caps;
	long result;

	memset(&caps, 0, sizeof(caps));
	result = d3d.device->lpVtbl->GetDeviceCaps(d3d.device, &caps);
	if (result < 0)
	{
#line 285 "\modules5\graphics\pc\d3d.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Error getting d3d device capabilities: %s", get_dx_error_name(result));
	}
	read_d3d_texture_caps(&caps);
	viewport.X = 0;
	viewport.Y = 0;
	viewport.Width = application_video_width;
	viewport.Height = application_video_height;
	viewport.MinZ = 0.0f;
	viewport.MaxZ = 1.0f;
	result = d3d.device->lpVtbl->SetViewport(d3d.device, &viewport);
	if (result < 0)
		return 0;
	initialise_d3d_state();
	d3d_initialised = 1;
	d3d_state_initialised = 1;
	return 1;
}

// FUNCTION: 0x4146a0
void destroy_d3d_buffer_slots(void)
{
	int i;

	if (!d3d.device)
		return;
	for (i = 0; i < 128; i++)
	{
		if (triangle_slots[i].vertex_data)
			triangle_slots[i].vertices->lpVtbl->Unlock(triangle_slots[i].vertices);
		if (triangle_slots[i].index_data)
			triangle_slots[i].indices->lpVtbl->Unlock(triangle_slots[i].indices);
		if (triangle_slots[i].vertices)
			release_d3d_vertex_buffer(triangle_slots[i].vertices);
		if (triangle_slots[i].indices)
			release_d3d_index_buffer(triangle_slots[i].indices);
		triangle_slots[i].vertices = 0;
		triangle_slots[i].indices = 0;
		triangle_slots[i].vertex_data = 0;
		triangle_slots[i].key.data_0 = 0;
		triangle_slots[i].key.data_4 = 0;
		triangle_slots[i].vertex_count = 0;
		triangle_slots[i].index_count = 0;
	}
	for (i = 0; i < 128; i++)
	{
		if (point_slots[i].vertex_data)
			point_slots[i].vertices->lpVtbl->Unlock(point_slots[i].vertices);
		if (point_slots[i].index_data)
			point_slots[i].indices->lpVtbl->Unlock(point_slots[i].indices);
		if (point_slots[i].vertices)
			release_d3d_vertex_buffer(point_slots[i].vertices);
		if (point_slots[i].indices)
			release_d3d_index_buffer(point_slots[i].indices);
		point_slots[i].vertices = 0;
		point_slots[i].indices = 0;
		point_slots[i].vertex_data = 0;
		point_slots[i].key.data_0 = 0;
		point_slots[i].key.data_4 = 0;
		point_slots[i].vertex_count = 0;
		point_slots[i].index_count = 0;
	}
	for (i = 0; i < 16; i++)
	{
		if (line_slots[i].vertices)
			release_d3d_vertex_buffer(line_slots[i].vertices);
		/* Razorworks: tests the vertex buffer again before releasing the index buffer */
		if (line_slots[i].vertices)
			release_d3d_index_buffer(line_slots[i].indices);
		line_slots[i].vertices = 0;
		line_slots[i].indices = 0;
		line_slots[i].vertex_data = 0;
		line_slots[i].key.data_0 = 0;
		line_slots[i].key.data_4 = 0;
		line_slots[i].vertex_count = 0;
		line_slots[i].index_count = 0;
	}
	if (unused_vertex_buffer)
	{
		release_d3d_vertex_buffer(unused_vertex_buffer);
		unused_vertex_buffer = 0;
	}
}

// FUNCTION: 0x414840
void create_d3d_buffer_slots(void)
{
	int i;
	int index_length = 0x1000;
	int vertex_length = 0x2f40;

	for (i = 0; i < 128; i++)
	{
		triangle_slots[i].indices = create_d3d_index_buffer(index_length, 8, 0x65, 1);
		triangle_slots[i].vertices = create_d3d_vertex_buffer(vertex_length, 8, 0x1c4, 1);
		triangle_slots[i].vertex_data = 0;
		triangle_slots[i].index_data = 0;
		triangle_slots[i].key.data_0 = 0;
		triangle_slots[i].vertex_count = 0;
		triangle_slots[i].index_count = 0;
	}
	for (i = 0; i < 128; i++)
	{
		point_slots[i].indices = create_d3d_index_buffer(index_length, 8, 0x65, 1);
		point_slots[i].vertices = create_d3d_vertex_buffer(vertex_length, 8, 0x1c4, 1);
		point_slots[i].vertex_data = 0;
		point_slots[i].index_data = 0;
		point_slots[i].key.data_0 = 0;
		point_slots[i].vertex_count = 0;
		point_slots[i].index_count = 0;
	}
	for (i = 0; i < 16; i++)
	{
		line_slots[i].indices = create_d3d_index_buffer(index_length, 8, 0x65, 1);
		line_slots[i].vertices = create_d3d_vertex_buffer(vertex_length, 8, 0x1c4, 1);
		line_slots[i].vertex_data = 0;
		line_slots[i].index_data = 0;
		line_slots[i].key.data_0 = 0;
		line_slots[i].vertex_count = 0;
		line_slots[i].index_count = 0;
	}
	unused_vertex_buffer = create_d3d_vertex_buffer(vertex_length, 8, 0x1c4, 1);
	triangle_slot = 0;
	line_slot = 0;
}

// FUNCTION: 0x4149d0
void read_d3d_texture_caps(D3DCAPS9 *caps)
{
	d3d_texture_video_memory = (caps->DevCaps & 0x200) != 0;
	d3d_unread_dev_caps_flag = (caps->DevCaps & 0x4000) == 0;
	if (d3d_ignore_dev_caps_flag)
		d3d_unread_dev_caps_flag = 0;
	d3d_minimum_texture_width = 4;
	d3d_minimum_texture_height = 4;
	d3d_maximum_texture_width = caps->MaxTextureWidth;
	d3d_texture_coordinates_exact = 0;
	d3d_maximum_texture_height = caps->MaxTextureHeight;
}

// FUNCTION: 0x414a40
void d3d_stub_414a40(void)
{
}

// FUNCTION: 0x414a50
void d3d_stub_414a50(void)
{
}

// FUNCTION: 0x414a60
void deinitialise_d3d(void)
{
	destroy_d3d_buffer_slots();
	if (d3d.device)
	{
		d3d.device->lpVtbl->Release(d3d.device);
		d3d.device = 0;
	}
}

// FUNCTION: 0x414a90
int begin_d3d_scene(void)
{
	points_drawn = 0;
	triangles_drawn = 0;
	if (!d3d.device || !d3d_device_ready)
		return 0;
	reset_d3d_buffer_slots();
	if (d3d.device->lpVtbl->BeginScene(d3d.device) < 0)
	{
		d3d.device->lpVtbl->EndScene(d3d.device);
		return 0;
	}
	set_d3d_alpha_fog_zbuffer(0, 1, 1, 1);
	d3d_scene_begun = 1;
	return 1;
}

// FUNCTION: 0x414b10
int end_d3d_scene(void)
{
	if (!d3d.device)
		return 0;
	flush_current_triangle_slot();
	flush_current_line_slot();
	flush_all_d3d_buffer_slots();
	if (d3d.device->lpVtbl->EndScene(d3d.device) < 0)
		return 0;
	d3d_scene_begun = 0;
	return 1;
}

// FUNCTION: 0x414b60
void swap_d3d_triangle_slot_priorities(void)
{
	int i;
	int first;
	int second;

	if (!d3d_triangle_slot_halves_swapped)
	{
		d3d_triangle_slot_halves_swapped = 1;
		first = 0;
		second = 0x80;
	}
	else
	{
		first = 0x80;
		second = 0;
		d3d_triangle_slot_halves_swapped = 0;
	}
	for (i = 0; i < 64; i++)
		triangle_slots[i].priority = first;
	for (; i < 128; i++)
		triangle_slots[i].priority = second;
}
