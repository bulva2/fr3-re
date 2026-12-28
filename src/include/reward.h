/* \fr3\source\unlock\reward.c: the goals the player reaches and the rewards they unlock. Header name is ours. */
#ifndef REWARD_H
#define REWARD_H

#include <linklist.h>
#include <unlock.h>

#define MAX_GOAL_LEVELS 5
#define MAX_REWARDS (6 * 32)

typedef enum GOAL_TYPES
{
	GOAL_TYPE_INVALID,
	GOAL_TYPE_CHALLENGE_COUNT,
	GOAL_TYPE_CHALLENGE_POSITION,
	GOAL_TYPE_CHALLENGE_THEME,
	GOAL_TYPE_COMPETITION_POSITION,
	GOAL_TYPE_COMPETITION_ROUND_POSITION,
	GOAL_TYPE_CUP_AND_TOKEN_COUNT,
	GOAL_TYPE_INITIALISATION,
	GOAL_TYPE_SHIELD_COUNT,
	GOAL_TYPE_TOKEN_COUNT,
	NUM_GOAL_TYPES
} GOAL_TYPES;

typedef struct
{
	char name[0x20];
	LINKED_LIST *goals;
	LINKED_LIST *rewards;
} OBJECTIVE;

typedef struct
{
	GOAL_TYPES type;
	unsigned int rewards[MAX_REWARDS / 32][MAX_GOAL_LEVELS];	/* for each level, a bit for each reward's id */
	unsigned char completed;									/* a bit for each driver profile */
	unsigned char number_of_levels;
	int a;
	int b;
	int c;
} GOAL;

typedef struct
{
	REWARD_TYPES type;
	int value;					/* -1: the current one */
} REWARD;

extern void initialise_objective_list(void);
extern void deinitialise_objective_list(void);
extern void load_objectives(void);
extern void check_goals(int driver_profile_index, GOAL_TYPES type, int a, int b, int c, int level);
extern void check_current_goals(GOAL_TYPES type, int a, int b, int c, int level);
extern GOAL *find_next_goal(LINKED_LIST_ELEMENT **objective_out, GOAL *after, GOAL_TYPES type, int a, int b, int c);
extern int get_goal_number_of_levels(GOAL *goal);
extern REWARD *get_next_goal_reward(LINKED_LIST_ELEMENT *objective_element, REWARD *after, GOAL *goal, int level);
extern void get_reward(REWARD *reward, int *index, int *type);
extern void reset_completed_goals(int driver_profile_index);
extern void restore_completed_goals(int driver_profile_index);

#endif
