/* \modules5\3d\pc\3dr_vps1.c: the renderer for graphics cards with vertex shaders and three texture stages. 3dr_vps2.c is its twin for
   two stages. Names are ours. Original range 0x456770-0x459d0e. */

#include <stddef.h>
#include <string.h>
#include <debug.h>
#include <rgb.h>
#include <vector.h>
#include <matrix.h>
#include <3dview.h>
#include <pshader.h>
#include <d3dwrap.h>
#include <3dobject.h>
#include <d3dinfo.h>

#define NUMBER_OF_TEXTURE_HASHES 64
#define MAXIMUM_TEXTURE_GROUPS 0x400
#define NO_TEXTURE 0xffff
#define SOLID_ALPHA 0.99f
#define COLOUR_WRITE_ALL 0xf
#define COLOUR_WRITE_RGB 7
/* vertex sizes */
#define VERTEX_SIZE_ONE_TEXTURE 0x18
#define VERTEX_SIZE_TWO_TEXTURES 0x20
#define VERTEX_SIZE_THREE_TEXTURES 0x28
#define VERTEX_SIZE_SKINNED 0x38
#define SHADER_CONSTANTS_CAMERA_FOG 2
#define SHADER_CONSTANTS_PROJECTION 3
#define SHADER_CONSTANTS_WORLD 7
#define SHADER_CONSTANTS_DIFFUSE 11
#define SHADER_CONSTANTS_LIGHT_DIRECTION 12
#define SHADER_CONSTANTS_EYE_POSITION 13
#define SHADER_CONSTANTS_COLOUR 14
#define SHADER_CONSTANTS_AMBIENT 16
#define SHADER_CONSTANTS_SPECULAR 17
#define SHADER_CONSTANTS_TEXTURE_MATRIX 24

/* OBJECT_3D_SURFACE flags */
#define SURFACE_BLEND 1
#define SURFACE_LUMINOUS 4
#define SURFACE_SPECULAR 8
#define SURFACE_REFLECTIVE 0x10
#define SURFACE_THIRD_TEXTURE 0x40
#define SURFACE_SECOND_TEXTURE 0x80
#define SURFACE_TEXTURE_TRANSFORM 0x100
#define SURFACE_RECEIVES_PROJECTION 0x200

typedef struct TEXTURE TEXTURE;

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

typedef struct
{
	unsigned short type;
	unsigned short index;
} OBJECT_3D_TEXTURE_ID;

/* the opaque or the translucent surfaces of an object */
typedef struct
{
	unsigned short number_of_surfaces;
	unsigned short has_colours : 1;
	unsigned short unknown_1 : 6;
	unsigned short has_offset : 1;
	unsigned short has_bones : 1;
	unsigned short unknown_9 : 7;
	unsigned short *indices;
	OBJECT_3D_SURFACE *surfaces;
	char *points;
} OBJECT_3D_SURFACES;

/* known members only */
typedef struct
{
	char unknown_0[0x28];
	OBJECT_3D_SURFACES opaque;
	OBJECT_3D_SURFACES translucent;
} OBJECT_3D_GEOMETRY;

/* known members only */
typedef struct
{
	char unknown_0[0x70];
	unsigned char unknown_70 : 6;
	unsigned char has_opaque_surfaces : 1;
	unsigned char mirrored : 1;
	char unknown_71[0x87];
	TEXTURE **textures;
} OBJECT_3D_DATABASE;

struct GEOMETRY_SURFACE;

/* one object that will be drawn; known members only */
typedef struct GEOMETRY_SLOT
{
	VIEWPOINT matrix;
	VECTOR ambient;
	VECTOR diffuse;
	VECTOR light_direction;
	OBJECT_3D_DATABASE *database;
	OBJECT_3D_GEOMETRY *geometry;
	void *object;
	int data_7c;
	int reflective;
	float brightness;
	float alpha;
	struct GEOMETRY_SURFACE *surfaces;
	OBJECT_3D_DATABASE *instance_database;
	struct GEOMETRY_SLOT *succ;
} GEOMETRY_SLOT;

typedef struct GEOMETRY_SURFACE
{
	OBJECT_3D_SURFACE *surface;
	GEOMETRY_SLOT *slot;
	struct GEOMETRY_SURFACE *succ;
	struct GEOMETRY_SURFACE *pred;
} GEOMETRY_SURFACE;

typedef struct TEXTURE_GROUP
{
	TEXTURE *texture;
	TEXTURE *specular_texture;
	TEXTURE *luminous_texture;
	GEOMETRY_SURFACE *head;
	GEOMETRY_SURFACE *tail;
	struct TEXTURE_GROUP *succ;
} TEXTURE_GROUP;

typedef struct
{
	int number_of_groups;
	TEXTURE_GROUP groups[MAXIMUM_TEXTURE_GROUPS];
} TEXTURE_GROUP_POOL;

typedef struct
{
	int used;
	TEXTURE_GROUP *groups[NUMBER_OF_TEXTURE_HASHES];
} TEXTURE_GROUP_TABLE;

/* a texture projected onto the geometry, e.g. a shadow; known members only */
typedef struct TEXTURE_PROJECTOR
{
	VIEWPOINT vp;
	VIEWPOINT projection;
	char unknown_80[0x44];
	TEXTURE *texture;
	int additive;
	int unknown_cc;
	RGB_COLOUR colour;
	struct TEXTURE_PROJECTOR *succ;
} TEXTURE_PROJECTOR;

typedef struct TRANSLUCENT_SURFACE
{
	int geometry_id;
	void *data_4;
	TEXTURE_PROJECTOR *projectors;
	GEOMETRY_SLOT *slot;
	struct TRANSLUCENT_SURFACE *succ;
} TRANSLUCENT_SURFACE;

/* known members only */
typedef struct
{
	char unknown_0[0x50];
	int id;
} OBJECT_3D_INSTANCE;

extern int object_3d_specular_enabled;
extern float fog_end;
extern RGB_COLOUR fog_colour;
extern float fog_minimum;
extern VECTOR vertex_shader_constants[];
extern OBJECT_3D_ENVIRONMENT_LIGHT object_3d_environment_light;
extern VIEWPOINT projector_projection_matrix;
extern VIEWPOINT projector_vp;
extern int object_3d_fading;
extern float object_3d_fade;
extern VIEWPOINT object_3d_projection_matrix;
extern VIEWPOINT current_3d_viewing_matrix;
extern int object_3d_specular_active;
extern RGB_COLOUR object_3d_surface_rgba;
extern TEXTURE *current_object_3d_texture;
extern int object_3d_track_speculars_enabled;
extern RGB_COLOUR current_object_3d_surface_specular_colour;
extern int current_object_3d_texture_transform_index;
extern OBJECT_3D_TEXTURE_ID current_object_3d_surface_dark_texture;
extern float current_object_3d_intensity;
extern OBJECT_3D_TEXTURE_ID current_object_3d_surface_shadow_texture;
extern float current_object_3d_surface_translucency;
extern RGB_COLOUR object_3d_track_specular_colour;
extern OBJECT_3D_SURFACE *current_object_3d_surface;
extern TEXTURE_GROUP_POOL texture_group_pool_1;
extern TEXTURE_GROUP_POOL texture_group_pool_2;
extern TEXTURE *textsys_state_10;
extern TEXTURE *textsys_state_11;
extern int environment_maps_allowed;
extern TEXTURE *current_object_3d_specular_texture;
extern TEXTURE *vb_reflection_texture;
extern TEXTURE *vb_specular_texture;
extern RGB_COLOUR sys_col_black;

extern void set_d3d_pipeline_type(int a);
extern void set_vertex_shader_constants(int first_constant, int number_of_constants);
extern void set_vertex_shader(int a);
extern void set_vertex_declaration(int a);
extern OBJECT_3D_DATABASE *get_object_3d_database(int id);
extern OBJECT_3D_GEOMETRY *get_object_3d_geometry_ptr(int id);
extern OBJECT_3D_SURFACE *get_object_3d_next_surface(OBJECT_3D_SURFACE *surface);
extern OBJECT_3D_SURFACE *read_object_3d_surface_header(OBJECT_3D_SURFACE *surface);
extern void set_shader_colour_constants(void);
extern void set_shader_reflection_constants(void);
extern void set_d3d_reflection_material(void);
extern void set_shader_specular_constants(void);
extern VIEWPOINT *get_object_3d_texture_transform(OBJECT_3D_DATABASE *database, int transform);
extern void set_object_3d_texture_transforms(OBJECT_3D_DATABASE *database, int fixed_function);
extern void set_shader_bone_constants(OBJECT_3D_DATABASE *database);
extern void set_object_3d_culling_reversed(int enabled);
extern void draw_object_3d_triangles(int first_vertex, int number_of_vertices, int first_index, int number_of_indices);
extern int geometry_uses_fixed_pipeline(OBJECT_3D_GEOMETRY *geometry);
extern TEXTURE_GROUP *get_texture_group(GEOMETRY_SLOT *slot, TEXTURE_GROUP_TABLE *table, TEXTURE_GROUP_POOL *pool);
extern GEOMETRY_SURFACE *get_free_geometry_surface(void);
extern GEOMETRY_SURFACE *add_surface_to_texture_group(GEOMETRY_SLOT *slot, TEXTURE_GROUP *group);
extern void set_geometry_buffers(OBJECT_3D_DATABASE *database, OBJECT_3D_GEOMETRY *geometry, int *second_texture_stage, int *third_texture_stage);
extern int set_geometry_shader_buffers(OBJECT_3D_GEOMETRY *geometry);
extern void set_d3d_emissive_material(RGB_COLOUR emissive);
extern void set_d3d_material(RGB_COLOUR diffuse, RGB_COLOUR specular);
extern void set_d3d_light(VECTOR *ambient, VECTOR *diffuse, VECTOR *direction);
extern void set_d3d_render_state_without_flush(int state, unsigned long value);
extern void set_d3d_texture_without_flush(int stage, TEXTURE *texture);
extern void set_d3d_sampler_state_without_flush(int stage, int state, unsigned long value);
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, unsigned long value);
extern void set_d3d_texture(int stage, void *texture);

