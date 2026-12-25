/* \modules5\graphics\pc\d3dwrap.c: the Direct3D 9 calls of the graphics code: light, transforms, drawing, buffers, textures,
   surfaces and occlusion queries, with their error messages. Names are ours. */

#include <string.h>
#include <debug.h>
#include <dxerror.h>
#include <matrix.h>
#include <pshader.h>

#define D3DFMT_A8R8G8B8 21
#define D3DFMT_X8R8G8B8 22
#define D3DFMT_R5G6B5 23
#define D3DFMT_X1R5G5B5 24
#define D3DFMT_A1R5G5B5 25
#define D3DFMT_A4R4G4B4 26
#define D3DFMT_R3G3B2 27
#define D3DFMT_A8 28
#define D3DFMT_A8R3G3B2 29
#define D3DFMT_X4R4G4B4 30
#define D3DFVF_DEFAULT 0x142			/* XYZ, diffuse, one texture coordinate pair */
#define D3DGETDATA_FLUSH 1
#define D3DISSUE_BEGIN 2
#define D3DISSUE_END 1
#define D3DLIGHT_DIRECTIONAL 3
#define D3DLOCK_DISCARD 0x2000
#define D3DPT_LINELIST 2
#define D3DPT_TRIANGLELIST 4
#define D3DPT_TRIANGLESTRIP 5
#define D3DQUERYTYPE_OCCLUSION 9
#define D3DTS_VIEW 2
#define D3DTS_PROJECTION 3
#define D3DTS_WORLD 256
#define NUMBER_OF_VERTEX_SHADER_CONSTANTS 96

typedef struct
{
	float r;
	float g;
	float b;
	float a;
} D3DCOLORVALUE;

typedef struct
{
	float x;
	float y;
	float z;
} D3DVECTOR;

typedef struct
{
	int Type;
	D3DCOLORVALUE Diffuse;
	D3DCOLORVALUE Specular;
	D3DCOLORVALUE Ambient;
	D3DVECTOR Position;
	D3DVECTOR Direction;
	float Range;
	float Falloff;
	float Attenuation0;
	float Attenuation1;
	float Attenuation2;
	float Theta;
	float Phi;
} D3DLIGHT9;

typedef struct D3D_DEVICE D3D_DEVICE;
typedef struct D3D_BUFFER D3D_BUFFER;
typedef struct D3D_TEXTURE D3D_TEXTURE;
typedef struct D3D_QUERY D3D_QUERY;

/* the methods this file calls */
typedef struct
{
	void *methods_0[18];
	long (__stdcall *GetBackBuffer)(D3D_DEVICE *device, int swap_chain, int index, int type, void *surface);
	void *methods_19[4];
	long (__stdcall *CreateTexture)(D3D_DEVICE *device, int width, int height, int levels, int usage, int format, int pool, void *texture,
		void *handle);
	void *methods_24[1];
	long (__stdcall *CreateCubeTexture)(D3D_DEVICE *device, int size, int levels, int usage, int format, int pool, void *texture, void *handle);
	long (__stdcall *CreateVertexBuffer)(D3D_DEVICE *device, int length, int usage, int fvf, int pool, D3D_BUFFER **buffer, void *handle);
	long (__stdcall *CreateIndexBuffer)(D3D_DEVICE *device, int length, int usage, int format, int pool, D3D_BUFFER **buffer, void *handle);
	long (__stdcall *CreateRenderTarget)(D3D_DEVICE *device, int width, int height, int format, int multisample, int quality, int lockable,
		void *surface, void *handle);
	long (__stdcall *CreateDepthStencilSurface)(D3D_DEVICE *device, int width, int height, int format, int multisample, int quality,
		int discard, void *surface, void *handle);
	void *methods_30[7];
	long (__stdcall *SetRenderTarget)(D3D_DEVICE *device, int index, void *surface);
	long (__stdcall *GetRenderTarget)(D3D_DEVICE *device, int index, void *surface);
	long (__stdcall *SetDepthStencilSurface)(D3D_DEVICE *device, void *surface);
	long (__stdcall *GetDepthStencilSurface)(D3D_DEVICE *device, void *surface);
	void *methods_41[3];
	long (__stdcall *SetTransform)(D3D_DEVICE *device, int state, VIEWPOINT *matrix);
	void *methods_45[6];
	long (__stdcall *SetLight)(D3D_DEVICE *device, int index, D3DLIGHT9 *light);
	void *methods_52[1];
	long (__stdcall *LightEnable)(D3D_DEVICE *device, int index, int enable);
	void *methods_54[16];
	long (__stdcall *ValidateDevice)(D3D_DEVICE *device, unsigned long *number_of_passes);
	void *methods_71[6];
	long (__stdcall *SetSoftwareVertexProcessing)(D3D_DEVICE *device, int software);
	void *methods_78[3];
	long (__stdcall *DrawPrimitive)(D3D_DEVICE *device, int type, int first_vertex, int number_of_primitives);
	long (__stdcall *DrawIndexedPrimitive)(D3D_DEVICE *device, int type, int base_vertex, int first_vertex, int number_of_vertices,
		int first_index, int number_of_primitives);
	void *methods_83[11];
	long (__stdcall *SetVertexShaderConstantF)(D3D_DEVICE *device, int first, VECTOR *constants, int count);
	void *methods_95[23];
	long (__stdcall *CreateQuery)(D3D_DEVICE *device, int type, D3D_QUERY **query);
} D3D_DEVICE_VTBL;

