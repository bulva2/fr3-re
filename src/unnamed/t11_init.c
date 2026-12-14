/* Entity system, t11_init.c (our name, after FR2's file layout). Names from FR2's pattern; type 11 is FR3-only (unknown).
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <string.h>

typedef struct { int type; void *data; } ENTITY;
extern void func_4ee3c0(int flag);

// FUNCTION: 0x4eb290
void initialise_type11_entity(ENTITY *en)
{
	func_4ee3c0(0);
	memset((char *)en->data + 8, 0, 12);
	func_4ee3c0(1);
}
