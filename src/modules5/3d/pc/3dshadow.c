/* \modules5\3d\pc\3dshadow.c: draws the shadow of an object into a texture, and on newer graphics cards blurs it by drawing that texture
   into another one, shifted a little. Names are ours. Original range 0x447c60-0x448c33. */

#include <stddef.h>
#include <debug.h>
#include <dxerror.h>
#include <rgb.h>
#include <vector.h>
#include <matrix.h>
#include <pshader.h>
#include <d3dwrap.h>

#define NO_TEXTURE 0xffff
#define SHADOW_VERTEX_FORMAT 0x444			/* D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX4 */
#define NUMBER_OF_BLUR_STAGES 4

typedef struct D3D_BUFFER D3D_BUFFER;
typedef struct D3D_DEVICE D3D_DEVICE;

typedef struct
{
	unsigned long x;
	unsigned long y;
	unsigned long width;
	unsigned long height;
	float minimum_z;
	float maximum_z;
} D3DVIEWPORT9;

/* the slots used here */
typedef struct
{
	char unknown_0[0xbc];
	long (__stdcall *SetViewport)(D3D_DEVICE *device, D3DVIEWPORT9 *viewport);
} D3D_DEVICE_VTBL;

struct D3D_DEVICE
{
	D3D_DEVICE_VTBL *lpVtbl;
};

/* known members only */
typedef struct
{
	D3D_DEVICE *device;
	char unknown_4[0x1c];
	int software_vertex_processing;
	char unknown_24[0x2c];
	int vertex_shaders;
	char unknown_54[0xc];
	int colour_write_enable;
} D3D_STATE;

/* known members only */
typedef struct
{
	int format;
	unsigned short width;
	unsigned short height;
	char unknown_8[0x14];
	void *surface;
} TEXTURE;

/* known members only */
typedef struct
{
	unsigned short flags;
	unsigned short texture;
	int unknown_4;
	unsigned short first_vertex;
	unsigned short number_of_vertices;
	unsigned short first_index;
	unsigned short number_of_indices;
} OBJECT_3D_SURFACE;

/* known members only */
typedef struct
{
	char unknown_0[0xf8];
	TEXTURE **textures;
} OBJECT_3D_DATABASE;

/* known members only */
typedef struct
{
	char unknown_0[0x28];
	unsigned short number_of_surfaces;
	char unknown_2a[6];
	OBJECT_3D_SURFACE *surfaces;
	int unknown_34;
	unsigned short number_of_translucent_surfaces;
	char unknown_3a[6];
	OBJECT_3D_SURFACE *translucent_surfaces;
	int unknown_44;
	D3D_BUFFER *vertices;
	D3D_BUFFER *indices;
} OBJECT_3D_GEOMETRY;

/* known members only */
typedef struct
{
	int unknown_0;
	int id;
	int unknown_8[2];
	VIEWPOINT vp;
} INSTANCE_3D;

typedef struct
{
	float x;
	float y;
	float z;
	float rhw;
	RGB_COLOUR colour;
	float u0;
	float v0;
	float u1;
	float v1;
	float u2;
	float v2;
	float u3;
	float v3;
} SHADOW_VERTEX;

extern D3D_STATE data_5b36f4;
extern VECTOR vertex_shader_constants[];
extern VIEWPOINT object_3d_projection_matrix;
extern TEXTURE *current_object_3d_texture;
extern OBJECT_3D_SURFACE *current_object_3d_surface;

