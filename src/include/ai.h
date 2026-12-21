/* Computer drivers: what they perceive and what they decide to do about it. Header name is ours; the structs, enums and
   members are FR2's. */
#ifndef AI_H
#define AI_H

#include <entity.h>
#include <vector.h>

typedef enum
{
	AI_BEHAVIOUR_TYPE_INVALID,
	AI_BEHAVIOUR_TYPE_AVOID,
	AI_BEHAVIOUR_TYPE_BLOCK,
	AI_BEHAVIOUR_TYPE_CRUISE,
	AI_BEHAVIOUR_TYPE_MAINTAIN_OFFSET,
	AI_BEHAVIOUR_TYPE_OVERTAKE,
	AI_BEHAVIOUR_TYPE_PREPARE_TO_START,
	AI_BEHAVIOUR_TYPE_PULL_BACK,
	AI_BEHAVIOUR_TYPE_RACE,
	AI_BEHAVIOUR_TYPE_RACE_START,
	AI_BEHAVIOUR_TYPE_RETURN_TO_TRACK,
	AI_BEHAVIOUR_TYPE_REVERSE,
	AI_BEHAVIOUR_TYPE_SLIPSTREAM,
	AI_BEHAVIOUR_TYPE_STOP,
	AI_BEHAVIOUR_TYPE_TURN_AROUND
} AI_BEHAVIOUR_TYPES;

typedef enum
{
	AI_INTENTION_STAGE_INVALID,
	AI_INTENTION_STAGE_INTENT_DECIDED,
	AI_INTENTION_STAGE_RACE_MARSHALL,
	AI_INTENTION_STAGE_RACE_SAFETY,
	AI_INTENTION_STAGE_RACING,
	NUM_AI_INTENTION_STAGES
} AI_INTENTION_STAGES;

typedef enum
{
	AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_INVALID,
	AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_DONE,
	AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_OFFSET,
	AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_OFFSET_AND_LOOKAHEAD,
	AI_BEHAVIOUR_OUTPUT_STEERING_TYPE_VECTOR,
	NUM_AI_BEHAVIOUR_OUTPUT_STEERING_TYPES
} AI_BEHAVIOUR_OUTPUT_STEERING_TYPES;

typedef enum
{
	AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_INVALID,
	AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_DONE,
	AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_2,			/* the names of these two are ours */
	AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPE_3
} AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPES;

typedef struct
{
	ENTITY *nearest_cars_ahead[6];
	ENTITY *obstacle;
	float direction_dp;
	float relative_speed;
	float chosen_gap[2];
	float half_track_width;
	float distance_between_cars;
	float offset_from_centre_line;
	float gap_target_offset_from_centre_line;
	float distance_to_travel_laterally;
	float time_until_obstacle_approach;
	float target_radius;
	float time_available_to_avoid;
	float current_braking_distance;
	float current_braking_time;
	float target_racing_speed;
	float required_acc;
	int on_track;
	int inside_gap;
	int gap_available;
	int obstacle_alongside;
} AI_PERCEPTION;

typedef struct
{
	VECTOR steering;
	float braking;
	float speed_limit;
	float acceleration;
	float desired_offset;
	float radius_modifier;
	float steering_lookahead_distance;
	AI_INTENTION_STAGES intention_stage;
	AI_BEHAVIOUR_TYPES behaviour_type;
	AI_BEHAVIOUR_OUTPUT_STEERING_TYPES behaviour_output_steering_type;
	AI_BEHAVIOUR_OUTPUT_ACCELERATION_TYPES behaviour_output_acceleration_type;
} AI_ACTION;

typedef void (*GAMEPLAY_AI_FUNCTION)(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);

/* ai_ig.c */
extern void ai_generate_intention(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
extern void ai_generate_racing_intention(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);

/* ai_init.c */
extern void initialise_ai_gameplay_ptr(int game_type);
extern void initialise_ai_perception(AI_PERCEPTION *perceptions);
extern void initialise_ai_action(AI_ACTION *action);

/* ai_updt.c */
extern void race_ai_car(ENTITY *driver_en);

/* behave\bh_race.c */
extern void calculate_ai_racing_steering(ENTITY *car_en, AI_ACTION *action);
extern void calculate_ai_racing_accelerations(ENTITY *car_en, AI_ACTION *action);

#endif
