/* Entity system, gh_draw.c (our name, after FR2's file layout): draws the ghost cars. */

#include <string.h>
#include <entity.h>
#include <ent_data.h>

extern void func_515360(ENTITY *en, char *object, int data);

// FUNCTION: 0x4e2110
void scan_ghost_entity_3d_object_fn(ENTITY *en)
{
	func_515360(en, ((GHOST_ENTITY *)en->data)->object, 0);
}

// FUNCTION: 0x4e2130
void visual_update_ghost_entity_3d_object_fn(ENTITY *en)
{
	GHOST_ENTITY *raw = en->data;

	memcpy(raw->object + 0x10, &raw->viewpoint, sizeof(VIEWPOINT));
}

// FUNCTION: 0x4e2160
void overload_ghost_draw_functions(void)
{
	fn_scan_entity_3d_object[ENTITY_TYPE_GHOST] = scan_ghost_entity_3d_object_fn;
	fn_visual_update_entity_3d_object[ENTITY_TYPE_GHOST] = visual_update_ghost_entity_3d_object_fn;
}
