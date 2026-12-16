/* Entity system, bo_updt.c (our name): bonuses turn on the spot. */

#include <entity.h>
#include <ent_data.h>

extern float game_delta_time;
extern float func_42ab60(float value);
extern void func_42a2a0(VIEWPOINT *result, float a, float b, float c, float d, float e, float f);
extern void func_42c710(VIEWPOINT *result, VIEWPOINT *a, VIEWPOINT *b);

// FUNCTION: 0x4ed530
void update_bonus_entity_fn(ENTITY *en)
{
	float turn;
	VIEWPOINT viewpoint;
	VIEWPOINT result;
	VIEWPOINT rotation;

	copy_viewpoint(&viewpoint, &((BONUS_ENTITY *)en->data)->viewpoint);
	turn = game_delta_time;
	turn = func_42ab60(turn);
	func_42a2a0(&rotation, turn * 6.2831853f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
	func_42c710(&result, &rotation, &viewpoint);
	copy_viewpoint(&((BONUS_ENTITY *)en->data)->viewpoint, &result);
}

// FUNCTION: 0x4ed5b0
void overload_bonus_update_functions(void)
{
	fn_update_entity[ENTITY_TYPE_BONUS] = update_bonus_entity_fn;
}
