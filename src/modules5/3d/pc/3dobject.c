/* \modules5\3d\pc\3dobject.c: what the drawing of the parts of a 3d object shares: reading a surface's header and vertex streams, the
   lights, and the vertex shader constants for camera, material, texture movement and bones. Names are ours. Original range
   0x440ec0-0x441ef5. */

#include <stddef.h>
#include <debug.h>
#include <fpu.h>
#include <matrix.h>
#include <rgb.h>
#include <3denvset.h>
#include <d3dwrap.h>
#include <3dview.h>
#include <3dobject.h>
#include <d3dinfo.h>

#define PI 3.14159265358979323846
#define RAD(angle) ((angle) * PI / 180.0)
#define LIMIT_COLOUR(x) ((x) < 0.0f ? 0.0f : (x) > 1.0 / 255.0 ? 1.0f / 255.0f : (x))
#define ALIGN_POINTER(p) ((char *)(((unsigned int)(p) + 3) & ~3))
#define SHADER_CONSTANTS_CAMERA_FOG 2
#define SHADER_CONSTANTS_PROJECTION 3
#define SHADER_CONSTANTS_COLOUR 14
#define SHADER_CONSTANTS_REFLECTION 15
#define SHADER_CONSTANTS_SPECULAR 17
#define SHADER_CONSTANTS_TEXTURE_MATRIX 24
#define SHADER_CONSTANTS_BONES 32
#define NO_TEXTURE 0xffff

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

/* known members only */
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
	int format;
	unsigned short width;
	unsigned short height;

} TEXTURE;

/* the optional parts of the header follow */
typedef struct
{
	unsigned short flags;
	unsigned short texture;
	unsigned short number_of_points;
	char unknown_6[0xa];

} OBJECT_3D_SURFACE;

typedef struct
{
	unsigned int type : 8;
	unsigned int database : 4;
	unsigned int kind : 4;
	unsigned int index : 16;

} OBJECT_3D_ID;

typedef struct
{
	OBJECT_3D_ID id;
	VIEWPOINT matrix;

} OBJECT_3D_TEXTURE_TRANSFORM;

/* known members only */
typedef struct
{
	int loaded;
	OBJECT_3D_ID id;
	char unknown_8[0x68];
	unsigned int unknown_70 : 24;
	unsigned int number_of_texture_transforms : 8;
	char unknown_74[0x10];
	OBJECT_3D_TEXTURE_TRANSFORM **texture_transforms;
	VIEWPOINT *bones;

} OBJECT_3D_DATABASE;

/* a light as the renderer wants it */
typedef struct
{
	VECTOR colour;
	VECTOR unknown_10;
	VECTOR direction;

} OBJECT_3D_LIGHT;

/* the lights of one object */
typedef struct
{
	VECTOR unknown_0;
	VECTOR colour;
	VECTOR unknown_20;
	VECTOR direction;
	VECTOR ambient;

} OBJECT_3D_INSTANCE_LIGHT;

extern float fog_end;
extern float fog_minimum;
extern VECTOR vertex_shader_constants[];
extern VECTOR ambient_3d_light[];				/* a LIGHT_3D_SOURCE (3dlight.c): direction, position, colour */
extern OBJECT_3D_LIGHT *current_3d_lights;
extern float reflection_blend_table[256];
extern float object_3d_fade;

void set_object_3d_scene_lights(void);
VIEWPOINT *get_object_3d_texture_transform(OBJECT_3D_DATABASE *database, int transform);

/* What the renderers (3ddraw.c, 3dr_*.c) share about the object and the surface being drawn. current_object_3d_surface_points and its
   normals, texture, shadow and dark texture lists, relative_position, intensity, texture, surface and the shadow and dark textures are FR2's
   names, as are light_texture_list, track_specular_texture and reflection_texture, which nothing reads any more. The other names are ours, chosen so
   that the compiler's order (a hash of the names) is the original's; nothing reads the unused and unread ones. */
