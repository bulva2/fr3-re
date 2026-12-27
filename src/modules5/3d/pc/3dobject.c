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

/* what the Direct3D device can do; known members only */
typedef struct
{
	D3D_DEVICE *device;
	char unknown_4[0x1c];
	int unknown_20;
	char unknown_24[0x2c];
	int unknown_50;

} D3D_STATE;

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

extern D3D_STATE data_5b36f4;
extern float data_5b66e4;
extern float data_5b66f0;
extern VECTOR vertex_shader_constants[];
extern VECTOR ambient_3d_light[];				/* a LIGHT_3D_SOURCE (3dlight.c): direction, position, colour */
extern OBJECT_3D_LIGHT *current_3d_lights;
extern float data_58f68c[256];
extern float data_79d2fc;
extern VIEWPOINT data_79d300;
extern VIEWPOINT data_79d340;
extern VIEWPOINT data_7ba380;
extern int data_7ba3dc;
extern unsigned char *data_7ba3e0;
extern VECTOR data_7ba404;
extern VECTOR data_7ba424;
extern VECTOR data_7ba434;
extern char *data_7ba450;
extern char *data_7ba464;
extern char *data_7ba478;
extern char *data_7ba480;
extern char *data_7ba488;
extern char *data_7ba48c;
extern char *data_7ba490;
extern char *data_7ba494;
extern RGB_COLOUR data_7ba498;
extern int data_7ba49c;
extern int data_7ba4ac;
extern RGB_COLOUR data_7ba4b4;
extern int data_7ba4b8;
extern int data_7ba4c0;
extern int data_7ba4c4;
extern int data_7ba4c8;
extern float data_7ba4cc;
extern int data_7ba4d0;
extern float data_7ba4d4;
extern RGB_COLOUR data_7ba4dc;
extern RGB_COLOUR data_7ba4e0;
extern OBJECT_3D_SURFACE *data_7ba4ec;

extern void func_414f20(void);
extern void func_415180(void);
extern void set_d3d_material(RGB_COLOUR colour, RGB_COLOUR emissive);
extern void set_d3d_render_state_without_flush(int state, int value);
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, int value);
extern TEXTURE *func_4182f0(void);
extern void set_d3d_light(VECTOR *colour, VECTOR *offset, VECTOR *direction);
extern void set_vertex_shader_constants(int first_constant, int number_of_constants);
extern void get_4d_projection_matrix(VIEWPOINT *m, float hither, float yonder, float width_view_angle, float height_view_angle);
extern void multiply_3d_matrix_transpose_matrix(VIEWPOINT *result, VIEWPOINT *vp, VIEWPOINT *view);
extern char *get_object_3d_name_from_id(OBJECT_3D_ID id);
extern char *get_object_3d_texture_transform_name_from_id(OBJECT_3D_ID id);

void func_441390(void);
VIEWPOINT *func_441c40(OBJECT_3D_DATABASE *database, int transform);

int data_58fadc = 2;
float data_58fae0 = 1.0f;

