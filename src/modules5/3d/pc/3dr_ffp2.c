/* \modules5\3d\pc\3dr_ffp2.c: the renderer for graphics cards with a fixed function pipeline and at least two texture stages. The
   surfaces wait in one table of texture groups for each way of drawing them. Names are ours. Original range 0x452fa0-0x45676f. */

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
#include <3dgeobuf.h>

#define NO_TEXTURE 0xffff
#define SOLID_ALPHA 0.99f
#define SKINNED_VERTEX_SIZE 0x38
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
extern TEXTURE *textsys_state_11;
extern int environment_maps_allowed;
extern TEXTURE *current_object_3d_specular_texture;
extern TEXTURE *vb_specular_texture;
extern RGB_COLOUR sys_col_black;

extern void set_d3d_pipeline_type(int a);
extern void set_vertex_shader_constants(int first_constant, int number_of_constants);
extern void set_vertex_shader(int a);
extern void set_vertex_declaration(int a);
extern OBJECT_3D_DATABASE_INFO *get_object_3d_database(int id);
extern OBJECT_3D *get_object_3d_geometry_ptr(int id);
extern OBJECT_3D_SURFACE *get_object_3d_next_surface(OBJECT_3D_SURFACE *surface);
extern OBJECT_3D_SURFACE *read_object_3d_surface_header(OBJECT_3D_SURFACE *surface);
extern void set_shader_colour_constants(void);
extern void set_shader_reflection_constants(void);
extern void set_d3d_reflection_material(void);
extern void set_shader_specular_constants(void);
extern VIEWPOINT *get_object_3d_texture_transform(OBJECT_3D_INSTANCE *instance, int transform);
extern void set_object_3d_texture_transforms(OBJECT_3D_INSTANCE *instance, int fixed_function);
extern void set_shader_bone_constants(OBJECT_3D_INSTANCE *instance);
extern void set_object_3d_culling_reversed(int enabled);
extern void draw_object_3d_triangles(int first_vertex, int number_of_vertices, int first_index, int number_of_indices);
extern int geometry_uses_fixed_pipeline(OBJECT_3D *geometry);
extern GEOMETRY_SURFACE *get_free_geometry_surface(void);
extern void set_geometry_buffers(OBJECT_3D_DATABASE_INFO *database, OBJECT_3D *geometry, int *second_texture_stage, int *third_texture_stage);
extern int set_geometry_shader_buffers(OBJECT_3D *geometry);
extern void set_d3d_emissive_material(RGB_COLOUR emissive);
extern void set_d3d_material(RGB_COLOUR diffuse, RGB_COLOUR specular);
extern void set_d3d_light(VECTOR *ambient, VECTOR *diffuse, VECTOR *direction);
extern void set_d3d_render_state_without_flush(int state, unsigned long value);
extern void set_d3d_texture_without_flush(int stage, TEXTURE *texture);
extern void set_d3d_sampler_state_without_flush(int stage, int state, unsigned long value);
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, unsigned long value);

void ffp2_render_prelit_buffered_surface_list(GEOMETRY_SURFACE *surface);
void ffp2_render_prelit_third_texture_buffered_surface_list(GEOMETRY_SURFACE *surface);
void ffp2_render_prelit_specular_buffered_surface_list(GEOMETRY_SURFACE *surface);
void ffp2_render_prelit_skinned_buffered_surface_list(GEOMETRY_SURFACE *surface);
void ffp2_render_translucent_buffered_group(TEXTURE_GROUP *group);
void ffp2_render_depth_only_buffered_surface_list(GEOMETRY_SURFACE *surface);

GEOMETRY_SLOT *fading_slots;
GEOMETRY_SLOT *translucent_objects;
TEXTURE_GROUP_TABLE skinned_table;
TEXTURE_GROUP_TABLE plain_groups;
TEXTURE_GROUP_TABLE three_texture_texture_groups;
GEOMETRY_SLOT *specular_slots;
TEXTURE_GROUP_TABLE fading_groups;
TEXTURE_GROUP_TABLE two_texture_texture_table;
TEXTURE_GROUP_TABLE fading_reflection_surfaces;
TEXTURE_GROUP_TABLE translucent_table;
TEXTURE_GROUP_TABLE skinned_translucent_table;
TEXTURE_GROUP_TABLE translucent_reflection_table;

void ffp2_render_prelit_reflective_reflection_buffered_surface_list(GEOMETRY_SURFACE *surface);
void ffp2_render_translucent_skinned_buffered_group(TEXTURE_GROUP *group);
void ffp2_draw_prelit_object(TRANSLUCENT_OBJECT *object, VIEWPOINT *matrix, OBJECT_3D_INSTANCE *instance);
void ffp2_draw_lit_object(TRANSLUCENT_OBJECT *object, VIEWPOINT *matrix, OBJECT_3D_INSTANCE *instance);
void ffp2_draw_prelit_skinned_object(TRANSLUCENT_OBJECT *object, VIEWPOINT *matrix, OBJECT_3D_INSTANCE *instance);
void ffp2_draw_lit_skinned_object(TRANSLUCENT_OBJECT *object, VIEWPOINT *matrix, OBJECT_3D_INSTANCE *instance);

// FUNCTION: 0x452fa0
void ffp2_initialise_buffered_surfaces(void)
{
	specular_slots = NULL;
	translucent_objects = NULL;
	fading_slots = NULL;
	translucent_table.used = 0;
	skinned_translucent_table.used = 0;
	translucent_reflection_table.used = 0;
	fading_groups.used = 0;
	fading_reflection_surfaces.used = 0;
	plain_groups.used = 0;
	skinned_table.used = 0;
	two_texture_texture_table.used = 0;
	three_texture_texture_groups.used = 0;
	memset(translucent_table.groups, 0, sizeof(translucent_table.groups));
	memset(skinned_translucent_table.groups, 0, sizeof(skinned_translucent_table.groups));
	memset(translucent_reflection_table.groups, 0, sizeof(translucent_reflection_table.groups));
	memset(fading_groups.groups, 0, sizeof(fading_groups.groups));
	memset(fading_reflection_surfaces.groups, 0, sizeof(fading_reflection_surfaces.groups));
	memset(plain_groups.groups, 0, sizeof(plain_groups.groups));
	memset(skinned_table.groups, 0, sizeof(skinned_table.groups));
	memset(two_texture_texture_table.groups, 0, sizeof(two_texture_texture_table.groups));
	memset(three_texture_texture_groups.groups, 0, sizeof(three_texture_texture_groups.groups));
}

// FUNCTION: 0x453090
void ffp2_add_buffered_surface(GEOMETRY_SLOT *slot)
{
	TEXTURE_GROUP_TABLE *table;

	if (slot->geometry->opaque.flags.skinned_geometry)
		table = &skinned_table;
	else if (current_object_3d_surface->flags.dark_mapped && current_object_3d_surface->flags.shadow_mapped)
		table = &three_texture_texture_groups;
	else if (current_object_3d_surface->flags.dark_mapped || current_object_3d_surface->flags.shadow_mapped)
		table = &two_texture_texture_table;
	else
		table = &plain_groups;
	add_surface_to_texture_group(slot, get_texture_group(slot, table, &texture_group_pool_2));
	if (current_object_3d_surface->flags.specular && d3d.colour_write)
	{
		GEOMETRY_SURFACE *surface = get_free_geometry_surface();

		if (surface)
		{
			surface->surface = current_object_3d_surface;
			surface->slot = slot;
			surface->succ = slot->surfaces;
			if (!surface->succ)
			{
				slot->succ = specular_slots;
				specular_slots = slot;
			}
			slot->surfaces = surface;
		}
	}
}

