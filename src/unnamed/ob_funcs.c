/* Entity system, ob_funcs.c (our name, after FR2's file layout). Names from FR2's pattern;
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <entity.h>

extern void overload_obstacle_create_functions(void);
extern void overload_obstacle_destroy_functions(void);
extern void overload_obstacle_draw_functions(void);
extern void overload_obstacle_list_functions(void);
extern void overload_obstacle_update_functions(void);

// FUNCTION: 0x4d9a40
void overload_obstacle_functions(void)
{
	overload_mobile_entity_list_functions(ENTITY_TYPE_OBSTACLE);
	overload_obstacle_create_functions();
	overload_obstacle_destroy_functions();
	overload_obstacle_draw_functions();
	overload_obstacle_list_functions();
	overload_obstacle_update_functions();
}