VIEWPOINT object_3d_projection_matrix;
VIEWPOINT current_3d_viewing_matrix;
int object_3d_translucent_surfaces[1024][29];	/* TRANSLUCENT_OBJECT (3ddraw.c) */
VIEWPOINT current_3d_world_view_matrix;
VECTOR current_object_3d_scale_vector;
char *current_object_3d_surface_point_normals;
RGB_COLOUR object_3d_surface_rgba;
int unused_object_3d_flag_j;
void *object_3d_slot;
int unused_object_3d_flag_f;
TEXTURE *current_object_3d_texture;
int object_3d_track_speculars_enabled;
VECTOR *current_object_3d_relative_position;
RGB_COLOUR current_object_3d_surface_specular_colour;
int current_object_3d_texture_transform_index;
unsigned short *current_object_3d_strip_data;
int object_3d_unread_flag_a;
int object_3d_unread_flag_b;
int current_object_3d_surface_dark_texture;
float current_object_3d_intensity;
int current_object_3d_surface_shadow_texture;
float current_object_3d_surface_translucency;
TEXTURE *current_object_3d_track_specular_texture;
RGB_COLOUR object_3d_track_specular_colour;
RGB_COLOUR current_object_3d_reflection_strength;
void *current_object_3d_translucent_surfaces;
TEXTURE *current_object_3d_reflection_texture;
OBJECT_3D_SURFACE *current_object_3d_surface;

int object_3d_specular_enabled = 1;
int object_3d_unread_flag_d = 0;
int object_3d_cull_mode = 2;
float object_3d_unread_half_size = 1.0f;

OBJECT_3D_ID object_3d_geometry_id;
VIEWPOINT *current_object_3d_vp_ptr;
int current_object_3d_unused_1;
int current_3d_object_number_of_bones;
unsigned char *object_3d_bone_index;
OBJECT_3D_ENVIRONMENT_LIGHT object_3d_environment_light;
char *object_3d_surface_point_diffuse;
int object_3d_unused_8;
int object_3d_unused_9;
int object_3d_spare_9;
int current_object_3d_unused_d;
char *current_object_3d_surface_point_shadow_texture_list;
int unused_object_3d_5;
int unused_object_3d_4;
int object_3d_specular_active;
char *current_object_3d_surface_point_light_texture_list;
char *current_object_3d_surface_point_dark_texture_list;
int object_3d_transparent_surface_index;
char *current_object_3d_surface_blend_factor_list;
unsigned short *current_object_3d_faces;
char *current_object_3d_surface_points;
char *current_object_3d_surface_point_texture_list;
char *object_3d_surface_point_bone_list;

extern void flush_current_triangle_slot(void);
extern void flush_current_line_slot(void);
extern void set_d3d_material(RGB_COLOUR colour, RGB_COLOUR emissive);
extern void set_d3d_render_state_without_flush(int state, int value);
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, int value);
extern TEXTURE *get_render_target(void);
extern void set_d3d_light(VECTOR *colour, VECTOR *offset, VECTOR *direction);
extern void set_vertex_shader_constants(int first_constant, int number_of_constants);
extern void get_4d_projection_matrix(VIEWPOINT *m, float hither, float yonder, float width_view_angle, float height_view_angle);
extern void multiply_3d_matrix_transpose_matrix(VIEWPOINT *result, VIEWPOINT *vp, VIEWPOINT *view);
extern char *get_object_3d_name_from_id(OBJECT_3D_ID id);
extern char *get_object_3d_texture_transform_name_from_id(OBJECT_3D_ID id);