// FUNCTION: 0x453150
void ffp2_add_buffered_translucent_surface(GEOMETRY_SLOT *slot)
{
	TEXTURE_GROUP_TABLE *table;
	int reflective;

	if (current_object_3d_surface->flags.dark_mapped)
		return;
	if (slot->geometry->opaque.flags.skinned_geometry)
		table = &skinned_translucent_table;
	else if (slot->translucency < SOLID_ALPHA)
	{
		if (current_object_3d_surface->flags.reflective)
			table = &fading_reflection_surfaces;
		else
			table = &fading_groups;
	}
	else
	{
		if (current_object_3d_surface->flags.reflective)
			table = &translucent_reflection_table;
		else
			table = &translucent_table;
	}
	add_surface_to_texture_group(slot, get_texture_group(slot, table, &texture_group_pool_1));
	reflective = 0;
	if (!slot->geometry->opaque.flags.skinned_geometry && current_object_3d_surface->flags.reflective && environment_maps_allowed)
	{
		slot->reflective = 1;
		reflective = 1;
	}
	if (reflective)
	{
		GEOMETRY_SURFACE *surface;

		if (!slot->surfaces)
		{
			if (slot->translucency < SOLID_ALPHA)
			{
				slot->succ = fading_slots;
				fading_slots = slot;
			}
			else
			{
				slot->succ = translucent_objects;
				translucent_objects = slot;
			}
		}
		surface = get_free_geometry_surface();
		if (surface)
		{
			surface->surface = current_object_3d_surface;
			surface->slot = slot;
			surface->succ = slot->surfaces;
			slot->surfaces = surface;
		}
	}
}

/* Draws the opaque surfaces. */
// FUNCTION: 0x453270
void ffp2_render_buffered_surfaces(void)
{
	VECTOR ambient;
	VECTOR diffuse;
	VECTOR light_direction;
	TEXTURE_GROUP *group;
	int loop;

	ambient = object_3d_environment_light.ambient;
	diffuse = object_3d_environment_light.diffuse;
	light_direction = object_3d_environment_light.direction;
	set_d3d_software_vertex_processing(0);
	set_d3d_render_state_without_flush(0xe, 1);
	set_d3d_render_state_without_flush(0x1b, 0);
	set_d3d_render_state_without_flush(0xf, 1);
	set_d3d_render_state_without_flush(0x18, 0x7f);
	set_d3d_render_state_without_flush(0x89, 0);
	set_d3d_render_state_without_flush(0x8f, 0);
	set_d3d_render_state_without_flush(0x91, 2);
	set_d3d_render_state_without_flush(0x93, 2);
	set_d3d_render_state_without_flush(0x92, 2);
	set_d3d_render_state_without_flush(0x94, 1);
	for (loop = 0; loop < NUMBER_OF_TEXTURE_HASHES; loop++)
		for (group = plain_groups.groups[loop]; group; group = group->succ)
			ffp2_render_prelit_buffered_surface_list(group->head);
	for (loop = 0; loop < NUMBER_OF_TEXTURE_HASHES; loop++)
		for (group = two_texture_texture_table.groups[loop]; group; group = group->succ)
			ffp2_render_prelit_buffered_surface_list(group->head);
	for (loop = 0; loop < NUMBER_OF_TEXTURE_HASHES; loop++)
		for (group = three_texture_texture_groups.groups[loop]; group; group = group->succ)
			ffp2_render_prelit_buffered_surface_list(group->head);
	if (three_texture_texture_groups.used)
	{
		set_d3d_render_state_without_flush(0xf, 0);
		set_d3d_render_state_without_flush(0x1b, 1);
		set_d3d_render_state_without_flush(0x13, 5);
		set_d3d_render_state_without_flush(0x14, 6);
		for (loop = 0; loop < NUMBER_OF_TEXTURE_HASHES; loop++)
			for (group = three_texture_texture_groups.groups[loop]; group; group = group->succ)
				ffp2_render_prelit_third_texture_buffered_surface_list(group->head);
		set_d3d_texture_stage_state_without_flush(0, 11, 0);
	}
	if (d3d.back_buffer_alpha && object_3d_track_speculars_enabled && vb_specular_texture && specular_slots)
	{
		GEOMETRY_SLOT *slot;

		set_d3d_render_state_without_flush(0x94, 0);
		set_d3d_render_state_without_flush(0x89, 1);
		set_d3d_render_state_without_flush(0x1d, 0);
		set_d3d_render_state_without_flush(0xe, 0);
		set_d3d_texture_stage_state_without_flush(0, 11, 0);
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
		set_d3d_emissive_material(object_3d_track_specular_colour);
		set_d3d_render_state_without_flush(0x18, 1);
		for (slot = specular_slots; slot; slot = slot->succ)
			ffp2_render_prelit_specular_buffered_surface_list(slot->surfaces);
		specular_slots = NULL;
	}
	set_d3d_render_state_without_flush(0xe, 1);
	set_d3d_render_state_without_flush(0x1b, 0);
	set_d3d_render_state_without_flush(0xf, 1);
	set_d3d_render_state_without_flush(0x18, 0x7f);
	if (skinned_table.used)
	{
		set_d3d_software_vertex_processing(1);
		set_d3d_render_state_without_flush(0x89, 0);
		set_d3d_render_state_without_flush(0x8f, 0);
		set_d3d_render_state_without_flush(0x91, 2);
		set_d3d_render_state_without_flush(0x93, 2);
		set_d3d_render_state_without_flush(0x92, 2);
		set_d3d_render_state_without_flush(0x94, 1);
		for (loop = 0; loop < NUMBER_OF_TEXTURE_HASHES; loop++)
			for (group = skinned_table.groups[loop]; group; group = group->succ)
				ffp2_render_prelit_skinned_buffered_surface_list(group->head);
		set_d3d_software_vertex_processing(0);
	}
	object_3d_environment_light.ambient = ambient;
	object_3d_environment_light.diffuse = diffuse;
	object_3d_environment_light.direction = light_direction;
}