struct D3D_DEVICE
{
	D3D_DEVICE_VTBL *lpVtbl;
};

typedef struct
{
	void *methods_0[2];
	unsigned long (__stdcall *Release)(D3D_BUFFER *buffer);
	void *methods_3[6];
	void (__stdcall *PreLoad)(D3D_BUFFER *buffer);
	void *methods_10[1];
	long (__stdcall *Lock)(D3D_BUFFER *buffer, int offset, int size, void **data, int flags);
	long (__stdcall *Unlock)(D3D_BUFFER *buffer);
} D3D_BUFFER_VTBL;

/* a vertex or an index buffer */
struct D3D_BUFFER
{
	D3D_BUFFER_VTBL *lpVtbl;
};

/* a texture or a surface */
typedef struct
{
	void *methods_0[2];
	long (__stdcall *Release)(D3D_TEXTURE *texture);
	void *methods_3[6];
	void (__stdcall *PreLoad)(D3D_TEXTURE *texture);
} D3D_TEXTURE_VTBL;

struct D3D_TEXTURE
{
	D3D_TEXTURE_VTBL *lpVtbl;
};

typedef struct
{
	void *methods_0[2];
	unsigned long (__stdcall *Release)(D3D_QUERY *query);
	void *methods_3[3];
	long (__stdcall *Issue)(D3D_QUERY *query, int flags);
	long (__stdcall *GetData)(D3D_QUERY *query, void *data, int size, int flags);
} D3D_QUERY_VTBL;

struct D3D_QUERY
{
	D3D_QUERY_VTBL *lpVtbl;
};

typedef struct
{
	char pad_0[0x1c];
	D3D_TEXTURE *texture;
} TEXTURE;

typedef struct
{
	D3D_DEVICE *device;
	char pad_4[0x34 - 0x4];
	int software_vertex_processing_only;
} D3D_STATE;

extern D3D_STATE data_5b36f4;
extern volatile int data_58c850;		/* the device is ready; the main thread sets it (0x413110) */
extern int data_58c978;
extern int data_58c97c;
extern int data_58c980;
extern VECTOR vertex_shader_constants[NUMBER_OF_VERTEX_SHADER_CONSTANTS];
extern VIEWPOINT *visual_3d_vp;
extern void wait_for_d3d_device(void);
extern void set_d3d_indices(D3D_BUFFER *indices, int base_vertex);
extern void set_d3d_vertex_format(int vertex_format);
extern void set_d3d_stream(int stream, D3D_BUFFER *vertices, int vertex_size);
extern void func_416a90(int a);
extern void get_vertex_shader_constant(VECTOR *constant, int index);
extern void set_vertex_shader(int a);

int d3d_world_is_camera_relative = 0;
int d3d_software_vertex_processing = 0;

