/* \fr3\source\entity\people\driver\dr_updt.c. Names from FR2's pattern. */

#include <debug.h>
#include <entity.h>
#include <ent_data.h>

extern float time_acceleration;
extern void func_4e6cc0(ENTITY *en);

// FUNCTION: 0x4e6790
void update_driver_entity_fn(ENTITY *en)
{
	ENTITY *car = fn_get_entity_first_child[en->type][LIST_TYPE_CAR](en, LIST_TYPE_CAR);
	int control_type = ((CAR_ENTITY *)car->data)->control_type;

	switch (control_type)
	{
		case 1:
			if (time_acceleration > 0.0f)
				func_4e6cc0(en);
			break;
		case 2:
		case 3:
		case 4:
		case 5:
		case 6:
			break;
		default:
#line 46 "\fr3\source\entity\people\driver\dr_updt.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown control type %d", control_type);
			break;
	}
}

// FUNCTION: 0x4e6810
void overload_driver_update_functions(void)
{
	fn_update_entity[ENTITY_TYPE_DRIVER] = update_driver_entity_fn;
}