void vps1_render_prelit_buffered_surface_list(GEOMETRY_SURFACE *surface);
void vps1_render_prelit_reflective_reflection_buffered_surface_list(GEOMETRY_SURFACE *surface);
void vps1_render_prelit_specular_buffered_surface_list(GEOMETRY_SURFACE *surface);
void vps1_render_translucent_buffered_group(TEXTURE_GROUP *group, int colour_write_all, int colour_write_rgb);
void vps1_render_depth_only_buffered_surface_list(GEOMETRY_SURFACE *surface);
void vps1_render_fading_buffered_group(TEXTURE_GROUP *group, int colour_write_all, int colour_write_rgb);
void vps1_render_fading_reflection_buffered_group(TEXTURE_GROUP *group, int colour_write_all, int colour_write_rgb);

TEXTURE_GROUP_TABLE vps1_reflective_groups;
GEOMETRY_SLOT *vps1_specular_objects;
TEXTURE_GROUP_TABLE vps1_plain_texture_table;
TEXTURE_GROUP_TABLE vps1_fading_textures;
TEXTURE_GROUP_TABLE vps1_translucent_surfaces;

// FUNCTION: 0x456770
void vps1_initialise_buffered_surfaces(void)
{
	vps1_specular_objects = NULL;
	vps1_translucent_surfaces.used = 0;
	vps1_fading_textures.used = 0;
	vps1_plain_texture_table.used = 0;
	vps1_reflective_groups.used = 0;
	memset(vps1_translucent_surfaces.groups, 0, sizeof(vps1_translucent_surfaces.groups));
	memset(vps1_fading_textures.groups, 0, sizeof(vps1_fading_textures.groups));
	memset(vps1_plain_texture_table.groups, 0, sizeof(vps1_plain_texture_table.groups));
	memset(vps1_reflective_groups.groups, 0, sizeof(vps1_reflective_groups.groups));
}

// FUNCTION: 0x4567e0
void vps1_add_buffered_surface(GEOMETRY_SLOT *slot)
{
	TEXTURE_GROUP_TABLE *table;

	if (current_object_3d_surface->flags & SURFACE_REFLECTIVE)
		table = &vps1_reflective_groups;
	else
		table = &vps1_plain_texture_table;
	add_surface_to_texture_group(slot, get_texture_group(slot, table, &texture_group_pool_2));
	if (current_object_3d_surface->flags & SURFACE_SPECULAR && !(current_object_3d_surface->flags & SURFACE_REFLECTIVE))
	{
		GEOMETRY_SURFACE *surface = get_free_geometry_surface();

		if (surface)
		{
			surface->surface = current_object_3d_surface;
			surface->slot = slot;
			surface->succ = slot->surfaces;
			if (!surface->succ)
			{
				slot->succ = vps1_specular_objects;
				vps1_specular_objects = slot;
			}
			slot->surfaces = surface;
		}
	}
}

// FUNCTION: 0x456870
void vps1_add_buffered_translucent_surface(GEOMETRY_SLOT *slot)
{
	TEXTURE_GROUP_TABLE *table;

	if (current_object_3d_surface->flags & SURFACE_SECOND_TEXTURE)
		return;
	if (slot->alpha < SOLID_ALPHA)
		table = &vps1_fading_textures;
	else
		table = &vps1_translucent_surfaces;
	add_surface_to_texture_group(slot, get_texture_group(slot, table, &texture_group_pool_1));
}

/* Draws the opaque surfaces. */
// FUNCTION: 0x4568b0
void vps1_render_buffered_surfaces(void)
{
	int loop;
	TEXTURE_GROUP *group;
	GEOMETRY_SLOT *slot;
	VECTOR diffuse;
	VECTOR light_direction;
	VECTOR fog;
	VECTOR ambient;

	ambient = object_3d_environment_light.ambient;
	diffuse = object_3d_environment_light.diffuse;
	light_direction = object_3d_environment_light.direction;
	fog.w = fog_colour.a / 255.0f;
	fog.x = -fog.w / (fog_end - fog_minimum);
	fog.y = fog_minimum * fog.w / (fog_end - fog_minimum) + 1.0f;
	fog.w = 1.0f - fog.w;
	memcpy(&vertex_shader_constants[SHADER_CONSTANTS_CAMERA_FOG], &fog, sizeof(VECTOR));
	set_vertex_shader_constants(SHADER_CONSTANTS_CAMERA_FOG, 1);
	set_d3d_render_state_without_flush(0x23, 0);
	set_d3d_render_state_without_flush(0x8c, 0);
	set_d3d_render_state_without_flush(0x89, 0);
	set_d3d_render_state_without_flush(0x1d, 0);
	set_d3d_render_state_without_flush(0x8f, 0);
	if (vb_reflection_texture && vps1_reflective_groups.used)
	{
		set_d3d_render_state_without_flush(0xe, 1);
		set_d3d_render_state_without_flush(0x1b, 1);
		set_d3d_render_state_without_flush(0x13, 1);
		set_d3d_render_state_without_flush(0x14, 5);
		set_d3d_render_state_without_flush(0xf, 0);
		vertex_shader_constants[SHADER_CONSTANTS_AMBIENT].x = 0.0f;
		vertex_shader_constants[SHADER_CONSTANTS_AMBIENT].y = 0.0f;
		vertex_shader_constants[SHADER_CONSTANTS_AMBIENT].z = 0.0f;
		vertex_shader_constants[SHADER_CONSTANTS_AMBIENT].w = 128.0f / 255.0f;
		set_vertex_shader_constants(SHADER_CONSTANTS_AMBIENT, 1);
		set_d3d_texture_without_flush(0, vb_reflection_texture);
		set_d3d_texture_stage_state_without_flush(0, 1, 4);
		set_d3d_texture_stage_state_without_flush(0, 2, 2);
		set_d3d_texture_stage_state_without_flush(0, 3, 0);
		set_d3d_texture_stage_state_without_flush(0, 4, 4);
		set_d3d_texture_stage_state_without_flush(0, 5, 2);
		set_d3d_texture_stage_state_without_flush(0, 6, 0);
		set_d3d_sampler_state_without_flush(0, 1, 1);
		set_d3d_sampler_state_without_flush(0, 2, 1);
		set_d3d_sampler_state_without_flush(0, 5, 2);
		set_d3d_sampler_state_without_flush(0, 6, 2);
		set_d3d_sampler_state_without_flush(0, 7, 0);
		set_d3d_texture_stage_state_without_flush(1, 1, 1);
		set_d3d_texture_stage_state_without_flush(1, 4, 1);
		for (loop = 0; loop < NUMBER_OF_TEXTURE_HASHES; loop++)
			for (group = vps1_reflective_groups.groups[loop]; group; group = group->succ)
				vps1_render_prelit_reflective_reflection_buffered_surface_list(group->head);
		set_d3d_render_state_without_flush(0x1b, 1);
		set_d3d_render_state_without_flush(0x13, 2);
		set_d3d_render_state_without_flush(0x14, 2);
		set_d3d_texture_stage_state_without_flush(0, 0x18, 0);
		set_d3d_texture_stage_state_without_flush(0, 0xb, 0);
		for (loop = 0; loop < NUMBER_OF_TEXTURE_HASHES; loop++)
			for (group = vps1_reflective_groups.groups[loop]; group; group = group->succ)
				vps1_render_prelit_buffered_surface_list(group->head);
	}
	set_d3d_render_state_without_flush(0xe, 1);
	set_d3d_render_state_without_flush(0x1b, 0);
	set_d3d_render_state_without_flush(0xf, 1);
	set_d3d_render_state_without_flush(0x18, 0x7f);
	for (loop = 0; loop < NUMBER_OF_TEXTURE_HASHES; loop++)
		for (group = vps1_plain_texture_table.groups[loop]; group; group = group->succ)
			vps1_render_prelit_buffered_surface_list(group->head);
	if (object_3d_track_speculars_enabled && vb_specular_texture && d3d.back_buffer_alpha && vps1_specular_objects)
	{
		set_d3d_render_state_without_flush(0xe, 0);
		set_d3d_render_state_without_flush(0x18, 1);
		set_d3d_render_state_without_flush(0x1b, 1);
		set_d3d_render_state_without_flush(0x13, 7);
		set_d3d_render_state_without_flush(0x14, 2);
		set_d3d_texture_without_flush(0, vb_specular_texture);
		set_d3d_sampler_state_without_flush(0, 1, 1);
		set_d3d_sampler_state_without_flush(0, 2, 1);
		set_d3d_texture_stage_state_without_flush(0, 1, 4);
		set_d3d_texture_stage_state_without_flush(0, 2, 2);
		set_d3d_texture_stage_state_without_flush(0, 3, 0);
		set_d3d_texture_stage_state_without_flush(0, 4, 4);
		set_d3d_texture_stage_state_without_flush(0, 5, 2);
		set_d3d_texture_stage_state_without_flush(0, 6, 0);
		set_d3d_texture_stage_state_without_flush(1, 1, 1);
		set_d3d_texture_stage_state_without_flush(1, 4, 1);
		vertex_shader_constants[SHADER_CONSTANTS_AMBIENT].x = object_3d_track_specular_colour.r / 255.0f;
		vertex_shader_constants[SHADER_CONSTANTS_AMBIENT].y = object_3d_track_specular_colour.g / 255.0f;
		vertex_shader_constants[SHADER_CONSTANTS_AMBIENT].z = object_3d_track_specular_colour.b / 255.0f;
		vertex_shader_constants[SHADER_CONSTANTS_AMBIENT].w = object_3d_track_specular_colour.a / 255.0f;
		set_vertex_shader_constants(SHADER_CONSTANTS_AMBIENT, 1);
		for (slot = vps1_specular_objects; slot; slot = slot->succ)
			vps1_render_prelit_specular_buffered_surface_list(slot->surfaces);
		vps1_specular_objects = NULL;
	}
	set_d3d_render_state_without_flush(0xe, 1);
	set_d3d_render_state_without_flush(0x1b, 0);
	set_d3d_render_state_without_flush(0xf, 1);
	object_3d_environment_light.ambient = ambient;
	object_3d_environment_light.diffuse = diffuse;
	object_3d_environment_light.direction = light_direction;
}

