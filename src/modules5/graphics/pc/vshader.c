/* \modules5\graphics\pc\vshader.c: loading the vertex shaders and vertex declarations, selecting them and keeping the shaders'
constants. Names are ours. */

#include <string.h>
#include <debug.h>
#include <dxerror.h>
#include <files.h>
#include <memalloc.h>
#include <safemem.h>
#include <vector.h>
#include <d3dwrap.h>
#include <stddef.h>

#define NUMBER_OF_VERTEX_SHADER_CONSTANTS 96
#define MAXIMUM_VERTEX_ELEMENTS 16

#define D3DTSS_TEXCOORDINDEX 11
#define D3DDECLTYPE_FLOAT2 1
#define D3DDECLTYPE_FLOAT3 2
#define D3DDECLTYPE_FLOAT4 3
#define D3DDECLTYPE_D3DCOLOR 4
#define D3DDECLTYPE_UNUSED 17
#define D3DDECLUSAGE_POSITION 0
#define D3DDECLUSAGE_BLENDWEIGHT 1
#define D3DDECLUSAGE_BLENDINDICES 2
#define D3DDECLUSAGE_NORMAL 3
#define D3DDECLUSAGE_TEXCOORD 5
#define D3DDECLUSAGE_TANGENT 6
#define D3DDECLUSAGE_BINORMAL 7
#define D3DDECLUSAGE_COLOR 10

/* what a vertex consists of */
#define VERTEX_POSITION 0x1
#define VERTEX_POSITION_4 0x2
#define VERTEX_COLOUR 0x4
#define VERTEX_NORMAL 0x8
#define VERTEX_TEXTURE_0 0x10
#define VERTEX_TEXTURE_1 0x20
#define VERTEX_TEXTURE_2 0x40
#define VERTEX_WEIGHTS 0x80
#define VERTEX_INDICES 0x100
#define VERTEX_TANGENT 0x200
#define VERTEX_BINORMAL 0x400

typedef struct
{
	char filename[256];
	int version;
	void *shader;
} VERTEX_SHADER;

typedef struct
{
	void *declaration;
	int flags;
} VERTEX_DECLARATION;

/* D3DVERTEXELEMENT9 */
typedef struct
{
	unsigned short Stream;
	unsigned short Offset;
	unsigned char Type;
	unsigned char Method;
	unsigned char Usage;
	unsigned char UsageIndex;
} D3D_VERTEX_ELEMENT;

typedef struct D3D_DEVICE D3D_DEVICE;

typedef struct
{
	void *methods_0[86];
	long (__stdcall *CreateVertexDeclaration)(D3D_DEVICE *device, D3D_VERTEX_ELEMENT *elements, void **declaration);
	long (__stdcall *SetVertexDeclaration)(D3D_DEVICE *device, void *declaration);
	void *methods_160[3];
	long (__stdcall *CreateVertexShader)(D3D_DEVICE *device, void *function, void **shader);
	long (__stdcall *SetVertexShader)(D3D_DEVICE *device, void *shader);
	void *methods_174;
	long (__stdcall *SetVertexShaderConstantF)(D3D_DEVICE *device, int first, float *constants, int count);
	long (__stdcall *GetVertexShaderConstantF)(D3D_DEVICE *device, int first, float *constants, int count);
} D3D_DEVICE_VTBL;

struct D3D_DEVICE
{
	D3D_DEVICE_VTBL *lpVtbl;
};

typedef struct D3D_RESOURCE D3D_RESOURCE;

typedef struct
{
	void *methods_0[2];
	unsigned long (__stdcall *Release)(D3D_RESOURCE *resource);
} D3D_RESOURCE_VTBL;

struct D3D_RESOURCE
{
	D3D_RESOURCE_VTBL *lpVtbl;
};

typedef struct
{
	D3D_DEVICE *device;
	char x_4[0x20 - 0x4];
	int software_vertex_processing;
	char x_24[0x50 - 0x24];
	int shaders;
} D3D_STATE;

extern D3D_STATE data_5b36f4;
extern unsigned long d3d_fvf;
extern void add_device_functions(void (*lost_function)(void), void (*restore_function)(void));
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, unsigned long value);

