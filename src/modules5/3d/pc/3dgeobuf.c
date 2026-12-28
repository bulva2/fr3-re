/* \modules5\3d\pc\3dgeobuf.c: collects the geometry of the objects that will be drawn, sorted by texture, and passes it to the
   renderer of the graphics card's pipeline (3dr_*.c). Names are ours. Original range 0x448c50-0x4493a9. */

#include <stddef.h>
#include <debug.h>
#include <d3dwrap.h>
#include <3dgeobuf.h>

#define MAXIMUM_GEOMETRY_SURFACES 0x2000
#define MAXIMUM_TRANSLUCENT_SURFACES 256
#define MAXIMUM_GEOMETRY_SLOTS 0x400

extern OBJECT_3D_SURFACE *current_object_3d_surface;

GEOMETRY_SURFACE geometry_surfaces[MAXIMUM_GEOMETRY_SURFACES];
BUFFERED_SHADOWS translucent_surface_buffer[MAXIMUM_TRANSLUCENT_SURFACES];
GEOMETRY_SLOT object_slots[MAXIMUM_GEOMETRY_SLOTS];
BUFFERED_SHADOWS *translucent_list_head;
int number_of_translucent_surfaces;
int number_of_geometry_slots;
int number_of_geometry_surfaces;
TEXTURE_GROUP_POOL texture_group_pool_1;
TEXTURE_GROUP_POOL texture_group_pool_2;

extern OBJECT_3D_TEXTURE_ID current_object_3d_surface_dark_texture;
extern OBJECT_3D_TEXTURE_ID current_object_3d_surface_shadow_texture;
extern int get_renderer_type(void);
extern void set_d3d_render_state_without_flush(int state, int value);
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, int value);

// FUNCTION: 0x448c50
void initialise_geometry_buffers(void)
{
	texture_group_pool_1.number_of_groups = 0;
	texture_group_pool_2.number_of_groups = 0;
	number_of_geometry_surfaces = 0;
	number_of_geometry_slots = 0;
	number_of_translucent_surfaces = 0;
	translucent_list_head = NULL;
	switch (get_renderer_type())
	{
		case 1:
			ffp1_initialise_buffered_surfaces();
			break;
		default:
#line 65 "\modules5\3d\pc\3dgeobuf.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid pipeline");
			break;
		case 3:
			vps1_initialise_buffered_surfaces();
			break;
		case 4:
			vps2_initialise_buffered_surfaces();
			break;
		case 2:
			ffp2_initialise_buffered_surfaces();
			break;
	}
}

// FUNCTION: 0x448cd0
GEOMETRY_SLOT *add_geometry_slot(OBJECT_3D_DATABASE_INFO *database, OBJECT_3D *geometry, int outcode)
{
	int index;

	if (number_of_geometry_slots >= MAXIMUM_GEOMETRY_SLOTS)
		return NULL;
	index = number_of_geometry_slots;
	object_slots[index].database = database;
	object_slots[index].outcode = outcode;
	object_slots[index].geometry = geometry;
	object_slots[index].succ = NULL;
	object_slots[index].surfaces = NULL;
	object_slots[index].unread_7c = 0;
	object_slots[index].reflective = 0;
	number_of_geometry_slots++;
	return &object_slots[number_of_geometry_slots - 1];
}

// FUNCTION: 0x448d40
int get_texture_hash(TEXTURE *texture)
{
	return ((int)texture >> 3) & (NUMBER_OF_TEXTURE_HASHES - 1);
}