/* Draws the translucent surfaces. */

/* Draws the translucent surfaces. */
// FUNCTION: 0x456e00
void vps1_render_buffered_translucent_surfaces(void)
{
	VECTOR ambient;
	VECTOR diffuse;
	VECTOR light_direction;
	VECTOR fog;
	TEXTURE_GROUP *group;
	int loop;
	int colour_write_all;
	int colour_write_rgb;

	if (!texture_group_pool_1.number_of_groups)
		return;
	ambient = object_3d_environment_light.ambient;
	diffuse = object_3d_environment_light.diffuse;
	light_direction = object_3d_environment_light.direction;
	colour_write_all = COLOUR_WRITE_ALL;
	colour_write_rgb = COLOUR_WRITE_RGB;
	set_d3d_render_state_without_flush(0x89, 0);
	set_d3d_render_state_without_flush(0x1d, 0);
	set_d3d_render_state_without_flush(0x8f, 0);
	fog.w = fog_colour.a / 255.0f;
	fog.x = -fog.w / (fog_end - fog_minimum);
	fog.y = fog_minimum * fog.w / (fog_end - fog_minimum) + 1.0f;
	fog.w = 1.0f - fog.w;
	memcpy(&vertex_shader_constants[SHADER_CONSTANTS_CAMERA_FOG], &fog, sizeof(VECTOR));
	set_vertex_shader_constants(SHADER_CONSTANTS_CAMERA_FOG, 1);
	set_d3d_render_state_without_flush(0x23, 0);
	set_d3d_render_state_without_flush(0x8c, 0);
	if (vps1_translucent_surfaces.used)
	{
		set_d3d_render_state_without_flush(0x1b, 0);
		set_d3d_render_state_without_flush(0xf, 0);
		set_d3d_render_state_without_flush(0x18, 0x7f);
		set_d3d_texture_stage_state_without_flush(0, 1, 4);
		set_d3d_texture_stage_state_without_flush(0, 2, 2);
		set_d3d_texture_stage_state_without_flush(0, 3, 0);
		set_d3d_texture_stage_state_without_flush(0, 4, 4);
		set_d3d_texture_stage_state_without_flush(0, 5, 2);
		set_d3d_texture_stage_state_without_flush(0, 6, 0);
		set_d3d_texture_without_flush(1, textsys_state_10);
		set_d3d_texture_stage_state_without_flush(1, 0xb, 1);
		set_d3d_texture_stage_state_without_flush(1, 1, 0x19);
		set_d3d_texture_stage_state_without_flush(1, 0x1a, 1);
		set_d3d_texture_stage_state_without_flush(1, 2, 0x20);
		set_d3d_texture_stage_state_without_flush(1, 3, 3);
		set_d3d_texture_stage_state_without_flush(1, 4, 4);
		set_d3d_texture_stage_state_without_flush(1, 5, 4);
		set_d3d_texture_stage_state_without_flush(1, 6, 3);
		if (current_object_3d_specular_texture)
			set_d3d_texture_without_flush(2, current_object_3d_specular_texture);
		else
			set_d3d_texture_without_flush(2, textsys_state_10);
		set_d3d_texture_stage_state_without_flush(2, 0xb, 2);
		set_d3d_texture_stage_state_without_flush(2, 1, 0x19);
		set_d3d_texture_stage_state_without_flush(2, 0x1a, 1);
		set_d3d_texture_stage_state_without_flush(2, 2, 2);
		set_d3d_texture_stage_state_without_flush(2, 3, 4);
		set_d3d_texture_stage_state_without_flush(2, 4, 3);
		set_d3d_texture_stage_state_without_flush(2, 6, 1);
		set_d3d_texture_stage_state_without_flush(3, 1, 1);
		set_d3d_texture_stage_state_without_flush(3, 4, 1);
		for (loop = 0; loop < NUMBER_OF_TEXTURE_HASHES; loop++)
			for (group = vps1_translucent_surfaces.groups[loop]; group; group = group->succ)
				vps1_render_translucent_buffered_group(group, colour_write_all, colour_write_rgb);
	}
	if (vps1_fading_textures.used)
	{
		set_d3d_render_state_without_flush(0xf, 0);
		set_d3d_render_state_without_flush(0x1b, 1);
		set_d3d_render_state_without_flush(0x13, 1);
		set_d3d_render_state_without_flush(0x14, 2);
		set_d3d_texture_stage_state_without_flush(0, 1, 3);
		set_d3d_texture_stage_state_without_flush(0, 3, 0);
		set_d3d_texture_stage_state_without_flush(0, 4, 3);
		set_d3d_texture_stage_state_without_flush(0, 6, 0);
		set_d3d_render_state_without_flush(0x94, 0);
		set_d3d_pipeline_type(2);
		set_pixel_shader(-1);
		set_vertex_shader(3);
		set_vertex_declaration(0);
		for (loop = 0; loop < NUMBER_OF_TEXTURE_HASHES; loop++)
			for (group = vps1_fading_textures.groups[loop]; group; group = group->succ)
				vps1_render_depth_only_buffered_surface_list(group->head);
		set_d3d_render_state_without_flush(0x1b, 1);
		set_d3d_render_state_without_flush(0x13, 5);
		set_d3d_render_state_without_flush(0x14, 6);
		set_d3d_texture_stage_state_without_flush(0, 1, 4);
		set_d3d_texture_stage_state_without_flush(0, 2, 2);
		set_d3d_texture_stage_state_without_flush(0, 3, 0);
		set_d3d_texture_stage_state_without_flush(0, 4, 4);
		set_d3d_texture_stage_state_without_flush(0, 5, 2);
		set_d3d_texture_stage_state_without_flush(0, 6, 0);
		set_d3d_texture_stage_state_without_flush(1, 1, 1);
		set_d3d_texture_stage_state_without_flush(1, 4, 1);
		for (loop = 0; loop < NUMBER_OF_TEXTURE_HASHES; loop++)
			for (group = vps1_fading_textures.groups[loop]; group; group = group->succ)
				vps1_render_fading_buffered_group(group, colour_write_all, colour_write_rgb);
		set_d3d_render_state_without_flush(0x1b, 1);
		set_d3d_render_state_without_flush(0x13, 2);
		set_d3d_render_state_without_flush(0x14, 2);
		set_d3d_texture_without_flush(0, textsys_state_10);
		set_d3d_texture_without_flush(1, textsys_state_10);
		set_d3d_texture_without_flush(2, current_object_3d_specular_texture ? current_object_3d_specular_texture : textsys_state_10);
		set_d3d_texture_stage_state_without_flush(0, 1, 2);
		set_d3d_texture_stage_state_without_flush(0, 2, 2);
		set_d3d_texture_stage_state_without_flush(0, 4, 2);
		set_d3d_texture_stage_state_without_flush(0, 5, 2);
		set_d3d_texture_stage_state_without_flush(1, 0xb, 1);
		set_d3d_texture_stage_state_without_flush(1, 1, 4);
		set_d3d_texture_stage_state_without_flush(1, 2, 0x20);
		set_d3d_texture_stage_state_without_flush(1, 3, 3);
		set_d3d_texture_stage_state_without_flush(1, 4, 4);
		set_d3d_texture_stage_state_without_flush(1, 5, 4);
		set_d3d_texture_stage_state_without_flush(1, 6, 3);
		set_d3d_texture_stage_state_without_flush(2, 0xb, 2);
		set_d3d_texture_stage_state_without_flush(2, 1, 0x19);
		set_d3d_texture_stage_state_without_flush(2, 0x1a, 1);
		set_d3d_texture_stage_state_without_flush(2, 2, 2);
		set_d3d_texture_stage_state_without_flush(2, 3, 4);
		set_d3d_texture_stage_state_without_flush(2, 4, 3);
		set_d3d_texture_stage_state_without_flush(2, 6, 1);
		set_d3d_texture_stage_state_without_flush(3, 1, 1);
		set_d3d_texture_stage_state_without_flush(3, 4, 1);
		for (loop = 0; loop < NUMBER_OF_TEXTURE_HASHES; loop++)
		{
			for (group = vps1_fading_textures.groups[loop]; group; group = group->succ)
				vps1_render_fading_reflection_buffered_group(group, colour_write_all, colour_write_rgb);
			vps1_fading_textures.groups[loop] = NULL;
		}
		set_d3d_render_state_without_flush(0x1b, 0);
	}
	set_d3d_texture(1, NULL);
	set_d3d_texture(2, NULL);
	object_3d_environment_light.ambient = ambient;
	object_3d_environment_light.diffuse = diffuse;
	object_3d_environment_light.direction = light_direction;
	texture_group_pool_1.number_of_groups = 0;
	set_d3d_render_state_without_flush(0xa8, 7);
}