// FUNCTION: 0x440ec0
OBJECT_3D_SURFACE *read_object_3d_surface_header(OBJECT_3D_SURFACE *surface)
{
	int *data = (int *)(surface + 1);

	object_3d_bone_index = NULL;
	current_3d_object_number_of_bones = 0;
	if (surface->flags & 0x800)
	{
		current_3d_object_number_of_bones = *data++;
		object_3d_bone_index = (unsigned char *)data;
		data += 4;
	}
	if (surface->flags & 0x100)
		current_object_3d_texture_transform_index = *data++;
	if (surface->texture == NO_TEXTURE || surface->flags & 2 || surface->flags & 4)
	{
		RGB_COLOUR colour = *(RGB_COLOUR *)data++;

		if (surface->flags & 1)
		{
			object_3d_surface_rgba.r = colour.r * current_object_3d_intensity * object_3d_fade * current_object_3d_surface_translucency;
			object_3d_surface_rgba.g = colour.g * current_object_3d_intensity * object_3d_fade * current_object_3d_surface_translucency;
			object_3d_surface_rgba.b = colour.b * current_object_3d_intensity * object_3d_fade * current_object_3d_surface_translucency;
			object_3d_surface_rgba.a = colour.a;
		}
		else
		{
			object_3d_surface_rgba.r = colour.r;
			object_3d_surface_rgba.g = colour.g;
			object_3d_surface_rgba.b = colour.b;
			object_3d_surface_rgba.a = colour.a;
		}
	}
	else if (surface->flags & 1)
	{
		object_3d_surface_rgba.b = object_3d_surface_rgba.g = object_3d_surface_rgba.r = current_object_3d_intensity * 255.0f * current_object_3d_surface_translucency;
		object_3d_surface_rgba.a = 255;
	}
	else
	{
		object_3d_surface_rgba.r = 255;
		object_3d_surface_rgba.g = 255;
		object_3d_surface_rgba.b = 255;
		object_3d_surface_rgba.a = 255;
	}
	if (surface->flags & 8)
	{
		RGB_COLOUR colour = *(RGB_COLOUR *)data++;

		current_object_3d_surface_specular_colour.r = colour.r * current_object_3d_surface_translucency;
		current_object_3d_surface_specular_colour.g = colour.g * current_object_3d_surface_translucency;
		current_object_3d_surface_specular_colour.b = colour.b * current_object_3d_surface_translucency;
		current_object_3d_surface_specular_colour.a = colour.a;
	}
	else
	{
		current_object_3d_surface_specular_colour.r = 0;
		current_object_3d_surface_specular_colour.g = 0;
		current_object_3d_surface_specular_colour.b = 0;
		current_object_3d_surface_specular_colour.a = 1;
	}
	if (surface->flags & 0x10)
		current_object_3d_reflection_strength = *(RGB_COLOUR *)data++;
	else
	{
		current_object_3d_reflection_strength.r = 0;
		current_object_3d_reflection_strength.g = 0;
		current_object_3d_reflection_strength.b = 0;
		current_object_3d_reflection_strength.a = 0;
	}
	if (surface->flags & 0x80)
		current_object_3d_surface_dark_texture = *data++;
	if (surface->flags & 0x40)
		current_object_3d_surface_shadow_texture = *data++;
	return (OBJECT_3D_SURFACE *)data;
}

// FUNCTION: 0x441130
void set_object_3d_surface_streams(int lit, char **data)
{
	int number_of_points = current_object_3d_surface->number_of_points;

	current_object_3d_surface_points = *data;
	*data += number_of_points * 12;
	*data = ALIGN_POINTER(*data);
	object_3d_surface_point_bone_list = NULL;
	current_object_3d_surface_blend_factor_list = NULL;
	if (current_object_3d_surface->flags & 0x800)
	{
		object_3d_surface_point_bone_list = *data;
		*data += number_of_points * 4;
		*data = ALIGN_POINTER(*data);
		current_object_3d_surface_blend_factor_list = *data;
		*data += number_of_points * 16;
		*data = ALIGN_POINTER(*data);
	}
	current_object_3d_surface_point_normals = NULL;
	object_3d_surface_point_diffuse = NULL;
	if (lit)
	{
		current_object_3d_surface_point_normals = *data;
		*data += number_of_points * 4;
		*data = ALIGN_POINTER(*data);
	}
	else
	{
		object_3d_surface_point_diffuse = *data;
		*data += number_of_points * 4;
		*data = ALIGN_POINTER(*data);
	}
	current_object_3d_surface_point_texture_list = NULL;
	current_object_3d_surface_point_shadow_texture_list = NULL;
	current_object_3d_surface_point_dark_texture_list = NULL;
	if (current_object_3d_surface->texture != NO_TEXTURE)
	{
		current_object_3d_surface_point_texture_list = *data;
		*data += number_of_points * 4;
		*data = ALIGN_POINTER(*data);
	}
	if (current_object_3d_surface->flags & 0x80)
	{
		current_object_3d_surface_point_dark_texture_list = *data;
		*data += number_of_points * 4;
		*data = ALIGN_POINTER(*data);
	}
	if (current_object_3d_surface->flags & 0x40)
	{
		current_object_3d_surface_point_shadow_texture_list = *data;
		*data += number_of_points * 4;
		*data = ALIGN_POINTER(*data);
	}
}