MEMORY_POOL vertex_shader_memory_pool = NO_MEMORY_POOL;
int vertex_shaders_initialised = 0;
VERTEX_SHADER vertex_shaders[] =
{
	{"vshaders\\unlit\\base.vso", 1},
	{"vshaders\\unlit\\bspecenv.vso", 1},
	{"vshaders\\unlit\\specenv.vso", 1},
	{"vshaders\\unlit\\luminous.vso", 1},
	{"vshaders\\shadow\\shadow.vso", 1},
	{"vshaders\\shadow\\shad_1t.vso", 1},
	{"vshaders\\shadow\\shad_2t.vso", 1},
	{"vshaders\\prelit\\t1.vso", 1},
	{"vshaders\\prelit\\t1_tt.vso", 1},
	{"vshaders\\prelit\\t2.vso", 1},
	{"vshaders\\prelit\\t3.vso", 1},
	{"vshaders\\prelit\\t3nodark.vso", 1},
	{"vshaders\\prelit\\refl.vso", 1},
	{"vshaders\\prelit\\spec1.vso", 1},
	{"vshaders\\prelit\\pretrans.vso", 1},
	{"vshaders\\skinned\\unlit\\basic.vso", 1},
	{"vshaders\\skinned\\unlit\\luminous.vso", 1},
	{"vshaders\\skinned\\prelit\\t1.vso", 1},
	{"vshaders\\skinned\\prelit\\t1_tt.vso", 1},
	{"vshaders\\unlit\\tt_base.vso", 1},
	{"vshaders\\unlit\\tt_lum.vso", 1},
	{"vshaders\\test\\test.vso", 1},
	{"vshaders\\test\\norm.vso", 1},
	{"vshaders\\test\\spec.vso", 1},
	{"vshaders\\unlit\\aspecenv.vso", 1}
};
int number_of_vertex_shaders = 25;
VERTEX_DECLARATION vertex_declarations[] =
{
	{NULL, VERTEX_POSITION | VERTEX_NORMAL | VERTEX_TEXTURE_0},
	{NULL, VERTEX_POSITION | VERTEX_NORMAL | VERTEX_TEXTURE_0 | VERTEX_TEXTURE_1},
	{NULL, VERTEX_POSITION | VERTEX_NORMAL | VERTEX_TEXTURE_0 | VERTEX_TEXTURE_1 | VERTEX_TEXTURE_2},
	{NULL, VERTEX_POSITION | VERTEX_COLOUR | VERTEX_TEXTURE_0},
	{NULL, VERTEX_POSITION | VERTEX_COLOUR | VERTEX_TEXTURE_0 | VERTEX_TEXTURE_1},
	{NULL, VERTEX_POSITION | VERTEX_COLOUR | VERTEX_TEXTURE_0 | VERTEX_TEXTURE_1 | VERTEX_TEXTURE_2},
	{NULL, VERTEX_POSITION_4 | VERTEX_COLOUR | VERTEX_TEXTURE_0},
	{NULL, VERTEX_POSITION | VERTEX_NORMAL | VERTEX_TEXTURE_0 | VERTEX_WEIGHTS | VERTEX_INDICES},
	{NULL, VERTEX_POSITION | VERTEX_COLOUR | VERTEX_TEXTURE_0 | VERTEX_WEIGHTS | VERTEX_INDICES},
	{NULL, VERTEX_POSITION | VERTEX_NORMAL | VERTEX_TEXTURE_0 | VERTEX_TANGENT},
	{NULL, VERTEX_POSITION | VERTEX_COLOUR}
};
int number_of_vertex_declarations = 11;
int vertex_shaders_enabled = 1;
VECTOR vertex_shader_constants[NUMBER_OF_VERTEX_SHADER_CONSTANTS];
VECTOR vertex_shader_constants_set[NUMBER_OF_VERTEX_SHADER_CONSTANTS];
int current_vertex_declaration;
int current_vertex_shader;

void load_vertex_shaders(void);
void vertex_shaders_lost(void);
void *load_vertex_shader(char *filename);
void release_vertex_shader(D3D_RESOURCE *shader);
void get_vertex_shader_constant(VECTOR *constant, int index);
void *create_vertex_declaration(int flags);
void reset_vertex_shader(int shader);
void reset_vertex_declaration(int declaration);

// FUNCTION: 0x4276b0
void set_vertex_shaders_enabled(int enabled)
{
	vertex_shaders_enabled = enabled;
}

