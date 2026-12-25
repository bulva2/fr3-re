/* \modules5\graphics\pc\pshader.c: loading the pixel shaders, selecting one and keeping their constants. Names are ours. */

#include <string.h>
#include <debug.h>
#include <dxerror.h>
#include <files.h>
#include <memalloc.h>
#include <safemem.h>
#include <pshader.h>

#define NUMBER_OF_PIXEL_SHADER_CONSTANTS 32

typedef struct
{
	float x;
	float y;
	float z;
	float w;
} PIXEL_SHADER_CONSTANT;

typedef struct
{
	char filename[256];
	int version;
	void *shader;
} PIXEL_SHADER;

typedef struct D3D_DEVICE D3D_DEVICE;

typedef struct
{
	void *methods_0[106];
	long (__stdcall *CreatePixelShader)(D3D_DEVICE *device, void *function, void **shader);
	long (__stdcall *SetPixelShader)(D3D_DEVICE *device, void *shader);
	void *methods_108;
	long (__stdcall *SetPixelShaderConstantF)(D3D_DEVICE *device, int first, float *constants, int count);
} D3D_DEVICE_VTBL;

struct D3D_DEVICE
{
	D3D_DEVICE_VTBL *lpVtbl;
};

typedef struct
{
	D3D_DEVICE *device;
	char pad_4[0x54 - 0x4];
	int pixel_shaders_supported;
	int pixel_shaders_2_supported;
} D3D_STATE;

extern D3D_STATE data_5b36f4;
extern void add_device_functions(void (*lost_function)(void), void (*restore_function)(void));

MEMORY_POOL pixel_shader_memory_pool = NO_MEMORY_POOL;
PIXEL_SHADER pixel_shaders[] =
{
	{"pshaders\\effects\\blur.pso", 1},
	{"pshaders\\unlit\\base.pso", 2},
	{"pshaders\\unlit\\baseenv.pso", 2},
	{"pshaders\\unlit\\bspecenv.pso", 2},
	{"pshaders\\unlit\\env.pso", 2},
	{"pshaders\\unlit\\specenv.pso", 2},
	{"pshaders\\unlit\\passtex.pso", 2},
	{"pshaders\\unlit\\passcol.pso", 2}
};
int number_of_pixel_shaders = 8;
int pixel_shaders_initialised = 0;
int pixel_shaders_enabled = 1;
PIXEL_SHADER_CONSTANT pixel_shader_constants[NUMBER_OF_PIXEL_SHADER_CONSTANTS];
PIXEL_SHADER_CONSTANT pixel_shader_constants_set[NUMBER_OF_PIXEL_SHADER_CONSTANTS];
int current_pixel_shader;

void pixel_shaders_lost(void);
void restore_pixel_shaders(void);
void load_pixel_shaders(void);
void *load_pixel_shader(char *filename);
void reset_pixel_shader(int shader);
void set_pixel_shader_constants(int first, int count);

// FUNCTION: 0x428290
void set_pixel_shaders_enabled(int enabled)
{
	pixel_shaders_enabled = enabled;
}