// FUNCTION: 0x441290
void set_3d_world_view_matrix(VIEWPOINT *vp, VIEWPOINT *view, VECTOR *scale, VECTOR *position)
{
	multiply_3d_matrix_transpose_matrix(&current_3d_world_view_matrix, vp, view);
	current_3d_world_view_matrix.xv.w = 0.0f;
	current_3d_world_view_matrix.yv.w = 0.0f;
	current_3d_world_view_matrix.zv.w = 0.0f;
	current_3d_world_view_matrix.xv.x *= scale->x;
	current_3d_world_view_matrix.xv.y *= scale->x;
	current_3d_world_view_matrix.xv.z *= scale->x;
	current_3d_world_view_matrix.xv.w *= scale->x;
	current_3d_world_view_matrix.yv.x *= scale->y;
	current_3d_world_view_matrix.yv.y *= scale->y;
	current_3d_world_view_matrix.yv.z *= scale->y;
	current_3d_world_view_matrix.yv.w *= scale->y;
	current_3d_world_view_matrix.zv.x *= scale->z;
	current_3d_world_view_matrix.zv.y *= scale->z;
	current_3d_world_view_matrix.zv.z *= scale->z;
	current_3d_world_view_matrix.zv.w *= scale->z;
	current_3d_world_view_matrix.position.x = position->x;
	current_3d_world_view_matrix.position.y = position->y;
	current_3d_world_view_matrix.position.z = position->z;
	current_3d_world_view_matrix.position.w = 0.0f;
}

// FUNCTION: 0x441390
void set_object_3d_scene_lights(void)
{
	object_3d_environment_light.ambient = ambient_3d_light[2];
	if (current_3d_lights)
	{
		object_3d_environment_light.direction = current_3d_lights->colour;
		object_3d_environment_light.diffuse = current_3d_lights->direction;
	}
}

// FUNCTION: 0x4413d0
void set_object_3d_instance_lights(OBJECT_3D_INSTANCE_LIGHT *light)
{
	object_3d_environment_light.ambient = light->ambient;
	object_3d_environment_light.direction = light->colour;
	object_3d_environment_light.diffuse = light->direction;
}

// FUNCTION: 0x441400
void reset_object_3d_lights(void)
{
	set_object_3d_scene_lights();
}