// FUNCTION: 0x440ec0
OBJECT_3D_SURFACE *func_440ec0(OBJECT_3D_SURFACE *surface)
{
	int *data = (int *)(surface + 1);

	data_7ba3e0 = NULL;
	data_7ba3dc = 0;
	if (surface->flags & 0x800)
	{
		data_7ba3dc = *data++;
		data_7ba3e0 = (unsigned char *)data;
		data += 4;
	}
	if (surface->flags & 0x100)
		data_7ba4b8 = *data++;
	if (surface->texture == NO_TEXTURE || surface->flags & 2 || surface->flags & 4)
	{
		RGB_COLOUR colour = *(RGB_COLOUR *)data++;

		if (surface->flags & 1)
		{
			data_7ba498.r = colour.r * data_7ba4cc * data_79d2fc * data_7ba4d4;
			data_7ba498.g = colour.g * data_7ba4cc * data_79d2fc * data_7ba4d4;
			data_7ba498.b = colour.b * data_7ba4cc * data_79d2fc * data_7ba4d4;
			data_7ba498.a = colour.a;
		}
		else
		{
			data_7ba498.r = colour.r;
			data_7ba498.g = colour.g;
			data_7ba498.b = colour.b;
			data_7ba498.a = colour.a;
		}
	}
	else if (surface->flags & 1)
	{
		data_7ba498.b = data_7ba498.g = data_7ba498.r = data_7ba4cc * 255.0f * data_7ba4d4;
		data_7ba498.a = 255;
	}
	else
	{
		data_7ba498.r = 255;
		data_7ba498.g = 255;
		data_7ba498.b = 255;
		data_7ba498.a = 255;
	}
	if (surface->flags & 8)
	{
		RGB_COLOUR colour = *(RGB_COLOUR *)data++;

		data_7ba4b4.r = colour.r * data_7ba4d4;
		data_7ba4b4.g = colour.g * data_7ba4d4;
		data_7ba4b4.b = colour.b * data_7ba4d4;
		data_7ba4b4.a = colour.a;
	}
	else
	{
		data_7ba4b4.r = 0;
		data_7ba4b4.g = 0;
		data_7ba4b4.b = 0;
		data_7ba4b4.a = 1;
	}
	if (surface->flags & 0x10)
		data_7ba4e0 = *(RGB_COLOUR *)data++;
	else
	{
		data_7ba4e0.r = 0;
		data_7ba4e0.g = 0;
		data_7ba4e0.b = 0;
		data_7ba4e0.a = 0;
	}
	if (surface->flags & 0x80)
		data_7ba4c8 = *data++;
	if (surface->flags & 0x40)
		data_7ba4d0 = *data++;
	return (OBJECT_3D_SURFACE *)data;
}

// FUNCTION: 0x441130
void func_441130(int lit, char **data)
{
	int number_of_points = data_7ba4ec->number_of_points;

	data_7ba488 = *data;
	*data += number_of_points * 12;
	*data = ALIGN_POINTER(*data);
	data_7ba490 = NULL;
	data_7ba480 = NULL;
	if (data_7ba4ec->flags & 0x800)
	{
		data_7ba490 = *data;
		*data += number_of_points * 4;
		*data = ALIGN_POINTER(*data);
		data_7ba480 = *data;
		*data += number_of_points * 16;
		*data = ALIGN_POINTER(*data);
	}
	data_7ba494 = NULL;
	data_7ba450 = NULL;
	if (lit)
	{
		data_7ba494 = *data;
		*data += number_of_points * 4;
		*data = ALIGN_POINTER(*data);
	}
	else
	{
		data_7ba450 = *data;
		*data += number_of_points * 4;
		*data = ALIGN_POINTER(*data);
	}
	data_7ba48c = NULL;
	data_7ba464 = NULL;
	data_7ba478 = NULL;
	if (data_7ba4ec->texture != NO_TEXTURE)
	{
		data_7ba48c = *data;
		*data += number_of_points * 4;
		*data = ALIGN_POINTER(*data);
	}
	if (data_7ba4ec->flags & 0x80)
	{
		data_7ba478 = *data;
		*data += number_of_points * 4;
		*data = ALIGN_POINTER(*data);
	}
	if (data_7ba4ec->flags & 0x40)
	{
		data_7ba464 = *data;
		*data += number_of_points * 4;
		*data = ALIGN_POINTER(*data);
	}
}

// FUNCTION: 0x441290
void func_441290(VIEWPOINT *vp, VIEWPOINT *view, VECTOR *scale, VECTOR *position)
{
	multiply_3d_matrix_transpose_matrix(&data_7ba380, vp, view);
	data_7ba380.xv.w = 0.0f;
	data_7ba380.yv.w = 0.0f;
	data_7ba380.zv.w = 0.0f;
	data_7ba380.xv.x *= scale->x;
	data_7ba380.xv.y *= scale->x;
	data_7ba380.xv.z *= scale->x;
	data_7ba380.xv.w *= scale->x;
	data_7ba380.yv.x *= scale->y;
	data_7ba380.yv.y *= scale->y;
	data_7ba380.yv.z *= scale->y;
	data_7ba380.yv.w *= scale->y;
	data_7ba380.zv.x *= scale->z;
	data_7ba380.zv.y *= scale->z;
	data_7ba380.zv.z *= scale->z;
	data_7ba380.zv.w *= scale->z;
	data_7ba380.position.x = position->x;
	data_7ba380.position.y = position->y;
	data_7ba380.position.z = position->z;
	data_7ba380.position.w = 0.0f;
}

