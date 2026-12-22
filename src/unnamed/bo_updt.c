/* Entity system, bo_updt.c (our name): bonuses turn on the spot. */

#include <maths.h>
#include <entity.h>
#include <ent_data.h>
#include <matrix.h>

extern float game_delta_time;

// FUNCTION: 0x4ed530
void update_bonus_entity_fn(ENTITY *en)
{
	float turn;
	VIEWPOINT viewpoint;
	VIEWPOINT result;
	VIEWPOINT rotation;

	copy_matrix(&viewpoint, &((BONUS_ENTITY *)en->data)->viewpoint);
	turn = game_delta_time;
	turn = frac(turn);
	get_4d_transformation_matrix(&rotation, turn * 6.2831853f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
	multiply_4d_matrix_matrix(&result, &rotation, &viewpoint);
	copy_matrix(&((BONUS_ENTITY *)en->data)->viewpoint, &result);
}

// FUNCTION: 0x4ed5b0
void overload_bonus_update_functions(void)
{
	fn_update_entity[ENTITY_TYPE_BONUS] = update_bonus_entity_fn;
}