/* Draws the translucent surfaces. */
// FUNCTION: 0x4536b0
void ffp2_render_buffered_translucent_surfaces(void)
{
	VECTOR diffuse;
	VECTOR ambient;
	VECTOR light_direction;
	TEXTURE_GROUP *group;
	int loop;

	if (!texture_group_pool_1.number_of_groups)
		return;
	set_d3d_software_vertex_processing(0);
	ambient = object_3d_environment_light.ambient;
	diffuse = object_3d_environment_light.diffuse;
	light_direction = object_3d_environment_light.direction;
	set_d3d_render_state_without_flush(0x91, 0);
	set_d3d_render_state_without_flush(0x93, 0);
	set_d3d_render_state_without_flush(0x92, 0);
	set_d3d_render_state_without_flush(0x94, 0);
	if (translucent_table.used || translucent_reflection_table.used)
	{
		set_d3d_render_state_without_flush(0x89, 1);
		set_d3d_render_state_without_flush(0x8f, 0);
		set_d3d_render_state_without_flush(0x1b, 0);
		set_d3d_render_state_without_flush(0xf, 1);
		set_d3d_render_state_without_flush(0x18, 0x7f);
		set_d3d_render_state_without_flush(0x23, 0);
		set_d3d_render_state_without_flush(0x8c, 3);
		set_d3d_render_state_without_flush(0x1d, 1);
		set_d3d_texture_stage_state_without_flush(0, 1, 4);
		set_d3d_texture_stage_state_without_flush(0, 2, 2);
		set_d3d_texture_stage_state_without_flush(0, 3, 0);
		set_d3d_texture_stage_state_without_flush(0, 4, 4);
		set_d3d_texture_stage_state_without_flush(0, 5, 2);
		set_d3d_texture_stage_state_without_flush(0, 6, 0);
		set_d3d_texture_stage_state_without_flush(1, 1, 1);
		set_d3d_texture_stage_state_without_flush(1, 4, 1);
		for (loop = 0; loop < NUMBER_OF_TEXTURE_HASHES; loop++)
		{
			for (group = translucent_table.groups[loop]; group; group = group->succ)
				ffp2_render_translucent_buffered_group(group);
			translucent_table.groups[loop] = NULL;
			for (group = translucent_reflection_table.groups[loop]; group; group = group->succ)
				ffp2_render_translucent_buffered_group(group);
			translucent_reflection_table.groups[loop] = NULL;
		}
		if (translucent_reflection_table.used && environment_maps_allowed && current_object_3d_specular_texture)
		{
			GEOMETRY_SLOT *slot;

			set_d3d_texture_without_flush(0, current_object_3d_specular_texture);
			set_d3d_texture_stage_state_without_flush(0, 1, 4);
			set_d3d_texture_stage_state_without_flush(0, 2, 2);
			set_d3d_texture_stage_state_without_flush(0, 3, 0);
			set_d3d_texture_stage_state_without_flush(0, 4, 4);
			set_d3d_texture_stage_state_without_flush(0, 5, 2);
			set_d3d_texture_stage_state_without_flush(0, 6, 0);
			set_d3d_texture_stage_state_without_flush(1, 1, 1);
			set_d3d_texture_stage_state_without_flush(1, 4, 1);
			set_d3d_render_state_without_flush(0x1d, 0);
			set_d3d_render_state_without_flush(0xf, 0);
			set_d3d_render_state_without_flush(0x1b, 1);
			set_d3d_render_state_without_flush(0x13, 2);
			set_d3d_render_state_without_flush(0x14, 2);
			set_d3d_texture_stage_state_without_flush(0, 11, 0x30000);
			set_d3d_texture_stage_state_without_flush(0, 24, 2);
			for (slot = translucent_objects; slot; slot = slot->succ)
				if (slot->reflective)
					ffp2_render_prelit_reflective_reflection_buffered_surface_list(slot->surfaces);
			set_d3d_render_state_without_flush(0xf, 1);
			set_d3d_render_state_without_flush(0x1b, 0);
			set_d3d_texture_stage_state_without_flush(0, 11, 0);
			set_d3d_texture_stage_state_without_flush(0, 24, 0);
		}
	}
	if (fading_reflection_surfaces.used)
	{
		set_d3d_render_state_without_flush(0x89, 0);
		set_d3d_render_state_without_flush(0x1d, 0);
		set_d3d_render_state_without_flush(0x8f, 0);
		set_d3d_render_state_without_flush(0x23, 0);
		set_d3d_render_state_without_flush(0x8c, 0);
		set_d3d_render_state_without_flush(0xf, 0);
		set_d3d_render_state_without_flush(0x1b, 1);
		set_d3d_render_state_without_flush(0x13, 1);
		set_d3d_render_state_without_flush(0x14, 2);
		set_d3d_texture_stage_state_without_flush(0, 1, 1);
		set_d3d_texture_stage_state_without_flush(0, 4, 1);
		set_d3d_render_state_without_flush(0x94, 0);
		if (fading_groups.used || fading_reflection_surfaces.used)
		{
			if (!d3d.shaders && d3d.rendered_textures)
				set_d3d_software_vertex_processing(0);
			for (loop = 0; loop < NUMBER_OF_TEXTURE_HASHES; loop++)
			{
				for (group = fading_groups.groups[loop]; group; group = group->succ)
					ffp2_render_depth_only_buffered_surface_list(group->head);
				for (group = fading_reflection_surfaces.groups[loop]; group; group = group->succ)
					ffp2_render_depth_only_buffered_surface_list(group->head);
			}
		}
		set_d3d_render_state_without_flush(0x1b, 1);
		set_d3d_render_state_without_flush(0x13, 5);
		set_d3d_render_state_without_flush(0x14, 6);
		if (fading_groups.used || fading_reflection_surfaces.used)
		{
			if (!d3d.shaders && d3d.rendered_textures)
				set_d3d_software_vertex_processing(0);
			set_d3d_render_state_without_flush(0x89, 1);
			set_d3d_render_state_without_flush(0x8f, 0);
			set_d3d_render_state_without_flush(0x23, 0);
			set_d3d_render_state_without_flush(0x8c, 3);
			set_d3d_texture_stage_state_without_flush(0, 1, 4);
			set_d3d_texture_stage_state_without_flush(0, 2, 2);
			set_d3d_texture_stage_state_without_flush(0, 3, 0);
			set_d3d_texture_stage_state_without_flush(0, 4, 4);
			set_d3d_texture_stage_state_without_flush(0, 5, 2);
			set_d3d_texture_stage_state_without_flush(0, 6, 0);
			set_d3d_texture_stage_state_without_flush(1, 1, 1);
			set_d3d_texture_stage_state_without_flush(1, 4, 1);
			set_d3d_render_state_without_flush(0x94, 0);
			for (loop = 0; loop < NUMBER_OF_TEXTURE_HASHES; loop++)
			{
				for (group = fading_groups.groups[loop]; group; group = group->succ)
					ffp2_render_translucent_buffered_group(group);
				fading_groups.groups[loop] = NULL;
				for (group = fading_reflection_surfaces.groups[loop]; group; group = group->succ)
					ffp2_render_translucent_buffered_group(group);
				fading_reflection_surfaces.groups[loop] = NULL;
			}
		}
		set_d3d_render_state_without_flush(0x1b, 0);
	}
	if (skinned_translucent_table.used)
	{
		set_d3d_software_vertex_processing(1);
		set_d3d_render_state_without_flush(0x1b, 0);
		set_d3d_render_state_without_flush(0xf, 1);
		set_d3d_render_state_without_flush(0x18, 0x7f);
		set_d3d_render_state_without_flush(0x23, 0);
		set_d3d_render_state_without_flush(0x8c, 3);
		set_d3d_texture_stage_state_without_flush(0, 1, 4);
		set_d3d_texture_stage_state_without_flush(0, 2, 2);
		set_d3d_texture_stage_state_without_flush(0, 3, 0);
		set_d3d_texture_stage_state_without_flush(0, 4, 4);
		set_d3d_texture_stage_state_without_flush(0, 5, 2);
		set_d3d_texture_stage_state_without_flush(0, 6, 0);
		set_d3d_texture_stage_state_without_flush(1, 1, 1);
		set_d3d_texture_stage_state_without_flush(1, 4, 1);
		for (loop = 0; loop < NUMBER_OF_TEXTURE_HASHES; loop++)
		{
			for (group = skinned_translucent_table.groups[loop]; group; group = group->succ)
				ffp2_render_translucent_skinned_buffered_group(group);
			skinned_translucent_table.groups[loop] = NULL;
		}
		set_d3d_software_vertex_processing(0);
	}
	object_3d_environment_light.ambient = ambient;
	object_3d_environment_light.diffuse = diffuse;
	object_3d_environment_light.direction = light_direction;
	texture_group_pool_1.number_of_groups = 0;
}

/* Draws the textures projected onto one object. */
// FUNCTION: 0x453de0
void ffp2_render_object_3d_buffered_shadows(BUFFERED_SHADOWS *surface)
{
	SCENE_SHADOW *shadow;
	OBJECT_3D *geometry;
	VECTOR position;
	VIEWPOINT texture_matrix;
	VIEWPOINT relative;
	VIEWPOINT bias;
	VIEWPOINT view;
	VIEWPOINT inverse;
	VIEWPOINT projected;

	set_d3d_texture_stage_state_without_flush(0, 11, 0x20000);
	set_d3d_texture_stage_state_without_flush(0, 24, 0x103);
	set_d3d_render_state_without_flush(0x89, 1);
	if (surface->slot->geometry->opaque.flags.world_coordinates)
		set_d3d_camera_relative_world_matrix();
	else
		set_d3d_world_matrix(&surface->slot->world);
	set_d3d_render_state_without_flush(0x88, surface->slot->outcode != 0);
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
	set_geometry_buffers(NULL, geometry, NULL, NULL);
	for (shadow = surface->shadows; shadow; shadow = shadow->next)
	{
		int loop;

		if (shadow->additive)
		{
			set_d3d_render_state_without_flush(0x13, 2);
			set_d3d_render_state_without_flush(0x14, 2);
		}
		else
		{
			set_d3d_render_state_without_flush(0x13, 5);
			set_d3d_render_state_without_flush(0x14, 6);
		}
		memcpy(&projector_vp, &shadow->vp, sizeof(VIEWPOINT));
		memcpy(&projector_projection_matrix, &shadow->projection, sizeof(VIEWPOINT));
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
		set_d3d_transform(0x10, &texture_matrix);
		set_d3d_emissive_material(shadow->colour);
		set_d3d_texture_without_flush(0, shadow->texture);
		set_d3d_sampler_state_without_flush(0, 1, 3);
		set_d3d_sampler_state_without_flush(0, 2, 3);
		set_d3d_sampler_state_without_flush(0, 5, 2);
		set_d3d_sampler_state_without_flush(0, 6, 2);
		set_d3d_sampler_state_without_flush(0, 7, 0);
		current_object_3d_surface = geometry->opaque.surfaces;
		for (loop = geometry->opaque.number_of_surfaces; loop > 0; loop--)
		{
			int first_vertex;
			int number_of_vertices;
			int number_of_indices;
			int first_index;

			first_vertex = current_object_3d_surface->first_vertex;
			number_of_vertices = current_object_3d_surface->number_of_vertices;
			first_index = current_object_3d_surface->first_index;
			number_of_indices = current_object_3d_surface->number_of_indices;

			if (current_object_3d_surface->flags.receives_projected_shadows)
				draw_object_3d_triangles(first_vertex, number_of_vertices, first_index, number_of_indices);
			current_object_3d_surface = get_object_3d_next_surface(current_object_3d_surface);
		}
	}
	set_d3d_texture_stage_state_without_flush(0, 11, 0);
	set_d3d_texture_stage_state_without_flush(0, 24, 0);
}