extern int func_4144f0(void);
extern TEXTURE *get_3d_shadow_texture(int shadow_index);
extern TEXTURE *func_4430a0(void);
extern void func_416a90(int a);
extern void func_418050(RGB_COLOUR colour);
extern void func_418280(TEXTURE *texture);
extern void set_vertex_shader_constants(int first_constant, int number_of_constants);
extern void set_vertex_shader(int a);
extern void set_vertex_declaration(int a);
extern OBJECT_3D_DATABASE *get_object_3d_database(int id);
extern OBJECT_3D_GEOMETRY *get_object_3d_geometry_ptr(int id);
extern OBJECT_3D_SURFACE *get_object_3d_next_surface(OBJECT_3D_SURFACE *surface);
extern OBJECT_3D_SURFACE *func_440ec0(OBJECT_3D_SURFACE *surface);
extern int get_object_3d_shadow_geometry_id_from_scene_id(int id);
extern char *get_object_3d_name_from_id(int id);
extern char *get_object_3d_texture_name_from_texture_ptr(TEXTURE *texture);
extern void set_geometry_buffers(OBJECT_3D_DATABASE *db, OBJECT_3D_GEOMETRY *geometry, int a, int b);
extern void set_d3d_emissive_material(RGB_COLOUR colour);
extern void set_d3d_vertex_format(int vertex_format);
extern void set_d3d_stream(int stream, D3D_BUFFER *vertices, int vertex_size);
extern void set_d3d_indices(D3D_BUFFER *indices, int base);
extern void set_d3d_texture(int stage, void *texture);
extern void set_d3d_texture_without_flush(int stage, TEXTURE *texture);
extern int set_d3d_render_state_without_flush(int state, unsigned long value);
extern void set_d3d_sampler_state_without_flush(int stage, int state, unsigned long value);
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, unsigned long value);

void draw_shadow_geometry(INSTANCE_3D *instance, int geometry_id, VECTOR *light_direction, float strength, float fade);
void set_shadow_vertices(SHADOW_VERTEX *vertices, float width, float height, float offset, float u, float v, RGB_COLOUR colour);

VIEWPOINT shadow_view_matrix;
D3D_BUFFER *shadow_vertex_buffer;
INSTANCE_3D *shadow_instance;

// FUNCTION: 0x447c60
void initialise_3d_shadows(void)
{
	TEXTURE *render_texture;
	TEXTURE *shadow_texture;
	RGB_COLOUR colour;

	shadow_vertex_buffer = NULL;
	shadow_texture = get_3d_shadow_texture(0);
	render_texture = func_4430a0();
	if (!shadow_texture || !render_texture)
		return;
	colour.r = 0;
	colour.g = 0;
	colour.b = 0;
	colour.a = 0x40;
	switch (func_4144f0())
	{
		case 3:
		case 4:
		{
			SHADOW_VERTEX *vertices;
			float u;
			float v;

			shadow_vertex_buffer = create_d3d_vertex_buffer(4 * sizeof(SHADOW_VERTEX), 8, SHADOW_VERTEX_FORMAT, 1);
			vertices = lock_d3d_vertex_buffer(shadow_vertex_buffer, 0, 0, 0);
			u = 1.0f / render_texture->width;
			v = 1.0f / render_texture->height;
			set_shadow_vertices(vertices, shadow_texture->width, shadow_texture->height, -0.5f, u, v, colour);
			unlock_d3d_vertex_buffer(shadow_vertex_buffer);
			break;
		}
	}
}

// FUNCTION: 0x447d60
void deinitialise_3d_shadows(void)
{
	if (shadow_vertex_buffer)
	{
		release_d3d_vertex_buffer(shadow_vertex_buffer);
		shadow_vertex_buffer = NULL;
	}
}