// FUNCTION: 0x457550
void vps1_render_object_3d_buffered_shadows(TRANSLUCENT_SURFACE *surface)
{
	OBJECT_3D_GEOMETRY *geometry;
	VIEWPOINT world;
	TEXTURE_PROJECTOR *projector;
	int loop;
	VECTOR fog;
	VIEWPOINT bias;
	VIEWPOINT view;

	set_d3d_pipeline_type(2);
	set_pixel_shader(-1);
	fog.w = fog_colour.a / 255.0f;
	fog.x = -fog.w / (fog_end - fog_minimum);
	fog.y = fog_minimum * fog.w / (fog_end - fog_minimum) + 1.0f;
	fog.w = 1.0f - fog.w;
	memcpy(&vertex_shader_constants[SHADER_CONSTANTS_CAMERA_FOG], &fog, sizeof(VECTOR));
	set_vertex_shader_constants(SHADER_CONSTANTS_CAMERA_FOG, 1);
	set_d3d_render_state_without_flush(0x23, 0);
	set_d3d_render_state_without_flush(0x8c, 0);
	set_d3d_texture_stage_state_without_flush(0, 0xb, 0);
	set_d3d_texture_stage_state_without_flush(0, 0x18, 0x100);
	set_d3d_render_state_without_flush(0x13, 5);
	set_d3d_render_state_without_flush(0x14, 6);
	if (surface->slot->geometry->opaque.has_offset)
	{
		VIEWPOINT offset;

		set_4d_identity_matrix(&offset);
		offset.position.x = -visual_3d_vp->position.x;
		offset.position.y = -visual_3d_vp->position.y;
		offset.position.z = -visual_3d_vp->position.z;
		offset.position.w = 1.0f;
		multiply_4d_matrix_matrix(&world, &offset, &current_3d_viewing_matrix);
	}
	else
		multiply_4d_matrix_matrix(&world, &surface->slot->matrix, &current_3d_viewing_matrix);
	get_4d_transpose_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD], &world);
	multiply_4d_matrix_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_PROJECTION], &object_3d_projection_matrix, (VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD]);
	set_vertex_shader_constants(SHADER_CONSTANTS_PROJECTION, 4);
	set_vertex_shader_constants(SHADER_CONSTANTS_WORLD, 4);
	set_d3d_render_state_without_flush(0x88, surface->slot->object != NULL);
	view.xv.x = visual_3d_vp->xv.x;
	view.xv.y = visual_3d_vp->xv.y;
	view.xv.z = visual_3d_vp->xv.z;
	view.xv.w = 0.0f;
	view.yv.x = visual_3d_vp->yv.x;
	view.yv.y = visual_3d_vp->yv.y;
	view.yv.z = visual_3d_vp->yv.z;
	view.yv.w = 0.0f;
	view.zv.x = visual_3d_vp->zv.x;
	view.zv.y = visual_3d_vp->zv.y;
	view.zv.z = visual_3d_vp->zv.z;
	view.zv.w = 0.0f;
	view.position.x = 0.0f;
	view.position.y = 0.0f;
	view.position.z = 0.0f;
	view.position.w = 1.0f;
	bias.xv.x = 0.5f;
	bias.xv.y = 0.0f;
	bias.xv.z = 0.0f;
	bias.xv.w = 0.0f;
	bias.yv.x = 0.0f;
	bias.yv.y = -0.5f;
	bias.yv.z = 0.0f;
	bias.yv.w = 0.0f;
	bias.zv.x = 0.5f;
	bias.zv.y = 0.5f;
	bias.zv.z = 1.0f;
	bias.zv.w = 0.0f;
	bias.position.x = 0.0f;
	bias.position.y = 0.0f;
	bias.position.z = 0.0f;
	bias.position.w = 1.0f;
	geometry = get_object_3d_geometry_ptr(surface->geometry_id);
	switch (set_geometry_shader_buffers(geometry))
	{
		case VERTEX_SIZE_ONE_TEXTURE:
			set_vertex_declaration(3);
			break;
		case VERTEX_SIZE_TWO_TEXTURES:
			set_vertex_declaration(4);
			break;
		case VERTEX_SIZE_THREE_TEXTURES:
			set_vertex_declaration(5);
			break;
		default:
#line 859 "\modules5\3d\pc\3dr_vps1.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown vertex size for render_vs_object_3d_buffered_shadows");
	}
	for (projector = surface->projectors; projector; projector = projector->succ)
	{
		VIEWPOINT projected;
		VECTOR position;
		VIEWPOINT texture_matrix;
		VIEWPOINT relative;
		VIEWPOINT inverse;

		set_d3d_texture_stage_state_without_flush(0, 1, 3);
		set_d3d_texture_stage_state_without_flush(0, 3, 0);
		set_d3d_texture_stage_state_without_flush(0, 4, 4);
		set_d3d_texture_stage_state_without_flush(0, 5, 2);
		set_d3d_texture_stage_state_without_flush(0, 6, 0);
		set_d3d_texture_stage_state_without_flush(1, 1, 1);
		set_d3d_texture_stage_state_without_flush(1, 4, 1);
		memcpy(&projector_vp, &projector->vp, sizeof(VIEWPOINT));
		memcpy(&projector_projection_matrix, &projector->projection, sizeof(VIEWPOINT));
		get_4d_transpose_matrix(&inverse, &projector_vp);
		inverse.xv.w = 0.0f;
		inverse.yv.w = 0.0f;
		inverse.zv.w = 0.0f;
		inverse.position.x = 0.0f;
		inverse.position.y = 0.0f;
		inverse.position.z = 0.0f;
		inverse.position.w = 0.0f;
		position.x = visual_3d_vp->position.x - projector_vp.position.x;
		position.y = visual_3d_vp->position.y - projector_vp.position.y;
		position.z = visual_3d_vp->position.z - projector_vp.position.z;
		position.w = 0.0f;
		multiply_4d_transpose_matrix_vector(&position, &projector_vp, &position);
		multiply_4d_matrix_matrix(&relative, &view, &inverse);
		relative.position.x = position.x;
		relative.position.y = position.y;
		relative.position.z = position.z;
		relative.position.w = 0.0f;
		multiply_4d_matrix_transpose_matrix(&projected, &relative, &projector_projection_matrix);
		multiply_4d_matrix_matrix(&texture_matrix, &projected, &bias);
		get_4d_transpose_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_TEXTURE_MATRIX], &texture_matrix);
		set_vertex_shader_constants(SHADER_CONSTANTS_TEXTURE_MATRIX, 4);
		set_d3d_texture_without_flush(0, projector->texture);
		set_d3d_sampler_state_without_flush(0, 1, 3);
		set_d3d_sampler_state_without_flush(0, 2, 3);
		set_d3d_sampler_state_without_flush(0, 5, 2);
		set_d3d_sampler_state_without_flush(0, 6, 2);
		set_d3d_sampler_state_without_flush(0, 7, 0);
		set_vertex_shader(5);
		vertex_shader_constants[SHADER_CONSTANTS_COLOUR].x = 0.0f;
		vertex_shader_constants[SHADER_CONSTANTS_COLOUR].y = projector->colour.a * (1.0f / 255.0f);
		vertex_shader_constants[SHADER_CONSTANTS_COLOUR].z = 0.0f;
		vertex_shader_constants[SHADER_CONSTANTS_COLOUR].w = 0.0f;
		set_vertex_shader_constants(SHADER_CONSTANTS_COLOUR, 1);
		current_object_3d_surface = geometry->opaque.surfaces;
		for (loop = geometry->opaque.number_of_surfaces; loop > 0; loop--)
		{
			if (current_object_3d_surface->flags & SURFACE_RECEIVES_PROJECTION)
				draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
			current_object_3d_surface = get_object_3d_next_surface(current_object_3d_surface);
		}
	}
	set_d3d_texture_stage_state_without_flush(0, 0x18, 0);
}

// FUNCTION: 0x457b60
void vps1_render_prelit_buffered_surface_list(GEOMETRY_SURFACE *surface)
{
	VIEWPOINT world;

	while (surface)
	{
		int stage;

		current_object_3d_intensity = surface->slot->brightness;
		current_object_3d_surface_translucency = surface->slot->alpha;
		current_object_3d_surface = surface->surface;
		read_object_3d_surface_header(current_object_3d_surface);
		object_3d_environment_light.ambient = surface->slot->ambient;
		object_3d_environment_light.diffuse = surface->slot->diffuse;
		object_3d_environment_light.direction = surface->slot->light_direction;
		set_d3d_pipeline_type(2);
		set_pixel_shader(-1);
		set_object_3d_texture_transforms(surface->slot->instance_database, 0);
		if (surface->slot->geometry->opaque.has_bones)
			set_shader_bone_constants(surface->slot->instance_database);
		switch (set_geometry_shader_buffers(surface->slot->geometry))
		{
			case VERTEX_SIZE_ONE_TEXTURE:
				set_vertex_declaration(3);
				if (current_object_3d_surface->flags & SURFACE_TEXTURE_TRANSFORM)
					set_vertex_shader(8);
				else
					set_vertex_shader(7);
				break;
			case VERTEX_SIZE_TWO_TEXTURES:
				set_vertex_shader(9);
				set_vertex_declaration(4);
				break;
			case VERTEX_SIZE_THREE_TEXTURES:
				set_vertex_declaration(5);
				if (!(current_object_3d_surface->flags & SURFACE_SECOND_TEXTURE) && current_object_3d_surface->flags & SURFACE_THIRD_TEXTURE)
					set_vertex_shader(0xb);
				else
					set_vertex_shader(0xa);
				break;
			case VERTEX_SIZE_SKINNED:
				set_vertex_declaration(8);
				if (current_object_3d_surface->flags & SURFACE_TEXTURE_TRANSFORM)
					set_vertex_shader(0x12);
				else
					set_vertex_shader(0x11);
				break;
			default:
#line 1098 "\modules5\3d\pc\3dr_vps1.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unknown vertex size for render_prelit_buffered_surface_list");
		}
		stage = 0;
		if (current_object_3d_surface->texture != NO_TEXTURE)
			current_object_3d_texture = surface->slot->database->textures[current_object_3d_surface->texture];
		else
			current_object_3d_texture = textsys_state_11;
		set_d3d_texture_without_flush(stage, current_object_3d_texture);
		set_d3d_texture_stage_state_without_flush(stage, 1, 4);
		set_d3d_texture_stage_state_without_flush(stage, 2, 2);
		set_d3d_texture_stage_state_without_flush(stage, 3, 0);
		set_d3d_texture_stage_state_without_flush(stage, 4, 2);
		set_d3d_texture_stage_state_without_flush(stage, 5, 2);
		stage++;
		if (current_object_3d_surface->flags & SURFACE_SECOND_TEXTURE)
		{
			set_d3d_texture_without_flush(stage, surface->slot->database->textures[current_object_3d_surface_dark_texture.index]);
			set_d3d_texture_stage_state_without_flush(stage, 1, 0xa);
			set_d3d_texture_stage_state_without_flush(stage, 2, 1);
			set_d3d_texture_stage_state_without_flush(stage, 3, 2);
			set_d3d_texture_stage_state_without_flush(stage, 4, 2);
			set_d3d_texture_stage_state_without_flush(stage, 5, 1);
			set_d3d_sampler_state_without_flush(stage, 1, 1);
			set_d3d_sampler_state_without_flush(stage, 2, 1);
			stage++;
		}
		if (current_object_3d_surface->flags & SURFACE_THIRD_TEXTURE)
		{
			set_d3d_texture_without_flush(stage, surface->slot->database->textures[current_object_3d_surface_shadow_texture.index]);
			set_d3d_texture_stage_state_without_flush(stage, 1, 0xd);
			set_d3d_texture_stage_state_without_flush(stage, 2, 2);
			set_d3d_texture_stage_state_without_flush(stage, 3, 1);
			set_d3d_texture_stage_state_without_flush(stage, 4, 2);
			set_d3d_texture_stage_state_without_flush(stage, 5, 1);
			set_d3d_sampler_state_without_flush(stage, 7, 0);
			stage++;
		}
		set_d3d_texture_stage_state_without_flush(stage, 1, 1);
		set_d3d_texture_stage_state_without_flush(stage, 4, 1);
		set_d3d_render_state_without_flush(0x88, surface->slot->object != NULL);
		if (surface->slot->geometry->opaque.has_offset)
		{
			VIEWPOINT view;

			set_4d_identity_matrix(&view);
			view.position.x = -visual_3d_vp->position.x;
			view.position.y = -visual_3d_vp->position.y;
			view.position.z = -visual_3d_vp->position.z;
			view.position.w = 1.0f;
			multiply_4d_matrix_matrix(&world, &view, &current_3d_viewing_matrix);
			get_4d_transpose_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD], &world);
			multiply_4d_matrix_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_PROJECTION], &object_3d_projection_matrix, (VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD]);
			set_vertex_shader_constants(SHADER_CONSTANTS_PROJECTION, 4);
			set_vertex_shader_constants(SHADER_CONSTANTS_WORLD, 4);
		}
		else
		{
			multiply_4d_matrix_matrix(&world, &surface->slot->matrix, &current_3d_viewing_matrix);
			get_4d_transpose_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD], &world);
			multiply_4d_matrix_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_PROJECTION], &object_3d_projection_matrix, (VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD]);
			set_vertex_shader_constants(SHADER_CONSTANTS_PROJECTION, 4);
			set_vertex_shader_constants(SHADER_CONSTANTS_WORLD, 4);
		}
		set_object_3d_culling_reversed(!surface->slot->instance_database->mirrored);
		draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
		surface = surface->succ;
	}
}