// FUNCTION: 0x4276c0
void initialise_vertex_shaders(void)
{
	long result;

	if (!vertex_shaders_enabled)
		return;
	vertex_shaders_initialised = 1;
	vertex_shader_memory_pool = create_memory_pool("Vertex Shaders");
	memset(vertex_shader_constants, 0, sizeof(vertex_shader_constants));
	memset(vertex_shader_constants_set, 0, sizeof(vertex_shader_constants_set));
	result = data_5b36f4.device->lpVtbl->SetVertexShaderConstantF(data_5b36f4.device, 0, (float *)vertex_shader_constants, NUMBER_OF_VERTEX_SHADER_CONSTANTS);
	if (result < 0)
	{
#line 229 "\modules5\graphics\pc\vshader.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to SetVertexShaderConstant: %s", get_dx_error_name(result));
	}
	load_vertex_shaders();
	reset_vertex_shader(-1);
	reset_vertex_declaration(-1);
	add_device_functions(vertex_shaders_lost, load_vertex_shaders);
}

// FUNCTION: 0x427780
void release_vertex_shaders(void)
{
	int loop;

	vertex_shaders_initialised = 0;
	for (loop = 0; loop < number_of_vertex_shaders; loop++)
	{
		if (vertex_shaders[loop].shader)
			vertex_shaders[loop].shader = 0;
	}
}

// FUNCTION: 0x4277d0
void load_vertex_shaders(void)
{
	int loop;

	for (loop = 0; loop < number_of_vertex_shaders; loop++)
	{
		if (!file_exists(vertex_shaders[loop].filename))
		{
#line 300 "\modules5\graphics\pc\vshader.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("File not found: %s", vertex_shaders[loop].filename);
		}
		vertex_shaders[loop].shader = load_vertex_shader(vertex_shaders[loop].filename);
	}
	for (loop = 0; loop < number_of_vertex_declarations; loop++)
		vertex_declarations[loop].declaration = create_vertex_declaration(vertex_declarations[loop].flags);
	if (!data_5b36f4.shaders && data_5b36f4.software_vertex_processing)
		set_d3d_software_vertex_processing(1);
	for (loop = 0; loop < NUMBER_OF_VERTEX_SHADER_CONSTANTS; loop++)
		data_5b36f4.device->lpVtbl->SetVertexShaderConstantF(data_5b36f4.device, loop, (float *)&vertex_shader_constants[loop], 1);
	if (!data_5b36f4.shaders && data_5b36f4.software_vertex_processing)
		set_d3d_software_vertex_processing(0);
}

// FUNCTION: 0x4278d0
void vertex_shaders_lost(void)
{
	int loop;

	for (loop = 0; loop < number_of_vertex_shaders; loop++)
	{
		if (vertex_shaders[loop].shader)
		{
			release_vertex_shader(vertex_shaders[loop].shader);
			vertex_shaders[loop].shader = 0;
		}
	}
}

// FUNCTION: 0x427920
void *load_vertex_shader(char *filename)
{
	void *shader = 0;
	int size;
	void *buffer;
	FILE *file;
	long result;

	if (!file_exists(filename))
		return 0;
	size = file_size(filename);
	buffer = safe_malloc_aligned_memory(vertex_shader_memory_pool, size, 0);
	file = safe_fopen(filename, "rb");
	if (!file)
		return 0;
	safe_fread(buffer, 1, size, file);
	safe_fclose(file);
	result = data_5b36f4.device->lpVtbl->CreateVertexShader(data_5b36f4.device, buffer, &shader);
	if (result < 0)
	{
#line 447 "\modules5\graphics\pc\vshader.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to create vertex shader: %s", get_dx_error_name(result));
		return 0;
	}
	safe_free(vertex_shader_memory_pool, buffer);
	return shader;
}

// FUNCTION: 0x4279f0
void release_vertex_shader(D3D_RESOURCE *shader)
{
	shader->lpVtbl->Release(shader);
}

