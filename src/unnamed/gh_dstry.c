/* Entity system, gh_dstry.c (our name, after FR2's file layout): destroying ghost cars. Names from FR2's pattern. */

#include <stddef.h>
#include <entity.h>
#include <ent_data.h>
#include <safemem.h>
#include <gamepool.h>

extern void deinitialise_ghost_entity(ENTITY *en);

// FUNCTION: 0x4e2180
void destroy_ghost_entity_fn(ENTITY *en)
{
	void *data = en->data;

	deinitialise_ghost_entity(en);
	delete_entity_from_parents_child_list(en, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
	delete_entity_from_parents_child_list(en, LIST_TYPE_GHOST);
	delete_entity_from_parents_child_list(en, LIST_TYPE_UPDATE);
	safe_free(get_game_memory_pool(0x26), data);
	set_free_entity(en);
}

// FUNCTION: 0x4e21d0
void destroy_ghost_parts(ENTITY *en)
{
	GHOST_ENTITY *raw = en->data;
	int loop;

	for (loop = 0; loop < NUMBER_OF_GHOST_WHEELS; loop++)
	{
		safe_free(get_game_memory_pool(0x26), raw->wheel_objects[loop].wheels);
		raw->wheel_objects[loop].wheels = NULL;
		safe_free(get_game_memory_pool(0x26), raw->wheel_objects[loop].moving_wheels);
		raw->wheel_objects[loop].moving_wheels = NULL;
		safe_free(get_game_memory_pool(0x26), raw->wheel_objects[loop].static_wheels);
		raw->wheel_objects[loop].static_wheels = NULL;
		safe_free(get_game_memory_pool(0x26), raw->wheel_objects[loop].hubs);
		raw->wheel_objects[loop].hubs = NULL;
		if (raw->wheel_objects[loop].suspensions)
		{
			safe_free(get_game_memory_pool(0x26), raw->wheel_objects[loop].suspensions);
			raw->wheel_objects[loop].suspensions = NULL;
		}
		if (raw->wheel_objects[loop].supports)
		{
			safe_free(get_game_memory_pool(0x26), raw->wheel_objects[loop].supports);
			raw->wheel_objects[loop].supports = NULL;
		}
	}
	if (raw->brake_lights_on_list)
	{
		safe_free(get_game_memory_pool(0x26), raw->brake_lights_on_list);
		raw->brake_lights_on_list = NULL;
	}
	if (raw->brake_lights_off_list)
	{
		safe_free(get_game_memory_pool(0x26), raw->brake_lights_off_list);
		raw->brake_lights_off_list = NULL;
	}
	if (raw->reverse_lights_on_list)
	{
		safe_free(get_game_memory_pool(0x26), raw->reverse_lights_on_list);
		raw->reverse_lights_on_list = NULL;
	}
	if (raw->reverse_lights_off_list)
	{
		safe_free(get_game_memory_pool(0x26), raw->reverse_lights_off_list);
		raw->reverse_lights_off_list = NULL;
	}
	if (raw->left_exhaust_flash_depth[0] > 0)
	{
		for (loop = 0; loop < 4; loop++)
		{
			safe_free(get_game_memory_pool(0x26), raw->left_exhaust_flash[loop]);
			raw->left_exhaust_flash[loop] = NULL;
		}
	}
	if (raw->right_exhaust_flash_depth[0] > 0)
	{
		for (loop = 0; loop < 4; loop++)
		{
			safe_free(get_game_memory_pool(0x26), raw->right_exhaust_flash[loop]);
			raw->right_exhaust_flash[loop] = NULL;
		}
	}
}

// FUNCTION: 0x4e23b0
void destroy_ghost_entity_family_fn(ENTITY *en)
{
	destroy_entity(en);
}

// FUNCTION: 0x4e23c0
void kill_ghost_entity_fn(ENTITY *en)
{
}

// FUNCTION: 0x4e23d0
void overload_ghost_destroy_functions(void)
{
	fn_destroy_entity[ENTITY_TYPE_GHOST] = destroy_ghost_entity_fn;
	fn_destroy_entity_family[ENTITY_TYPE_GHOST] = destroy_ghost_entity_family_fn;
	fn_kill_entity[ENTITY_TYPE_GHOST] = kill_ghost_entity_fn;
}