// FUNCTION: 0x458030
void vps1_render_prelit_reflective_reflection_buffered_surface_list(GEOMETRY_SURFACE *surface)
{
	set_d3d_pipeline_type(2);
	set_pixel_shader(-1);
	while (surface)
	{
		int vertex_size;

		vertex_size = set_geometry_shader_buffers(surface->slot->geometry);
		set_vertex_shader(0xc);
		switch (vertex_size)
		{
			case VERTEX_SIZE_ONE_TEXTURE:
				set_vertex_declaration(3);
				break;
			case VERTEX_SIZE_TWO_TEXTURES:
				set_vertex_declaration(4);
				break;
			case VERTEX_SIZE_THREE_TEXTURES:
				set_vertex_declaration(5);
				break;
			default:
#line 1289 "\modules5\3d\pc\3dr_vps1.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unknown vertex size for render_prelit_reflective_reflection_buffered_surface_list");
		}
		current_object_3d_surface = surface->surface;
		read_object_3d_surface_header(current_object_3d_surface);
		set_d3d_render_state_without_flush(0x88, surface->slot->object != NULL);
		if (surface->slot->geometry->opaque.has_offset)
		{
			VIEWPOINT view;
			VIEWPOINT world;

			set_4d_identity_matrix(&view);
			view.position.x = -visual_3d_vp->position.x;
			view.position.y = -visual_3d_vp->position.y;
			view.position.z = -visual_3d_vp->position.z;
			view.position.w = 1.0f;
			multiply_4d_matrix_matrix(&world, &view, &current_3d_viewing_matrix);
			get_4d_transpose_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD], &world);
			multiply_4d_matrix_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_PROJECTION], &object_3d_projection_matrix, (VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD]);
			set_vertex_shader_constants(SHADER_CONSTANTS_PROJECTION, 4);
			set_vertex_shader_constants(SHADER_CONSTANTS_WORLD, 4);
		}
		else
		{
			VIEWPOINT world;

			multiply_4d_matrix_matrix(&world, &surface->slot->matrix, &current_3d_viewing_matrix);
			get_4d_transpose_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD], &world);
			multiply_4d_matrix_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_PROJECTION], &object_3d_projection_matrix, (VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD]);
			set_vertex_shader_constants(SHADER_CONSTANTS_PROJECTION, 4);
			set_vertex_shader_constants(SHADER_CONSTANTS_WORLD, 4);
		}
		set_object_3d_culling_reversed(!surface->slot->instance_database->mirrored);
		draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
		surface = surface->succ;
	}
}

// FUNCTION: 0x458200
void vps1_render_prelit_specular_buffered_surface_list(GEOMETRY_SURFACE *surface)
{
	VIEWPOINT world;

	set_d3d_pipeline_type(2);
	set_pixel_shader(-1);
	while (surface)
	{
		VIEWPOINT view;

		current_object_3d_intensity = surface->slot->brightness;
		current_object_3d_surface_translucency = surface->slot->alpha;
		current_object_3d_surface = surface->surface;
		read_object_3d_surface_header(current_object_3d_surface);
		object_3d_environment_light.ambient = surface->slot->ambient;
		object_3d_environment_light.diffuse = surface->slot->diffuse;
		object_3d_environment_light.direction = surface->slot->light_direction;
		set_vertex_shader(0xd);
		switch (set_geometry_shader_buffers(surface->slot->geometry))
		{
			case VERTEX_SIZE_ONE_TEXTURE:
				set_vertex_declaration(3);
				break;
			case VERTEX_SIZE_TWO_TEXTURES:
				set_vertex_declaration(4);
				break;
			case VERTEX_SIZE_THREE_TEXTURES:
				set_vertex_declaration(5);
				break;
			default:
#line 1410 "\modules5\3d\pc\3dr_vps1.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unknown vertex size for render_prelit_specular_buffered_surface_list");
		}
		if (surface->slot->geometry->opaque.has_offset)
		{
			set_4d_identity_matrix(&view);
			view.position.x = -visual_3d_vp->position.x;
			view.position.y = -visual_3d_vp->position.y;
			view.position.z = -visual_3d_vp->position.z;
			view.position.w = 1.0f;
			multiply_4d_matrix_matrix(&world, &view, &current_3d_viewing_matrix);
			get_4d_transpose_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD], &world);
			multiply_4d_matrix_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_PROJECTION], &object_3d_projection_matrix, (VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD]);
			set_vertex_shader_constants(SHADER_CONSTANTS_PROJECTION, 4);
			set_vertex_shader_constants(SHADER_CONSTANTS_WORLD, 4);
		}
		else
		{
			multiply_4d_matrix_matrix(&world, &surface->slot->matrix, &current_3d_viewing_matrix);
			get_4d_transpose_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD], &world);
			multiply_4d_matrix_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_PROJECTION], &object_3d_projection_matrix, (VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD]);
			set_vertex_shader_constants(SHADER_CONSTANTS_PROJECTION, 4);
			set_vertex_shader_constants(SHADER_CONSTANTS_WORLD, 4);
		}
		set_d3d_render_state_without_flush(0x88, surface->slot->object != NULL);
		draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
		surface = surface->succ;
	}
}