// FUNCTION: 0x447d90
void draw_3d_shadow(INSTANCE_3D *instance, int shadow_index, VECTOR *light_direction, float strength, float fade, int visible)
{
	TEXTURE *render_texture;
	TEXTURE *shadow_texture;
	RGB_COLOUR colour;

	shadow_instance = instance;
	shadow_texture = get_3d_shadow_texture(shadow_index);
	switch (func_4144f0())
	{
		D3DVIEWPORT9 viewport;
		int geometry_id;
		long result;
		int loop;

		case 3:
		case 4:
			func_418280(render_texture = func_4430a0());
			geometry_id = get_object_3d_shadow_geometry_id_from_scene_id(instance->id);
			viewport.x = 0;
			viewport.y = 0;
			viewport.width = render_texture->width;
			viewport.height = render_texture->height;
			viewport.minimum_z = 0.0f;
			viewport.maximum_z = 1.0f;
			result = data_5b36f4.device->lpVtbl->SetViewport(data_5b36f4.device, &viewport);
			if (result < 0)
			{
#line 203 "\modules5\3d\pc\3dshadow.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unable to set viewport: %s", get_dx_error_name(result));
			}
			colour.r = 0;
			colour.g = 0;
			colour.b = 0;
			colour.a = 0xff;
			func_418050(colour);
			draw_shadow_geometry(instance, geometry_id, light_direction, strength, fade);
			func_418280(shadow_texture);
			set_d3d_stream(0, shadow_vertex_buffer, sizeof(SHADOW_VERTEX));
			set_d3d_indices(NULL, 0);
			func_416a90(1);
			set_d3d_vertex_format(SHADOW_VERTEX_FORMAT);
			set_vertex_shader(-1);
			set_pixel_shader(-1);
			set_d3d_render_state_without_flush(0x1b, 0);
			set_d3d_texture(0, render_texture->surface);
			set_d3d_texture(1, render_texture->surface);
			set_d3d_texture(2, render_texture->surface);
			set_d3d_texture(3, render_texture->surface);
			for (loop = 0; loop < NUMBER_OF_BLUR_STAGES; loop++)
			{
				set_d3d_texture_stage_state_without_flush(loop, 11, loop);
				set_d3d_texture_stage_state_without_flush(loop, 1, 3);
				set_d3d_texture_stage_state_without_flush(loop, 3, 0);
				set_d3d_texture_stage_state_without_flush(loop, 5, 2);
				set_d3d_texture_stage_state_without_flush(loop, 6, 0);
				if (loop == 0)
					set_d3d_texture_stage_state_without_flush(loop, 4, 4);
				else
				{
					set_d3d_texture_stage_state_without_flush(loop, 4, 0x19);
					set_d3d_texture_stage_state_without_flush(loop, 0x1b, 1);
				}
				set_d3d_sampler_state_without_flush(loop, 1, 3);
				set_d3d_sampler_state_without_flush(loop, 2, 3);
				set_d3d_sampler_state_without_flush(loop, 5, 2);
				set_d3d_sampler_state_without_flush(loop, 6, 2);
				set_d3d_sampler_state_without_flush(loop, 7, 0);
			}
			set_d3d_texture_stage_state_without_flush(4, 1, 1);
			set_d3d_texture_stage_state_without_flush(4, 4, 1);
			draw_d3d_primitives(5, 0, 2);
			break;
		default:
			func_418280(shadow_texture);
			geometry_id = get_object_3d_shadow_geometry_id_from_scene_id(instance->id);
			viewport.x = 1;
			viewport.y = 1;
			viewport.width = shadow_texture->width - 2;
			viewport.height = shadow_texture->height - 2;
			viewport.minimum_z = 0.0f;
			viewport.maximum_z = 1.0f;
			result = data_5b36f4.device->lpVtbl->SetViewport(data_5b36f4.device, &viewport);
			if (result < 0)
			{
#line 291 "\modules5\3d\pc\3dshadow.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unable to set viewport: %s", get_dx_error_name(result));
			}
			colour.r = 0;
			colour.g = 0;
			colour.b = 0;
			colour.a = 0xff;
			func_418050(colour);
			draw_shadow_geometry(instance, geometry_id, light_direction, strength, fade);
			break;
	}
	set_d3d_texture_stage_state_without_flush(1, 1, 1);
	set_d3d_texture_stage_state_without_flush(1, 4, 1);
	set_d3d_render_state_without_flush(0x1b, 0);
}

