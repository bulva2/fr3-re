/* \modules5\graphics\pc\d3d.c: setting up and shutting down the Direct3D 9 device state, its vertex and index buffer
   pools and the scene begin/end calls. Names are ours. */

#include <string.h>
#include <debug.h>
#include <dxerror.h>
#include <winmain.h>
#include <winsize.h>
#include <d3dvert.h>
#include <d3dwrap.h>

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

extern D3D_DEVICE *data_5b36f4;
extern int data_58c850;
extern int data_5b6680;
extern int data_5b6684;
extern int data_5b6688;
extern int data_5b668c;
extern int data_5b6694;
extern int data_5b6698;
extern int data_5b66a0;
extern int data_5b66a8;

extern void func_414eb0(void);
extern void func_414f20(void);
extern void func_415180(void);
extern void func_4152f0(void);
extern void initialise_d3d_state(void);
extern void set_d3d_alpha_fog_zbuffer(int a, int b, int c, int d);

int data_58c95c = 0;
int data_58c960 = 0;
int data_58c964 = 0;
int data_58c968 = 0;
int data_58c96c = 0;
int data_58c970 = 1;
int data_58c974 = 0;

int func_4145c0(void);
void func_4146a0(void);
void func_414840(void);
void func_4149d0(D3DCAPS9 *caps);
void func_414a60(void);

// FUNCTION: 0x414580
int func_414580(void)
{
	add_shutdown_function(func_414a60);
	func_4145c0();
	func_414840();
	return 1;
}

// FUNCTION: 0x4145a0
void func_4145a0(int value)
{
	data_58c96c = value;
}

// FUNCTION: 0x4145b0
int func_4145b0(void)
{
	return 0;
}

// FUNCTION: 0x4145c0
int func_4145c0(void)
{
	D3DVIEWPORT9 viewport;
	D3DCAPS9 caps;
	long result;

	memset(&caps, 0, sizeof(caps));
	/* a dead store, but it gives the original's registers */
	result = (long)data_5b36f4;
	result = data_5b36f4->lpVtbl->GetDeviceCaps(data_5b36f4, &caps);
	if (result < 0)
	{
#line 285 "\modules5\graphics\pc\d3d.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Error getting d3d device capabilities: %s", get_dx_error_name(result));
	}
	func_4149d0(&caps);
	viewport.X = 0;
	viewport.Y = 0;
	viewport.Width = application_video_width;
	viewport.Height = application_video_height;
	viewport.MinZ = 0.0f;
	viewport.MaxZ = 1.0f;
	result = data_5b36f4->lpVtbl->SetViewport(data_5b36f4, &viewport);
	if (result < 0)
		return 0;
	initialise_d3d_state();
	data_58c960 = 1;
	data_58c964 = 1;
	return 1;
}

// FUNCTION: 0x4146a0
void func_4146a0(void)
{
	int i;

	if (!data_5b36f4)
		return;
	for (i = 0; i < 128; i++)
	{
		if (data_5b37a0[i].vertex_data)
			data_5b37a0[i].vertices->lpVtbl->Unlock(data_5b37a0[i].vertices);
		if (data_5b37a0[i].index_data)
			data_5b37a0[i].indices->lpVtbl->Unlock(data_5b37a0[i].indices);
		if (data_5b37a0[i].vertices)
			release_d3d_vertex_buffer(data_5b37a0[i].vertices);
		if (data_5b37a0[i].indices)
			release_d3d_index_buffer(data_5b37a0[i].indices);
		data_5b37a0[i].vertices = 0;
		data_5b37a0[i].indices = 0;
		data_5b37a0[i].vertex_data = 0;
		data_5b37a0[i].key.data_0 = 0;
		data_5b37a0[i].key.data_4 = 0;
		data_5b37a0[i].vertex_count = 0;
		data_5b37a0[i].index_count = 0;
	}
	for (i = 0; i < 128; i++)
	{
		if (data_5b4da0[i].vertex_data)
			data_5b4da0[i].vertices->lpVtbl->Unlock(data_5b4da0[i].vertices);
		if (data_5b4da0[i].index_data)
			data_5b4da0[i].indices->lpVtbl->Unlock(data_5b4da0[i].indices);
		if (data_5b4da0[i].vertices)
			release_d3d_vertex_buffer(data_5b4da0[i].vertices);
		if (data_5b4da0[i].indices)
			release_d3d_index_buffer(data_5b4da0[i].indices);
		data_5b4da0[i].vertices = 0;
		data_5b4da0[i].indices = 0;
		data_5b4da0[i].vertex_data = 0;
		data_5b4da0[i].key.data_0 = 0;
		data_5b4da0[i].key.data_4 = 0;
		data_5b4da0[i].vertex_count = 0;
		data_5b4da0[i].index_count = 0;
	}
	for (i = 0; i < 16; i++)
	{
		if (data_5b63a0[i].vertices)
			release_d3d_vertex_buffer(data_5b63a0[i].vertices);
		/* Razorworks: tests the vertex buffer again before releasing the index buffer */
		if (data_5b63a0[i].vertices)
			release_d3d_index_buffer(data_5b63a0[i].indices);
		data_5b63a0[i].vertices = 0;
		data_5b63a0[i].indices = 0;
		data_5b63a0[i].vertex_data = 0;
		data_5b63a0[i].key.data_0 = 0;
		data_5b63a0[i].key.data_4 = 0;
		data_5b63a0[i].vertex_count = 0;
		data_5b63a0[i].index_count = 0;
	}
	if (data_5b666c)
	{
		release_d3d_vertex_buffer(data_5b666c);
		data_5b666c = 0;
	}
}