// FUNCTION: 0x441390
void func_441390(void)
{
	data_7ba434 = ambient_3d_light[2];
	if (current_3d_lights)
	{
		data_7ba404 = current_3d_lights->colour;
		data_7ba424 = current_3d_lights->direction;
	}
}

// FUNCTION: 0x4413d0
void func_4413d0(OBJECT_3D_INSTANCE_LIGHT *light)
{
	data_7ba434 = light->ambient;
	data_7ba404 = light->colour;
	data_7ba424 = light->direction;
}

// FUNCTION: 0x441400
void func_441400(void)
{
	func_441390();
}

// FUNCTION: 0x441410
void func_441410(int perspective)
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

	func_414f20();
	func_415180();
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
	data_79d340 = view;
	set_4d_identity_matrix(&world);
	set_d3d_world_matrix(&world);
	func_441390();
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
		float scale = 1.0f / data_58fae0;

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
		TEXTURE *render_target = func_4182f0();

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
			data_5b36f4.device->lpVtbl->SetViewport(data_5b36f4.device, &viewport);
		else if (viewport.x < render_target->width && viewport.x + viewport.width <= render_target->width
			&& viewport.y < render_target->height && viewport.y + viewport.height <= render_target->height)
			data_5b36f4.device->lpVtbl->SetViewport(data_5b36f4.device, &viewport);
	}
	old = get_d3d_software_vertex_processing();
	if (!data_5b36f4.unknown_50 && data_5b36f4.unknown_20)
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
	fog_range = data_5b66e4 - data_5b66f0;
	vertex_shader_constants[SHADER_CONSTANTS_CAMERA_FOG].w = 0.0f;
	if (fog_range)
	{
		float inverse = 1.0f / fog_range;

		vertex_shader_constants[SHADER_CONSTANTS_CAMERA_FOG].y = data_5b66f0 * inverse + 1.0f;
		vertex_shader_constants[SHADER_CONSTANTS_CAMERA_FOG].z = -inverse;
	}
	else
	{
		vertex_shader_constants[SHADER_CONSTANTS_CAMERA_FOG].z = -1.0f;
		vertex_shader_constants[SHADER_CONSTANTS_CAMERA_FOG].y = 0.0f;
	}
	set_vertex_shader_constants(SHADER_CONSTANTS_CAMERA_FOG, 1);
	get_4d_transpose_matrix(&data_79d300, &projection);
	copy_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_PROJECTION], &data_79d300);
	set_vertex_shader_constants(SHADER_CONSTANTS_PROJECTION, 4);
	if (!data_5b36f4.unknown_50 && data_5b36f4.unknown_20)
		set_d3d_software_vertex_processing(old);
}

// FUNCTION: 0x441830
void func_441830(int enabled)
{
	data_7ba4c0 = enabled;
}

// FUNCTION: 0x441840
void func_441840(int enabled)
{
	data_7ba49c = enabled;
}

// FUNCTION: 0x441850
void func_441850(int enabled)
{
	data_7ba4ac = enabled;
}

// FUNCTION: 0x441860
void func_441860(int enabled)
{
	data_7ba4c4 = enabled;
}

// FUNCTION: 0x441870
void func_441870(void)
{
	vertex_shader_constants[SHADER_CONSTANTS_COLOUR].x = data_7ba498.r / 255.0f;
	vertex_shader_constants[SHADER_CONSTANTS_COLOUR].y = data_7ba498.g / 255.0f;
	vertex_shader_constants[SHADER_CONSTANTS_COLOUR].z = data_7ba498.b / 255.0f;
	vertex_shader_constants[SHADER_CONSTANTS_COLOUR].w = data_7ba498.a / 255.0f * data_7ba4d4 * data_79d2fc;
}