// FUNCTION: 0x448100
void begin_3d_shadows(VIEWPOINT *vp)
{
	if (!data_5b36f4.vertex_shaders)
	{
		set_d3d_render_state_without_flush(0x89, 1);
		copy_matrix(&shadow_view_matrix, vp);
		if (data_5b36f4.software_vertex_processing)
			set_d3d_software_vertex_processing(0);
	}
	else
	{
		VIEWPOINT matrix;

		set_d3d_render_state_without_flush(0x89, 0);
		vertex_shader_constants[0].x = 0.0f;
		vertex_shader_constants[0].y = 0.0f;
		vertex_shader_constants[0].z = 0.0f;
		vertex_shader_constants[0].w = 1.0f;
		vertex_shader_constants[1].x = 1.0f;
		vertex_shader_constants[1].y = 0.5f;
		vertex_shader_constants[1].z = 2.0f;
		vertex_shader_constants[1].w = 1.0f;
		set_vertex_shader_constants(0, 2);
		vertex_shader_constants[3].x = object_3d_projection_matrix.xv.x;
		vertex_shader_constants[3].y = object_3d_projection_matrix.xv.y;
		vertex_shader_constants[3].z = object_3d_projection_matrix.xv.z;
		vertex_shader_constants[3].w = object_3d_projection_matrix.xv.w;
		vertex_shader_constants[4].x = object_3d_projection_matrix.yv.x;
		vertex_shader_constants[4].y = object_3d_projection_matrix.yv.y;
		vertex_shader_constants[4].z = object_3d_projection_matrix.yv.z;
		vertex_shader_constants[4].w = object_3d_projection_matrix.yv.w;
		vertex_shader_constants[5].x = object_3d_projection_matrix.zv.x;
		vertex_shader_constants[5].y = object_3d_projection_matrix.zv.y;
		vertex_shader_constants[5].z = object_3d_projection_matrix.zv.z;
		vertex_shader_constants[5].w = object_3d_projection_matrix.zv.w;
		vertex_shader_constants[6].x = object_3d_projection_matrix.position.x;
		vertex_shader_constants[6].y = object_3d_projection_matrix.position.y;
		vertex_shader_constants[6].z = object_3d_projection_matrix.position.z;
		vertex_shader_constants[6].w = object_3d_projection_matrix.position.w;
		set_vertex_shader_constants(3, 4);
		get_4d_transpose_matrix(&matrix, vp);
		vertex_shader_constants[7].x = matrix.xv.x;
		vertex_shader_constants[7].y = matrix.xv.y;
		vertex_shader_constants[7].z = matrix.xv.z;
		vertex_shader_constants[7].w = matrix.xv.w;
		vertex_shader_constants[8].x = matrix.yv.x;
		vertex_shader_constants[8].y = matrix.yv.y;
		vertex_shader_constants[8].z = matrix.yv.z;
		vertex_shader_constants[8].w = matrix.yv.w;
		vertex_shader_constants[9].x = matrix.zv.x;
		vertex_shader_constants[9].y = matrix.zv.y;
		vertex_shader_constants[9].z = matrix.zv.z;
		vertex_shader_constants[9].w = matrix.zv.w;
		vertex_shader_constants[10].x = matrix.position.x;
		vertex_shader_constants[10].y = matrix.position.y;
		vertex_shader_constants[10].z = matrix.position.z;
		vertex_shader_constants[10].w = matrix.position.w;
		set_vertex_shader_constants(7, 4);
	}
	set_d3d_render_state_without_flush(0xf, 0);
	set_d3d_texture_stage_state_without_flush(1, 1, 1);
	set_d3d_texture_stage_state_without_flush(1, 4, 1);
	set_d3d_render_state_without_flush(0x1b, 0);
	set_d3d_render_state_without_flush(0x1c, 0);
	set_d3d_render_state_without_flush(0x7, 0);
	set_d3d_render_state_without_flush(0xe, 0);
	set_d3d_render_state_without_flush(0x16, 1);
	set_d3d_render_state_without_flush(0x1d, 0);
	if (data_5b36f4.colour_write_enable)
		set_d3d_render_state_without_flush(0xa8, 0xf);
	set_d3d_texture(0, NULL);
	set_d3d_sampler_state_without_flush(0, 7, 0);
	set_d3d_sampler_state_without_flush(0, 6, 2);
	set_d3d_sampler_state_without_flush(0, 5, 2);
}

