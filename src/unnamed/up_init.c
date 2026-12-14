/* Object 329: original names and file unknown (names are addresses). */

#include <string.h>

typedef struct { int type; void *data; } ENTITY;
#define FIELD(p, off, T) (*(T *)((char *)(p) + (off)))
extern void func_4ee3c0(int flag);
extern void func_4edd50(ENTITY *en, int k, void *v, int x);
extern void *get_world_entity(void);

// FUNCTION: 0x4d1ea0
void initialise_update_entity(ENTITY *en)
{
	func_4ee3c0(0);
	memset((char *)en->data + 0x14, 0, 0x4);
	FIELD(en->data, 0x14, int) = 7;
	func_4edd50(en, 0x19, get_world_entity(), 0);
	func_4ee3c0(1);
}