// FUNCTION: 0x4418f0
void func_4418f0(void)
{
	float reflection = data_7ba4e0.r / 255.0f * (data_7ba4d4 * data_79d2fc);
	float blend = data_58f68c[data_7ba4e0.a];

	reflection *= data_7ba434.w;
	vertex_shader_constants[SHADER_CONSTANTS_REFLECTION].x = data_7ba4b4.a * 1.5f;
	vertex_shader_constants[SHADER_CONSTANTS_REFLECTION].y = 0.0f;
	vertex_shader_constants[SHADER_CONSTANTS_REFLECTION].z = reflection * blend;
	vertex_shader_constants[SHADER_CONSTANTS_REFLECTION].w = reflection * (1.0f - blend);
}

// FUNCTION: 0x441980
void func_441980(void)
{
	float reflection = data_7ba4e0.r;
	float blend;
	int value;
	RGB_COLOUR colour;
	RGB_COLOUR emissive;

	reflection *= data_7ba434.w;
	reflection *= data_7ba4d4;
	reflection *= data_79d2fc;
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
	blend = data_58f68c[data_7ba4e0.a];
	if (blend > 0.25f)
	{
		data_7ba434.x = 1.0f;
		data_7ba434.y = 1.0f;
		data_7ba434.z = 1.0f;
		data_7ba424.x = 0.0f;
		data_7ba424.y = 0.0f;
		data_7ba424.z = 0.0f;
	}
	else
	{
		data_7ba434.x = 0.5f - blend;
		data_7ba434.y = 0.5f - blend;
		data_7ba434.z = 0.5f - blend;
		data_7ba424.z = data_7ba424.y = data_7ba424.x = -(0.5f - blend);
	}
	set_d3d_light(&data_7ba434, &data_7ba424, &visual_3d_vp->zv);
}

// FUNCTION: 0x441a80
void func_441a80(void)
{
	float r = data_7ba424.x;
	float g = data_7ba424.y;
	float b = data_7ba424.z;
	float strength = data_7ba404.w * 1.4285715f;

	strength *= data_7ba4d4;
	strength *= data_79d2fc;
	strength *= 1.0 / 255.0;
	r *= strength;
	g *= strength;
	b *= strength;
	r = LIMIT_COLOUR(r);
	g = LIMIT_COLOUR(g);
	b = LIMIT_COLOUR(b);
	vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].x = data_7ba4b4.r * r;
	vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].y = data_7ba4b4.g * g;
	vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].z = data_7ba4b4.b * b;
	vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].w = vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].y;
}

// FUNCTION: 0x441c40
VIEWPOINT *func_441c40(OBJECT_3D_DATABASE *database, int transform)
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
void func_441cd0(OBJECT_3D_DATABASE *database, int fixed_function)
{
	int coordinates = 0;

	if (data_7ba4ec->flags & 0x100)
	{
		VIEWPOINT *matrix;

		coordinates = 2;
		matrix = func_441c40(database, data_7ba4b8);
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
void func_441d80(OBJECT_3D_DATABASE *database)
{
	if (data_7ba3e0)
	{
		int loop;

		for (loop = 0; loop < data_7ba3dc; loop++)
		{
			VIEWPOINT m;

			get_4d_transpose_matrix(&m, &database->bones[data_7ba3e0[loop]]);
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
		set_vertex_shader_constants(SHADER_CONSTANTS_BONES, data_7ba3dc * 4);
	}
}

// FUNCTION: 0x441e90
void func_441e90(int mode)
{
	data_58fadc = mode;
}

// FUNCTION: 0x441ea0
void func_441ea0(int enabled)
{
	if (enabled)
		set_d3d_render_state_without_flush(22, data_58fadc);
	else
		set_d3d_render_state_without_flush(22, 1);
}

// FUNCTION: 0x441ed0
void func_441ed0(float size)
{
	data_58fae0 = size * 0.5f;
}

// FUNCTION: 0x441ef0
void func_441ef0(RGB_COLOUR colour)
{
	data_7ba4dc = colour;
}