D3DCOLORVALUE light_diffuse;
D3DCOLORVALUE light_direction;		/* a: the strength of the specular colour */
D3DCOLORVALUE light_ambient;
VIEWPOINT view_matrix;
VIEWPOINT projection_matrix;
/* counted since the last reset; the unused ones are only cleared */
int unused_counter_6399f0;
int number_of_primitives_sent;
int number_of_vertices_sent;
int number_of_draw_calls_sent;
int unused_counter_639a00;
int unused_counter_639a04;
int number_of_light_changes_sent;
int unused_counter_639a0c;

// FUNCTION: 0x41d690
void reset_d3d_counters(void)
{
	unused_counter_639a0c = 0;
	unused_counter_639a00 = 0;
	unused_counter_639a04 = 0;
	number_of_light_changes_sent = 0;
	unused_counter_6399f0 = 0;
	number_of_draw_calls_sent = 0;
	number_of_vertices_sent = 0;
	number_of_primitives_sent = 0;
}

// FUNCTION: 0x41d6d0
void func_41d6d0(void)
{
}

// FUNCTION: 0x41d6e0
void reset_d3d_light(void)
{
	light_ambient.r = 0.0f;
	light_ambient.g = 0.0f;
	light_ambient.b = 0.0f;
	light_ambient.a = 0.0f;
	light_diffuse.r = 0.0f;
	light_diffuse.g = 0.0f;
	light_diffuse.b = 0.0f;
	light_diffuse.a = 0.0f;
	light_direction.r = 0.0f;
	light_direction.g = 0.0f;
	light_direction.b = 0.0f;
	light_direction.a = 0.0f;
}

/* Compares the shader constants with the device's; nothing is left of what it did with the result. */
// FUNCTION: 0x41d730
void check_vertex_shader_constants(void)
{
	int loop;

	for (loop = 0; loop < NUMBER_OF_VERTEX_SHADER_CONSTANTS; loop++)
	{
		VECTOR constant;

		get_vertex_shader_constant(&constant, loop);
		if (memcmp(&constant, &vertex_shader_constants[loop], sizeof(VECTOR)))
		{
		}
	}
}

// FUNCTION: 0x41d780
void get_d3d_transform(int state, VIEWPOINT *matrix)
{
#line 166 "\modules5\graphics\pc\d3dwrap.c"
	set_error_location(__FILE__, __LINE__, 0);
	error_printf("Unable to GetTransform in d3d");
}

// FUNCTION: 0x41d7b0
void set_d3d_light(D3DCOLORVALUE *ambient, D3DCOLORVALUE *diffuse, D3DCOLORVALUE *direction)
{
	D3DLIGHT9 light;

	if (ambient->r == light_ambient.r && ambient->g == light_ambient.g && ambient->b == light_ambient.b && ambient->a == light_ambient.a
		&& diffuse->r == light_diffuse.r && diffuse->g == light_diffuse.g && diffuse->b == light_diffuse.b && diffuse->a == light_diffuse.a
		&& direction->r == light_direction.r && direction->g == light_direction.g && direction->b == light_direction.b && direction->a == light_direction.a)
		return;
	memset(&light, 0, sizeof(light));
	light.Type = D3DLIGHT_DIRECTIONAL;
	light.Ambient.r = ambient->r;
	light.Ambient.g = ambient->g;
	light.Ambient.b = ambient->b;
	light.Diffuse.r = diffuse->r;
	light.Diffuse.g = diffuse->g;
	light.Diffuse.b = diffuse->b;
	light.Diffuse.a = diffuse->a;
	light.Specular.r = diffuse->r * direction->a / 0.7f;
	light.Specular.g = diffuse->g * direction->a / 0.7f;
	light.Specular.b = diffuse->b * direction->a / 0.7f;
	light.Direction.x = direction->r;
	light.Direction.y = direction->g;
	light.Direction.z = direction->b;
	data_5b36f4.device->lpVtbl->SetLight(data_5b36f4.device, 0, &light);
	data_5b36f4.device->lpVtbl->LightEnable(data_5b36f4.device, 0, 1);
	light_ambient = *ambient;
	light_diffuse = *diffuse;
	light_direction = *direction;
	number_of_light_changes_sent++;
}