// FUNCTION: 0x441410
void set_object_3d_projection_matrices(int perspective)
{
	float yonder;
	VIEWPOINT world;
	VIEWPOINT view;
	VIEWPOINT projection;
	float hither;
	float width_view_angle;
	float height_view_angle;
	float fog_range;
	int old;

	flush_current_triangle_slot();
	flush_current_line_slot();
	if (perspective && visual_3d_vp)
	{
		get_4d_transpose_matrix(&view, visual_3d_vp);
		view.xv.w = 0.0f;
		view.yv.w = 0.0f;
		view.zv.w = 0.0f;
		view.position.x = 0.0f;
		view.position.y = 0.0f;
		view.position.z = 0.0f;
		view.position.w = 1.0f;
	}
	else
	{
		current_3d_lights = NULL;
		get_4d_transpose_matrix(&view, visual_3d_vp);
		view.xv.w = 0.0f;
		view.yv.w = 0.0f;
		view.zv.w = 0.0f;
		view.position.x = 0.0f;
		view.position.y = 0.0f;
		view.position.z = 0.0f;
		view.position.w = 1.0f;
	}
	set_d3d_view_matrix(&view);
	current_3d_viewing_matrix = view;
	set_4d_identity_matrix(&world);
	set_d3d_world_matrix(&world);
	set_object_3d_scene_lights();
	hither = 1.0f;
	yonder = 10000.0f;
	width_view_angle = (float)RAD(59.99);
	height_view_angle = (float)RAD(46.82);
	if (active_3d_environment)
	{
		hither = active_3d_environment->hither;
		yonder = active_3d_environment->yonder;
		width_view_angle = active_3d_environment->width_view_angle;
		height_view_angle = active_3d_environment->height_view_angle;
	}
	if (perspective)
		get_4d_projection_matrix(&projection, hither, yonder, width_view_angle, height_view_angle);
	else
	{
		float depth = 10.0f / (yonder - hither);
		float scale = 1.0f / object_3d_unread_half_size;

		projection.xv.x = scale;
		projection.xv.y = 0.0f;
		projection.xv.z = 0.0f;
		projection.xv.w = 0.0f;
		projection.yv.x = 0.0f;
		projection.yv.y = scale;
		projection.yv.z = 0.0f;
		projection.yv.w = 0.0f;
		projection.zv.x = 0.0f;
		projection.zv.y = 0.0f;
		projection.zv.z = depth;
		projection.zv.w = 0.0f;
		projection.position.x = 0.0f;
		projection.position.y = 0.0f;
		projection.position.z = 0.0f;
		projection.position.w = 1.0f;
	}
	set_d3d_projection_matrix(&projection);
	{
		RGB_COLOUR white;

		white.r = 255;
		white.g = 255;
		white.b = 255;
		white.a = 255;
		set_d3d_material(white, white);
	}
	if (active_3d_environment)
	{
		D3DVIEWPORT9 viewport;
		TEXTURE *render_target = get_render_target();

		float_to_int(active_3d_environment->xmin, (int *)&viewport.x);
		float_to_int(active_3d_environment->ymin, (int *)&viewport.y);
		{
			float width = active_3d_environment->xmax - active_3d_environment->xmin + 0.99f;
			float height = active_3d_environment->ymax - active_3d_environment->ymin + 0.99f;

			float_to_int(width, (int *)&viewport.width);
			float_to_int(height, (int *)&viewport.height);
		}
		viewport.minimum_z = 0.0f;
		viewport.maximum_z = 1.0f;
		if (!render_target)
			d3d.device->lpVtbl->SetViewport(d3d.device, &viewport);
		else if (viewport.x < render_target->width && viewport.x + viewport.width <= render_target->width
			&& viewport.y < render_target->height && viewport.y + viewport.height <= render_target->height)
			d3d.device->lpVtbl->SetViewport(d3d.device, &viewport);
	}
	old = get_d3d_software_vertex_processing();
	if (!d3d.shaders && d3d.rendered_textures)
		set_d3d_software_vertex_processing(1);
	vertex_shader_constants[0].x = 0.0f;
	vertex_shader_constants[0].y = 0.0f;
	vertex_shader_constants[0].z = 0.0f;
	vertex_shader_constants[0].w = 1.0f;
	set_vertex_shader_constants(0, 1);
	vertex_shader_constants[1].x = 1.0f;
	vertex_shader_constants[1].y = 0.5f;
	vertex_shader_constants[1].z = 2.0f;
	vertex_shader_constants[1].w = 1.0f;
	set_vertex_shader_constants(1, 1);
	vertex_shader_constants[SHADER_CONSTANTS_CAMERA_FOG].x = 1.0f;
	fog_range = fog_end - fog_minimum;
	vertex_shader_constants[SHADER_CONSTANTS_CAMERA_FOG].w = 0.0f;
	if (fog_range)
	{
		float inverse = 1.0f / fog_range;

		vertex_shader_constants[SHADER_CONSTANTS_CAMERA_FOG].y = fog_minimum * inverse + 1.0f;
		vertex_shader_constants[SHADER_CONSTANTS_CAMERA_FOG].z = -inverse;
	}
	else
	{
		vertex_shader_constants[SHADER_CONSTANTS_CAMERA_FOG].z = -1.0f;
		vertex_shader_constants[SHADER_CONSTANTS_CAMERA_FOG].y = 0.0f;
	}
	set_vertex_shader_constants(SHADER_CONSTANTS_CAMERA_FOG, 1);
	get_4d_transpose_matrix(&object_3d_projection_matrix, &projection);
	copy_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_PROJECTION], &object_3d_projection_matrix);
	set_vertex_shader_constants(SHADER_CONSTANTS_PROJECTION, 4);
	if (!d3d.shaders && d3d.rendered_textures)
		set_d3d_software_vertex_processing(old);
}

// FUNCTION: 0x441830
void set_object_3d_unread_flag_a(int enabled)
{
	object_3d_unread_flag_a = enabled;
}

// FUNCTION: 0x441840
void set_object_3d_unread_flag_j(int enabled)
{
	unused_object_3d_flag_j = enabled;
}

// FUNCTION: 0x441850
void set_object_3d_track_speculars_enabled(int enabled)
{
	object_3d_track_speculars_enabled = enabled;
}

// FUNCTION: 0x441860
void set_object_3d_unread_flag_b(int enabled)
{
	object_3d_unread_flag_b = enabled;
}

// FUNCTION: 0x441870
void set_shader_colour_constants(void)
{
	vertex_shader_constants[SHADER_CONSTANTS_COLOUR].x = object_3d_surface_rgba.r / 255.0f;
	vertex_shader_constants[SHADER_CONSTANTS_COLOUR].y = object_3d_surface_rgba.g / 255.0f;
	vertex_shader_constants[SHADER_CONSTANTS_COLOUR].z = object_3d_surface_rgba.b / 255.0f;
	vertex_shader_constants[SHADER_CONSTANTS_COLOUR].w = object_3d_surface_rgba.a / 255.0f * current_object_3d_surface_translucency * object_3d_fade;
}