/* Finds or adds the group of the current surface's textures. */
// FUNCTION: 0x448d50
TEXTURE_GROUP *get_texture_group(GEOMETRY_SLOT *slot, TEXTURE_GROUP_TABLE *table, TEXTURE_GROUP_POOL *pool)
{
	OBJECT_3D_DATABASE_INFO *database;
	TEXTURE *texture;
	TEXTURE *dark_texture;
	TEXTURE *shadow_texture;
	TEXTURE_GROUP *group;
	int hash;

	table->used = 1;
	database = slot->database;
	texture = NULL;
	dark_texture = NULL;
	shadow_texture = NULL;
	if (current_object_3d_surface->texture_index != 0xffff)
		texture = database->system_textures[current_object_3d_surface->texture_index];
	if (current_object_3d_surface->flags.shadow_mapped)
		shadow_texture = database->system_textures[current_object_3d_surface_shadow_texture.index];
	if (current_object_3d_surface->flags.dark_mapped)
		dark_texture = database->system_textures[current_object_3d_surface_dark_texture.index];
	hash = get_texture_hash(texture);
	group = table->groups[hash];
	while (group)
	{
		if (texture == group->texture && dark_texture == group->dark_texture && shadow_texture == group->shadow_texture)
			return group;
		group = group->succ;
	}
	group = &pool->groups[pool->number_of_groups];
	group->head = NULL;
	group->tail = NULL;
	group->texture = texture;
	group->dark_texture = dark_texture;
	group->shadow_texture = shadow_texture;
	pool->number_of_groups++;
	group->succ = table->groups[hash];
	table->groups[hash] = group;
	return group;
}

// FUNCTION: 0x448e60
GEOMETRY_SURFACE *get_free_geometry_surface(void)
{
	GEOMETRY_SURFACE *surface;

	if (number_of_geometry_surfaces >= MAXIMUM_GEOMETRY_SURFACES)
		return NULL;
	surface = &geometry_surfaces[number_of_geometry_surfaces];
	number_of_geometry_surfaces++;
	return surface;
}

/* Adds the current surface to a group, sorted by its first vertex. */
// FUNCTION: 0x448e90
GEOMETRY_SURFACE *add_surface_to_texture_group(GEOMETRY_SLOT *slot, TEXTURE_GROUP *group)
{
	GEOMETRY_SURFACE *new_surface;
	GEOMETRY_SURFACE *current;

	new_surface = get_free_geometry_surface();
	if (new_surface)
	{
		new_surface->surface = current_object_3d_surface;
		new_surface->slot = slot;
		current = group->head;
		while (current)
		{
			if (current->surface->first_vertex > current_object_3d_surface->first_vertex)
				break;
			current = current->succ;
		}
		if (current)
		{
			new_surface->succ = current;
			new_surface->pred = current->pred;
			current->pred = new_surface;
			if (new_surface->pred)
				new_surface->pred->succ = new_surface;
			else
				group->head = new_surface;
		}
		else
		{
			new_surface->succ = NULL;
			new_surface->pred = group->tail;
			if (new_surface->pred)
				new_surface->pred->succ = new_surface;
			else
				group->head = new_surface;
			group->tail = new_surface;
		}
	}
	return new_surface;
}

// FUNCTION: 0x448f50
void add_geometry_slot_surfaces(GEOMETRY_SLOT *slot)
{
	switch (get_renderer_type())
	{
		case 1:
			ffp1_add_buffered_surface(slot);
			break;
		default:
#line 332 "\modules5\3d\pc\3dgeobuf.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid pipeline");
			break;
		case 3:
			vps1_add_buffered_surface(slot);
			break;
		case 4:
			vps2_add_buffered_surface(slot);
			break;
		case 2:
			ffp2_add_buffered_surface(slot);
			break;
	}
}

// FUNCTION: 0x448fc0
void add_geometry_slot_translucent_surfaces(GEOMETRY_SLOT *slot)
{
	switch (get_renderer_type())
	{
		case 1:
			ffp1_add_buffered_translucent_surface(slot);
			break;
		default:
#line 377 "\modules5\3d\pc\3dgeobuf.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid pipeline");
			break;
		case 3:
			vps1_add_buffered_translucent_surface(slot);
			break;
		case 4:
			vps2_add_buffered_translucent_surface(slot);
			break;
		case 2:
			ffp2_add_buffered_translucent_surface(slot);
			break;
	}
}

// FUNCTION: 0x449020
void add_buffered_shadows(VIEWPOINT *vp, object_3d_id_number geometry_id, SCENE_SHADOW *shadows, GEOMETRY_SLOT *slot)
{
	BUFFERED_SHADOWS *surface;

	surface = &translucent_surface_buffer[number_of_translucent_surfaces];
	surface->geometry_id = geometry_id;
	surface->vp = vp;
	surface->shadows = shadows;
	surface->slot = slot;
	surface->succ = translucent_list_head;
	translucent_list_head = surface;
	number_of_translucent_surfaces++;
}