// FUNCTION: 0x427a00
void set_vertex_shader_constants(int first, int count)
{
	int loop;
	int unchanged = 1;

	for (loop = 0; loop < count; loop++)
	{
		unsigned int new_x = *(unsigned int *)&vertex_shader_constants[first + loop].x;
		unsigned int new_y;
		unsigned int new_z;
		unsigned int new_w;
		unsigned int old_x = *(unsigned int *)&vertex_shader_constants_set[first + loop].x;
		unsigned int old_y;
		unsigned int old_z;
		unsigned int old_w;
		unsigned int difference_x;
		unsigned int difference_y;
		unsigned int difference_z;
		unsigned int difference_w;

		new_y = *(unsigned int *)&vertex_shader_constants[first + loop].y;
		old_y = *(unsigned int *)&vertex_shader_constants_set[first + loop].y;
		new_z = *(unsigned int *)&vertex_shader_constants[first + loop].z;
		old_z = *(unsigned int *)&vertex_shader_constants_set[first + loop].z;
		new_w = *(unsigned int *)&vertex_shader_constants[first + loop].w;
		old_w = *(unsigned int *)&vertex_shader_constants_set[first + loop].w;
		difference_x = old_x ^ new_x;
		difference_y = old_y ^ new_y;
		difference_z = old_z ^ new_z;
		difference_w = old_w ^ new_w;
		if ((difference_x | difference_y | difference_z | difference_w) != 0)
		{
			unchanged = 0;
			*(unsigned int *)&vertex_shader_constants_set[first + loop].x = new_x;
			*(unsigned int *)&vertex_shader_constants_set[first + loop].y = new_y;
			*(unsigned int *)&vertex_shader_constants_set[first + loop].z = new_z;
			*(unsigned int *)&vertex_shader_constants_set[first + loop].w = new_w;
		}
	}
	if (!unchanged)
	{
		long result = data_5b36f4.device->lpVtbl->SetVertexShaderConstantF(data_5b36f4.device, first, (float *)&vertex_shader_constants[first], count);

		if (result < 0)
		{
#line 566 "\modules5\graphics\pc\vshader.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to SetVertexShaderConstant: %s", get_dx_error_name(result));
		}
	}
}

// FUNCTION: 0x427b30
void get_vertex_shader_constant(VECTOR *constant, int index)
{
	long result = data_5b36f4.device->lpVtbl->GetVertexShaderConstantF(data_5b36f4.device, index, (float *)constant, 1);

	if (result < 0)
	{
#line 595 "\modules5\graphics\pc\vshader.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to GetVertexShaderConstant: %s", get_dx_error_name(result));
	}
}

// FUNCTION: 0x427b80
void compare_vertex_shader_constants(void)
{
	int loop;
	VECTOR constant;

	for (loop = 0; loop < NUMBER_OF_VERTEX_SHADER_CONSTANTS; loop++)
	{
		get_vertex_shader_constant(&constant, loop);
		if (memcmp(&vertex_shader_constants_set[loop], &constant, sizeof(constant)))
		{
#line 617 "\modules5\graphics\pc\vshader.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Vertex shader constants do not match d3d");
		}
	}
}

