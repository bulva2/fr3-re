/* Object 452: original names and file unknown (names are addresses). */

#include <entity.h>

UPDATE_ENTITY_FUNCTION fn_update_entity[NUM_ENTITY_TYPES];

// FUNCTION: 0x4ee3e0
void default_update_entity(void)
{
}

// FUNCTION: 0x4ee3f0
void initialise_entity_update_default_functions(void)
{
	int i;

	for (i = 0; i < 19; i++)
		fn_update_entity[i] = default_update_entity;
}