// FUNCTION: 0x449080
void draw_geometry_buffers(void)
{
	switch (get_renderer_type())
	{
		case 1:
			ffp1_render_buffered_surfaces();
			break;
		default:
#line 446 "\modules5\3d\pc\3dgeobuf.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid pipeline");
			break;
		case 3:
			vps1_render_buffered_surfaces();
			break;
		case 4:
			vps2_render_buffered_surfaces();
			break;
		case 2:
			ffp2_render_buffered_surfaces();
			break;
	}
}

// FUNCTION: 0x4490f0
void draw_translucent_geometry_buffers(void)
{
	switch (get_renderer_type())
	{
		case 1:
			ffp1_render_buffered_translucent_surfaces();
			break;
		default:
#line 491 "\modules5\3d\pc\3dgeobuf.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid pipeline");
			break;
		case 3:
			vps1_render_buffered_translucent_surfaces();
			break;
		case 4:
			vps2_render_buffered_translucent_surfaces();
			break;
		case 2:
			ffp2_render_buffered_translucent_surfaces();
			break;
	}
}

// FUNCTION: 0x449160
void draw_buffered_shadows(void)
{
	BUFFERED_SHADOWS *surface;

	if (!translucent_list_head)
		return;
	set_d3d_render_state_without_flush(0x1d, 0);
	set_d3d_render_state_without_flush(0x1b, 1);
	set_d3d_render_state_without_flush(0xf, 1);
	set_d3d_render_state_without_flush(0x18, 1);
	set_d3d_render_state_without_flush(0xe, 0);
	set_d3d_render_state_without_flush(0x91, 0);
	set_d3d_render_state_without_flush(0x93, 0);
	set_d3d_render_state_without_flush(0x92, 0);
	set_d3d_render_state_without_flush(0x94, 0);
	set_d3d_texture_stage_state_without_flush(0, 1, 4);
	set_d3d_texture_stage_state_without_flush(0, 2, 2);
	set_d3d_texture_stage_state_without_flush(0, 3, 0);
	set_d3d_texture_stage_state_without_flush(0, 4, 4);
	set_d3d_texture_stage_state_without_flush(0, 5, 2);
	set_d3d_texture_stage_state_without_flush(0, 6, 0);
	set_d3d_texture_stage_state_without_flush(1, 1, 1);
	set_d3d_texture_stage_state_without_flush(1, 4, 1);
	surface = translucent_list_head;
	switch (get_renderer_type())
	{
		case 1:
			while (surface)
			{
				ffp1_render_object_3d_buffered_shadows(surface);
				surface = surface->succ;
			}
			break;
		default:
#line 579 "\modules5\3d\pc\3dgeobuf.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid pipeline");
			break;
		case 3:
			while (surface)
			{
				vps1_render_object_3d_buffered_shadows(surface);
				surface = surface->succ;
			}
			break;
		case 4:
			while (surface)
			{
				vps2_render_object_3d_buffered_shadows(surface);
				surface = surface->succ;
			}
			break;
		case 2:
			while (surface)
			{
				ffp2_render_object_3d_buffered_shadows(surface);
				surface = surface->succ;
			}
			break;
	}
	set_d3d_texture_stage_state_without_flush(0, 11, 0);
	set_d3d_texture_stage_state_without_flush(0, 24, 0);
	set_d3d_render_state_without_flush(0x1b, 0);
	set_d3d_render_state_without_flush(0x18, 0x7f);
	set_d3d_render_state_without_flush(0xe, 1);
}

// FUNCTION: 0x449350
void draw_geometry_object(TRANSLUCENT_OBJECT *object, VIEWPOINT *vp, OBJECT_3D_INSTANCE *instance)
{
	switch (get_renderer_type())
	{
		case 1:
			ffp1_draw_object(object, vp, instance);
			break;
		default:
#line 655 "\modules5\3d\pc\3dgeobuf.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid pipeline");
			break;
		case 3:
			vps1_draw_object(object, vp, instance);
			break;
		case 4:
			vps2_draw_object(object, vp, instance);
			break;
		case 2:
			ffp2_draw_object(object, vp, instance);
			break;
	}
}