// FUNCTION: 0x4541e0
void ffp2_render_prelit_buffered_surface_list(GEOMETRY_SURFACE *surface)
{
	int second_texture_stage;
	int third_texture_stage;

	while (surface)
	{
		int stage;

		set_geometry_buffers(surface->slot->database, surface->slot->geometry, &second_texture_stage, &third_texture_stage);
		current_object_3d_surface = surface->surface;
		read_object_3d_surface_header(current_object_3d_surface);
		set_object_3d_texture_transforms(surface->slot->instance, 1);
		set_d3d_texture_stage_state_without_flush(0, 11, 0);
		set_d3d_texture_stage_state_without_flush(0, 2, 2);
		set_d3d_texture_stage_state_without_flush(0, 3, 0);
		set_d3d_texture_stage_state_without_flush(0, 5, 2);
		set_d3d_texture_stage_state_without_flush(0, 6, 0);
		if (current_object_3d_surface->texture_index != NO_TEXTURE)
		{
			current_object_3d_texture = surface->slot->database->system_textures[current_object_3d_surface->texture_index];
			set_d3d_texture_without_flush(0, current_object_3d_texture);
			set_d3d_texture_stage_state_without_flush(0, 1, 4);
			set_d3d_texture_stage_state_without_flush(0, 4, 2);
		}
		else
		{
			set_d3d_texture_stage_state_without_flush(0, 1, 3);
			set_d3d_texture_stage_state_without_flush(0, 4, 3);
		}
		stage = 1;
		if (current_object_3d_surface->flags.dark_mapped)
		{
			set_d3d_texture_stage_state_without_flush(1, 11, second_texture_stage);
			set_d3d_texture_without_flush(1, surface->slot->database->system_textures[current_object_3d_surface_dark_texture.index]);
			set_d3d_texture_stage_state_without_flush(1, 1, 10);
			set_d3d_texture_stage_state_without_flush(1, 2, 1);
			set_d3d_texture_stage_state_without_flush(1, 3, 2);
			set_d3d_texture_stage_state_without_flush(1, 4, 2);
			set_d3d_texture_stage_state_without_flush(1, 5, 1);
			set_d3d_sampler_state_without_flush(1, 1, 1);
			set_d3d_sampler_state_without_flush(1, 2, 1);
			stage = 2;
		}
		else if (current_object_3d_surface->flags.shadow_mapped)
		{
			set_d3d_texture_stage_state_without_flush(1, 11, third_texture_stage);
			set_d3d_texture_without_flush(1, surface->slot->database->system_textures[current_object_3d_surface_shadow_texture.index]);
			set_d3d_texture_stage_state_without_flush(1, 1, 13);
			set_d3d_texture_stage_state_without_flush(1, 2, 2);
			set_d3d_texture_stage_state_without_flush(1, 3, 1);
			set_d3d_texture_stage_state_without_flush(1, 4, 2);
			set_d3d_texture_stage_state_without_flush(1, 5, 1);
			set_d3d_sampler_state_without_flush(1, 7, 0);
			stage = 2;
		}
		set_d3d_texture_stage_state_without_flush(stage, 1, 1);
		set_d3d_texture_stage_state_without_flush(stage, 4, 1);
		if (surface->slot->geometry->opaque.flags.world_coordinates)
			set_d3d_camera_relative_world_matrix();
		else
			set_d3d_world_matrix(&surface->slot->world);
		set_d3d_render_state_without_flush(0x88, surface->slot->outcode != 0);
		set_object_3d_culling_reversed(!surface->slot->instance->double_sided);
		draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
		surface = surface->succ;
	}
}

// FUNCTION: 0x4544d0
void ffp2_render_prelit_third_texture_buffered_surface_list(GEOMETRY_SURFACE *surface)
{
	int third_texture_stage;

	while (surface)
	{
		current_object_3d_surface = surface->surface;
		if (current_object_3d_surface->flags.shadow_mapped)
		{
			set_geometry_buffers(surface->slot->database, surface->slot->geometry, NULL, &third_texture_stage);
			read_object_3d_surface_header(current_object_3d_surface);
			set_d3d_texture_stage_state_without_flush(0, 11, third_texture_stage);
			set_d3d_texture_stage_state_without_flush(0, 1, 4);
			set_d3d_texture_stage_state_without_flush(0, 2, 2);
			set_d3d_texture_stage_state_without_flush(0, 3, 0);
			set_d3d_texture_stage_state_without_flush(0, 4, 4);
			set_d3d_texture_stage_state_without_flush(0, 5, 2);
			set_d3d_texture_stage_state_without_flush(0, 6, 0);
			set_d3d_texture_without_flush(0, surface->slot->database->system_textures[current_object_3d_surface_shadow_texture.index]);
			set_d3d_sampler_state_without_flush(0, 7, 0);
			set_d3d_texture_stage_state_without_flush(1, 1, 1);
			set_d3d_texture_stage_state_without_flush(1, 4, 1);
			if (surface->slot->geometry->opaque.flags.world_coordinates)
				set_d3d_camera_relative_world_matrix();
			else
				set_d3d_world_matrix(&surface->slot->world);
			set_d3d_render_state_without_flush(0x88, surface->slot->outcode != 0);
			set_object_3d_culling_reversed(!surface->slot->instance->double_sided);
			draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
		}
		surface = surface->succ;
	}
}

// FUNCTION: 0x454660
void ffp2_render_prelit_specular_buffered_surface_list(GEOMETRY_SURFACE *surface)
{
	set_geometry_buffers(surface->slot->database, surface->slot->geometry, NULL, NULL);
	do
	{
		current_object_3d_surface = surface->surface;
		read_object_3d_surface_header(current_object_3d_surface);
		if (surface->slot->geometry->opaque.flags.world_coordinates)
			set_d3d_camera_relative_world_matrix();
		else
			set_d3d_world_matrix(&surface->slot->world);
		set_d3d_render_state_without_flush(0x88, surface->slot->outcode != 0);
		draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
		surface = surface->succ;
	}
	while (surface);
}

