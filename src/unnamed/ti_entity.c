/* Entity system, ti_entity.c (our name, after FR2's file layout). Names from FR2's pattern; type 11 is FR3-only (unknown).
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <stddef.h>
#include <entity.h>

extern ENTITY *timer_entity;
void set_timer_entity(ENTITY *en);
extern void func_4eadb0(void);
extern void func_4eae80(void);

// FUNCTION: 0x4eef90
ENTITY *create_timer_entity(void)
{
	ENTITY *en;

	en = create_entity(ENTITY_TYPE_TIMER, 2);
	set_timer_entity(en);
	func_4eadb0();
	return en;
}

// FUNCTION: 0x4eefb0
void destroy_timer_entity(void)
{
	destroy_entity_family_functions[timer_entity->type](timer_entity);
	func_4eae80();
	set_timer_entity(NULL);
}

// FUNCTION: 0x4eefd0
void set_timer_entity(ENTITY *en)
{
	timer_entity = en;
}

// FUNCTION: 0x4eefe0
ENTITY *get_timer_entity(void)
{
	return timer_entity;
}