// FUNCTION: 0x4418f0
void set_shader_reflection_constants(void)
{
	float reflection = current_object_3d_reflection_strength.r / 255.0f * (current_object_3d_surface_translucency * object_3d_fade);
	float blend = reflection_blend_table[current_object_3d_reflection_strength.a];

	reflection *= object_3d_environment_light.ambient.w;
	vertex_shader_constants[SHADER_CONSTANTS_REFLECTION].x = current_object_3d_surface_specular_colour.a * 1.5f;
	vertex_shader_constants[SHADER_CONSTANTS_REFLECTION].y = 0.0f;
	vertex_shader_constants[SHADER_CONSTANTS_REFLECTION].z = reflection * blend;
	vertex_shader_constants[SHADER_CONSTANTS_REFLECTION].w = reflection * (1.0f - blend);
}

// FUNCTION: 0x441980
void set_d3d_reflection_material(void)
{
	float reflection = current_object_3d_reflection_strength.r;
	float blend;
	int value;
	RGB_COLOUR colour;
	RGB_COLOUR emissive;

	reflection *= object_3d_environment_light.ambient.w;
	reflection *= current_object_3d_surface_translucency;
	reflection *= object_3d_fade;
	value = reflection;
	colour.r = value;
	colour.g = value;
	colour.b = value;
	colour.a = 255;
	emissive.r = 0;
	emissive.g = 0;
	emissive.b = 0;
	emissive.a = 255;
	set_d3d_material(colour, emissive);
	blend = reflection_blend_table[current_object_3d_reflection_strength.a];
	if (blend > 0.25f)
	{
		object_3d_environment_light.ambient.x = 1.0f;
		object_3d_environment_light.ambient.y = 1.0f;
		object_3d_environment_light.ambient.z = 1.0f;
		object_3d_environment_light.diffuse.x = 0.0f;
		object_3d_environment_light.diffuse.y = 0.0f;
		object_3d_environment_light.diffuse.z = 0.0f;
	}
	else
	{
		object_3d_environment_light.ambient.x = 0.5f - blend;
		object_3d_environment_light.ambient.y = 0.5f - blend;
		object_3d_environment_light.ambient.z = 0.5f - blend;
		object_3d_environment_light.diffuse.z = object_3d_environment_light.diffuse.y = object_3d_environment_light.diffuse.x = -(0.5f - blend);
	}
	set_d3d_light(&object_3d_environment_light.ambient, &object_3d_environment_light.diffuse, &visual_3d_vp->zv);
}

// FUNCTION: 0x441a80
void set_shader_specular_constants(void)
{
	float r = object_3d_environment_light.diffuse.x;
	float g = object_3d_environment_light.diffuse.y;
	float b = object_3d_environment_light.diffuse.z;
	float strength = object_3d_environment_light.direction.w * 1.4285715f;

	strength *= current_object_3d_surface_translucency;
	strength *= object_3d_fade;
	strength *= 1.0 / 255.0;
	r *= strength;
	g *= strength;
	b *= strength;
	r = LIMIT_COLOUR(r);
	g = LIMIT_COLOUR(g);
	b = LIMIT_COLOUR(b);
	vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].x = current_object_3d_surface_specular_colour.r * r;
	vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].y = current_object_3d_surface_specular_colour.g * g;
	vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].z = current_object_3d_surface_specular_colour.b * b;
	vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].w = vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].y;
}

// FUNCTION: 0x441c40
VIEWPOINT *get_object_3d_texture_transform(OBJECT_3D_DATABASE *database, int transform)
{
	int loop;
	OBJECT_3D_ID id;

	for (loop = 0; loop < (int)database->number_of_texture_transforms; loop++)
	{
		OBJECT_3D_TEXTURE_TRANSFORM **transforms = database->texture_transforms;

		if (transforms[loop])
		{
			OBJECT_3D_TEXTURE_TRANSFORM *texture_transform = transforms[loop];

			if (texture_transform->id.index == transform)
				return &texture_transform->matrix;
		}
	}
	id = database->id;
	id.kind = 9;
	id.index = transform;
#line 927 "\modules5\3d\pc\3dobject.c"
	set_error_location(__FILE__, __LINE__, 0);
	error_printf("Unable to find texture transform\n\nObject: %s\n\nTransform name: %s", get_object_3d_name_from_id(database->id), get_object_3d_texture_transform_name_from_id(id));
	return NULL;
}

