/* Entity system, cr_draw.c (our name): draws the cars. */

#include <string.h>
#include <app3d.h>
#include <entity.h>
#include <ent_data.h>
#include <gameflow.h>

extern void func_4dc280(ENTITY *en, float time);

// FUNCTION: 0x4df150
void scan_car_entity_3d_object_fn(ENTITY *en)
{
	insert_car_object_into_application(en, *(INSTANCE_3D **)((CAR_ENTITY *)en->data)->data_c4, 0);
}

// FUNCTION: 0x4df170
void visual_update_car_entity_3d_object_fn(ENTITY *en)
{
	CAR_ENTITY *raw = en->data;
	char *object = *(char **)raw->data_c4;
	char *physics;

	if (raw->control_type != 3)
		memcpy(object + 0x10, &raw->viewpoint, sizeof(VIEWPOINT));
	physics = (char *)((CAR_ENTITY *)en->data)->physics;
	*(float *)(object + 0x8c) = *(float *)(*(char **)(physics + 0x2c) + 0x584) - *(float *)(*(char **)(physics + 0x9c) + 0x98);
	func_4dc280(en, game_delta_time);
}

// FUNCTION: 0x4df1e0
void overload_car_draw_functions(void)
{
	fn_scan_entity_3d_object[ENTITY_TYPE_CAR] = scan_car_entity_3d_object_fn;
	fn_visual_update_entity_3d_object[ENTITY_TYPE_CAR] = visual_update_car_entity_3d_object_fn;
}
