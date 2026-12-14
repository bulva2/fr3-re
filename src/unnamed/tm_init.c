/* Entity system, tm_init.c (our name, after FR2's file layout). Names from FR2's pattern; type 11 is FR3-only (unknown).
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <string.h>

typedef struct { int type; void *data; } ENTITY;
extern void func_4ee3c0(int flag);
extern void func_4edd50(ENTITY *en, int k, void *v, int x);
extern void *func_4eb3c0(void);
extern void *get_world_entity(void);
extern void *data_8db79c;

// FUNCTION: 0x4eeba0
void initialise_team_entity(ENTITY *en)
{
	func_4ee3c0(0);
	memset((char *)en->data + 0x2c, 0, 0x4);
	func_4edd50(en, 0x15, func_4eb3c0(), 0);
	func_4edd50(en, 0x16, get_world_entity(), 0);
	func_4edd50(en, 0x19, data_8db79c, 0);
	func_4ee3c0(1);
}