// FUNCTION: 0x4546f0
void ffp2_render_prelit_skinned_buffered_surface_list(GEOMETRY_SURFACE *surface)
{
	VECTOR fog;

	fog.w = fog_colour.a / 255.0f;
	fog.x = -fog.w / (fog_end - fog_minimum);
	fog.y = fog_minimum * fog.w / (fog_end - fog_minimum) + 1.0f;
	fog.w = 1.0f - fog.w;
	memcpy(&vertex_shader_constants[SHADER_CONSTANTS_CAMERA_FOG], &fog, sizeof(VECTOR));
	set_vertex_shader_constants(SHADER_CONSTANTS_CAMERA_FOG, 1);
	set_d3d_render_state_without_flush(0x23, 0);
	set_d3d_render_state_without_flush(0x8c, 0);
	while (surface)
	{
		VIEWPOINT world;

		current_object_3d_intensity = surface->slot->intensity;
		current_object_3d_surface_translucency = surface->slot->translucency;
		current_object_3d_surface = surface->surface;
		read_object_3d_surface_header(current_object_3d_surface);
		object_3d_environment_light.ambient = surface->slot->ambient;
		object_3d_environment_light.diffuse = surface->slot->diffuse;
		object_3d_environment_light.direction = surface->slot->light_direction;
		set_d3d_pipeline_type(2);
		set_pixel_shader(-1);
		set_object_3d_texture_transforms(surface->slot->instance, 0);
		set_shader_bone_constants(surface->slot->instance);
		switch (set_geometry_shader_buffers(surface->slot->geometry))
		{
			default:
#line 1435 "\modules5\3d\pc\3dr_ffp2.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unknown vertex size for render_prelit_skinned_buffered_surface_list");
				break;
			case SKINNED_VERTEX_SIZE:
				set_vertex_declaration(8);
				if (current_object_3d_surface->flags.texture_transform)
					set_vertex_shader(0x12);
				else
					set_vertex_shader(0x11);
				break;
		}
		if (current_object_3d_surface->texture_index != NO_TEXTURE)
		current_object_3d_texture = surface->slot->database->system_textures[current_object_3d_surface->texture_index];
		else
			current_object_3d_texture = textsys_state_11;
		set_d3d_texture_without_flush(0, current_object_3d_texture);
		set_d3d_texture_stage_state_without_flush(0, 1, 4);
		set_d3d_texture_stage_state_without_flush(0, 2, 2);
		set_d3d_texture_stage_state_without_flush(0, 3, 0);
		set_d3d_texture_stage_state_without_flush(0, 4, 2);
		set_d3d_texture_stage_state_without_flush(0, 5, 2);
		set_d3d_texture_stage_state_without_flush(1, 1, 1);
		set_d3d_texture_stage_state_without_flush(1, 4, 1);
		set_d3d_render_state_without_flush(0x88, surface->slot->outcode != 0);
		if (surface->slot->geometry->opaque.flags.world_coordinates)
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
			multiply_4d_matrix_matrix(&world, &surface->slot->world, &current_3d_viewing_matrix);
			get_4d_transpose_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD], &world);
			multiply_4d_matrix_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_PROJECTION], &object_3d_projection_matrix, (VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD]);
			set_vertex_shader_constants(SHADER_CONSTANTS_PROJECTION, 4);
			set_vertex_shader_constants(SHADER_CONSTANTS_WORLD, 4);
		}
		set_object_3d_culling_reversed(!surface->slot->instance->double_sided);
		draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
		surface = surface->succ;
	}
}

// FUNCTION: 0x454a70
void ffp2_render_translucent_buffered_group(TEXTURE_GROUP *group)
{
	GEOMETRY_SURFACE *surface;

	for (surface = group->head; surface; surface = surface->succ)
	{
		RGB_COLOUR colour;
		int alpha;

		current_object_3d_intensity = surface->slot->intensity;
		current_object_3d_surface_translucency = surface->slot->translucency;
		set_geometry_buffers(surface->slot->database, surface->slot->geometry, NULL, NULL);
		current_object_3d_surface = surface->surface;
		read_object_3d_surface_header(current_object_3d_surface);
		set_d3d_world_matrix(&surface->slot->world);
		set_d3d_light(&surface->slot->ambient, &surface->slot->diffuse, &surface->slot->light_direction);
		current_object_3d_texture = group->texture;
		set_object_3d_texture_transforms(surface->slot->instance, 1);
		if (current_object_3d_surface->flags.specular)
			set_d3d_render_state_without_flush(0x1d, 1);
		else
			set_d3d_render_state_without_flush(0x1d, 0);
		alpha = current_object_3d_surface_translucency * 255.0f;
		set_object_3d_texture_transforms(surface->slot->instance, 1);
		colour.r = object_3d_surface_rgba.r;
		colour.g = object_3d_surface_rgba.g;
		colour.b = object_3d_surface_rgba.b;
		colour.a = alpha;
		if (group->texture)
		{
			current_object_3d_texture = group->texture;
			if (current_object_3d_surface->flags.luminous)
				set_d3d_emissive_material(colour);
			else
				set_d3d_material(colour, current_object_3d_surface_specular_colour);
			set_d3d_texture_without_flush(0, current_object_3d_texture);
			set_d3d_texture_stage_state_without_flush(0, 1, 4);
			set_d3d_texture_stage_state_without_flush(0, 4, 4);
		}
		else
		{
			set_d3d_texture_stage_state_without_flush(0, 1, 3);
			set_d3d_texture_stage_state_without_flush(0, 4, 3);
			if (current_object_3d_surface->flags.luminous)
				set_d3d_emissive_material(colour);
			else
				set_d3d_material(colour, current_object_3d_surface_specular_colour);
		}
		set_d3d_render_state_without_flush(0x88, surface->slot->outcode != 0);
		set_object_3d_culling_reversed(!surface->slot->instance->double_sided);
		draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
	}
}

// FUNCTION: 0x454c80
void ffp2_render_depth_only_buffered_surface_list(GEOMETRY_SURFACE *surface)
{
	while (surface)
	{
		set_geometry_buffers(surface->slot->database, surface->slot->geometry, NULL, NULL);
		current_object_3d_surface = surface->surface;
		set_d3d_world_matrix(&surface->slot->world);
		set_d3d_render_state_without_flush(0x88, surface->slot->outcode != 0);
		set_object_3d_culling_reversed(!surface->slot->instance->double_sided);
		draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
		surface = surface->succ;
	}
}

// FUNCTION: 0x454d20
void ffp2_render_prelit_reflective_reflection_buffered_surface_list(GEOMETRY_SURFACE *surface)
{
	VIEWPOINT matrix;

	set_d3d_world_matrix(&surface->slot->world);
	set_geometry_buffers(surface->slot->database, surface->slot->geometry, NULL, NULL);
	matrix.xv.x = 0.5f;
	matrix.xv.y = 0.0f;
	matrix.xv.z = 0.0f;
	matrix.xv.w = 0.0f;
	matrix.yv.x = 0.0f;
	matrix.yv.y = -0.5f;
	matrix.yv.z = 0.0f;
	matrix.yv.w = 0.0f;
	matrix.zv.x = 0.0f;
	matrix.zv.y = 0.0f;
	matrix.zv.z = 0.0f;
	matrix.zv.w = 0.0f;
	matrix.position.x = 0.5f;
	matrix.position.y = 0.5f;
	matrix.position.z = 0.0f;
	matrix.position.w = 1.0f;
	set_d3d_transform(0x10, &matrix);
	do
	{
		current_object_3d_surface = surface->surface;
		current_object_3d_surface_translucency = surface->slot->translucency;
		read_object_3d_surface_header(current_object_3d_surface);
		if (current_object_3d_surface->flags.reflective)
		{
			object_3d_environment_light.ambient.w = surface->slot->ambient.w;
			set_d3d_reflection_material();
			set_d3d_render_state_without_flush(0x88, surface->slot->outcode != 0);
			set_object_3d_culling_reversed(!surface->slot->instance->double_sided);
			draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
		}
		surface = surface->succ;
	}
	while (surface);
}