// FUNCTION: 0x41d990
void set_d3d_software_vertex_processing(int software)
{
	long result;

	if (software == d3d_software_vertex_processing || data_5b36f4.software_vertex_processing_only)
		return;
	d3d_software_vertex_processing = software;
	result = data_5b36f4.device->lpVtbl->SetSoftwareVertexProcessing(data_5b36f4.device, software);
	if (result < 0)
	{
#line 270 "\modules5\graphics\pc\d3dwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to set software vertex processing: %s", get_dx_error_name(result));
	}
	set_d3d_indices(NULL, 0);
	func_416a90(1);
	set_d3d_vertex_format(D3DFVF_DEFAULT);
	set_vertex_shader(-1);
	set_pixel_shader(-1);
	set_d3d_stream(0, NULL, 0);
	result = data_5b36f4.device->lpVtbl->SetVertexShaderConstantF(data_5b36f4.device, 0, vertex_shader_constants, NUMBER_OF_VERTEX_SHADER_CONSTANTS);
	if (result < 0)
	{
#line 289 "\modules5\graphics\pc\d3dwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to SetVertexShaderConstant: %s", get_dx_error_name(result));
	}
}

// FUNCTION: 0x41da70
int get_d3d_software_vertex_processing(void)
{
	return d3d_software_vertex_processing;
}

// FUNCTION: 0x41da80
void set_d3d_transform(int state, VIEWPOINT *matrix)
{
	long result = data_5b36f4.device->lpVtbl->SetTransform(data_5b36f4.device, state, matrix);

	if (result < 0)
	{
#line 316 "\modules5\graphics\pc\d3dwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to SetTransfrom: %s", get_dx_error_name(result));
	}
}

// FUNCTION: 0x41dad0
void get_d3d_projection_matrix(VIEWPOINT *matrix)
{
	memcpy(matrix, &projection_matrix, sizeof(VIEWPOINT));
}

// FUNCTION: 0x41db00
void set_d3d_projection_matrix(VIEWPOINT *matrix)
{
	long result = data_5b36f4.device->lpVtbl->SetTransform(data_5b36f4.device, D3DTS_PROJECTION, matrix);

	if (result < 0)
	{
#line 349 "\modules5\graphics\pc\d3dwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to SetTransform: %s", get_dx_error_name(result));
	}
	memcpy(&projection_matrix, matrix, sizeof(VIEWPOINT));
}

// FUNCTION: 0x41db70
void get_d3d_view_matrix(VIEWPOINT *matrix)
{
	memcpy(matrix, &view_matrix, sizeof(VIEWPOINT));
}

// FUNCTION: 0x41dba0
void set_d3d_view_matrix(VIEWPOINT *matrix)
{
	long result = data_5b36f4.device->lpVtbl->SetTransform(data_5b36f4.device, D3DTS_VIEW, matrix);

	if (result < 0)
	{
#line 385 "\modules5\graphics\pc\d3dwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to SetTransfrom: %s", get_dx_error_name(result));
	}
	memcpy(&view_matrix, matrix, sizeof(VIEWPOINT));
}

// FUNCTION: 0x41dc10
void set_d3d_world_matrix(VIEWPOINT *matrix)
{
	long result;

	d3d_world_is_camera_relative = 0;
	result = data_5b36f4.device->lpVtbl->SetTransform(data_5b36f4.device, D3DTS_WORLD, matrix);
	if (result < 0)
	{
#line 414 "\modules5\graphics\pc\d3dwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to SetTransfrom: %s", get_dx_error_name(result));
	}
}

// FUNCTION: 0x41dc70
void get_d3d_world_matrix(VIEWPOINT *matrix)
{
	long result = data_5b36f4.device->lpVtbl->SetTransform(data_5b36f4.device, D3DTS_WORLD, matrix);

	if (result < 0)
	{
#line 438 "\modules5\graphics\pc\d3dwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to GetTransform: %s", get_dx_error_name(result));
	}
}

