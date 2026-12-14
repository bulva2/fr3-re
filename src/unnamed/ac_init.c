/* Entity system, ac_init.c (our name, after FR2's file layout). Names from FR2's pattern; type 11 is FR3-only (unknown).
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <string.h>

typedef struct { int type; void *data; } ENTITY;
extern void func_4ee3c0(int flag);
extern void func_4edd50(ENTITY *en, int k, void *v, int x);
extern void *get_timer_entity(void);
extern void *data_8db784;

// FUNCTION: 0x4ed290
void initialise_action_entity(ENTITY *en)
{
	func_4ee3c0(0);
	memset((char *)en->data + 0x18, 0, 0x70);
	func_4edd50(en, 2, get_timer_entity(), 0);
	func_4ee3c0(1);
}

// FUNCTION: 0x4ed2e0
void func_4ed2e0(ENTITY *en)
{
	func_4edd50(en, 0x19, data_8db784, 0);
}