// FUNCTION: 0x454e50
void ffp2_render_translucent_skinned_buffered_group(TEXTURE_GROUP *group)
{
	GEOMETRY_SURFACE *surface;
	VECTOR fog;

	fog.w = fog_colour.a / 255.0f;
	fog.x = -fog.w / (fog_end - fog_minimum);
	fog.y = fog_minimum * fog.w / (fog_end - fog_minimum) + 1.0f;
	fog.w = 1.0f - fog.w;
	memcpy(&vertex_shader_constants[SHADER_CONSTANTS_CAMERA_FOG], &fog, sizeof(VECTOR));
	set_vertex_shader_constants(SHADER_CONSTANTS_CAMERA_FOG, 1);
	set_d3d_render_state_without_flush(0x23, 0);
	set_d3d_render_state_without_flush(0x8c, 0);
	for (surface = group->head; surface; surface = surface->succ)
	{
		VIEWPOINT world;
		VIEWPOINT view;
		RGB_COLOUR colour;

		current_object_3d_intensity = surface->slot->intensity;
		current_object_3d_surface_translucency = surface->slot->translucency;
		set_geometry_shader_buffers(surface->slot->geometry);
		current_object_3d_surface = surface->surface;
		read_object_3d_surface_header(current_object_3d_surface);
		if (current_object_3d_surface->texture_index != NO_TEXTURE)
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
		if (surface->slot->geometry->opaque.flags.world_coordinates)
		{
			set_4d_identity_matrix(&view);
			view.position.x = -visual_3d_vp->position.x;
			view.position.y = -visual_3d_vp->position.y;
			view.position.z = -visual_3d_vp->position.z;
			view.position.w = 1.0f;
			multiply_4d_matrix_matrix(&world, &view, &current_3d_viewing_matrix);
		}
		else
			multiply_4d_matrix_matrix(&world, &surface->slot->world, &current_3d_viewing_matrix);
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
		multiply_3d_transpose_matrix_vector(&vertex_shader_constants[SHADER_CONSTANTS_LIGHT_DIRECTION], &surface->slot->world, &object_3d_environment_light.direction);
		vertex_shader_constants[SHADER_CONSTANTS_LIGHT_DIRECTION].w = 1.0f;
		multiply_3d_transpose_matrix_vector(&vertex_shader_constants[SHADER_CONSTANTS_EYE_POSITION], &surface->slot->world, &surface->slot->world.position);
		vertex_shader_constants[SHADER_CONSTANTS_EYE_POSITION].w = 1.0f;
		set_vertex_shader_constants(SHADER_CONSTANTS_DIFFUSE, 1);
		set_vertex_shader_constants(SHADER_CONSTANTS_AMBIENT, 1);
		set_vertex_shader_constants(SHADER_CONSTANTS_LIGHT_DIRECTION, 1);
		set_vertex_shader_constants(SHADER_CONSTANTS_EYE_POSITION, 1);
		set_shader_colour_constants();
		set_shader_reflection_constants();
		set_shader_bone_constants(surface->slot->instance);
		if (current_object_3d_surface->flags.specular)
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
		colour.a = 255;
		set_d3d_render_state_without_flush(0x3c, *(unsigned long *)&colour);
		set_vertex_shader_constants(SHADER_CONSTANTS_COLOUR, 4);
		set_d3d_render_state_without_flush(0x88, surface->slot->outcode != 0);
		set_d3d_pipeline_type(2);
		set_pixel_shader(-1);
		set_d3d_texture_stage_state_without_flush(1, 1, 1);
		set_d3d_texture_stage_state_without_flush(1, 4, 1);
		set_vertex_shader(0xf);
		set_vertex_declaration(7);
		set_object_3d_culling_reversed(!surface->slot->instance->double_sided);
		draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
	}
}

// FUNCTION: 0x455290
void ffp2_draw_object(TRANSLUCENT_OBJECT *object, VIEWPOINT *matrix, OBJECT_3D_INSTANCE *instance)
{
	OBJECT_3D *geometry = get_object_3d_geometry_ptr(object->geometry_id);

	if (!geometry->opaque.flags.coloured_vertices)
	{
		if (!geometry_uses_fixed_pipeline(geometry))
			ffp2_draw_prelit_object(object, matrix, instance);
		else
			ffp2_draw_lit_object(object, matrix, instance);
	}
	else
	{
		if (!geometry_uses_fixed_pipeline(geometry))
			ffp2_draw_prelit_skinned_object(object, matrix, instance);
		else
			ffp2_draw_lit_skinned_object(object, matrix, instance);
	}
}

// FUNCTION: 0x4552e0
void ffp2_draw_prelit_object(TRANSLUCENT_OBJECT *object, VIEWPOINT *matrix, OBJECT_3D_INSTANCE *instance)
{
	OBJECT_3D_DATABASE_INFO *database;
	OBJECT_3D *geometry;
	int pass;
	int reflective;
	VECTOR fog;
	OBJECT_3D_SURFACE_INFORMATION *surfaces;
	int specular;
	VIEWPOINT world;

	database = get_object_3d_database(object->geometry_id);
	geometry = get_object_3d_geometry_ptr(object->geometry_id);
	set_d3d_texture_stage_state_without_flush(0, 1, 4);
	set_d3d_texture_stage_state_without_flush(0, 2, 2);
	set_d3d_texture_stage_state_without_flush(0, 3, 0);
	set_d3d_texture_stage_state_without_flush(0, 4, 4);
	set_d3d_texture_stage_state_without_flush(0, 5, 2);
	set_d3d_texture_stage_state_without_flush(0, 6, 0);
	set_d3d_texture_stage_state_without_flush(1, 1, 1);
	set_d3d_texture_stage_state_without_flush(1, 4, 1);
	fog.w = fog_colour.a / 255.0f;
	fog.x = -fog.w / (fog_end - fog_minimum);
	fog.y = fog_minimum * fog.w / (fog_end - fog_minimum) + 1.0f;
	fog.w = 1.0f - fog.w;
	memcpy(&vertex_shader_constants[SHADER_CONSTANTS_CAMERA_FOG], &fog, sizeof(VECTOR));
	set_vertex_shader_constants(SHADER_CONSTANTS_CAMERA_FOG, 1);
	set_d3d_render_state_without_flush(0x23, 0);
	set_d3d_render_state_without_flush(0x8c, 3);
	set_d3d_software_vertex_processing(1);
	set_geometry_shader_buffers(geometry);
	multiply_4d_matrix_matrix(&world, matrix, &current_3d_viewing_matrix);
	get_4d_transpose_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD], &world);
	multiply_4d_matrix_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_PROJECTION], &object_3d_projection_matrix, (VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD]);
	set_vertex_shader_constants(SHADER_CONSTANTS_PROJECTION, 8);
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
	if (instance->fades && object_3d_fading)
		pass = 0;
	else
		pass = 1;
	for (; pass < 2; pass++)
	{
		int loop;
		OBJECT_3D_SURFACE *succ;

		if (pass == 0)
			surfaces = &geometry->opaque;
		else
			surfaces = &geometry->translucent;
		current_object_3d_surface = surfaces->surfaces;
		for (loop = surfaces->number_of_surfaces; loop > 0; loop--)
		{
			succ = read_object_3d_surface_header(current_object_3d_surface);
			if (geometry->translucent.flags.skinned_geometry)
				set_shader_bone_constants(instance);
			set_object_3d_texture_transforms(instance, 0);
			if (current_object_3d_surface->flags.additive)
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
			if (current_object_3d_surface->texture_index != NO_TEXTURE)
				current_object_3d_texture = database->system_textures[current_object_3d_surface->texture_index];
			else
				current_object_3d_texture = textsys_state_11;
			set_d3d_texture_without_flush(0, current_object_3d_texture);
			vertex_shader_constants[SHADER_CONSTANTS_AMBIENT] = object_3d_environment_light.ambient;
			vertex_shader_constants[SHADER_CONSTANTS_AMBIENT].w = 1.0f;
			set_shader_colour_constants();
			if (current_object_3d_surface->flags.reflective)
				reflective = 1;
			if (current_object_3d_surface->flags.specular)
				specular = 1;
			set_vertex_shader_constants(SHADER_CONSTANTS_COLOUR, 1);
			set_vertex_shader_constants(SHADER_CONSTANTS_AMBIENT, 1);
			set_d3d_pipeline_type(2);
			set_pixel_shader(-1);
			set_vertex_declaration(0);
			if (current_object_3d_surface->flags.texture_transform)
			{
				set_object_3d_texture_transforms(instance, 0);
				if (current_object_3d_surface->flags.luminous || current_object_3d_surface->flags.additive)
					set_vertex_shader(0x14);
				else
					set_vertex_shader(0x13);
			}
			else if (current_object_3d_surface->flags.luminous || current_object_3d_surface->flags.additive)
			{
				if (geometry->opaque.flags.skinned_geometry)
					set_vertex_shader(0x10);
				else
					set_vertex_shader(3);
			}
			else
			{
				if (geometry->opaque.flags.skinned_geometry)
					set_vertex_shader(0xf);
				else
					set_vertex_shader(0);
			}
			draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
			current_object_3d_surface = succ;
		}
		set_d3d_texture_stage_state_without_flush(0, 24, 0);
		if (specular)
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
			set_d3d_texture_stage_state_without_flush(1, 1, 1);
			set_d3d_texture_stage_state_without_flush(1, 4, 1);
			current_object_3d_surface = surfaces->surfaces;
			for (loop = surfaces->number_of_surfaces; loop > 0; loop--)
			{
				succ = read_object_3d_surface_header(current_object_3d_surface);
				if (current_object_3d_surface->flags.specular)
				{
					vertex_shader_constants[SHADER_CONSTANTS_AMBIENT] = object_3d_environment_light.ambient;
					vertex_shader_constants[SHADER_CONSTANTS_AMBIENT].w = 1.0f;
					set_shader_colour_constants();
					set_shader_reflection_constants();
					set_shader_specular_constants();
					set_vertex_shader_constants(SHADER_CONSTANTS_COLOUR, 4);
					draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
				}
				current_object_3d_surface = succ;
			}
			set_d3d_texture_stage_state_without_flush(0, 1, 4);
			set_d3d_texture_stage_state_without_flush(0, 2, 2);
			set_d3d_texture_stage_state_without_flush(0, 3, 0);
			set_d3d_texture_stage_state_without_flush(0, 4, 4);
			set_d3d_texture_stage_state_without_flush(0, 5, 2);
			set_d3d_texture_stage_state_without_flush(0, 6, 0);
		}
		if (reflective && environment_maps_allowed && current_object_3d_specular_texture)
		{
			set_d3d_render_state_without_flush(0x13, 2);
			set_d3d_render_state_without_flush(0x14, 2);
			set_d3d_render_state_without_flush(0x22, *(unsigned long *)&sys_col_black);
			set_d3d_pipeline_type(2);
			set_vertex_shader(2);
			set_vertex_declaration(0);
			set_pixel_shader(-1);
			set_d3d_texture_without_flush(0, current_object_3d_specular_texture);
			current_object_3d_surface = geometry->translucent.surfaces;
			for (loop = geometry->translucent.number_of_surfaces; loop > 0; loop--)
			{
				succ = read_object_3d_surface_header(current_object_3d_surface);
				if (current_object_3d_surface->flags.reflective)
				{
					vertex_shader_constants[SHADER_CONSTANTS_AMBIENT] = object_3d_environment_light.ambient;
					vertex_shader_constants[SHADER_CONSTANTS_AMBIENT].w = 1.0f;
					set_shader_colour_constants();
					set_shader_reflection_constants();
					set_shader_specular_constants();
					set_vertex_shader_constants(SHADER_CONSTANTS_COLOUR, 4);
					draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
				}
				current_object_3d_surface = succ;
			}
		}
	}
}