// FUNCTION: 0x448400
void end_3d_shadows(void)
{
	if (data_5b36f4.colour_write_enable)
		set_d3d_render_state_without_flush(0xa8, 7);
}

// source uncertain (docs/uncertain-matches.md): which address goes through an existing pointer
// FUNCTION: 0x448420
void draw_shadow_geometry(INSTANCE_3D *instance, int geometry_id, VECTOR *light_direction, float strength, float fade)
{
	OBJECT_3D_GEOMETRY *geometry;
	OBJECT_3D_DATABASE *db = get_object_3d_database(geometry_id);
	VIEWPOINT *vp;
	OBJECT_3D_GEOMETRY *translucent_geometry = geometry = get_object_3d_geometry_ptr(geometry_id);
	float alpha;

	current_object_3d_surface = translucent_geometry->surfaces;
	set_d3d_render_state_without_flush(0xf, 0);
	set_d3d_render_state_without_flush(0x88, 1);
	set_d3d_texture_stage_state_without_flush(0, 1, 3);
	set_d3d_texture_stage_state_without_flush(0, 3, 0);
	set_d3d_texture_stage_state_without_flush(0, 4, 3);
	set_d3d_texture_stage_state_without_flush(0, 6, 0);
	vp = &instance->vp;
	alpha = strength * fade;
	if (!data_5b36f4.vertex_shaders)
	{
		int number_of_vertices;
		int number_of_indices;
		VIEWPOINT view;
		VIEWPOINT matrix;
		int first_vertex;
		VECTOR light;
		int loop;
		VIEWPOINT world;
		RGB_COLOUR colour;
		float translucent_alpha;
		int first_index;

		set_geometry_buffers(db, geometry, 0, 0);
		multiply_3d_transpose_matrix_vector(&light, vp, light_direction);
		set_4d_identity_matrix(&matrix);
		light_direction = &light;
		matrix.yv.y = 0.0f;
		matrix.yv.x = light_direction->x;
		matrix.yv.w = 0.0f;
		matrix.yv.z = light_direction->z;
		multiply_4d_matrix_matrix(&world, &matrix, &shadow_view_matrix);
		set_d3d_world_matrix(&world);
		set_4d_identity_matrix(&view);
		set_d3d_view_matrix(&view);
		colour.r = 0;
		colour.g = 0;
		colour.b = 0;
		colour.a = alpha * 255.0f;
		set_d3d_emissive_material(colour);
		if (geometry->number_of_surfaces)
		{
			first_vertex = current_object_3d_surface->first_vertex;
			number_of_vertices = current_object_3d_surface->number_of_vertices;
			first_index = current_object_3d_surface->first_index;
			number_of_indices = current_object_3d_surface->number_of_indices;
			current_object_3d_surface = get_object_3d_next_surface(current_object_3d_surface);
			for (loop = geometry->number_of_surfaces - 1; loop > 0; loop--)
			{
				if (current_object_3d_surface->texture != NO_TEXTURE)
				{
					current_object_3d_texture = db->textures[current_object_3d_surface->texture];
#line 507 "\modules5\3d\pc\3dshadow.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Object: %s has shadow geometry with a texture: %s", get_object_3d_name_from_id(shadow_instance->id),
						get_object_3d_texture_name_from_texture_ptr(current_object_3d_texture));
				}
				number_of_vertices += current_object_3d_surface->number_of_vertices;
				number_of_indices += current_object_3d_surface->number_of_indices;
				current_object_3d_surface = get_object_3d_next_surface(current_object_3d_surface);
			}
			draw_d3d_triangle_list(first_vertex, number_of_vertices, first_index, number_of_indices);
		}
		if (translucent_geometry->number_of_translucent_surfaces)
		{
			set_d3d_texture_stage_state_without_flush(0, 2, 2);
			set_d3d_texture_stage_state_without_flush(0, 3, 0);
			set_d3d_texture_stage_state_without_flush(0, 5, 2);
			set_d3d_texture_stage_state_without_flush(0, 6, 0);
			set_d3d_render_state_without_flush(0x1b, 1);
			set_d3d_render_state_without_flush(0x13, 2);
			set_d3d_render_state_without_flush(0x14, 2);
			colour.r = 0;
			colour.g = 0;
			translucent_alpha = fade * 0.5f;
			colour.b = 0;
			colour.a = translucent_alpha * 255.0f;
			set_d3d_emissive_material(colour);
			current_object_3d_surface = translucent_geometry->translucent_surfaces;
			for (loop = translucent_geometry->number_of_translucent_surfaces - 1; loop >= 0; loop--)
			{
				first_vertex = current_object_3d_surface->first_vertex;
				number_of_vertices = current_object_3d_surface->number_of_vertices;
				first_index = current_object_3d_surface->first_index;
				number_of_indices = current_object_3d_surface->number_of_indices;

				func_440ec0(current_object_3d_surface);
				if (current_object_3d_surface->texture != NO_TEXTURE)
				{
					current_object_3d_texture = db->textures[current_object_3d_surface->texture];
					set_d3d_texture_without_flush(0, current_object_3d_texture);
					set_d3d_texture_stage_state_without_flush(0, 1, 4);
					set_d3d_texture_stage_state_without_flush(0, 4, 4);
				}
				else
				{
					set_d3d_texture_stage_state_without_flush(0, 1, 3);
					set_d3d_texture_stage_state_without_flush(0, 4, 3);
				}
				draw_d3d_triangle_list(first_vertex, number_of_vertices, first_index, number_of_indices);
				current_object_3d_surface = get_object_3d_next_surface(current_object_3d_surface);
			}
			set_d3d_render_state_without_flush(0x1b, 0);
		}
	}
	else
	{
		float translucent_alpha;
		int first_index;
		int number_of_vertices;
		int first_vertex;
		int loop;
		int number_of_indices;

		set_d3d_indices(geometry->indices, 0);
		set_d3d_stream(0, geometry->vertices, 0x20);
		func_416a90(2);
		set_vertex_shader(4);
		set_vertex_declaration(0);
		set_pixel_shader(-1);
		multiply_3d_transpose_matrix_vector(&vertex_shader_constants[12], vp, light_direction);
		vertex_shader_constants[12].w = 1.0f;
		set_vertex_shader_constants(12, 1);
		vertex_shader_constants[14].x = 1.0f;
		vertex_shader_constants[14].y = 0.0f;
		vertex_shader_constants[14].z = 0.0f;
		vertex_shader_constants[14].w = alpha;
		set_vertex_shader_constants(14, 1);
		if (geometry->number_of_surfaces)
		{
			first_vertex = current_object_3d_surface->first_vertex;
			number_of_vertices = current_object_3d_surface->number_of_vertices;
			first_index = current_object_3d_surface->first_index;
			number_of_indices = current_object_3d_surface->number_of_indices;
			current_object_3d_surface = get_object_3d_next_surface(current_object_3d_surface);
			for (loop = geometry->number_of_surfaces - 1; loop > 0; loop--)
			{
				if (current_object_3d_surface->texture != NO_TEXTURE)
				{
					current_object_3d_texture = db->textures[current_object_3d_surface->texture];
#line 648 "\modules5\3d\pc\3dshadow.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Object: %s has shadow geometry with a texture: %s", get_object_3d_name_from_id(shadow_instance->id),
						get_object_3d_texture_name_from_texture_ptr(current_object_3d_texture));
				}
				number_of_vertices += current_object_3d_surface->number_of_vertices;
				number_of_indices += current_object_3d_surface->number_of_indices;
				current_object_3d_surface = get_object_3d_next_surface(current_object_3d_surface);
			}
			draw_d3d_triangle_list(first_vertex, number_of_vertices, first_index, number_of_indices);
		}
		if (translucent_geometry->number_of_translucent_surfaces)
		{
			set_d3d_texture_stage_state_without_flush(0, 2, 2);
			set_d3d_texture_stage_state_without_flush(0, 3, 0);
			set_d3d_texture_stage_state_without_flush(0, 5, 2);
			set_d3d_texture_stage_state_without_flush(0, 6, 0);
			set_d3d_render_state_without_flush(0x1b, 1);
			set_d3d_render_state_without_flush(0x13, 2);
			set_d3d_render_state_without_flush(0x14, 2);
			translucent_alpha = fade * 0.5f;
			vertex_shader_constants[14].x = 1.0f;
			vertex_shader_constants[14].y = 0.0f;
			vertex_shader_constants[14].z = 0.0f;
			vertex_shader_constants[14].w = translucent_alpha;
			set_vertex_shader_constants(14, 1);
			current_object_3d_surface = translucent_geometry->translucent_surfaces;
			for (loop = translucent_geometry->number_of_translucent_surfaces - 1; loop >= 0; loop--)
			{
				first_vertex = current_object_3d_surface->first_vertex;
				number_of_vertices = current_object_3d_surface->number_of_vertices;
				first_index = current_object_3d_surface->first_index;
				number_of_indices = current_object_3d_surface->number_of_indices;

				func_440ec0(current_object_3d_surface);
				if (current_object_3d_surface->texture != NO_TEXTURE)
				{
					current_object_3d_texture = db->textures[current_object_3d_surface->texture];
					set_d3d_texture_without_flush(0, current_object_3d_texture);
					set_d3d_texture_stage_state_without_flush(0, 1, 4);
					set_d3d_texture_stage_state_without_flush(0, 4, 4);
				}
				else
				{
					set_d3d_texture_stage_state_without_flush(0, 1, 3);
					set_d3d_texture_stage_state_without_flush(0, 4, 3);
				}
				draw_d3d_triangle_list(first_vertex, number_of_vertices, first_index, number_of_indices);
				current_object_3d_surface = get_object_3d_next_surface(current_object_3d_surface);
			}
			set_d3d_render_state_without_flush(0x1b, 0);
		}
	}
}