// FUNCTION: 0x414840
void func_414840(void)
{
	int i;
	int index_length = 0x1000;
	int vertex_length = 0x2f40;

	for (i = 0; i < 128; i++)
	{
		data_5b37a0[i].indices = create_d3d_index_buffer(index_length, 8, 0x65, 1);
		data_5b37a0[i].vertices = create_d3d_vertex_buffer(vertex_length, 8, 0x1c4, 1);
		data_5b37a0[i].vertex_data = 0;
		data_5b37a0[i].index_data = 0;
		data_5b37a0[i].key.data_0 = 0;
		data_5b37a0[i].vertex_count = 0;
		data_5b37a0[i].index_count = 0;
	}
	for (i = 0; i < 128; i++)
	{
		data_5b4da0[i].indices = create_d3d_index_buffer(index_length, 8, 0x65, 1);
		data_5b4da0[i].vertices = create_d3d_vertex_buffer(vertex_length, 8, 0x1c4, 1);
		data_5b4da0[i].vertex_data = 0;
		data_5b4da0[i].index_data = 0;
		data_5b4da0[i].key.data_0 = 0;
		data_5b4da0[i].vertex_count = 0;
		data_5b4da0[i].index_count = 0;
	}
	for (i = 0; i < 16; i++)
	{
		data_5b63a0[i].indices = create_d3d_index_buffer(index_length, 8, 0x65, 1);
		data_5b63a0[i].vertices = create_d3d_vertex_buffer(vertex_length, 8, 0x1c4, 1);
		data_5b63a0[i].vertex_data = 0;
		data_5b63a0[i].index_data = 0;
		data_5b63a0[i].key.data_0 = 0;
		data_5b63a0[i].vertex_count = 0;
		data_5b63a0[i].index_count = 0;
	}
	data_5b666c = create_d3d_vertex_buffer(vertex_length, 8, 0x1c4, 1);
	data_5b6660 = 0;
	data_5b6668 = 0;
}

// FUNCTION: 0x4149d0
void func_4149d0(D3DCAPS9 *caps)
{
	data_5b6688 = (caps->DevCaps & 0x200) != 0;
	data_58c970 = (caps->DevCaps & 0x4000) == 0;
	if (data_58c95c)
		data_58c970 = 0;
	data_5b668c = 4;
	data_5b66a0 = 4;
	data_5b6698 = caps->MaxTextureWidth;
	data_5b6684 = 0;
	data_5b6694 = caps->MaxTextureHeight;
}

// FUNCTION: 0x414a40
void func_414a40(void)
{
}

// FUNCTION: 0x414a50
void func_414a50(void)
{
}

// FUNCTION: 0x414a60
void func_414a60(void)
{
	func_4146a0();
	if (data_5b36f4)
	{
		data_5b36f4->lpVtbl->Release(data_5b36f4);
		data_5b36f4 = 0;
	}
}

// FUNCTION: 0x414a90
int func_414a90(void)
{
	data_5b66a8 = 0;
	data_5b6680 = 0;
	if (!data_5b36f4 || !data_58c850)
		return 0;
	func_414eb0();
	if (data_5b36f4->lpVtbl->BeginScene(data_5b36f4) < 0)
	{
		data_5b36f4->lpVtbl->EndScene(data_5b36f4);
		return 0;
	}
	set_d3d_alpha_fog_zbuffer(0, 1, 1, 1);
	data_58c968 = 1;
	return 1;
}

// FUNCTION: 0x414b10
int func_414b10(void)
{
	if (!data_5b36f4)
		return 0;
	func_414f20();
	func_415180();
	func_4152f0();
	if (data_5b36f4->lpVtbl->EndScene(data_5b36f4) < 0)
		return 0;
	data_58c968 = 0;
	return 1;
}

// FUNCTION: 0x414b60
void func_414b60(void)
{
	int i;
	int first;
	int second;

	if (!data_58c974)
	{
		data_58c974 = 1;
		first = 0;
		second = 0x80;
	}
	else
	{
		first = 0x80;
		second = 0;
		data_58c974 = 0;
	}
	for (i = 0; i < 64; i++)
		data_5b37a0[i].priority = first;
	for (; i < 128; i++)
		data_5b37a0[i].priority = second;
}
