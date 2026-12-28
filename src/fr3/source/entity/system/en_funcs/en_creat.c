/* \fr3\source\entity\system\en_funcs\en_creat.c: creates entities. Names from FR2. */

#include <debug.h>
#include <entity.h>

CREATE_ENTITY_FUNCTION fn_create_entity[NUM_ENTITY_TYPES];

// FUNCTION: 0x4ed6c0
ENTITY *default_create_entity(int type, void *pargs)
{
#line 25 "\fr3\source\entity\system\en_funcs\en_creat.c"
	set_error_location(__FILE__, __LINE__, 0);
	error_printf("default_create_entity invoked: %s", entity_type_database[type].name);
	return 0;
}

// FUNCTION: 0x4ed6f0
void initialise_entity_create_default_functions(void)
{
	int i;

	reset_log_file("logfile\\entity.log");

	for (i = 0; i < NUM_ENTITY_TYPES; i++)
		fn_create_entity[i] = default_create_entity;
}

// FUNCTION: 0x4ed720
ENTITY *create_entity(int type, ...)
{
	ENTITY *en = fn_create_entity[type](type, &type + 1);

	if (!en)
	{
#line 95 "\fr3\source\entity\system\en_funcs\en_creat.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to create entity %s. Limit of %d reached", entity_type_database[type].name, number_of_entities);
	}
	return en;
}
