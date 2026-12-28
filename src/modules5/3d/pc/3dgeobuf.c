/* \modules5\3d\pc\3dgeobuf.c: collects the geometry of the objects that will be drawn, sorted by texture, and passes it to the
   renderer of the graphics card's pipeline (3dr_*.c). Names are ours. Original range 0x448c50-0x4493a9. */

#include <stddef.h>
#include <debug.h>
#include <d3dwrap.h>

#define MAXIMUM_GEOMETRY_SURFACES 0x2000
#define MAXIMUM_TRANSLUCENT_SURFACES 256
#define MAXIMUM_GEOMETRY_SLOTS 0x400
#define MAXIMUM_TEXTURE_GROUPS 0x400
#define NUMBER_OF_TEXTURE_HASHES 64

#define SURFACE_LUMINOUS 0x40
#define SURFACE_SPECULAR 0x80

typedef struct TEXTURE TEXTURE;

/* known members only */
typedef struct
{
	unsigned char flags;
	unsigned char unknown_1;
	unsigned short texture;
	int unknown_4;
	unsigned short first_point;
	unsigned short first_index;
	unsigned short number_of_points;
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
	char unknown_0[0x70];
	OBJECT_3D_DATABASE *database;
	void *geometry;
	void *object;
	int data_7c;
	int data_80;
	char unknown_84[8];
	int data_8c;
	int data_90;
	int data_94;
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

typedef struct TRANSLUCENT_SURFACE
{
	void *data_0;
	void *data_4;
	void *data_8;
	int data_c;
	struct TRANSLUCENT_SURFACE *succ;
} TRANSLUCENT_SURFACE;

extern OBJECT_3D_SURFACE *current_object_3d_surface;
extern OBJECT_3D_SURFACE current_object_3d_surface_dark_texture;
extern OBJECT_3D_SURFACE current_object_3d_surface_shadow_texture;

extern int get_renderer_type(void);
extern void set_d3d_render_state_without_flush(int state, int value);
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, int value);
extern void ffp1_initialise_buffered_surfaces(void);
extern void ffp2_initialise_buffered_surfaces(void);
extern void vps1_initialise_buffered_surfaces(void);
extern void vps2_initialise_buffered_surfaces(void);
extern void ffp1_add_buffered_surface(GEOMETRY_SLOT *slot);
extern void ffp2_add_buffered_surface(GEOMETRY_SLOT *slot);
extern void vps1_add_buffered_surface(GEOMETRY_SLOT *slot);
extern void vps2_add_buffered_surface(GEOMETRY_SLOT *slot);
extern void ffp1_add_buffered_translucent_surface(GEOMETRY_SLOT *slot);
extern void ffp2_add_buffered_translucent_surface(GEOMETRY_SLOT *slot);
extern void vps1_add_buffered_translucent_surface(GEOMETRY_SLOT *slot);
extern void vps2_add_buffered_translucent_surface(GEOMETRY_SLOT *slot);
extern void ffp1_render_buffered_surfaces(void);
extern void ffp2_render_buffered_surfaces(void);
extern void vps1_render_buffered_surfaces(void);
extern void vps2_render_buffered_surfaces(void);
extern void ffp1_render_buffered_translucent_surfaces(void);
extern void ffp2_render_buffered_translucent_surfaces(void);
extern void vps1_render_buffered_translucent_surfaces(void);
extern void vps2_render_buffered_translucent_surfaces(void);
extern void ffp1_render_object_3d_buffered_shadows(TRANSLUCENT_SURFACE *surface);
extern void ffp2_render_object_3d_buffered_shadows(TRANSLUCENT_SURFACE *surface);
extern void vps1_render_object_3d_buffered_shadows(TRANSLUCENT_SURFACE *surface);
extern void vps2_render_object_3d_buffered_shadows(TRANSLUCENT_SURFACE *surface);
extern void ffp1_draw_object(void *data, void *geometry, int type);
extern void ffp2_draw_object(void *data, void *geometry, int type);
extern void vps1_draw_object(void *data, void *geometry, int type);
extern void vps2_draw_object(void *data, void *geometry, int type);

GEOMETRY_SURFACE geometry_surfaces[MAXIMUM_GEOMETRY_SURFACES];
TRANSLUCENT_SURFACE translucent_surface_buffer[MAXIMUM_TRANSLUCENT_SURFACES];
GEOMETRY_SLOT object_slots[MAXIMUM_GEOMETRY_SLOTS];
TRANSLUCENT_SURFACE *translucent_list_head;
int number_of_translucent_surfaces;
int number_of_geometry_slots;
int number_of_geometry_surfaces;
TEXTURE_GROUP_POOL texture_group_pool_1;
TEXTURE_GROUP_POOL texture_group_pool_2;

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
GEOMETRY_SLOT *add_geometry_slot(OBJECT_3D_DATABASE *database, void *geometry, void *object)
{
	int index;

	if (number_of_geometry_slots >= MAXIMUM_GEOMETRY_SLOTS)
		return NULL;
	index = number_of_geometry_slots;
	object_slots[index].database = database;
	object_slots[index].object = object;
	object_slots[index].geometry = geometry;
	object_slots[index].data_94 = 0;
	object_slots[index].data_8c = 0;
	object_slots[index].data_7c = 0;
	object_slots[index].data_80 = 0;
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
	OBJECT_3D_DATABASE *database;
	TEXTURE *texture;
	TEXTURE *specular_texture;
	TEXTURE *luminous_texture;
	TEXTURE_GROUP *group;
	int hash;

	table->used = 1;
	database = slot->database;
	texture = NULL;
	specular_texture = NULL;
	luminous_texture = NULL;
	if (current_object_3d_surface->texture != 0xffff)
		texture = database->textures[current_object_3d_surface->texture];
	if (current_object_3d_surface->flags & SURFACE_LUMINOUS)
		luminous_texture = database->textures[current_object_3d_surface_shadow_texture.texture];
	if (current_object_3d_surface->flags & SURFACE_SPECULAR)
		specular_texture = database->textures[current_object_3d_surface_dark_texture.texture];
	hash = get_texture_hash(texture);
	group = table->groups[hash];
	while (group)
	{
		if (texture == group->texture && specular_texture == group->specular_texture && luminous_texture == group->luminous_texture)
			return group;
		group = group->succ;
	}
	group = &pool->groups[pool->number_of_groups];
	group->head = NULL;
	group->tail = NULL;
	group->texture = texture;
	group->specular_texture = specular_texture;
	group->luminous_texture = luminous_texture;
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

/* Adds the current surface to a group, sorted by its first point. */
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
			if (current->surface->first_point > current_object_3d_surface->first_point)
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
void add_translucent_surface(void *data_4, void *data_0, void *data_8, int data_c)
{
	TRANSLUCENT_SURFACE *surface;

	surface = &translucent_surface_buffer[number_of_translucent_surfaces];
	surface->data_0 = data_0;
	surface->data_4 = data_4;
	surface->data_8 = data_8;
	surface->data_c = data_c;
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
void draw_translucent_surfaces(void)
{
	TRANSLUCENT_SURFACE *surface;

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
void draw_geometry_object(void *data, void *geometry, int type)
{
	switch (get_renderer_type())
	{
		case 1:
			ffp1_draw_object(data, geometry, type);
			break;
		default:
#line 655 "\modules5\3d\pc\3dgeobuf.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid pipeline");
			break;
		case 3:
			vps1_draw_object(data, geometry, type);
			break;
		case 4:
			vps2_draw_object(data, geometry, type);
			break;
		case 2:
			ffp2_draw_object(data, geometry, type);
			break;
	}
}