/* source uncertain: UsageIndex is written after number++; where flags and offset change makes no difference */
// FUNCTION: 0x427c00
void *create_vertex_declaration(int flags)
{
	D3D_VERTEX_ELEMENT elements[MAXIMUM_VERTEX_ELEMENTS];
	D3D_VERTEX_ELEMENT end = { 0xff, 0, D3DDECLTYPE_UNUSED, 0, 0, 0 };
	void *declaration;
	unsigned short offset = 0;
	int number = 0;
	long result;

	if (flags & VERTEX_POSITION)
	{
		elements[number].Stream = 0;
		elements[number].Offset = offset;
		elements[number].Type = D3DDECLTYPE_FLOAT3;
		elements[number].Method = 0;
		elements[number].Usage = D3DDECLUSAGE_POSITION;
		number++;
		elements[number - 1].UsageIndex = 0;
		flags &= ~VERTEX_POSITION;
		offset += 12;
	}
	if (flags & VERTEX_POSITION_4)
	{
		elements[number].Stream = 0;
		elements[number].Offset = offset;
		elements[number].Type = D3DDECLTYPE_FLOAT4;
		elements[number].Method = 0;
		elements[number].Usage = D3DDECLUSAGE_POSITION;
		number++;
		elements[number - 1].UsageIndex = 0;
		flags &= ~VERTEX_POSITION_4;
		offset += 16;
	}
	if (flags & VERTEX_COLOUR)
	{
		elements[number].Stream = 0;
		elements[number].Offset = offset;
		elements[number].Type = D3DDECLTYPE_D3DCOLOR;
		elements[number].Method = 0;
		elements[number].Usage = D3DDECLUSAGE_COLOR;
		number++;
		elements[number - 1].UsageIndex = 0;
		flags &= ~VERTEX_COLOUR;
		offset += 4;
	}
	if (flags & VERTEX_NORMAL)
	{
		elements[number].Stream = 0;
		elements[number].Offset = offset;
		elements[number].Type = D3DDECLTYPE_FLOAT3;
		elements[number].Method = 0;
		elements[number].Usage = D3DDECLUSAGE_NORMAL;
		number++;
		elements[number - 1].UsageIndex = 0;
		flags &= ~VERTEX_NORMAL;
		offset += 12;
	}
	if (flags & VERTEX_TEXTURE_0)
	{
		elements[number].Stream = 0;
		elements[number].Offset = offset;
		elements[number].Type = D3DDECLTYPE_FLOAT2;
		elements[number].Method = 0;
		elements[number].Usage = D3DDECLUSAGE_TEXCOORD;
		number++;
		elements[number - 1].UsageIndex = 0;
		flags &= ~VERTEX_TEXTURE_0;
		offset += 8;
	}
	if (flags & VERTEX_TEXTURE_1)
	{
		elements[number].Stream = 0;
		elements[number].Offset = offset;
		elements[number].Type = D3DDECLTYPE_FLOAT2;
		elements[number].Method = 0;
		elements[number].Usage = D3DDECLUSAGE_TEXCOORD;
		number++;
		elements[number - 1].UsageIndex = 1;
		flags &= ~VERTEX_TEXTURE_1;
		offset += 8;
	}
	if (flags & VERTEX_TEXTURE_2)
	{
		elements[number].Stream = 0;
		elements[number].Offset = offset;
		elements[number].Type = D3DDECLTYPE_FLOAT2;
		elements[number].Method = 0;
		elements[number].Usage = D3DDECLUSAGE_TEXCOORD;
		number++;
		elements[number - 1].UsageIndex = 2;
		flags &= ~VERTEX_TEXTURE_2;
		offset += 8;
	}
	if (flags & VERTEX_TANGENT)
	{
		elements[number].Stream = 0;
		elements[number].Offset = offset;
		elements[number].Type = D3DDECLTYPE_FLOAT4;
		elements[number].Method = 0;
		elements[number].Usage = D3DDECLUSAGE_TANGENT;
		number++;
		elements[number - 1].UsageIndex = 0;
		flags &= ~VERTEX_TANGENT;
		offset += 16;
	}
	if (flags & VERTEX_BINORMAL)
	{
		elements[number].Stream = 0;
		elements[number].Offset = offset;
		elements[number].Type = D3DDECLTYPE_FLOAT4;
		elements[number].Method = 0;
		elements[number].Usage = D3DDECLUSAGE_BINORMAL;
		number++;
		elements[number - 1].UsageIndex = 0;
		flags &= ~VERTEX_BINORMAL;
		offset += 16;
	}
	if (flags & VERTEX_WEIGHTS)
	{
		elements[number].Stream = 0;
		elements[number].Offset = offset;
		elements[number].Type = D3DDECLTYPE_FLOAT4;
		elements[number].Method = 0;
		elements[number].Usage = D3DDECLUSAGE_BLENDWEIGHT;
		number++;
		elements[number - 1].UsageIndex = 0;
		flags &= ~VERTEX_WEIGHTS;
		offset += 16;
	}
	if (flags & VERTEX_INDICES)
	{
		elements[number].Stream = 0;
		elements[number].Offset = offset;
		elements[number].Type = D3DDECLTYPE_FLOAT4;
		elements[number].Method = 0;
		elements[number].Usage = D3DDECLUSAGE_BLENDINDICES;
		number++;
		elements[number - 1].UsageIndex = 0;
		flags &= ~VERTEX_INDICES;
		offset += 16;
	}
	memcpy(&elements[number], &end, sizeof(end));
	result = data_5b36f4.device->lpVtbl->CreateVertexDeclaration(data_5b36f4.device, elements, &declaration);
	if (result < 0)
	{
#line 876 "\modules5\graphics\pc\vshader.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to create vertex shader declaration (%s)", get_dx_error_name(result));
	}
	return declaration;
}