/* source uncertain: the local value for a render state */
// FUNCTION: 0x458400
void vps1_render_translucent_buffered_group(TEXTURE_GROUP *group, int colour_write_all, int colour_write_rgb)
{
	GEOMETRY_SURFACE *surface;

	for (surface = group->head; surface; surface = surface->succ)
	{
		VIEWPOINT world;
		RGB_COLOUR colour;

		current_object_3d_intensity = surface->slot->brightness;
		current_object_3d_surface_translucency = surface->slot->alpha;
		set_geometry_shader_buffers(surface->slot->geometry);
		current_object_3d_surface = surface->surface;
		read_object_3d_surface_header(current_object_3d_surface);
		if (current_object_3d_surface->texture != NO_TEXTURE)
		{
			current_object_3d_texture = group->texture;
			set_d3d_texture_without_flush(0, current_object_3d_texture);
			set_d3d_texture_stage_state_without_flush(0, 1, 4);
			set_d3d_texture_stage_state_without_flush(0, 4, 4);
		}
		else
		{
			set_d3d_texture_stage_state_without_flush(0, 1, 3);
			set_d3d_texture_stage_state_without_flush(0, 4, 3);
		}
		if (surface->slot->geometry->opaque.has_offset)
		{
			VIEWPOINT view;

			set_4d_identity_matrix(&view);
			view.position.x = -visual_3d_vp->position.x;
			view.position.y = -visual_3d_vp->position.y;
			view.position.z = -visual_3d_vp->position.z;
			view.position.w = 1.0f;
			multiply_4d_matrix_matrix(&world, &view, &current_3d_viewing_matrix);
		}
		else
			multiply_4d_matrix_matrix(&world, &surface->slot->matrix, &current_3d_viewing_matrix);
		get_4d_transpose_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD], &world);
		multiply_4d_matrix_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_PROJECTION], &object_3d_projection_matrix, (VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD]);
		set_vertex_shader_constants(SHADER_CONSTANTS_PROJECTION, 4);
		set_vertex_shader_constants(SHADER_CONSTANTS_WORLD, 4);
		object_3d_environment_light.ambient = surface->slot->ambient;
		object_3d_environment_light.diffuse = surface->slot->diffuse;
		object_3d_environment_light.direction = surface->slot->light_direction;
		vertex_shader_constants[SHADER_CONSTANTS_DIFFUSE] = object_3d_environment_light.diffuse;
		vertex_shader_constants[SHADER_CONSTANTS_DIFFUSE].w = 0.0f;
		vertex_shader_constants[SHADER_CONSTANTS_AMBIENT] = object_3d_environment_light.ambient;
		vertex_shader_constants[SHADER_CONSTANTS_AMBIENT].w = 1.0f;
		multiply_3d_transpose_matrix_vector(&vertex_shader_constants[SHADER_CONSTANTS_LIGHT_DIRECTION], &surface->slot->matrix, &object_3d_environment_light.direction);
		vertex_shader_constants[SHADER_CONSTANTS_LIGHT_DIRECTION].w = 1.0f;
		multiply_3d_transpose_matrix_vector(&vertex_shader_constants[SHADER_CONSTANTS_EYE_POSITION], &surface->slot->matrix, &surface->slot->matrix.position);
		vertex_shader_constants[SHADER_CONSTANTS_EYE_POSITION].w = 1.0f;
		set_shader_colour_constants();
		set_shader_reflection_constants();
		if (surface->slot->geometry->opaque.has_bones)
			set_shader_bone_constants(surface->slot->instance_database);
		if (current_object_3d_surface->flags & SURFACE_SPECULAR)
			set_shader_specular_constants();
		else
		{
			vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].x = 0.0f;
			vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].y = 0.0f;
			vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].z = 0.0f;
			vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].w = 1.0f;
		}
		colour.r = (int)(vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].x * 255.0f);
		colour.g = (int)(vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].y * 255.0f);
		colour.b = (int)(vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].z * 255.0f);
		colour.a = colour.g;
		set_d3d_render_state_without_flush(0x3c, *(unsigned long *)&colour);
		set_vertex_shader_constants(SHADER_CONSTANTS_DIFFUSE, 1);
		set_vertex_shader_constants(SHADER_CONSTANTS_LIGHT_DIRECTION, 1);
		set_vertex_shader_constants(SHADER_CONSTANTS_EYE_POSITION, 1);
		set_vertex_shader_constants(SHADER_CONSTANTS_COLOUR, 1);
		set_vertex_shader_constants(SHADER_CONSTANTS_COLOUR + 1, 1);
		set_vertex_shader_constants(SHADER_CONSTANTS_AMBIENT, 1);
		set_vertex_shader_constants(SHADER_CONSTANTS_SPECULAR, 1);
		{
			int value = 0x88;

			set_d3d_render_state_without_flush(value, surface->slot->object != NULL);
		}
		set_d3d_pipeline_type(2);
		set_pixel_shader(-1);
		if (surface->slot->geometry->opaque.has_bones)
		{
			set_d3d_texture_stage_state_without_flush(1, 1, 1);
			set_d3d_texture_stage_state_without_flush(1, 4, 1);
			set_vertex_shader(0xf);
			set_vertex_declaration(7);
			set_d3d_render_state_without_flush(0xa8, colour_write_rgb);
		}
		else
		{
			set_vertex_declaration(0);
			if (current_object_3d_surface->flags & SURFACE_LUMINOUS || current_object_3d_surface->flags & SURFACE_BLEND)
			{
				set_d3d_texture_stage_state_without_flush(1, 1, 1);
				set_d3d_texture_stage_state_without_flush(1, 4, 1);
				set_vertex_shader(3);
				set_d3d_render_state_without_flush(0xf, 1);
				set_d3d_render_state_without_flush(0xa8, colour_write_rgb);
			}
			else if (current_object_3d_surface->flags & SURFACE_SPECULAR || current_object_3d_surface->flags & SURFACE_REFLECTIVE)
			{
				set_d3d_texture_stage_state_without_flush(1, 1, 0x19);
				set_d3d_texture_stage_state_without_flush(1, 4, 4);
				set_vertex_shader(1);
				set_d3d_render_state_without_flush(0xf, 0);
				set_d3d_render_state_without_flush(0xa8, colour_write_all);
			}
			else
			{
				set_d3d_texture_stage_state_without_flush(1, 1, 1);
				set_d3d_texture_stage_state_without_flush(1, 4, 1);
				set_vertex_shader(0);
				set_d3d_render_state_without_flush(0xf, 1);
				set_d3d_render_state_without_flush(0xa8, colour_write_rgb);
			}
		}
		set_object_3d_culling_reversed(!surface->slot->instance_database->mirrored);
		draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
	}
}

// FUNCTION: 0x4588d0
void vps1_render_depth_only_buffered_surface_list(GEOMETRY_SURFACE *surface)
{
	while (surface)
	{
		VIEWPOINT world;

		set_geometry_shader_buffers(surface->slot->geometry);
		current_object_3d_surface = surface->surface;
		multiply_4d_matrix_matrix(&world, &surface->slot->matrix, &current_3d_viewing_matrix);
		get_4d_transpose_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD], &world);
		multiply_4d_matrix_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_PROJECTION], &object_3d_projection_matrix, (VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD]);
		set_vertex_shader_constants(SHADER_CONSTANTS_PROJECTION, 4);
		set_vertex_shader_constants(SHADER_CONSTANTS_WORLD, 4);
		set_d3d_render_state_without_flush(0x88, surface->slot->object != NULL);
		set_object_3d_culling_reversed(!surface->slot->instance_database->mirrored);
		draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
		surface = surface->succ;
	}
}

// FUNCTION: 0x4589c0
void vps1_render_fading_buffered_group(TEXTURE_GROUP *group, int colour_write_all, int colour_write_rgb)
{
	GEOMETRY_SURFACE *surface;

	for (surface = group->head; surface; surface = surface->succ)
	{
		RGB_COLOUR colour;
		VIEWPOINT world;

		current_object_3d_intensity = surface->slot->brightness;
		current_object_3d_surface_translucency = surface->slot->alpha;
		set_geometry_shader_buffers(surface->slot->geometry);
		current_object_3d_surface = surface->surface;
		read_object_3d_surface_header(current_object_3d_surface);
		if (current_object_3d_surface->texture != NO_TEXTURE)
		{
			current_object_3d_texture = group->texture;
			set_d3d_texture_without_flush(0, current_object_3d_texture);
			set_d3d_texture_stage_state_without_flush(0, 1, 4);
			set_d3d_texture_stage_state_without_flush(0, 4, 4);
		}
		else
		{
			set_d3d_texture_stage_state_without_flush(0, 1, 3);
			set_d3d_texture_stage_state_without_flush(0, 4, 3);
		}
		if (surface->slot->geometry->opaque.has_offset)
		{
			VIEWPOINT view;

			set_4d_identity_matrix(&view);
			view.position.x = -visual_3d_vp->position.x;
			view.position.y = -visual_3d_vp->position.y;
			view.position.z = -visual_3d_vp->position.z;
			view.position.w = 1.0f;
			multiply_4d_matrix_matrix(&world, &view, &current_3d_viewing_matrix);
		}
		else
			multiply_4d_matrix_matrix(&world, &surface->slot->matrix, &current_3d_viewing_matrix);
		get_4d_transpose_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD], &world);
		multiply_4d_matrix_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_PROJECTION], &object_3d_projection_matrix, (VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD]);
		set_vertex_shader_constants(SHADER_CONSTANTS_PROJECTION, 4);
		set_vertex_shader_constants(SHADER_CONSTANTS_WORLD, 4);
		object_3d_environment_light.ambient = surface->slot->ambient;
		object_3d_environment_light.diffuse = surface->slot->diffuse;
		object_3d_environment_light.direction = surface->slot->light_direction;
		vertex_shader_constants[SHADER_CONSTANTS_DIFFUSE] = object_3d_environment_light.diffuse;
		vertex_shader_constants[SHADER_CONSTANTS_DIFFUSE].w = 0.0f;
		vertex_shader_constants[SHADER_CONSTANTS_AMBIENT] = object_3d_environment_light.ambient;
		vertex_shader_constants[SHADER_CONSTANTS_AMBIENT].w = 1.0f;
		multiply_3d_transpose_matrix_vector(&vertex_shader_constants[SHADER_CONSTANTS_LIGHT_DIRECTION], &surface->slot->matrix, &object_3d_environment_light.direction);
		vertex_shader_constants[SHADER_CONSTANTS_LIGHT_DIRECTION].w = 1.0f;
		multiply_3d_transpose_matrix_vector(&vertex_shader_constants[SHADER_CONSTANTS_EYE_POSITION], &surface->slot->matrix, &surface->slot->matrix.position);
		vertex_shader_constants[SHADER_CONSTANTS_EYE_POSITION].w = 1.0f;
		set_vertex_shader_constants(SHADER_CONSTANTS_DIFFUSE, 1);
		set_vertex_shader_constants(SHADER_CONSTANTS_AMBIENT, 1);
		set_vertex_shader_constants(SHADER_CONSTANTS_LIGHT_DIRECTION, 1);
		set_vertex_shader_constants(SHADER_CONSTANTS_EYE_POSITION, 1);
		set_shader_colour_constants();
		set_shader_reflection_constants();
		if (surface->slot->geometry->opaque.has_bones)
			set_shader_bone_constants(surface->slot->instance_database);
		if (current_object_3d_surface->flags & SURFACE_SPECULAR)
			set_shader_specular_constants();
		else
		{
			vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].x = 0.0f;
			vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].y = 0.0f;
			vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].z = 0.0f;
			vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].w = 1.0f;
		}
		colour.r = (int)(vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].x * 255.0f);
		colour.g = (int)(vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].y * 255.0f);
		colour.b = (int)(vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].z * 255.0f);
		colour.a = colour.g;
		set_d3d_render_state_without_flush(0x3c, *(unsigned long *)&colour);
		set_vertex_shader_constants(SHADER_CONSTANTS_COLOUR, 4);
		set_d3d_render_state_without_flush(0x88, surface->slot->object != NULL);
		set_d3d_pipeline_type(2);
		set_pixel_shader(-1);
		if (surface->slot->geometry->opaque.has_bones)
		{
			set_vertex_shader(0xf);
			set_vertex_declaration(7);
			set_d3d_render_state_without_flush(0xa8, colour_write_rgb);
		}
		else
		{
			set_vertex_declaration(0);
			if (current_object_3d_surface->flags & SURFACE_LUMINOUS || current_object_3d_surface->flags & SURFACE_BLEND)
				set_vertex_shader(3);
			else
				set_vertex_shader(0);
		}
		set_d3d_render_state_without_flush(0xa8, colour_write_rgb);
		set_object_3d_culling_reversed(!surface->slot->instance_database->mirrored);
		draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
	}
}

