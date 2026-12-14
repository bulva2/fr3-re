/* Entity system, ob_funcs.c (our name, after FR2's file layout). Names from FR2's pattern; type 11 is FR3-only (unknown).
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <entity.h>

extern void func_4d2660(int a);
extern void func_4d9930(void);
extern void overload_obstacle_destroy_functions(void);
extern void func_4d99a0(void);
extern void func_4d9d60(void);
extern void func_4da430(void);

// FUNCTION: 0x4d9a40
void overload_obstacle_functions(void)
{
	func_4d2660(ENTITY_TYPE_OBSTACLE);
	func_4d9930();
	overload_obstacle_destroy_functions();
	func_4d99a0();
	func_4d9d60();
	func_4da430();
}