/* The world moved so that the camera is at its origin. */
// FUNCTION: 0x41dcc0
void set_d3d_camera_relative_world_matrix(void)
{
	VIEWPOINT matrix;
	long result;

	if (d3d_world_is_camera_relative)
		return;
	set_4d_identity_matrix(&matrix);
	matrix.position.x = -visual_3d_vp->position.x;
	matrix.position.y = -visual_3d_vp->position.y;
	matrix.position.z = -visual_3d_vp->position.z;
	matrix.position.w = 1.0f;
	d3d_world_is_camera_relative = 1;
	result = data_5b36f4.device->lpVtbl->SetTransform(data_5b36f4.device, D3DTS_WORLD, &matrix);
	if (result < 0)
	{
#line 473 "\modules5\graphics\pc\d3dwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to SetTransfrom: %s", get_dx_error_name(result));
	}
}

// FUNCTION: 0x41dd60
void draw_d3d_triangle_list(int first_vertex, int number_of_vertices, int first_index, int number_of_indices)
{
	data_5b36f4.device->lpVtbl->DrawIndexedPrimitive(data_5b36f4.device, D3DPT_TRIANGLELIST, 0, first_vertex, number_of_vertices, first_index,
		number_of_indices / 3);
	number_of_draw_calls_sent++;
	number_of_vertices_sent += number_of_vertices;
	number_of_primitives_sent += number_of_indices / 3;
	data_58c978++;
}

// FUNCTION: 0x41dde0
void draw_d3d_triangle_strip(int first_vertex, int number_of_vertices, int first_index, int number_of_indices)
{
	data_5b36f4.device->lpVtbl->DrawIndexedPrimitive(data_5b36f4.device, D3DPT_TRIANGLESTRIP, 0, first_vertex, number_of_vertices, first_index,
		number_of_indices - 2);
	number_of_draw_calls_sent++;
	number_of_vertices_sent += number_of_vertices;
	number_of_primitives_sent += number_of_indices - 2;
	data_58c97c++;
}

/* Razorworks: the count is one of primitives, but it is added up as vertices. */
// FUNCTION: 0x41de50
void draw_d3d_primitives(int type, int first_vertex, int number_of_primitives)
{
	data_5b36f4.device->lpVtbl->DrawPrimitive(data_5b36f4.device, type, first_vertex, number_of_primitives);
	number_of_draw_calls_sent++;
	number_of_vertices_sent += number_of_primitives;
	number_of_primitives_sent += number_of_primitives / 3;
	data_58c978++;
}

// FUNCTION: 0x41deb0
void draw_d3d_line_list(int first_vertex, int number_of_vertices, int first_index, int number_of_indices)
{
	data_5b36f4.device->lpVtbl->DrawIndexedPrimitive(data_5b36f4.device, D3DPT_LINELIST, 0, first_vertex, number_of_vertices, first_index,
		number_of_indices / 2);
	data_58c980++;
}

// FUNCTION: 0x41df00
D3D_BUFFER *create_d3d_index_buffer(int length, int usage, int format, int pool)
{
	D3D_BUFFER *buffer = NULL;
	long result;

	if (!data_58c850)
		wait_for_d3d_device();
	result = data_5b36f4.device->lpVtbl->CreateIndexBuffer(data_5b36f4.device, length, usage, format, pool, &buffer, NULL);
	if (result < 0)
	{
#line 618 "\modules5\graphics\pc\d3dwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to create index buffer: %s", get_dx_error_name(result));
	}
	return buffer;
}

// FUNCTION: 0x41df80
D3D_BUFFER *create_d3d_vertex_buffer(int length, int usage, int fvf, int pool)
{
	D3D_BUFFER *buffer = NULL;
	long result;

	if (!data_58c850)
		wait_for_d3d_device();
	result = data_5b36f4.device->lpVtbl->CreateVertexBuffer(data_5b36f4.device, length, usage, fvf, pool, &buffer, NULL);
	if (result < 0)
	{
#line 657 "\modules5\graphics\pc\d3dwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to create vertex buffer: %s", get_dx_error_name(result));
	}
	return buffer;
}

