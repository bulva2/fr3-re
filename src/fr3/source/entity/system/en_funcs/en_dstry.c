/* \fr3\source\entity\system\en_funcs\en_dstry.c: destroys entities. Names from FR2. */

#include <debug.h>
#include <entity.h>

DESTROY_ENTITY_FUNCTION fn_destroy_entity[NUM_ENTITY_TYPES];
DESTROY_ENTITY_FUNCTION fn_destroy_entity_family[NUM_ENTITY_TYPES];
DESTROY_ENTITY_FUNCTION fn_kill_entity[NUM_ENTITY_TYPES];

// FUNCTION: 0x4ed8e0
void default_destroy_entity(ENTITY *en)
{
#line 23 "\fr3\source\entity\system\en_funcs\en_dstry.c"
	set_error_location(__FILE__, __LINE__, 0);
	error_printf("default_destroy_entity invoked: %s (index = %d)", entity_type_database[en->type].name, en - entities);
}

// FUNCTION: 0x4ed920
void default_destroy_entity_family(ENTITY *en)
{
#line 32 "\fr3\source\entity\system\en_funcs\en_dstry.c"
	set_error_location(__FILE__, __LINE__, 0);
	error_printf("default_destroy_entity_family invoked: %s (index = %d)", entity_type_database[en->type].name, en - entities);
}

// FUNCTION: 0x4ed960
void default_kill_entity(ENTITY *en)
{
#line 41 "\fr3\source\entity\system\en_funcs\en_dstry.c"
	set_error_location(__FILE__, __LINE__, 0);
	error_printf("default_kill_entity invoked: %s (index = %d)", entity_type_database[en->type].name, en - entities);
}

// FUNCTION: 0x4ed9a0
void initialise_entity_destroy_default_functions(void)
{
	int i;

	for (i = 0; i < NUM_ENTITY_TYPES; i++)
	{
		fn_destroy_entity[i] = default_destroy_entity;
		fn_destroy_entity_family[i] = default_destroy_entity_family;
		fn_kill_entity[i] = default_kill_entity;
	}
}

// FUNCTION: 0x4ed9e0
void destroy_entity(ENTITY *en)
{
	fn_destroy_entity[en->type](en);
}

// FUNCTION: 0x4ed9f0
void destroy_entity_children(ENTITY *en, LIST_TYPES list)
{
	ENTITY *child = fn_get_entity_first_child[en->type][list](en, list);

	while (child)
	{
		fn_destroy_entity_family[child->type](child);
		child = fn_get_entity_first_child[en->type][list](en, list);
	}
}

// FUNCTION: 0x4eda50
void destroy_entities(void)
{
	ENTITY *en = first_used_entity;

	while (en)
	{
		fn_destroy_entity_family[en->type](en);
		en = first_used_entity;
	}
}