// FUNCTION: 0x4282a0
void initialise_pixel_shaders(void)
{
	long result;
	PIXEL_SHADER_CONSTANT constant;

	if (!pixel_shaders_enabled || !data_5b36f4.pixel_shaders_supported)
		return;
	pixel_shaders_initialised = 1;
	pixel_shader_memory_pool = create_memory_pool("Pixel Shaders");
	memset(pixel_shader_constants, 0, sizeof(pixel_shader_constants));
	memset(pixel_shader_constants_set, 0, sizeof(pixel_shader_constants_set));
	if (data_5b36f4.pixel_shaders_2_supported)
	{
		result = data_5b36f4.device->lpVtbl->SetPixelShaderConstantF(data_5b36f4.device, 0, &pixel_shader_constants[0].x, 32);
		if (result < 0)
		{
#line 166 "\modules5\graphics\pc\pshader.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to SetPixelShaderConstant: %s", get_dx_error_name(result));
		}
	}
	else
	{
		result = data_5b36f4.device->lpVtbl->SetPixelShaderConstantF(data_5b36f4.device, 0, &pixel_shader_constants[0].x, 8);
		if (result < 0)
		{
#line 174 "\modules5\graphics\pc\pshader.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to SetPixelShaderConstant: %s", get_dx_error_name(result));
		}
	}
	constant.x = 2.0f;
	constant.y = 1.0f;
	constant.z = 0.0f;
	constant.w = -0.75f;
	pixel_shader_constants[0] = constant;
	set_pixel_shader_constants(0, 1);
	constant.x = 4.0f;
	constant.y = 4.0f;
	constant.z = 4.0f;
	constant.w = 2.0f;
	pixel_shader_constants[1] = constant;
	set_pixel_shader_constants(1, 1);
	load_pixel_shaders();
	reset_pixel_shader(-1);
	add_device_functions(pixel_shaders_lost, restore_pixel_shaders);
}

// FUNCTION: 0x428410
void release_pixel_shaders(void)
{
	int loop;

	for (loop = 0; loop < number_of_pixel_shaders; loop++)
	{
		if (pixel_shaders[loop].shader)
			pixel_shaders[loop].shader = 0;
	}
}

// FUNCTION: 0x428460
void pixel_shaders_lost(void)
{
	release_pixel_shaders();
}

// FUNCTION: 0x428470
void restore_pixel_shaders(void)
{
	long result;
	PIXEL_SHADER_CONSTANT constant;

	memset(pixel_shader_constants, 0, sizeof(pixel_shader_constants));
	memset(pixel_shader_constants_set, 0, sizeof(pixel_shader_constants_set));
	if (data_5b36f4.pixel_shaders_2_supported)
	{
		result = data_5b36f4.device->lpVtbl->SetPixelShaderConstantF(data_5b36f4.device, 0, &pixel_shader_constants[0].x, 32);
		if (result < 0)
		{
#line 261 "\modules5\graphics\pc\pshader.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to SetPixelShaderConstant: %s", get_dx_error_name(result));
		}
	}
	else
	{
		result = data_5b36f4.device->lpVtbl->SetPixelShaderConstantF(data_5b36f4.device, 0, &pixel_shader_constants[0].x, 8);
		if (result < 0)
		{
#line 269 "\modules5\graphics\pc\pshader.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to SetPixelShaderConstant: %s", get_dx_error_name(result));
		}
	}
	constant.x = 2.0f;
	constant.y = 1.0f;
	constant.z = 0.0f;
	constant.w = -0.75f;
	pixel_shader_constants[0] = constant;
	set_pixel_shader_constants(0, 1);
	constant.x = 4.0f;
	constant.y = 4.0f;
	constant.z = 4.0f;
	constant.w = 2.0f;
	pixel_shader_constants[1] = constant;
	set_pixel_shader_constants(1, 1);
	load_pixel_shaders();
}

// FUNCTION: 0x4285b0
void load_pixel_shaders(void)
{
	int loop;

	for (loop = 0; loop < number_of_pixel_shaders; loop++)
	{
		if (!file_exists(pixel_shaders[loop].filename))
		{
#line 309 "\modules5\graphics\pc\pshader.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("File not found: %s", pixel_shaders[loop].filename);
		}
		switch (pixel_shaders[loop].version)
		{
			default:
#line 333 "\modules5\graphics\pc\pshader.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unknown pixel shader version");
				break;
			case 1:
				pixel_shaders[loop].shader = load_pixel_shader(pixel_shaders[loop].filename);
				break;
			case 2:
				if (data_5b36f4.pixel_shaders_2_supported)
					pixel_shaders[loop].shader = load_pixel_shader(pixel_shaders[loop].filename);
				break;
		}
	}
}

