/* Entity system, en_draw.c (our name): draws the entities of the visible update lists. Function and variable names from FR2,
   except update_entity_visible. */

#include <entity.h>
#include <ent_data.h>

DRAW_ENTITY_FUNCTION fn_scan_entity_3d_object[NUM_ENTITY_TYPES];
DRAW_ENTITY_FUNCTION fn_visual_update_entity_3d_object[NUM_ENTITY_TYPES];

// FUNCTION: 0x4ed780
void scan_entity_3d_objects(void)
{
	int loop;

	for (loop = 0; loop < NUM_ENTITY_SUB_TYPE_UPDATE; loop++)
	{
		if (update_entity[loop] && update_entity_visible[((UPDATE_ENTITY *)update_entity[loop]->data)->sub_type])
		{
			ENTITY *en = fn_get_entity_first_child[update_entity[loop]->type][LIST_TYPE_UPDATE](update_entity[loop], LIST_TYPE_UPDATE);

			while (en)
			{
				if (get_entity_valid_3d_scan_function(en))
					fn_scan_entity_3d_object[en->type](en);
				en = fn_get_entity_child_succ[en->type][LIST_TYPE_UPDATE](en, LIST_TYPE_UPDATE);
			}
		}
	}
}

// FUNCTION: 0x4ed800
void visual_update_entity_3d_objects(void)
{
	int loop;

	for (loop = 0; loop < NUM_ENTITY_SUB_TYPE_UPDATE; loop++)
	{
		if (update_entity[loop] && update_entity_visible[((UPDATE_ENTITY *)update_entity[loop]->data)->sub_type])
		{
			ENTITY *en = fn_get_entity_first_child[update_entity[loop]->type][LIST_TYPE_UPDATE](update_entity[loop], LIST_TYPE_UPDATE);

			while (en)
			{
				fn_visual_update_entity_3d_object[en->type](en);
				en = fn_get_entity_child_succ[en->type][LIST_TYPE_UPDATE](en, LIST_TYPE_UPDATE);
			}
		}
	}
}

// FUNCTION: 0x4ed870
void default_draw_entity_3d_object(ENTITY *en)
{
}

// FUNCTION: 0x4ed880
void initialise_entity_scan_default_functions(void)
{
	int i;

	for (i = 0; i < NUM_ENTITY_TYPES; i++)
		fn_scan_entity_3d_object[i] = default_draw_entity_3d_object;
}

// FUNCTION: 0x4ed8a0
void initialise_entity_visual_update_default_functions(void)
{
	int i;

	for (i = 0; i < NUM_ENTITY_TYPES; i++)
		fn_visual_update_entity_3d_object[i] = default_draw_entity_3d_object;
}

// FUNCTION: 0x4ed8c0
int get_entity_valid_3d_scan_function(ENTITY *en)
{
	return fn_scan_entity_3d_object[en->type] != default_draw_entity_3d_object;
}