// FUNCTION: 0x458db0
void vps1_render_fading_reflection_buffered_group(TEXTURE_GROUP *group, int colour_write_all, int colour_write_rgb)
{
	GEOMETRY_SURFACE *surface;

	for (surface = group->head; surface; surface = surface->succ)
	{
		VIEWPOINT world;
		RGB_COLOUR colour;

		current_object_3d_intensity = surface->slot->brightness;
		current_object_3d_surface_translucency = surface->slot->alpha;
		set_geometry_shader_buffers(surface->slot->geometry);
		current_object_3d_surface = surface->surface;
		read_object_3d_surface_header(current_object_3d_surface);
		if (surface->slot->geometry->opaque.has_offset)
		{
			VIEWPOINT view;

			set_4d_identity_matrix(&view);
			view.position.x = -visual_3d_vp->position.x;
			view.position.y = -visual_3d_vp->position.y;
			view.position.z = -visual_3d_vp->position.z;
			view.position.w = 1.0f;
			multiply_4d_matrix_matrix(&world, &view, &current_3d_viewing_matrix);
			get_4d_transpose_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD], &world);
			multiply_4d_matrix_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_PROJECTION], &object_3d_projection_matrix, (VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD]);
			set_vertex_shader_constants(SHADER_CONSTANTS_PROJECTION, 4);
			set_vertex_shader_constants(SHADER_CONSTANTS_WORLD, 4);
		}
		else
		{
			multiply_4d_matrix_matrix(&world, &surface->slot->matrix, &current_3d_viewing_matrix);
			get_4d_transpose_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD], &world);
			multiply_4d_matrix_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_PROJECTION], &object_3d_projection_matrix, (VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD]);
			set_vertex_shader_constants(SHADER_CONSTANTS_PROJECTION, 4);
			set_vertex_shader_constants(SHADER_CONSTANTS_WORLD, 4);
		}
		object_3d_environment_light.ambient = surface->slot->ambient;
		object_3d_environment_light.diffuse = surface->slot->diffuse;
		object_3d_environment_light.direction = surface->slot->light_direction;
		vertex_shader_constants[SHADER_CONSTANTS_DIFFUSE] = object_3d_environment_light.diffuse;
		vertex_shader_constants[SHADER_CONSTANTS_DIFFUSE].w = 0.0f;
		vertex_shader_constants[SHADER_CONSTANTS_AMBIENT] = object_3d_environment_light.ambient;
		vertex_shader_constants[SHADER_CONSTANTS_AMBIENT].w = 1.0f;
		multiply_3d_transpose_matrix_vector(&vertex_shader_constants[SHADER_CONSTANTS_LIGHT_DIRECTION], &surface->slot->matrix, &object_3d_environment_light.direction);
		vertex_shader_constants[SHADER_CONSTANTS_LIGHT_DIRECTION].w = 1.0f;
		multiply_3d_transpose_matrix_vector(&vertex_shader_constants[SHADER_CONSTANTS_EYE_POSITION], &surface->slot->matrix, &surface->slot->matrix.position);
		vertex_shader_constants[SHADER_CONSTANTS_EYE_POSITION].w = 1.0f;
		set_vertex_shader_constants(SHADER_CONSTANTS_DIFFUSE, 1);
		set_vertex_shader_constants(SHADER_CONSTANTS_AMBIENT, 1);
		set_vertex_shader_constants(SHADER_CONSTANTS_LIGHT_DIRECTION, 1);
		set_vertex_shader_constants(SHADER_CONSTANTS_EYE_POSITION, 1);
		set_shader_colour_constants();
		set_shader_reflection_constants();
		if (surface->slot->geometry->opaque.has_bones)
			set_shader_bone_constants(surface->slot->instance_database);
		if (current_object_3d_surface->flags & SURFACE_SPECULAR)
			set_shader_specular_constants();
		else
		{
			vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].x = 0.0f;
			vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].y = 0.0f;
			vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].z = 0.0f;
			vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].w = 1.0f;
		}
		colour.r = (int)(vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].x * 255.0f);
		colour.g = (int)(vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].y * 255.0f);
		colour.b = (int)(vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].z * 255.0f);
		colour.a = colour.g;
		set_d3d_render_state_without_flush(0x3c, *(unsigned long *)&colour);
		set_vertex_shader_constants(SHADER_CONSTANTS_COLOUR, 4);
		set_d3d_render_state_without_flush(0x88, surface->slot->object != NULL);
		set_d3d_pipeline_type(2);
		set_pixel_shader(-1);
		if (surface->slot->geometry->opaque.has_bones)
			continue;
		if (current_object_3d_surface->flags & SURFACE_LUMINOUS || current_object_3d_surface->flags & SURFACE_BLEND)
			continue;
		if (current_object_3d_surface->flags & SURFACE_SPECULAR || current_object_3d_surface->flags & SURFACE_REFLECTIVE)
		{
			set_d3d_texture_stage_state_without_flush(1, 1, 0x19);
			set_d3d_texture_stage_state_without_flush(1, 4, 4);
			set_d3d_render_state_without_flush(0xf, 0);
			set_d3d_render_state_without_flush(0xa8, colour_write_all);
			set_vertex_shader(1);
			set_vertex_declaration(0);
			set_object_3d_culling_reversed(!surface->slot->instance_database->mirrored);
			draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
		}
	}
}

