/* Entity system, cr_funcs.c (our name, after FR2's file layout). overload_car_functions is FR2's name, the others are ours. */

#include <entity.h>
#include <ent_data.h>

/* As far as it is known. */
typedef struct
{
	char data_0[0x620];
	VECTOR velocity;
} CAR_PHYSICS_BODY;

typedef struct CAR_PHYSICS_STRUCT
{
	char data_0[0x2c];
	CAR_PHYSICS_BODY *body;
} CAR_PHYSICS;

extern void overload_car_create_functions(void);
extern void overload_car_destroy_functions(void);
extern void overload_car_draw_functions(void);
extern void overload_car_list_functions(void);
extern void overload_car_update_functions(void);

// FUNCTION: 0x4df600
void overload_car_functions(void)
{
	overload_mobile_functions(ENTITY_TYPE_CAR);
	overload_car_create_functions();
	overload_car_destroy_functions();
	overload_car_draw_functions();
	overload_car_list_functions();
	overload_car_update_functions();
}

/* Whether the car has passed a point of the track since the last frame, in either direction. */
// FUNCTION: 0x4df630
int get_car_passed_interpolant(ENTITY *en, float interpolant)
{
	int passed = 0;
	CAR_ENTITY *raw = en->data;
	float previous_total = raw->previous_total_interpolant;
	float total = raw->total_interpolant;
	float previous = raw->previous_interpolant;
	float current = raw->interpolant;

	if (total != previous_total)
	{
		if (total > previous_total)
		{
			if (previous > current)
				passed = interpolant > previous || interpolant <= current;
			else
				passed = interpolant > previous && interpolant <= current;
		}
		else
		{
			if (previous < current)
				passed = interpolant < previous || interpolant >= current;
			else
				passed = interpolant < previous && interpolant >= current;
		}
	}
	return passed;
}

// FUNCTION: 0x4df700
float get_car_forward_speed(ENTITY *en)
{
	CAR_ENTITY *raw = en->data;

	return vector_xyz_dot_product_function(&raw->viewpoint.zv, &raw->physics->body->velocity);
}

// FUNCTION: 0x4df720
int get_car_is_player(ENTITY *en)
{
	ENTITY *driver = fn_get_entity_parent[en->type][LIST_TYPE_CAR](en, LIST_TYPE_CAR);

	return ((DRIVER_ENTITY *)driver->data)->player_index != -1;
}