// FUNCTION: 0x455ad0
void ffp2_draw_lit_object(TRANSLUCENT_OBJECT *object, VIEWPOINT *matrix, OBJECT_3D_INSTANCE *instance)
{
	OBJECT_3D *geometry;
	OBJECT_3D_DATABASE_INFO *database;
	OBJECT_3D_SURFACE_INFORMATION *surfaces;
	int pass;
	OBJECT_3D_SURFACE *succ;

	database = get_object_3d_database(object->geometry_id);
	geometry = get_object_3d_geometry_ptr(object->geometry_id);
	set_d3d_texture_stage_state_without_flush(0, 1, 4);
	set_d3d_texture_stage_state_without_flush(0, 2, 2);
	set_d3d_texture_stage_state_without_flush(0, 3, 0);
	set_d3d_texture_stage_state_without_flush(0, 4, 4);
	set_d3d_texture_stage_state_without_flush(0, 5, 2);
	set_d3d_texture_stage_state_without_flush(0, 6, 0);
	set_d3d_texture_stage_state_without_flush(1, 1, 1);
	set_d3d_texture_stage_state_without_flush(1, 4, 1);
	set_d3d_render_state_without_flush(0x23, 0);
	set_d3d_render_state_without_flush(0x8c, 3);
	set_d3d_software_vertex_processing(0);
	set_geometry_buffers(database, geometry, NULL, NULL);
	set_d3d_render_state_without_flush(0x89, 1);
	set_d3d_render_state_without_flush(0x91, 0);
	set_d3d_render_state_without_flush(0x93, 0);
	set_d3d_render_state_without_flush(0x92, 0);
	set_d3d_render_state_without_flush(0x94, 0);
	set_d3d_texture_stage_state_without_flush(1, 1, 1);
	set_d3d_texture_stage_state_without_flush(1, 4, 1);
	set_d3d_world_matrix(matrix);
	set_d3d_light(&object_3d_environment_light.ambient, &object_3d_environment_light.diffuse, &object_3d_environment_light.direction);
	if (instance->fades && object_3d_fading)
		pass = 0;
	else
		pass = 1;
	for (; pass < 2; pass++)
	{
		int loop;

		if (pass == 0)
			surfaces = &geometry->opaque;
		else
			surfaces = &geometry->translucent;
		current_object_3d_surface = surfaces->surfaces;
		for (loop = surfaces->number_of_surfaces; loop > 0; loop--)
		{
			RGB_COLOUR colour;

			succ = read_object_3d_surface_header(current_object_3d_surface);
			set_object_3d_texture_transforms(instance, 1);
			if (current_object_3d_surface->flags.specular)
				object_3d_specular_active = object_3d_specular_enabled;
			else
				object_3d_specular_active = 0;
			set_d3d_render_state_without_flush(0x1d, object_3d_specular_active);
			colour.r = object_3d_surface_rgba.r;
			colour.g = object_3d_surface_rgba.g;
			colour.b = object_3d_surface_rgba.b;
			colour.a = current_object_3d_surface_translucency * object_3d_fade * object_3d_surface_rgba.a;
			if (current_object_3d_surface->flags.luminous || current_object_3d_surface->flags.additive)
				set_d3d_emissive_material(colour);
			else
				set_d3d_material(colour, current_object_3d_surface_specular_colour);
			if (current_object_3d_surface->texture_index != NO_TEXTURE)
				current_object_3d_texture = database->system_textures[current_object_3d_surface->texture_index];
			else
				current_object_3d_texture = textsys_state_11;
			set_d3d_texture_without_flush(0, current_object_3d_texture);
			if (current_object_3d_surface->flags.additive)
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
			draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
			if (current_object_3d_surface->flags.reflective && environment_maps_allowed && current_object_3d_specular_texture)
			{
				VECTOR ambient;
				VECTOR diffuse;
				VIEWPOINT texture_matrix;

				ambient = object_3d_environment_light.ambient;
				diffuse = object_3d_environment_light.diffuse;
				set_d3d_texture_without_flush(0, current_object_3d_specular_texture);
				set_d3d_render_state_without_flush(0x1d, 0);
				set_d3d_render_state_without_flush(0x1b, 1);
				set_d3d_render_state_without_flush(0x13, 2);
				set_d3d_render_state_without_flush(0x14, 2);
				set_d3d_texture_stage_state_without_flush(0, 11, 0x30000);
				set_d3d_texture_stage_state_without_flush(0, 24, 2);
				texture_matrix.xv.x = 0.5f;
				texture_matrix.xv.y = 0.0f;
				texture_matrix.xv.z = 0.0f;
				texture_matrix.xv.w = 0.0f;
				texture_matrix.yv.x = 0.0f;
				texture_matrix.yv.y = -0.5f;
				texture_matrix.yv.z = 0.0f;
				texture_matrix.yv.w = 0.0f;
				texture_matrix.zv.x = 0.0f;
				texture_matrix.zv.y = 0.0f;
				texture_matrix.zv.z = 0.0f;
				texture_matrix.zv.w = 0.0f;
				texture_matrix.position.x = 0.5f;
				texture_matrix.position.y = 0.5f;
				texture_matrix.position.z = 0.0f;
				texture_matrix.position.w = 1.0f;
				set_d3d_transform(0x10, &texture_matrix);
				set_d3d_reflection_material();
				draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
				object_3d_environment_light.ambient = ambient;
				object_3d_environment_light.diffuse = diffuse;
				set_d3d_light(&object_3d_environment_light.ambient, &object_3d_environment_light.diffuse, &object_3d_environment_light.direction);
				set_d3d_texture_stage_state_without_flush(0, 11, 0);
				set_d3d_texture_stage_state_without_flush(0, 24, 0);
			}
			current_object_3d_surface = succ;
		}
	}
}