// FUNCTION: 0x459150
void vps1_draw_object(OBJECT_3D_INSTANCE *instance, VIEWPOINT *matrix, OBJECT_3D_DATABASE *instance_database)
{
	OBJECT_3D_SURFACE *succ;
	OBJECT_3D_GEOMETRY *geometry;
	int loop;
	OBJECT_3D_DATABASE *database;
	VIEWPOINT world;
	int pass;
	VECTOR fog;
	OBJECT_3D_SURFACES *surfaces;

	database = get_object_3d_database(instance->id);
	geometry = get_object_3d_geometry_ptr(instance->id);
	fog.w = fog_colour.a / 255.0f;
	fog.x = -fog.w / (fog_end - fog_minimum);
	fog.y = fog_minimum * fog.w / (fog_end - fog_minimum) + 1.0f;
	fog.w = 1.0f - fog.w;
	memcpy(&vertex_shader_constants[SHADER_CONSTANTS_CAMERA_FOG], &fog, sizeof(VECTOR));
	set_vertex_shader_constants(SHADER_CONSTANTS_CAMERA_FOG, 1);
	set_d3d_render_state_without_flush(0x23, 0);
	set_d3d_render_state_without_flush(0x8c, 3);
	if (!geometry->opaque.has_colours)
	{
		VIEWPOINT world;
		int reflective;
		int specular;

		set_geometry_shader_buffers(geometry);
		multiply_4d_matrix_matrix(&world, matrix, &current_3d_viewing_matrix);
		get_4d_transpose_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD], &world);
		multiply_4d_matrix_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_PROJECTION], &object_3d_projection_matrix, (VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD]);
		set_vertex_shader_constants(SHADER_CONSTANTS_PROJECTION, 4);
		set_vertex_shader_constants(SHADER_CONSTANTS_WORLD, 4);
		vertex_shader_constants[SHADER_CONSTANTS_DIFFUSE] = object_3d_environment_light.diffuse;
		vertex_shader_constants[SHADER_CONSTANTS_DIFFUSE].w = 0.0f;
		set_vertex_shader_constants(SHADER_CONSTANTS_DIFFUSE, 1);
		vertex_shader_constants[SHADER_CONSTANTS_AMBIENT] = object_3d_environment_light.ambient;
		vertex_shader_constants[SHADER_CONSTANTS_AMBIENT].w = 1.0f;
		set_vertex_shader_constants(SHADER_CONSTANTS_AMBIENT, 1);
		multiply_3d_transpose_matrix_vector(&vertex_shader_constants[SHADER_CONSTANTS_LIGHT_DIRECTION], matrix, &object_3d_environment_light.direction);
		vertex_shader_constants[SHADER_CONSTANTS_LIGHT_DIRECTION].w = 1.0f;
		set_vertex_shader_constants(SHADER_CONSTANTS_LIGHT_DIRECTION, 1);
		multiply_3d_transpose_matrix_vector(&vertex_shader_constants[SHADER_CONSTANTS_EYE_POSITION], matrix, &matrix->position);
		vertex_shader_constants[SHADER_CONSTANTS_EYE_POSITION].w = 1.0f;
		set_vertex_shader_constants(SHADER_CONSTANTS_EYE_POSITION, 1);
		specular = 0;
		reflective = 0;
		if (instance_database->has_opaque_surfaces && object_3d_fading)
			pass = 0;
		else
			pass = 1;
		for (; pass < 2; pass++)
		{

			if (pass == 0)
				surfaces = &geometry->opaque;
			else
				surfaces = &geometry->translucent;
			current_object_3d_surface = surfaces->surfaces;
			set_d3d_texture_stage_state_without_flush(0, 1, 4);
			set_d3d_texture_stage_state_without_flush(0, 2, 2);
			set_d3d_texture_stage_state_without_flush(0, 3, 0);
			set_d3d_texture_stage_state_without_flush(0, 4, 4);
			set_d3d_texture_stage_state_without_flush(0, 5, 2);
			set_d3d_texture_stage_state_without_flush(0, 6, 0);
			set_d3d_texture_stage_state_without_flush(1, 1, 1);
			set_d3d_texture_stage_state_without_flush(1, 4, 1);
			for (loop = surfaces->number_of_surfaces; loop > 0; loop--)
			{
				succ = read_object_3d_surface_header(current_object_3d_surface);
				if (geometry->translucent.has_bones)
					set_shader_bone_constants(instance_database);
				set_object_3d_texture_transforms(instance_database, 0);
				if (current_object_3d_surface->flags & SURFACE_BLEND)
				{
					set_d3d_render_state_without_flush(0x13, 2);
					set_d3d_render_state_without_flush(0x14, 2);
					set_d3d_render_state_without_flush(0x22, *(unsigned long *)&sys_col_black);
				}
				else
				{
					set_d3d_render_state_without_flush(0x13, 5);
					set_d3d_render_state_without_flush(0x14, 6);
					set_d3d_render_state_without_flush(0x22, *(unsigned long *)&fog_colour);
				}
				if (current_object_3d_surface->texture != NO_TEXTURE)
					current_object_3d_texture = database->textures[current_object_3d_surface->texture];
				else
					current_object_3d_texture = textsys_state_11;
				set_d3d_texture_without_flush(0, current_object_3d_texture);
				vertex_shader_constants[SHADER_CONSTANTS_AMBIENT] = object_3d_environment_light.ambient;
				vertex_shader_constants[SHADER_CONSTANTS_AMBIENT].w = 1.0f;
				set_shader_colour_constants();
				if (current_object_3d_surface->flags & SURFACE_REFLECTIVE)
					reflective = 1;
				if (current_object_3d_surface->flags & SURFACE_SPECULAR)
					specular = 1;
				set_vertex_shader_constants(SHADER_CONSTANTS_COLOUR, 1);
				set_vertex_shader_constants(SHADER_CONSTANTS_AMBIENT, 1);
				set_d3d_pipeline_type(2);
				set_pixel_shader(-1);
				set_vertex_declaration(0);
				if (current_object_3d_surface->flags & SURFACE_TEXTURE_TRANSFORM)
				{
					set_object_3d_texture_transforms(instance_database, 0);
					if (current_object_3d_surface->flags & SURFACE_LUMINOUS || current_object_3d_surface->flags & SURFACE_BLEND)
						set_vertex_shader(0x14);
					else
						set_vertex_shader(0x13);
				}
				else if (current_object_3d_surface->flags & SURFACE_LUMINOUS || current_object_3d_surface->flags & SURFACE_BLEND)
				{
					if (geometry->opaque.has_bones)
						set_vertex_shader(0x10);
					else
						set_vertex_shader(3);
				}
				else
				{
					if (geometry->opaque.has_bones)
						set_vertex_shader(0xf);
					else
						set_vertex_shader(0);
				}
				draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
				current_object_3d_surface = succ;
			}
			set_d3d_texture_stage_state_without_flush(0, 0x18, 0);
			if (specular || (reflective && environment_maps_allowed && current_object_3d_specular_texture))
			{
				set_d3d_render_state_without_flush(0x13, 2);
				set_d3d_render_state_without_flush(0x14, 2);
				set_d3d_render_state_without_flush(0x22, *(unsigned long *)&sys_col_black);
				set_d3d_pipeline_type(2);
				set_vertex_shader(2);
				set_vertex_declaration(0);
				set_pixel_shader(-1);
				set_d3d_texture_stage_state_without_flush(0, 1, 4);
				set_d3d_texture_stage_state_without_flush(0, 2, 0x20);
				set_d3d_texture_stage_state_without_flush(0, 3, 3);
				set_d3d_texture_stage_state_without_flush(0, 4, 4);
				set_d3d_texture_stage_state_without_flush(0, 5, 4);
				set_d3d_texture_stage_state_without_flush(0, 6, 3);
				set_d3d_texture_stage_state_without_flush(1, 1, 0x19);
				set_d3d_texture_stage_state_without_flush(1, 0x1a, 1);
				set_d3d_texture_stage_state_without_flush(1, 2, 2);
				set_d3d_texture_stage_state_without_flush(1, 3, 4);
				set_d3d_texture_stage_state_without_flush(1, 4, 3);
				set_d3d_texture_stage_state_without_flush(1, 6, 1);
				set_d3d_texture_stage_state_without_flush(2, 1, 1);
				set_d3d_texture_stage_state_without_flush(2, 4, 1);
				set_d3d_texture_without_flush(0, textsys_state_10);
				if (current_object_3d_specular_texture)
					set_d3d_texture_without_flush(1, current_object_3d_specular_texture);
				else
					set_d3d_texture_without_flush(1, textsys_state_10);
				set_d3d_render_state_without_flush(0xa8, 0xf);
				current_object_3d_surface = surfaces->surfaces;
				for (loop = surfaces->number_of_surfaces; loop > 0; loop--)
				{
					succ = read_object_3d_surface_header(current_object_3d_surface);
					if (current_object_3d_surface->flags & SURFACE_SPECULAR || current_object_3d_surface->flags & SURFACE_REFLECTIVE)
					{
						RGB_COLOUR colour;

						vertex_shader_constants[SHADER_CONSTANTS_AMBIENT] = object_3d_environment_light.ambient;
						vertex_shader_constants[SHADER_CONSTANTS_AMBIENT].w = 1.0f;
						set_shader_colour_constants();
						set_shader_reflection_constants();
						if (current_object_3d_surface->flags & SURFACE_SPECULAR)
							set_shader_specular_constants();
						else
						{
							vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].x = 0.0f;
							vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].y = 0.0f;
							vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].z = 0.0f;
							vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].w = 1.0f;
						}
						colour.r = (int)(vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].x * 255.0f);
						colour.g = (int)(vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].y * 255.0f);
						colour.b = (int)(vertex_shader_constants[SHADER_CONSTANTS_SPECULAR].z * 255.0f);
						colour.a = colour.g;
						set_d3d_render_state_without_flush(0x3c, *(unsigned long *)&colour);
						set_vertex_shader_constants(SHADER_CONSTANTS_COLOUR, 4);
						draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
					}
					current_object_3d_surface = succ;
				}
				set_d3d_render_state_without_flush(0xa8, 7);
			}
		}
	}
	else
	{
		VIEWPOINT view;

		set_geometry_shader_buffers(geometry);
		if (geometry->opaque.has_offset)
		{
			set_4d_identity_matrix(&view);
			view.position.x = -visual_3d_vp->position.x;
			view.position.y = -visual_3d_vp->position.y;
			view.position.z = -visual_3d_vp->position.z;
			view.position.w = 1.0f;
			multiply_4d_matrix_matrix(&world, &view, &current_3d_viewing_matrix);
			get_4d_transpose_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD], &world);
			multiply_4d_matrix_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_PROJECTION], &object_3d_projection_matrix, (VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD]);
			set_vertex_shader_constants(SHADER_CONSTANTS_PROJECTION, 4);
			set_vertex_shader_constants(SHADER_CONSTANTS_WORLD, 4);
		}
		else
		{
			multiply_4d_matrix_matrix(&world, matrix, &current_3d_viewing_matrix);
			get_4d_transpose_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD], &world);
			multiply_4d_matrix_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_PROJECTION], &object_3d_projection_matrix, (VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD]);
			set_vertex_shader_constants(SHADER_CONSTANTS_PROJECTION, 4);
			set_vertex_shader_constants(SHADER_CONSTANTS_WORLD, 4);
		}
		if (instance_database->has_opaque_surfaces && object_3d_fading)
			pass = 0;
		else
			pass = 1;
		set_d3d_pipeline_type(2);
		set_pixel_shader(-1);
		set_d3d_texture_stage_state_without_flush(0, 1, 4);
		set_d3d_texture_stage_state_without_flush(0, 2, 2);
		set_d3d_texture_stage_state_without_flush(0, 3, 0);
		set_d3d_texture_stage_state_without_flush(0, 4, 4);
		set_d3d_texture_stage_state_without_flush(0, 5, 2);
		set_d3d_texture_stage_state_without_flush(0, 6, 0);
		set_d3d_texture_stage_state_without_flush(1, 1, 1);
		set_d3d_texture_stage_state_without_flush(1, 4, 1);
		for (; pass < 2; pass++)
		{

			if (pass == 0)
				surfaces = &geometry->opaque;
			else
				surfaces = &geometry->translucent;
			current_object_3d_surface = surfaces->surfaces;
			for (loop = surfaces->number_of_surfaces; loop > 0; loop--)
			{
				succ = read_object_3d_surface_header(current_object_3d_surface);
				if (surfaces->has_bones)
					set_shader_bone_constants(instance_database);
				if (current_object_3d_surface->flags & SURFACE_TEXTURE_TRANSFORM)
				{
					VIEWPOINT *transform;

					if (surfaces->has_bones)
					{
						set_vertex_shader(0x11);
						set_vertex_declaration(8);
					}
					else
					{
						set_vertex_shader(8);
						set_vertex_declaration(3);
					}
					set_d3d_texture_stage_state_without_flush(0, 24, 0);
					transform = get_object_3d_texture_transform(instance_database, current_object_3d_texture_transform_index);
					if (transform)
					{
						get_4d_transpose_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_TEXTURE_MATRIX], transform);
						set_vertex_shader_constants(SHADER_CONSTANTS_TEXTURE_MATRIX, 4);
					}
					else
					{
#line 2634 "\modules5\3d\pc\3dr_vps1.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("Unable to find texture transform matrix");
					}
				}
				else if (surfaces->has_bones)
				{
					set_vertex_shader(0x11);
					set_vertex_declaration(8);
				}
				else
				{
					set_vertex_shader(7);
					set_vertex_declaration(3);
				}
				if (current_object_3d_surface->flags & SURFACE_BLEND)
				{
					set_d3d_render_state_without_flush(0x13, 2);
					set_d3d_render_state_without_flush(0x14, 2);
					set_d3d_render_state_without_flush(0x22, *(unsigned long *)&sys_col_black);
				}
				else
				{
					set_d3d_render_state_without_flush(0x13, 5);
					set_d3d_render_state_without_flush(0x14, 6);
					set_d3d_render_state_without_flush(0x22, *(unsigned long *)&fog_colour);
				}
				if (current_object_3d_surface->texture != NO_TEXTURE)
					current_object_3d_texture = database->textures[current_object_3d_surface->texture];
				else
					current_object_3d_texture = textsys_state_11;
				set_d3d_texture_without_flush(0, current_object_3d_texture);
				draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
				current_object_3d_surface = succ;
			}
		}
	}
}