// FUNCTION: 0x41e000
void release_d3d_index_buffer(D3D_BUFFER *buffer)
{
	long result = buffer->lpVtbl->Release(buffer);

	if (result < 0)
	{
#line 690 "\modules5\graphics\pc\d3dwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to release index buffer: %s", get_dx_error_name(result));
	}
}

// FUNCTION: 0x41e040
void release_d3d_vertex_buffer(D3D_BUFFER *buffer)
{
	long result = buffer->lpVtbl->Release(buffer);

	if (result < 0)
	{
#line 710 "\modules5\graphics\pc\d3dwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to release vertex buffer: %s", get_dx_error_name(result));
	}
}

// FUNCTION: 0x41e080
void *lock_d3d_index_buffer(D3D_BUFFER *buffer, int offset, int size, int discard)
{
	int flags = 0;
	void *data = NULL;
	long result;

	if (discard)
		flags = D3DLOCK_DISCARD;
	result = buffer->lpVtbl->Lock(buffer, offset, size, &data, flags);
	if (result < 0)
	{
#line 742 "\modules5\graphics\pc\d3dwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to lock index buffer: %s", get_dx_error_name(result));
	}
	return data;
}

// FUNCTION: 0x41e0f0
void *lock_d3d_vertex_buffer(D3D_BUFFER *buffer, int offset, int size, int discard)
{
	int flags = 0;
	void *data = NULL;
	long result;

	if (discard)
		flags = D3DLOCK_DISCARD;
	result = buffer->lpVtbl->Lock(buffer, offset, size, &data, flags);
	if (result < 0)
	{
#line 776 "\modules5\graphics\pc\d3dwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to lock vertex buffer: %s", get_dx_error_name(result));
	}
	return data;
}

// FUNCTION: 0x41e160
void unlock_d3d_index_buffer(D3D_BUFFER *buffer)
{
	long result = buffer->lpVtbl->Unlock(buffer);

	if (result < 0)
	{
#line 797 "\modules5\graphics\pc\d3dwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to unlock index buffer: %s", get_dx_error_name(result));
	}
}

// FUNCTION: 0x41e1a0
void unlock_d3d_vertex_buffer(D3D_BUFFER *buffer)
{
	long result = buffer->lpVtbl->Unlock(buffer);

	if (result < 0)
	{
#line 816 "\modules5\graphics\pc\d3dwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to unlock vertex buffer: %s", get_dx_error_name(result));
	}
}

// FUNCTION: 0x41e1e0
void preload_d3d_texture(TEXTURE *texture)
{
	texture->texture->lpVtbl->PreLoad(texture->texture);
}

// FUNCTION: 0x41e1f0
void preload_d3d_vertex_buffer(D3D_BUFFER *buffer)
{
	buffer->lpVtbl->PreLoad(buffer);
}

// FUNCTION: 0x41e200
void preload_d3d_index_buffer(D3D_BUFFER *buffer)
{
	buffer->lpVtbl->PreLoad(buffer);
}

// FUNCTION: 0x41e210
void func_41e210(void)
{
}

// FUNCTION: 0x41e220
long validate_d3d_device(void)
{
	unsigned long number_of_passes;

	return data_5b36f4.device->lpVtbl->ValidateDevice(data_5b36f4.device, &number_of_passes);
}

// FUNCTION: 0x41e270
int get_d3d_format_number_of_bits(int format)
{
	switch (format)
	{
		case D3DFMT_A8R8G8B8:
		case D3DFMT_X8R8G8B8:
			return 32;
		case D3DFMT_R5G6B5:
		case D3DFMT_X1R5G5B5:
		case D3DFMT_A1R5G5B5:
		case D3DFMT_A4R4G4B4:
		case D3DFMT_A8R3G3B2:
		case D3DFMT_X4R4G4B4:
			return 16;
	}
	return 0;
}

// FUNCTION: 0x41e290
int set_d3d_render_target(void *surface, void *zbuffer)
{
	if (data_5b36f4.device->lpVtbl->SetRenderTarget(data_5b36f4.device, 0, surface) < 0)
		return 0;
	if (data_5b36f4.device->lpVtbl->SetDepthStencilSurface(data_5b36f4.device, zbuffer) < 0)
		return 0;
	return 1;
}

