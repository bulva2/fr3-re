#include <debug.h>
#include <memalloc.h>
#include <safemem.h>
#include <3drelist.h>

#define MAXIMUM_SCENE_SLOTS 2048
#define MAXIMUM_RENDER_LISTS 10

extern int data_7ba47c;

int render_list_system_initialised = 0;
MEMORY_POOL render_list_memory_pool = NO_MEMORY_POOL;
D_RENDER_LIST *current_3d_render_list = 0;
static SCENE_SLOT_DRAWING_LIST *free_scene_slot_list = 0;
static SCENE_SLOT_DRAWING_LIST *global_scene_slot_array = 0;
static D_RENDER_LIST global_scene_render_list_array[MAXIMUM_RENDER_LISTS];
static int current_global_scene_render_list_index;

static void add_scene_slot_to_free_list(SCENE_SLOT_DRAWING_LIST *slot);

// FUNCTION: 0x436f60
void initialise_3d_render_list_system(void)
{
	int loop;

	render_list_memory_pool = create_memory_pool("Render List System");
	free_scene_slot_list = 0;
	global_scene_slot_array = safe_malloc_aligned_memory(render_list_memory_pool, MAXIMUM_SCENE_SLOTS * sizeof(SCENE_SLOT_DRAWING_LIST), 0);
	for (loop = 0; loop < MAXIMUM_SCENE_SLOTS; loop++)
		add_scene_slot_to_free_list(&global_scene_slot_array[loop]);
	render_list_system_initialised = 1;
}

// FUNCTION: 0x436fb0
static void add_scene_slot_to_free_list(SCENE_SLOT_DRAWING_LIST *slot)
{
	slot->used = 0;
	slot->pred = 0;
	slot->succ = free_scene_slot_list;
	if (free_scene_slot_list)
		free_scene_slot_list->pred = slot;
	free_scene_slot_list = slot;
}

// FUNCTION: 0x436fe0
static void remove_scene_slot_from_free_list(SCENE_SLOT_DRAWING_LIST *slot)
{
	if (slot->succ)
		slot->succ->pred = slot->pred;
	if (slot->pred)
		slot->pred = slot->succ;
	else
		free_scene_slot_list = slot->succ;
	slot->pred = 0;
	slot->succ = 0;
	slot->used = 1;
}

// FUNCTION: 0x437020
SCENE_SLOT_DRAWING_LIST *get_3d_scene_slot(void)
{
	SCENE_SLOT_DRAWING_LIST *slot = free_scene_slot_list;

	if (!slot)
		return 0;
	remove_scene_slot_from_free_list(slot);
	return slot;
}

// FUNCTION: 0x437040
void reset_3d_scene_render_list_system(void)
{
	current_global_scene_render_list_index = 0;
	data_7ba47c = 0;
}

// FUNCTION: 0x437060
D_RENDER_LIST *create_3d_scene_render_list(void)
{
	if (current_global_scene_render_list_index < MAXIMUM_RENDER_LISTS)
	{
		global_scene_render_list_array[current_global_scene_render_list_index].zbuffered_list = 0;
		global_scene_render_list_array[current_global_scene_render_list_index].nonzbuffered_sorted_list = 0;
		global_scene_render_list_array[current_global_scene_render_list_index].last_nonzbuffered_insert_point = 0;
		return &global_scene_render_list_array[current_global_scene_render_list_index++];
	}
#line 232 "\modules5\3d\3drelist.c"
	set_error_location(__FILE__, __LINE__, 0);
	error_printf("Unable to allocate a render list");
	return 0;
}

// FUNCTION: 0x4370d0
void set_current_3d_render_list(D_RENDER_LIST *render_list)
{
	current_3d_render_list = render_list;
}

// FUNCTION: 0x4370e0
D_RENDER_LIST *get_current_3d_render_list(void)
{
	return current_3d_render_list;
}

// FUNCTION: 0x4370f0
void clear_3d_scene_zbuffered_objects(void)
{
	if (current_3d_render_list)
		current_3d_render_list->zbuffered_list = 0;
}

// FUNCTION: 0x437110
void clear_3d_scene_nonzbuffered_objects(void)
{
	if (current_3d_render_list)
	{
		current_3d_render_list->nonzbuffered_sorted_list = 0;
		current_3d_render_list->last_nonzbuffered_insert_point = 0;
	}
}

// FUNCTION: 0x437130
SCENE_SLOT_DRAWING_LIST *insert_zsorted_scene_slot_into_list(SCENE_SLOT_DRAWING_LIST *list, SCENE_SLOT_DRAWING_LIST *object)
{
	SCENE_SLOT_DRAWING_LIST *item;
	SCENE_SLOT_DRAWING_LIST *last_item;

	if (!list)
	{
		object->succ = list;
		object->pred = list;
		return object;
	}
	item = list;
	last_item = list;
	while (item)
	{
		last_item = item;
		if (object->z > item->z)
		{
			if (item->pred)
			{
				object->succ = item;
				object->pred = item->pred;
				item->pred->succ = object;
				item->pred = object;
				return list;
			}
			object->pred = item->pred;
			object->succ = list;
			list->pred = object;
			return object;
		}
		item = item->succ;
	}
	last_item->succ = object;
	object->succ = 0;
	object->pred = last_item;
	return list;
}
