/* Entity system, mo_creat.c (our name, after FR2's file layout): creating the mountings of cameras. Function names after
   FR2's pattern. */

#include <string.h>
#include <entity.h>
#include <ent_data.h>
#include <safemem.h>
#include <gamepool.h>

extern void initialise_mounting_entity(ENTITY *en, int sub_type);
extern void initialise_mounting_shake(ENTITY *en);

// FUNCTION: 0x4d62c0
ENTITY *create_mounting_entity(ENTITY *camera, int sub_type)
{
	ENTITY *en = create_entity(ENTITY_TYPE_MOUNTING, ENTITY_ATTR_PARENT, LIST_TYPE_CAMERA_MOUNTING, camera, ENTITY_ATTR_END);

	initialise_mounting_entity(en, sub_type);
	return en;
}

// FUNCTION: 0x4d62e0
ENTITY *create_mounting_entity_fn(int type, void *data)
{
	ENTITY *en = get_free_entity(type);

	if (en)
	{
		en->type = type;
		en->data = safe_malloc_aligned_memory(get_game_memory_pool(0x27), sizeof(MOUNTING_ENTITY), 0);
		memset(en->data, 0, sizeof(MOUNTING_ENTITY));
		set_entity_attributes(en, data);
	}
	return en;
}

// FUNCTION: 0x4d6340
CAMERA_SHAKE *create_mounting_shake(ENTITY *en)
{
	CAMERA_SHAKE *shake = safe_malloc_aligned_memory(get_game_memory_pool(0x27), sizeof(CAMERA_SHAKE), 0);

	((MOUNTING_ENTITY *)en->data)->shake = shake;
	initialise_mounting_shake(en);
	return shake;
}

// FUNCTION: 0x4d6380
void overload_mounting_create_functions(void)
{
	fn_create_entity[ENTITY_TYPE_MOUNTING] = create_mounting_entity_fn;
}