// FUNCTION: 0x427f60
void reset_vertex_shader(int shader)
{
	if (!vertex_shaders_enabled)
		return;
	current_vertex_shader = shader;
	if (shader == -1)
	{
		data_5b36f4.device->lpVtbl->SetVertexShader(data_5b36f4.device, NULL);
		return;
	}
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_TEXCOORDINDEX, 0);
	set_d3d_texture_stage_state_without_flush(1, D3DTSS_TEXCOORDINDEX, 1);
	set_d3d_texture_stage_state_without_flush(2, D3DTSS_TEXCOORDINDEX, 2);
	set_d3d_texture_stage_state_without_flush(3, D3DTSS_TEXCOORDINDEX, 3);
	set_d3d_texture_stage_state_without_flush(4, D3DTSS_TEXCOORDINDEX, 4);
	set_d3d_texture_stage_state_without_flush(5, D3DTSS_TEXCOORDINDEX, 5);
	set_d3d_texture_stage_state_without_flush(6, D3DTSS_TEXCOORDINDEX, 6);
	set_d3d_texture_stage_state_without_flush(7, D3DTSS_TEXCOORDINDEX, 7);
	data_5b36f4.device->lpVtbl->SetVertexShader(data_5b36f4.device, vertex_shaders[shader].shader);
}

// FUNCTION: 0x428040
void set_vertex_shader(int shader)
{
	if (!vertex_shaders_enabled || shader == current_vertex_shader)
		return;
	current_vertex_shader = shader;
	if (shader == -1)
	{
		data_5b36f4.device->lpVtbl->SetVertexShader(data_5b36f4.device, NULL);
		return;
	}
	set_d3d_texture_stage_state_without_flush(0, D3DTSS_TEXCOORDINDEX, 0);
	set_d3d_texture_stage_state_without_flush(1, D3DTSS_TEXCOORDINDEX, 1);
	set_d3d_texture_stage_state_without_flush(2, D3DTSS_TEXCOORDINDEX, 2);
	set_d3d_texture_stage_state_without_flush(3, D3DTSS_TEXCOORDINDEX, 3);
	set_d3d_texture_stage_state_without_flush(4, D3DTSS_TEXCOORDINDEX, 4);
	set_d3d_texture_stage_state_without_flush(5, D3DTSS_TEXCOORDINDEX, 5);
	set_d3d_texture_stage_state_without_flush(6, D3DTSS_TEXCOORDINDEX, 6);
	set_d3d_texture_stage_state_without_flush(7, D3DTSS_TEXCOORDINDEX, 7);
	data_5b36f4.device->lpVtbl->SetVertexShader(data_5b36f4.device, vertex_shaders[shader].shader);
}

// FUNCTION: 0x428120
void reset_vertex_declaration(int declaration)
{
	long result;

	if (!vertex_shaders_enabled)
		return;
	current_vertex_declaration = declaration;
	if (declaration == -1)
	{
		result = data_5b36f4.device->lpVtbl->SetVertexDeclaration(data_5b36f4.device, NULL);
		if (result < 0)
		{
#line 1030 "\modules5\graphics\pc\vshader.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Failed to set vertex shader declaration (%s)", get_dx_error_name(result));
		}
	}
	else
	{
		result = data_5b36f4.device->lpVtbl->SetVertexDeclaration(data_5b36f4.device, vertex_declarations[declaration].declaration);
		if (result < 0)
		{
#line 1038 "\modules5\graphics\pc\vshader.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Failed to set vertex shader declaration (%s)", get_dx_error_name(result));
		}
	}
}

// FUNCTION: 0x4281d0
void set_vertex_declaration(int declaration)
{
	long result;

	if (!vertex_shaders_enabled)
		return;
	d3d_fvf = 0;
	if (declaration == current_vertex_declaration)
		return;
	current_vertex_declaration = declaration;
	if (declaration == -1)
	{
		result = data_5b36f4.device->lpVtbl->SetVertexDeclaration(data_5b36f4.device, NULL);
		if (result < 0)
		{
#line 1080 "\modules5\graphics\pc\vshader.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Failed to set vertex shader declaration (%s)", get_dx_error_name(result));
		}
	}
	else
	{
		result = data_5b36f4.device->lpVtbl->SetVertexDeclaration(data_5b36f4.device, vertex_declarations[declaration].declaration);
		if (result < 0)
		{
#line 1088 "\modules5\graphics\pc\vshader.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Failed to set vertex shader declaration (%s)", get_dx_error_name(result));
		}
	}
}
