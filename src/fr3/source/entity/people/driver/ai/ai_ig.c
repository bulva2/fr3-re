/* \fr3\source\entity\people\driver\ai\ai_ig.c: how a computer driver decides what it wants to do ("intention generation"): the
   race marshall first, then what safety needs, then the race. ai_generate_intention and the stages are FR2's names, the other
   functions ours. Original range 0x4e6820-0x4e6be6. */

#include <math.h>
#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <director.h>
#include <gameflow.h>
#include <ai.h>

/* Known members only. */
typedef struct CAR_PHYSICS_STRUCT
{
	char data_0[0x20];
	int contacts;							/* bit 1, and bits 2 and 6 (0x44): what they stand for isn't known */
	float data_24;
} CAR_PHYSICS;

/* The track being raced on; known members only. */
typedef struct
{
	char data_0[0x28];
	float *track_width;						/* at each vertex */
} TRACK_WIDTH_DATA;

extern TRACK_WIDTH_DATA *do_not_use_externd_ai_track;

extern ENTITY *get_session_entity(void);
extern int get_session_race_marshall_allowed(ENTITY *session);
extern int behave_avoidance(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
extern void behave_return_to_racing_line(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
extern int behave_maintain_offset(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
extern int behave_turn_around(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
extern void behave_return_to_track(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
extern void behave_reverse(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
extern void behave_static_race_start(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
extern float bh_calc_direction_dp(ENTITY *car_en);
extern float get_car_offset_from_centre_line(ENTITY *car_en);
extern void get_car_dimensions_on_track(ENTITY *car_en, float *width, int a);
extern void calculate_normal_acceleration_data(ENTITY *car_en, AI_PERCEPTION *perceptions);
extern void get_obstacle_and_best_gap_ahead(ENTITY *car_en, AI_PERCEPTION *perceptions);
extern void update_ai_boost_use(ENTITY *car_en, AI_PERCEPTION *perceptions);

// FUNCTION: 0x4e6820
void ai_generate_race_marshall_intention(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action)
{
	ENTITY *session = get_session_entity();

	action->intention_stage = AI_INTENTION_STAGE_RACE_SAFETY;
	if (!get_session_race_marshall_allowed(session))
		behave_static_race_start(car_en, perceptions, action);
}

// FUNCTION: 0x4e6850
void ai_generate_race_safety_intention(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action)
{
	ENTITY *driver = fn_get_entity_parent[car_en->type][LIST_TYPE_CAR](car_en, LIST_TYPE_CAR);
	CAR_CONTROL *control = ((CAR_ENTITY *)car_en->data)->car_model;
	int vertex = ((CAR_ENTITY *)car_en->data)->current_vertex;
	int contacts;
	CAR_PHYSICS *physics;

	perceptions->direction_dp = bh_calc_direction_dp(car_en);
	perceptions->offset_from_centre_line = get_car_offset_from_centre_line(car_en);
	perceptions->half_track_width = do_not_use_externd_ai_track->track_width[vertex] * 0.5f;
	action->intention_stage = AI_INTENTION_STAGE_RACING;
	physics = ((CAR_ENTITY *)car_en->data)->physics;
	contacts = physics->contacts;
	if ((contacts & 2) && (contacts & 0x44))
		;
	else
	{
		if (((CAR_ENTITY *)car_en->data)->behaviour_type != AI_BEHAVIOUR_TYPE_REVERSE)
		{
			if (((CAR_ENTITY *)car_en->data)->speed < 20.0f && (contacts & 2) && (perceptions->direction_dp <= 0.0f
				|| (perceptions->direction_dp > 0.0f && (float)fabs(physics->data_24) > 0.707f)))
			{
				((DRIVER_ENTITY *)driver->data)->reverse_time = 10.0f;
				behave_reverse(car_en, perceptions, action);
			}
		}
		else
		{
			float reverse_time = ((DRIVER_ENTITY *)driver->data)->reverse_time;

			if ((contacts & 0x44) || reverse_time <= 0.0f)
				((CAR_ENTITY *)car_en->data)->behaviour_type = AI_BEHAVIOUR_TYPE_INVALID;
			else
				behave_reverse(car_en, perceptions, action);
		}
	}
	if (action->intention_stage != AI_INTENTION_STAGE_INTENT_DECIDED)
	{
		float limit;
		float width;

		get_car_dimensions_on_track(car_en, &width, 0);
		width *= 0.5f;
		limit = perceptions->half_track_width + width;
		if ((float)fabs(perceptions->offset_from_centre_line) > limit)
			behave_return_to_track(car_en, perceptions, action);
	}
	if (action->intention_stage != AI_INTENTION_STAGE_INTENT_DECIDED)
	{
		if (((CAR_ENTITY *)car_en->data)->behaviour_type == AI_BEHAVIOUR_TYPE_TURN_AROUND || perceptions->direction_dp < -0.1)
		{
			if (behave_turn_around(car_en, perceptions, action))
				action->intention_stage = AI_INTENTION_STAGE_INTENT_DECIDED;
		}
		else if (control->hand_brake_position > 0.0f)
		{
			model_hand_brake_off(control, 0);
			((DRIVER_ENTITY *)driver->data)->handbrake_latch = 2;
		}
	}
	else if (control->hand_brake_position > 0.0f)
	{
		model_hand_brake_off(control, 0);
		((DRIVER_ENTITY *)driver->data)->handbrake_latch = 2;
	}
}

// FUNCTION: 0x4e6a70
void ai_generate_gameplay_intention(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action)
{
	GAMEPLAY_AI_FUNCTION function = (GAMEPLAY_AI_FUNCTION)((GAMEPLAY_ENTITY *)get_gameplay_entity()->data)->gameplay_ai_function_ptr;

	if (function)
		function(car_en, perceptions, action);
	else
		ai_generate_racing_intention(car_en, perceptions, action);
}

// FUNCTION: 0x4e6ab0
void ai_generate_intention(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action)
{
	action->intention_stage = AI_INTENTION_STAGE_RACE_MARSHALL;
	do
	{
		switch (action->intention_stage)
		{
			case AI_INTENTION_STAGE_INTENT_DECIDED:
				break;
			case AI_INTENTION_STAGE_RACE_MARSHALL:
				ai_generate_race_marshall_intention(car_en, perceptions, action);
				break;
			case AI_INTENTION_STAGE_RACE_SAFETY:
				ai_generate_race_safety_intention(car_en, perceptions, action);
				break;
			case AI_INTENTION_STAGE_RACING:
				ai_generate_gameplay_intention(car_en, perceptions, action);
				break;
			default:
#line 361 "\fr3\source\entity\people\driver\ai\ai_ig.c"
				set_error_location(__FILE__, __LINE__, 0); error_printf("Illegal AI Intention Stage: %d", action->intention_stage);
				break;
		}
	} while (action->intention_stage != AI_INTENTION_STAGE_INTENT_DECIDED);
	((CAR_ENTITY *)car_en->data)->behaviour_type = action->behaviour_type;
}

// FUNCTION: 0x4e6b30
void ai_generate_racing_intention(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action)
{
	int decided = 0;

	fn_get_entity_parent[car_en->type][LIST_TYPE_CAR](car_en, LIST_TYPE_CAR);
	if (get_gameflow_gameplay_type() == 2)
		update_ai_boost_use(car_en, perceptions);
	calculate_normal_acceleration_data(car_en, perceptions);
	get_obstacle_and_best_gap_ahead(car_en, perceptions);
	if (perceptions->obstacle_alongside)
		decided = behave_maintain_offset(car_en, perceptions, action);
	if (!decided)
		decided = behave_avoidance(car_en, perceptions, action);
	if (decided)
	{
		action->intention_stage = AI_INTENTION_STAGE_INTENT_DECIDED;
		return;
	}
	behave_return_to_racing_line(car_en, perceptions, action);
	action->behaviour_output_acceleration_type = AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_3;
	action->intention_stage = AI_INTENTION_STAGE_INTENT_DECIDED;
}