/* source uncertain: the parameter matrix used again as a pointer to view and world */
// FUNCTION: 0x455fd0
void ffp2_draw_prelit_skinned_object(TRANSLUCENT_OBJECT *object, VIEWPOINT *matrix, OBJECT_3D_INSTANCE *instance)
{
	int pass;
	OBJECT_3D *geometry;
	VECTOR fog;
	OBJECT_3D_DATABASE_INFO *database;
	int loop;
	OBJECT_3D_SURFACE_INFORMATION *surfaces;
	VIEWPOINT world;

	database = get_object_3d_database(object->geometry_id);
	geometry = get_object_3d_geometry_ptr(object->geometry_id);
	set_d3d_texture_stage_state_without_flush(0, 1, 4);
	set_d3d_texture_stage_state_without_flush(0, 2, 2);
	set_d3d_texture_stage_state_without_flush(0, 3, 0);
	set_d3d_texture_stage_state_without_flush(0, 4, 4);
	set_d3d_texture_stage_state_without_flush(0, 5, 2);
	set_d3d_texture_stage_state_without_flush(0, 6, 0);
	set_d3d_texture_stage_state_without_flush(1, 1, 1);
	set_d3d_texture_stage_state_without_flush(1, 4, 1);
	fog.w = fog_colour.a / 255.0f;
	fog.x = -fog.w / (fog_end - fog_minimum);
	{
		float value = fog_minimum * fog.w / (fog_end - fog_minimum) + 1.0f;

		fog.y = value;
	}
	fog.w = 1.0f - fog.w;
	memcpy(&vertex_shader_constants[SHADER_CONSTANTS_CAMERA_FOG], &fog, sizeof(VECTOR));
	set_vertex_shader_constants(SHADER_CONSTANTS_CAMERA_FOG, 1);
	set_d3d_render_state_without_flush(0x23, 0);
	set_d3d_render_state_without_flush(0x8c, 3);
	set_d3d_software_vertex_processing(1);
	set_geometry_shader_buffers(geometry);
	if (geometry->opaque.flags.world_coordinates)
	{
		VIEWPOINT view;

		matrix = &view;
		set_4d_identity_matrix(matrix);
		view.position.x = -visual_3d_vp->position.x;
		view.position.y = -visual_3d_vp->position.y;
		view.position.z = -visual_3d_vp->position.z;
		view.position.w = 1.0f;
		matrix = &world;
		multiply_4d_matrix_matrix(matrix, &view, &current_3d_viewing_matrix);
	}
	else
		multiply_4d_matrix_matrix(&world, matrix, &current_3d_viewing_matrix);
	matrix = &world;
	get_4d_transpose_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD], matrix);
	multiply_4d_matrix_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_PROJECTION], &object_3d_projection_matrix, (VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_WORLD]);
	set_vertex_shader_constants(SHADER_CONSTANTS_PROJECTION, 4);
	set_vertex_shader_constants(SHADER_CONSTANTS_WORLD, 4);
	if (instance->fades && object_3d_fading)
		pass = 0;
	else
		pass = 1;
	set_d3d_pipeline_type(2);
	set_pixel_shader(-1);
	for (; pass < 2; pass++)
	{
		if (pass == 0)
			surfaces = &geometry->opaque;
		else
			surfaces = &geometry->translucent;
		current_object_3d_surface = surfaces->surfaces;
		for (loop = surfaces->number_of_surfaces; loop > 0; loop--)
		{
			OBJECT_3D_SURFACE *succ;

			succ = read_object_3d_surface_header(current_object_3d_surface);
			if (surfaces->flags.skinned_geometry)
				set_shader_bone_constants(instance);
			if (current_object_3d_surface->flags.texture_transform)
			{
				VIEWPOINT *transform;

				if (surfaces->flags.skinned_geometry)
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
				transform = get_object_3d_texture_transform(instance, current_object_3d_texture_transform_index);
				if (transform)
				{
					get_4d_transpose_matrix((VIEWPOINT *)&vertex_shader_constants[SHADER_CONSTANTS_TEXTURE_MATRIX], transform);
					set_vertex_shader_constants(SHADER_CONSTANTS_TEXTURE_MATRIX, 4);
				}
				else
				{
#line 2773 "\modules5\3d\pc\3dr_ffp2.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Unable to find texture transform matrix");
				}
			}
			else if (surfaces->flags.skinned_geometry)
			{
				set_vertex_shader(0x11);
				set_vertex_declaration(8);
			}
			else
			{
				set_vertex_shader(7);
				set_vertex_declaration(3);
			}
			if (current_object_3d_surface->flags.additive)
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
			if (current_object_3d_surface->texture_index != NO_TEXTURE)
				current_object_3d_texture = database->system_textures[current_object_3d_surface->texture_index];
			else
				current_object_3d_texture = textsys_state_11;
			set_d3d_texture_without_flush(0, current_object_3d_texture);
			draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
			current_object_3d_surface = succ;
		}
	}
}

/* source uncertain: the surface loop as if and do, a for everywhere else */
// FUNCTION: 0x456440
void ffp2_draw_lit_skinned_object(TRANSLUCENT_OBJECT *object, VIEWPOINT *matrix, OBJECT_3D_INSTANCE *instance)
{
	OBJECT_3D_DATABASE_INFO *database;
	OBJECT_3D_SURFACE_INFORMATION *surfaces;
	OBJECT_3D *geometry;
	OBJECT_3D_SURFACE *succ;
	VECTOR fog;
	int pass;
	int loop;

	database = get_object_3d_database(object->geometry_id);
	geometry = get_object_3d_geometry_ptr(object->geometry_id);
	set_d3d_texture_stage_state_without_flush(0, 1, 4);
	set_d3d_texture_stage_state_without_flush(0, 2, 2);
	set_d3d_texture_stage_state_without_flush(0, 3, 0);
	set_d3d_texture_stage_state_without_flush(0, 4, 4);
	set_d3d_texture_stage_state_without_flush(0, 5, 2);
	set_d3d_texture_stage_state_without_flush(0, 6, 0);
	set_d3d_texture_stage_state_without_flush(1, 1, 1);
	set_d3d_texture_stage_state_without_flush(1, 4, 1);
	fog.w = fog_colour.a / 255.0f;
	fog.x = -fog.w / (fog_end - fog_minimum);
	fog.y = fog_minimum * fog.w / (fog_end - fog_minimum) + 1.0f;
	fog.w = 1.0f - fog.w;
	memcpy(&vertex_shader_constants[SHADER_CONSTANTS_CAMERA_FOG], &fog, sizeof(VECTOR));
	set_d3d_render_state_without_flush(0x23, 0);
	set_d3d_render_state_without_flush(0x8c, 3);
	set_d3d_software_vertex_processing(0);
	set_geometry_buffers(database, geometry, NULL, NULL);
	set_d3d_render_state_without_flush(0x89, 0);
	set_d3d_render_state_without_flush(0x91, 2);
	set_d3d_render_state_without_flush(0x93, 2);
	set_d3d_render_state_without_flush(0x92, 2);
	set_d3d_render_state_without_flush(0x94, 1);
	set_d3d_render_state_without_flush(0x1d, 0);
	if (geometry->opaque.flags.world_coordinates)
		set_d3d_camera_relative_world_matrix();
	else
		set_d3d_world_matrix(matrix);
	if (instance->fades && object_3d_fading)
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
		loop = surfaces->number_of_surfaces;
		if (loop > 0)
		{
			do
			{
				succ = read_object_3d_surface_header(current_object_3d_surface);
				set_object_3d_texture_transforms(instance, 1);
				if (current_object_3d_surface->texture_index != NO_TEXTURE)
					current_object_3d_texture = database->system_textures[current_object_3d_surface->texture_index];
				else
					current_object_3d_texture = textsys_state_11;
				set_d3d_texture_without_flush(0, current_object_3d_texture);
				if (current_object_3d_surface->flags.additive)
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
				draw_object_3d_triangles(current_object_3d_surface->first_vertex, current_object_3d_surface->number_of_vertices, current_object_3d_surface->first_index, current_object_3d_surface->number_of_indices);
				current_object_3d_surface = succ;
				loop--;
			}
			while (loop > 0);
		}
	}
}
