/* Entity system, ob_draw.c (our name, after FR2's file layout): draws the obstacles. */

#include <app3d.h>
#include <entity.h>
#include <ent_data.h>

// FUNCTION: 0x4d9940
void scan_obstacle_entity_3d_object_fn(ENTITY *en)
{
	OBSTACLE_ENTITY *raw = en->data;
	unsigned char visible = raw->visible;

	if (visible)
		insert_misc_object_into_application((OBJECT_3D_INSTANCE *)raw->object);
}

// FUNCTION: 0x4d9970
void visual_update_obstacle_entity_3d_object_fn(ENTITY *en)
{
	OBSTACLE_ENTITY *raw = en->data;
	char *object = raw->object;
	VIEWPOINT viewpoint;

	copy_matrix(&viewpoint, &raw->viewpoint);
	copy_matrix((VIEWPOINT *)(object + 0x10), &viewpoint);
}

// FUNCTION: 0x4d99a0
void overload_obstacle_draw_functions(void)
{
	fn_scan_entity_3d_object[ENTITY_TYPE_OBSTACLE] = scan_obstacle_entity_3d_object_fn;
	fn_visual_update_entity_3d_object[ENTITY_TYPE_OBSTACLE] = visual_update_obstacle_entity_3d_object_fn;
}