// FUNCTION: 0x428670
void *load_pixel_shader(char *filename)
{
	void *shader = 0;
	int size;
	void *buffer;
	FILE *file;
	long result;

	if (!file_exists(filename))
		return 0;
	size = file_size(filename);
	buffer = safe_malloc_aligned_memory(pixel_shader_memory_pool, size, 0);
	file = safe_fopen(filename, "rb");
	if (!file)
		return 0;
	safe_fread(buffer, 1, size, file);
	safe_fclose(file);
	result = data_5b36f4.device->lpVtbl->CreatePixelShader(data_5b36f4.device, buffer, &shader);
	if (result < 0)
	{
#line 407 "\modules5\graphics\pc\pshader.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Unable to create pixel shader: %s", get_dx_error_name(result));
		return 0;
	}
	safe_free(pixel_shader_memory_pool, buffer);
	return shader;
}

// FUNCTION: 0x428740
void reset_pixel_shader(int shader)
{
	if (data_5b36f4.pixel_shaders_supported && pixel_shaders_enabled)
	{
		current_pixel_shader = shader;
		if (shader == -1)
			data_5b36f4.device->lpVtbl->SetPixelShader(data_5b36f4.device, 0);
		else
			data_5b36f4.device->lpVtbl->SetPixelShader(data_5b36f4.device, pixel_shaders[shader].shader);
	}
}

// FUNCTION: 0x4287a0
void set_pixel_shader(int shader)
{
	if (data_5b36f4.pixel_shaders_supported && pixel_shaders_enabled && shader != current_pixel_shader)
	{
		current_pixel_shader = shader;
		if (shader == -1)
			data_5b36f4.device->lpVtbl->SetPixelShader(data_5b36f4.device, 0);
		else
			data_5b36f4.device->lpVtbl->SetPixelShader(data_5b36f4.device, pixel_shaders[shader].shader);
	}
}

// FUNCTION: 0x428800
void set_pixel_shader_constants(int first, int count)
{
	int loop;
	int unchanged = 1;

	for (loop = 0; loop < count; loop++)
	{
		unsigned int new_x = *(unsigned int *)&pixel_shader_constants[first + loop].x;
		unsigned int new_y;
		unsigned int new_z;
		unsigned int new_w;
		unsigned int old_x = *(unsigned int *)&pixel_shader_constants_set[first + loop].x;
		unsigned int old_y;
		unsigned int old_z;
		unsigned int old_w;
		unsigned int difference_x;
		unsigned int difference_y;
		unsigned int difference_z;
		unsigned int difference_w;

		new_y = *(unsigned int *)&pixel_shader_constants[first + loop].y;
		old_y = *(unsigned int *)&pixel_shader_constants_set[first + loop].y;
		new_z = *(unsigned int *)&pixel_shader_constants[first + loop].z;
		old_z = *(unsigned int *)&pixel_shader_constants_set[first + loop].z;
		new_w = *(unsigned int *)&pixel_shader_constants[first + loop].w;
		old_w = *(unsigned int *)&pixel_shader_constants_set[first + loop].w;
		difference_x = old_x ^ new_x;
		difference_y = old_y ^ new_y;
		difference_z = old_z ^ new_z;
		difference_w = old_w ^ new_w;
		if ((difference_x | difference_y | difference_z | difference_w) != 0)
		{
			unchanged = 0;
			*(unsigned int *)&pixel_shader_constants_set[first + loop].x = new_x;
			*(unsigned int *)&pixel_shader_constants_set[first + loop].y = new_y;
			*(unsigned int *)&pixel_shader_constants_set[first + loop].z = new_z;
			*(unsigned int *)&pixel_shader_constants_set[first + loop].w = new_w;
		}
	}
	if (!unchanged)
	{
		long result = data_5b36f4.device->lpVtbl->SetPixelShaderConstantF(data_5b36f4.device, first, (float *)&pixel_shader_constants[first], count);

		if (result < 0)
		{
#line 616 "\modules5\graphics\pc\pshader.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to SetVertexShaderConstant: %s", get_dx_error_name(result));
		}
	}
}