// FUNCTION: 0x41e2d0
int get_d3d_render_target(void *surface, void *zbuffer)
{
	if (data_5b36f4.device->lpVtbl->GetRenderTarget(data_5b36f4.device, 0, surface) < 0)
		return 0;
	if (data_5b36f4.device->lpVtbl->GetDepthStencilSurface(data_5b36f4.device, zbuffer) < 0)
		return 0;
	return 1;
}

// FUNCTION: 0x41e310
int create_d3d_cube_texture(int size, int levels, int usage, int format, int pool, void *texture)
{
	return data_5b36f4.device->lpVtbl->CreateCubeTexture(data_5b36f4.device, size, 0, usage, format, pool, texture, NULL) >= 0;
}

// FUNCTION: 0x41e350
int create_d3d_texture(int width, int height, int levels, int usage, int format, int pool, void *texture)
{
	return data_5b36f4.device->lpVtbl->CreateTexture(data_5b36f4.device, width, height, levels, usage, format, pool, texture, NULL) >= 0;
}

// FUNCTION: 0x41e390
int release_d3d_texture(D3D_TEXTURE *texture)
{
	return texture->lpVtbl->Release(texture) >= 0;
}

// FUNCTION: 0x41e3b0
int release_d3d_surface(D3D_TEXTURE *surface)
{
	return surface->lpVtbl->Release(surface) >= 0;
}

// FUNCTION: 0x41e3d0
int create_d3d_zbuffer(int width, int height, int format, int multisample, void *zbuffer)
{
	return data_5b36f4.device->lpVtbl->CreateDepthStencilSurface(data_5b36f4.device, width, height, format, multisample, 0, 0, zbuffer, NULL) >= 0;
}

// FUNCTION: 0x41e400
int create_d3d_render_target(int width, int height, int format, int multisample, int lockable, void *surface)
{
	return data_5b36f4.device->lpVtbl->CreateRenderTarget(data_5b36f4.device, width, height, format, multisample, 0, lockable, surface, NULL) >= 0;
}

// FUNCTION: 0x41e430
int get_d3d_back_buffer(int index, int type, void *surface)
{
	return data_5b36f4.device->lpVtbl->GetBackBuffer(data_5b36f4.device, 0, index, type, surface) >= 0;
}

// FUNCTION: 0x41e460
D3D_QUERY *create_d3d_occlusion_query(void)
{
	D3D_QUERY *query;

	if (data_5b36f4.device->lpVtbl->CreateQuery(data_5b36f4.device, D3DQUERYTYPE_OCCLUSION, &query) < 0)
	{
#line 1230 "\modules5\graphics\pc\d3dwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to create occlusion query");
	}
	return query;
}

// FUNCTION: 0x41e4c0
void release_d3d_occlusion_query(D3D_QUERY *query)
{
	unsigned long number_of_pixels;

	query->lpVtbl->GetData(query, &number_of_pixels, sizeof(number_of_pixels), D3DGETDATA_FLUSH);
	query->lpVtbl->Release(query);
}

// FUNCTION: 0x41e4f0
void begin_d3d_occlusion_query(D3D_QUERY *query)
{
	if (query->lpVtbl->Issue(query, D3DISSUE_BEGIN) < 0)
	{
#line 1283 "\modules5\graphics\pc\d3dwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to issue occlusion begin");
	}
}

// FUNCTION: 0x41e530
void end_d3d_occlusion_query(D3D_QUERY *query)
{
	if (query->lpVtbl->Issue(query, D3DISSUE_END) < 0)
	{
#line 1302 "\modules5\graphics\pc\d3dwrap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to issue occlusion end");
	}
}

// FUNCTION: 0x41e570
long get_d3d_occlusion_query_result(D3D_QUERY *query, unsigned long *number_of_pixels)
{
	unsigned long data;
	long result = query->lpVtbl->GetData(query, &data, sizeof(data), D3DGETDATA_FLUSH);

	*number_of_pixels = data;
	return result;
}