// FUNCTION: 0x441cd0
void set_object_3d_texture_transforms(OBJECT_3D_DATABASE *database, int fixed_function)
{
	int coordinates = 0;

	if (current_object_3d_surface->flags & 0x100)
	{
		VIEWPOINT *matrix;

		coordinates = 2;
		matrix = get_object_3d_texture_transform(database, current_object_3d_texture_transform_index);
		if (matrix)
		{
			if (fixed_function)
				set_d3d_transform(16, matrix);
			else
			{
				get_4d_transpose_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_TEXTURE_MATRIX], matrix);
				set_vertex_shader_constants(SHADER_CONSTANTS_TEXTURE_MATRIX, 4);
			}
		}
		else
		{
#line 973 "\modules5\3d\pc\3dobject.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unable to find texture transform matrix");
		}
	}
	if (fixed_function)
		set_d3d_texture_stage_state_without_flush(0, 24, coordinates);
	else
		set_d3d_texture_stage_state_without_flush(0, 24, 0);
}

// FUNCTION: 0x441d80
void set_shader_bone_constants(OBJECT_3D_DATABASE *database)
{
	if (object_3d_bone_index)
	{
		int loop;

		for (loop = 0; loop < current_3d_object_number_of_bones; loop++)
		{
			VIEWPOINT m;

			get_4d_transpose_matrix(&m, &database->bones[object_3d_bone_index[loop]]);
			vertex_shader_constants[SHADER_CONSTANTS_BONES + loop * 4].x = m.xv.x;
			vertex_shader_constants[SHADER_CONSTANTS_BONES + loop * 4].y = m.xv.y;
			vertex_shader_constants[SHADER_CONSTANTS_BONES + loop * 4].z = m.xv.z;
			vertex_shader_constants[SHADER_CONSTANTS_BONES + loop * 4].w = m.xv.w;
			vertex_shader_constants[SHADER_CONSTANTS_BONES + loop * 4 + 1].x = m.yv.x;
			vertex_shader_constants[SHADER_CONSTANTS_BONES + loop * 4 + 1].y = m.yv.y;
			vertex_shader_constants[SHADER_CONSTANTS_BONES + loop * 4 + 1].z = m.yv.z;
			vertex_shader_constants[SHADER_CONSTANTS_BONES + loop * 4 + 1].w = m.yv.w;
			vertex_shader_constants[SHADER_CONSTANTS_BONES + loop * 4 + 2].x = m.zv.x;
			vertex_shader_constants[SHADER_CONSTANTS_BONES + loop * 4 + 2].y = m.zv.y;
			vertex_shader_constants[SHADER_CONSTANTS_BONES + loop * 4 + 2].z = m.zv.z;
			vertex_shader_constants[SHADER_CONSTANTS_BONES + loop * 4 + 2].w = m.zv.w;
			vertex_shader_constants[SHADER_CONSTANTS_BONES + loop * 4 + 3].x = m.position.x;
			vertex_shader_constants[SHADER_CONSTANTS_BONES + loop * 4 + 3].y = m.position.y;
			vertex_shader_constants[SHADER_CONSTANTS_BONES + loop * 4 + 3].z = m.position.z;
			vertex_shader_constants[SHADER_CONSTANTS_BONES + loop * 4 + 3].w = m.position.w;
		}
		set_vertex_shader_constants(SHADER_CONSTANTS_BONES, current_3d_object_number_of_bones * 4);
	}
}

// FUNCTION: 0x441e90
void set_object_3d_cull_mode(int mode)
{
	object_3d_cull_mode = mode;
}

// FUNCTION: 0x441ea0
void set_object_3d_culling_reversed(int enabled)
{
	if (enabled)
		set_d3d_render_state_without_flush(22, object_3d_cull_mode);
	else
		set_d3d_render_state_without_flush(22, 1);
}

// FUNCTION: 0x441ed0
void set_object_3d_unread_half_size(float size)
{
	object_3d_unread_half_size = size * 0.5f;
}

// FUNCTION: 0x441ef0
void set_object_3d_track_specular_colour(RGB_COLOUR colour)
{
	object_3d_track_specular_colour = colour;
}
