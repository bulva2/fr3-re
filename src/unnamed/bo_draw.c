/* Entity system, bo_draw.c (our name): draws the bonuses. */

#include <app3d.h>
#include <entity.h>
#include <ent_data.h>

// FUNCTION: 0x4ed1b0
void scan_bonus_entity_3d_object_fn(ENTITY *en)
{
	insert_misc_object_into_application((OBJECT_3D_INSTANCE *)((BONUS_ENTITY *)en->data)->object);
}

// FUNCTION: 0x4ed1c0
void visual_update_bonus_entity_3d_object_fn(ENTITY *en)
{
	BONUS_ENTITY *raw = en->data;
	char *object = raw->object;
	VIEWPOINT viewpoint;

	copy_matrix(&viewpoint, &raw->viewpoint);
	copy_matrix((VIEWPOINT *)(object + 0x10), &viewpoint);
}

// FUNCTION: 0x4ed1f0
void overload_bonus_draw_functions(void)
{
	fn_scan_entity_3d_object[ENTITY_TYPE_BONUS] = scan_bonus_entity_3d_object_fn;
	fn_visual_update_entity_3d_object[ENTITY_TYPE_BONUS] = visual_update_bonus_entity_3d_object_fn;
}