/* A square that covers the texture, with the four texture coordinates shifted by a pixel in each direction. */
// FUNCTION: 0x448b20
void set_shadow_vertices(SHADOW_VERTEX *vertices, float width, float height, float offset, float u, float v, RGB_COLOUR colour)
{
	float y2;
	float u2;
	float t;
	int loop;
	float u1;
	float y1;
	float x1 = 1.0f + offset;
	float v1;
	float x2;

	y1 = x1;
	x2 = width - 1.0f + offset;
	y2 = height - 1.0f + offset;
	v1 = 1.0f - v;
	u1 = 1.0f - u;
	u2 = 1.0f + u;
	for (loop = 0; loop < 4; loop++)
	{
		vertices->z = 10.0f;
		vertices->colour = colour;
		vertices->rhw = 0.1f;
		if (loop & 1)
		{
			vertices->x = x2;
			vertices->u0 = 1.0f - u;
			vertices->u1 = 1.0f + u;
			vertices->u2 = 1.0f - u;
			vertices->u3 = 1.0f + u;
		}
		else
		{
			vertices->x = x1;
			t = -u;
			vertices->u0 = t;
			vertices->u1 = u;
			vertices->u2 = t;
			vertices->u3 = u;
		}
		if (loop & 2)
		{
			vertices->y = y2;
			vertices->v0 = v1;
			vertices->v2 = 1.0f + v;
			vertices->v3 = 1.0f + v;
			vertices->v1 = v1;
		}
		else
		{
			vertices->y = y1;
			t = -v;
			vertices->v0 = t;
			vertices->v1 = t;
			vertices->v2 = v;
			vertices->v3 = v;
		}
		vertices++;
	}
}
