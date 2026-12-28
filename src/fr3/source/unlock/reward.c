/* \fr3\source\unlock\reward.c: objectives, read from reward\reward. Each objective has goals (finish a challenge in a
   position, win a cup, ...) and rewards; reaching a goal at some level unlocks the rewards marked for that level.
   Names are ours, the goal and reward type names are the file's.
   Shifts instead of imul in get_next_goal_reward and restore_completed_goals depend on the compiler's memory use (tools/mulwatch.py): the
   included headers and which call results have a local of their own, here and in the functions before, decide it. */

#include <linklist.h>
#include <db_comp.h>
#include <db_game.h>
#include <db_track.h>
#include <debug.h>
#include <file_tag.h>
#include <gamepool.h>
#include <gametype.h>
#include <gd_funcs.h>
#include <gf_funcs.h>
#include <safestr.h>
#include <save.h>
#include <stdarg.h>
#include <string.h>
#include <unlock.h>
#include "../database/db_car.h"
#include <driver.h>
#include <trackmap.h>

#define MAX_DRIVER_PROFILES 3
#define MAX_GOAL_LEVELS 5
#define MAX_REWARDS (6 * 32)
#define ELEMENT_DATA(element) ((void *)((unsigned int)(element) + sizeof(LINKED_LIST_ELEMENT)))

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

typedef enum REWARD_TYPES
{
	REWARD_TYPE_INVALID,
	REWARD_TYPE_CAR,
	REWARD_TYPE_CHALLENGE,
	REWARD_TYPE_COMPETITION,
	REWARD_TYPE_CUP,
	REWARD_TYPE_GAME_MODE,
	REWARD_TYPE_LIVERY,
	REWARD_TYPE_MOVIE,
	REWARD_TYPE_PICTURE_PACK,
	REWARD_TYPE_SHIELD,
	REWARD_TYPE_TOKEN,
	REWARD_TYPE_TRACK,
	REWARD_TYPE_TROPHY,
	NUM_REWARD_TYPES
} REWARD_TYPES;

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

extern DATABASE_CAR *get_database_car_data(char *name);
extern DATABASE_COMPETITION *get_database_competition_data(char *name);
extern LINKED_LIST *get_car_database(void);
extern LINKED_LIST *get_gameplay_database(void);
extern int get_number_of_items_in_car_database(void);
extern int get_number_of_competitions(void);
extern LINKED_LIST_ELEMENT *get_linked_list_element_from_data(LINKED_LIST *linked_list, void *data_ptr);
extern LINKED_LIST_ELEMENT *get_linked_list_last_element(LINKED_LIST *linked_list);
extern void set_reward_unlocked(int type, int driver_profile_index, int index, int unlocked);
extern int get_profile_reward_unlocked(int type, int driver_profile_index, int index);
extern LINKED_LIST_ELEMENT *get_gameflow_current_mode_element(void);
extern LINKED_LIST_ELEMENT *get_gameflow_current_car_element(int x);
extern LINKED_LIST_ELEMENT *get_gameflow_current_track_element(void);
extern int get_gameflow_current_competition_id(void);
extern int get_gameflow_ford_racing_type(void);

char *goal_type_names[NUM_GOAL_TYPES] =
{
	"GOAL_TYPE_INVALID",
	"CHALLENGE_COUNT",
	"CHALLENGE_POSITION",
	"CHALLENGE_THEME",
	"COMPETITION_POSITION",
	"COMPETITION_ROUND_POSITION",
	"CUP_AND_TOKEN_COUNT",
	"INITIALISATION",
	"SHIELD_COUNT",
	"TOKEN_COUNT"
};
char *reward_type_names[NUM_REWARD_TYPES] =
{
	"REWARD_TYPE_INVALID",
	"CAR",
	"CHALLENGE",
	"COMPETITION",
	"CUP",
	"GAMEMODE",
	"LIVERIES",
	"MOVIE",
	"PICTURE_PACK",
	"SHIELD",
	"TOKEN",
	"TRACK",
	"TROPHY"
};
LINKED_LIST *objective_list = 0;

void destroy_objective(void *data);
void destroy_goal(void *data);
void destroy_reward(void *data);
void check_goals(int driver_profile_index, GOAL_TYPES type, int a, int b, int c, int level);
void award_goal(int driver_profile_index, LINKED_LIST_ELEMENT *objective_element, GOAL *goal, int level);
void get_reward(REWARD *reward, int *index, int *type);

// FUNCTION: 0x498c40
void initialise_objective_list(void)
{
	objective_list = create_linked_list("Objective list", sizeof(OBJECTIVE), destroy_objective, 1, 0, 0, 0);
}

// FUNCTION: 0x498c70
void deinitialise_objective_list(void)
{
	destroy_linked_list(objective_list);
	objective_list = 0;
}

// FUNCTION: 0x498c90
void check_initialisation_goals(void)
{
	int i;

	for (i = 0; i < MAX_DRIVER_PROFILES; i++)
		check_goals(i, GOAL_TYPE_INITIALISATION, 0, 0, 0, 0);
}

// FUNCTION: 0x498cc0
LINKED_LIST_ELEMENT *add_objective(char *name)
{
	int number_of_objectives = get_linked_list_number_of_elements(objective_list);
	LINKED_LIST_ELEMENT *element = create_linked_list_element(objective_list, number_of_objectives, 0, 0);
	OBJECTIVE *objective;
	char list_name[32];

	insert_linked_list_element_into_linked_list(element, objective_list, 0);
	objective = ELEMENT_DATA(element);
	safe_sprintf(objective->name, sizeof(objective->name), "%s", name);
	safe_sprintf(list_name, sizeof(list_name), "%s goals", name);
	objective->goals = create_linked_list(list_name, sizeof(GOAL), destroy_goal, 1, 0, 0, 0);
	safe_sprintf(list_name, sizeof(list_name), "%s rewards", name);
	objective->rewards = create_linked_list(list_name, sizeof(REWARD), destroy_reward, 1, 0, 0, 0);
	return element;
}

// FUNCTION: 0x498d90
void destroy_objective(void *data)
{
	OBJECTIVE *objective = data;

	destroy_linked_list(objective->goals);
	destroy_linked_list(objective->rewards);
}

// FUNCTION: 0x498db0
LINKED_LIST_ELEMENT *add_goal(LINKED_LIST_ELEMENT *objective_element, GOAL_TYPES type, int a, int b, int c)
{
	OBJECTIVE *objective = ELEMENT_DATA(objective_element);
	int number_of_goals = get_linked_list_number_of_elements(objective->goals);
	LINKED_LIST_ELEMENT *element = create_linked_list_element(objective->goals, number_of_goals, 0, 0);
	GOAL *goal;

	insert_linked_list_element_into_linked_list(element, objective->goals, 0);
	goal = ELEMENT_DATA(element);
	goal->number_of_levels = 0;
	goal->type = type;
	goal->a = a;
	goal->b = b;
	goal->c = c;
	return element;
}

// FUNCTION: 0x498e20
void destroy_goal(void *data)
{
}

// FUNCTION: 0x498e30
LINKED_LIST_ELEMENT *add_reward(LINKED_LIST_ELEMENT *objective_element, REWARD_TYPES type, int value)
{
	OBJECTIVE *objective = ELEMENT_DATA(objective_element);
	int number_of_rewards = get_linked_list_number_of_elements(objective->rewards);
	LINKED_LIST_ELEMENT *element = create_linked_list_element(objective->rewards, number_of_rewards, 0, 0);
	REWARD *reward;

	insert_linked_list_element_into_linked_list(element, objective->rewards, get_linked_list_last_element(objective->rewards));
	reward = ELEMENT_DATA(element);
	reward->type = type;
	reward->value = value;
	return element;
}

// FUNCTION: 0x498e90
void destroy_reward(void *data)
{
}

// FUNCTION: 0x498ea0
void add_goal_rewards(LINKED_LIST_ELEMENT *goal_element, int level, ...)
{
	GOAL *goal = ELEMENT_DATA(goal_element);
	LINKED_LIST_ELEMENT *reward;
	va_list args;

	va_start(args, level);
	reward = va_arg(args, LINKED_LIST_ELEMENT *);
	while (reward)
	{
		int id = reward->element_id;
		int word = id / 32;

		id -= word * 32;
		goal->rewards[word][level] |= 1 << id;
		reward = va_arg(args, LINKED_LIST_ELEMENT *);
	}
	va_end(args);
	goal->number_of_levels = goal->number_of_levels > level + 1 ? goal->number_of_levels : level + 1;
}

// FUNCTION: 0x498f70
void load_objectives(void)
{
	TAG_MEMORY_FILE *file_ptr;
	LINKED_LIST_ELEMENT *objective;
	LINKED_LIST_ELEMENT *goal;
	int level;

	level = 0;
	objective = 0;
	goal = 0;
	file_ptr = load_tag_memory_file(get_game_memory_pool(0x40), "reward\\reward", 0, application_file_tags, 0x16b);
	if (file_ptr->file)
	{
		while (1)
		{
			int tag = get_next_file_tag(file_ptr, 2);

			switch (tag)
			{
				case FILE_TAG_OBJECTIVE:
					{
						char name[32];

						get_next_file_string(file_ptr, name, sizeof(name));
						objective = add_objective(name);
					}
					break;
				case FILE_TAG_END:
					close_tag_memory_file(get_game_memory_pool(0x40), file_ptr);
					return;
				case FILE_TAG_GOAL:
					{
						GOAL_TYPES type;
						int a;
						int b;
						int c;
						char name[32];

						get_next_file_tag(file_ptr, 2);
						type = get_next_file_enum(file_ptr, goal_type_names, NUM_GOAL_TYPES);
						a = 0;
						b = 0;
						c = 0;
						switch (type)
						{
							case GOAL_TYPE_CHALLENGE_COUNT:
							case GOAL_TYPE_SHIELD_COUNT:
							case GOAL_TYPE_TOKEN_COUNT:
								get_next_file_tag(file_ptr, 2);
								a = get_next_file_int(file_ptr);
								break;
							case GOAL_TYPE_CHALLENGE_POSITION:
								get_next_file_tag(file_ptr, 2);
								a = get_next_file_int(file_ptr);
								get_next_file_tag(file_ptr, 2);
								b = get_next_file_enum(file_ptr, difficulty_level_type_names, 4);
								get_next_file_tag(file_ptr, 2);
								get_next_file_word(file_ptr, name, sizeof(name));
								if (!stricmp(name, "CURRENT"))
									c = -1;
								else
									c = 1;
								break;
							case GOAL_TYPE_CHALLENGE_THEME:
								get_next_file_tag(file_ptr, 2);
								get_next_file_word(file_ptr, name, sizeof(name));
								if (!stricmp(name, "CURRENT"))
									a = -1;
								else
								{
#line 478 "\fr3\source\unlock\reward.c"
									set_error_location(__FILE__, __LINE__, 0);
									error_printf("CHALLENGE_THEME Only coded for Current");
								}
								break;
							case GOAL_TYPE_COMPETITION_POSITION:
								get_next_file_tag(file_ptr, 2);
								a = get_next_file_int(file_ptr);
								get_next_file_tag(file_ptr, 2);
								get_next_file_word(file_ptr, name, sizeof(name));
								if (!stricmp(name, "CURRENT"))
									b = -1;
								else
									b = get_linked_list_element_from_data(get_competition_database(), get_database_competition_data(name))->element_id;
								break;
							case GOAL_TYPE_COMPETITION_ROUND_POSITION:
								get_next_file_tag(file_ptr, 2);
								a = get_next_file_int(file_ptr);
								get_next_file_tag(file_ptr, 2);
								get_next_file_word(file_ptr, name, sizeof(name));
								if (!stricmp(name, "CURRENT"))
									b = -1;
								else
									b = get_linked_list_element_from_data(get_competition_database(), get_database_competition_data(name))->element_id;
								break;
							case GOAL_TYPE_CUP_AND_TOKEN_COUNT:
								get_next_file_tag(file_ptr, 2);
								a = get_next_file_int(file_ptr);
								get_next_file_tag(file_ptr, 2);
								b = get_next_file_int(file_ptr);
								break;
							case GOAL_TYPE_INITIALISATION:
								break;
							default:
#line 603 "\fr3\source\unlock\reward.c"
								set_error_location(__FILE__, __LINE__, 0);
								error_printf("Unknown goal type %d", type);
								break;
						}
						goal = add_goal(objective, type, a, b, c);
						level = 0;
					}
					break;
				case FILE_TAG_REWARD:
					{
						REWARD_TYPES type;
						int value = 0;

						tag = get_next_file_tag(file_ptr, 2);
						while (tag != FILE_TAG_REWARD_END)
						{
							LINKED_LIST_ELEMENT *reward;
							char name[32];

							type = get_next_file_enum(file_ptr, reward_type_names, NUM_REWARD_TYPES);

							switch (type)
							{
								case REWARD_TYPE_CAR:
								case REWARD_TYPE_CHALLENGE:
								case REWARD_TYPE_LIVERY:
									get_next_file_word(file_ptr, name, sizeof(name));
									if (!stricmp(name, "CURRENT") || !stricmp(name, "INVALID"))
										value = -1;
									else
										value = get_database_car_data(name)->car_id;
									break;
								case REWARD_TYPE_COMPETITION:
									get_next_file_word(file_ptr, name, sizeof(name));
									if (!stricmp(name, "CURRENT"))
										value = -1;
									else
										value = get_linked_list_element_from_data(get_competition_database(), get_database_competition_data(name))->element_id;
									break;
								case REWARD_TYPE_CUP:
								case REWARD_TYPE_SHIELD:
								case REWARD_TYPE_TOKEN:
									get_next_file_word(file_ptr, name, sizeof(name));
									if (!stricmp(name, "CURRENT"))
										value = -1;
									else
									{
#line 712 "\fr3\source\unlock\reward.c"
										set_error_location(__FILE__, __LINE__, 0);
										error_printf("System can only unlock current CUP or SHEILD");
									}
									break;
								case REWARD_TYPE_GAME_MODE:
									get_next_file_word(file_ptr, name, sizeof(name));
									if (!stricmp(name, "CURRENT"))
										value = -1;
									else
										value = get_linked_list_element_from_data(get_gameplay_database(), get_database_gameplay_data(name))->element_id;
									break;
								case REWARD_TYPE_MOVIE:
								case REWARD_TYPE_PICTURE_PACK:
									value = get_next_file_int(file_ptr);
									break;
								case REWARD_TYPE_TRACK:
									get_next_file_word(file_ptr, name, sizeof(name));
									if (!stricmp(name, "CURRENT"))
										value = -1;
									else
										value = get_database_track_data(name)->track_id;
									break;
								case REWARD_TYPE_TROPHY:
									value = get_next_file_enum(file_ptr, trophy_type_names, 5);
									break;
								default:
#line 808 "\fr3\source\unlock\reward.c"
									set_error_location(__FILE__, __LINE__, 0);
									error_printf("Unknown reward type %d", type);
									break;
							}
							reward = add_reward(objective, type, value);
							add_goal_rewards(goal, level, reward, 0);
							tag = get_next_file_tag(file_ptr, 2);
						}
						level++;
					}
					break;
				default:
#line 825 "\fr3\source\unlock\reward.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("unknown tag %d", tag);
					break;
			}
		}
	}
}

// FUNCTION: 0x4994c0
void check_goals(int driver_profile_index, GOAL_TYPES type, int a, int b, int c, int level)
{
	LINKED_LIST_ELEMENT *objective_element;

	for (objective_element = objective_list->first_element; objective_element; objective_element = objective_element->next)
	{
		OBJECTIVE *objective = ELEMENT_DATA(objective_element);
		LINKED_LIST *goals = objective->goals;
		LINKED_LIST_ELEMENT *goal_element;

		for (goal_element = goals->first_element; goal_element; goal_element = goal_element->next)
		{
			GOAL *goal = ELEMENT_DATA(goal_element);

			if (goal->type == type && !(goal->completed & 1 << driver_profile_index))
			{
				switch (goal->type)
				{
					case GOAL_TYPE_CHALLENGE_COUNT:
						if (goal->a == a)
							award_goal(driver_profile_index, objective_element, goal, level);
						break;
					case GOAL_TYPE_CHALLENGE_POSITION:
						if ((goal->c == a || goal->c == -1) && goal->a == b && (goal->b == c || goal->b == -1))
							award_goal(driver_profile_index, objective_element, goal, level);
						break;
					case GOAL_TYPE_CHALLENGE_THEME:
						if ((goal->a == a || goal->a == -1) && b == c)
							award_goal(driver_profile_index, objective_element, goal, level);
						break;
					case GOAL_TYPE_COMPETITION_POSITION:
						if ((goal->b == a || goal->b == -1) && goal->a == b)
							award_goal(driver_profile_index, objective_element, goal, level);
						break;
					case GOAL_TYPE_COMPETITION_ROUND_POSITION:
						if ((goal->b == a || goal->b == -1) && goal->a == b)
							award_goal(driver_profile_index, objective_element, goal, level);
						break;
					case GOAL_TYPE_CUP_AND_TOKEN_COUNT:
						if (goal->a == a && goal->b == b)
							award_goal(driver_profile_index, objective_element, goal, level);
						break;
					case GOAL_TYPE_INITIALISATION:
						award_goal(driver_profile_index, objective_element, goal, level);
						break;
					case GOAL_TYPE_SHIELD_COUNT:
						if (goal->a == a)
							award_goal(driver_profile_index, objective_element, goal, level);
						break;
					case GOAL_TYPE_TOKEN_COUNT:
						if (goal->a == a)
							award_goal(driver_profile_index, objective_element, goal, level);
						break;
					default:
#line 988 "\fr3\source\unlock\reward.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("Unknown goal type %d", goal->type);
						break;
				}
			}
		}
	}
}

// FUNCTION: 0x499650
void check_current_goals(GOAL_TYPES type, int a, int b, int c, int level)
{
	int driver_profile_index = get_current_driver_profile_index();

	check_goals(driver_profile_index, type, a, b, c, level);
}

// FUNCTION: 0x499680
void award_goal(int driver_profile_index, LINKED_LIST_ELEMENT *objective_element, GOAL *goal, int level)
{
	OBJECTIVE *objective = ELEMENT_DATA(objective_element);
	LINKED_LIST_ELEMENT *reward_element;

	for (reward_element = objective->rewards->first_element; reward_element; reward_element = reward_element->next)
	{
		REWARD *reward = ELEMENT_DATA(reward_element);
		int id = reward_element->element_id;
		int word = id / 32;

		id -= word * 32;
		if (goal->rewards[word][level] & 1 << id)
		{
			int index;
			int type;

			if (reward->value != -1)
				goal->completed |= 1 << driver_profile_index;
			get_reward(reward, &index, &type);
			set_reward_unlocked(type, driver_profile_index, index, 1);
		}
	}
}

// FUNCTION: 0x499720
int get_goal_number_of_levels_from_element(LINKED_LIST_ELEMENT *goal_element)
{
	return ((GOAL *)ELEMENT_DATA(goal_element))->number_of_levels;
}

// FUNCTION: 0x499750
GOAL *find_next_goal(LINKED_LIST_ELEMENT **objective_out, GOAL *after, GOAL_TYPES type, int a, int b, int c)
{
	int driver_profile_index = get_current_driver_profile_index();
	int found = after == 0;
	LINKED_LIST_ELEMENT *objective_element;

	for (objective_element = objective_list->first_element; objective_element; objective_element = objective_element->next)
	{
		OBJECTIVE *objective = ELEMENT_DATA(objective_element);
		LINKED_LIST_ELEMENT *goal_element;

		*objective_out = objective_element;
		for (goal_element = objective->goals->first_element; goal_element; goal_element = goal_element->next)
		{
			GOAL *goal = ELEMENT_DATA(goal_element);

			if (found && goal->type == type && !(goal->completed & 1 << driver_profile_index))
			{
				switch (goal->type)
				{
					case GOAL_TYPE_CHALLENGE_COUNT:
						if (goal->a == a)
							return goal;
						break;
					case GOAL_TYPE_CHALLENGE_POSITION:
						if ((goal->c == a || goal->c == -1) && goal->a == b && (goal->b == c || goal->b == -1))
							return goal;
						break;
					case GOAL_TYPE_CHALLENGE_THEME:
						if ((goal->a == a || goal->a == -1) && b == c)
							return goal;
						break;
					case GOAL_TYPE_COMPETITION_POSITION:
						if ((goal->b == a || goal->b == -1) && goal->a == b)
							return goal;
						break;
					case GOAL_TYPE_COMPETITION_ROUND_POSITION:
						if ((goal->b == a || goal->b == -1) && goal->a == b)
							return goal;
						break;
					case GOAL_TYPE_CUP_AND_TOKEN_COUNT:
						if (goal->a == a && goal->b == b)
							return goal;
						break;
					case GOAL_TYPE_INITIALISATION:
						break;
					case GOAL_TYPE_SHIELD_COUNT:
						if (goal->a == a)
							return goal;
						break;
					case GOAL_TYPE_TOKEN_COUNT:
						if (goal->a == a)
							return goal;
						break;
					default:
#line 1280 "\fr3\source\unlock\reward.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("Unknown goal type %d", goal->type);
						break;
				}
			}
			if (goal == after)
				found = 1;
		}
	}
	return 0;
}

// FUNCTION: 0x499930
int get_goal_number_of_levels(GOAL *goal)
{
	return goal->number_of_levels;
}

// FUNCTION: 0x499940
REWARD *get_next_goal_reward(LINKED_LIST_ELEMENT *objective_element, REWARD *after, GOAL *goal, int level)
{
	LINKED_LIST_ELEMENT *reward_element;
	int found = after == 0;

	for (reward_element = ((OBJECTIVE *)ELEMENT_DATA(objective_element))->rewards->first_element; reward_element;
		reward_element = reward_element->next)
	{
		REWARD *reward = ELEMENT_DATA(reward_element);

		if (found)
		{
			int id = reward_element->element_id;
			int word = id / 32;

			id -= word * 32;
			if (goal->rewards[word][level] & 1 << id)
				return reward;
		}
		if (reward == after)
			found = 1;
	}
	return 0;
}

// FUNCTION: 0x499a00
void get_reward(REWARD *reward, int *index, int *type)
{
	*type = reward->type;
	*index = reward->value;
	if (*index == -1)
	{
		switch (reward->type)
		{
			case REWARD_TYPE_CAR:
			case REWARD_TYPE_CHALLENGE:
			case REWARD_TYPE_LIVERY:
			case REWARD_TYPE_TOKEN:
			{
				LINKED_LIST_ELEMENT *car = get_gameflow_current_car_element(0);

				*index = car->element_id;
				break;
			}
			case REWARD_TYPE_COMPETITION:
			case REWARD_TYPE_CUP:
				*index = get_gameflow_current_competition_id();
				break;
			case REWARD_TYPE_GAME_MODE:
			{
				LINKED_LIST_ELEMENT *gameplay = get_gameflow_current_mode_element();

				*index = gameplay->element_id;
				break;
			}
			case REWARD_TYPE_SHIELD:
			{
				DATABASE_CAR *car = (DATABASE_CAR *)(get_gameflow_current_car_element(0) + 1);

				*index = car->challenge_theme_type;
				break;
			}
			case REWARD_TYPE_TRACK:
			{
				LINKED_LIST_ELEMENT *track = get_gameflow_current_track_element();

				*index = track->element_id;
				break;
			}
			case REWARD_TYPE_TROPHY:
				*index = get_gameflow_ford_racing_type();
				break;
			default:
#line 1477 "\fr3\source\unlock\reward.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unknown reward type %d", reward->type);
				break;
		}
	}
}

// FUNCTION: 0x499a90
void reset_completed_goals(int driver_profile_index)
{
	LINKED_LIST_ELEMENT *objective_element;

	for (objective_element = objective_list->first_element; objective_element; objective_element = objective_element->next)
	{
		LINKED_LIST_ELEMENT *goal_element;

		for (goal_element = ((OBJECTIVE *)ELEMENT_DATA(objective_element))->goals->first_element; goal_element;
			goal_element = goal_element->next)
			((GOAL *)ELEMENT_DATA(goal_element))->completed &= ~(1 << driver_profile_index);
	}
}

// FUNCTION: 0x499ae0
void restore_completed_goals(int driver_profile_index)
{
	int number_of_cars = get_linked_list_number_of_elements(get_car_database());
	int i;

	for (i = 0; i < number_of_cars; i++)
	{
		int done = 0;

		if (get_profile_reward_unlocked(REWARD_TYPE_CHALLENGE, driver_profile_index, i))
		{
			LINKED_LIST_ELEMENT *objective_element;

			for (objective_element = objective_list->first_element; objective_element && !done;
				objective_element = objective_element->next)
			{
				OBJECTIVE *objective;
				LINKED_LIST_ELEMENT *goal_element;

				objective = ELEMENT_DATA(objective_element);
				for (goal_element = objective->goals->first_element; goal_element && !done; goal_element = goal_element->next)
				{
					GOAL *goal = ELEMENT_DATA(goal_element);

					if (goal->type == GOAL_TYPE_CHALLENGE_COUNT && 1 < goal->number_of_levels)
					{
						LINKED_LIST_ELEMENT *reward_element;

						for (reward_element = objective->rewards->first_element; reward_element && !done;
							reward_element = reward_element->next)
						{
							REWARD *reward = ELEMENT_DATA(reward_element);

							if (reward->type == REWARD_TYPE_CHALLENGE)
							{
								int id = reward_element->element_id;

								if (reward->value == i)
								{
									int level;
									int word = id / 32;

									id -= word * 32;
									for (level = 0; level < goal->number_of_levels; level++)
										if (goal->rewards[word][level] & 1 << id && reward->value != -1)
										{
											done = 1;
											goal->completed |= 1 << driver_profile_index;
											break;
										}
								}
							}
						}
					}
				}
			}
		}
	}
}

// FUNCTION: 0x499c80
void check_all_goals(void)
{
	int profile;
	LINKED_LIST *cars = get_car_database();
	int number_of_cars = get_number_of_items_in_car_database();
	int number_of_competitions = get_number_of_competitions();

	for (profile = 0; profile < MAX_DRIVER_PROFILES; profile++)
	{
		int car;
		int competition;

		check_goals(profile, GOAL_TYPE_INITIALISATION, 0, 0, 0, 0);
		for (car = 0; car < number_of_cars; car++)
		{
			if (((DATABASE_CAR *)(get_linked_list_element_from_id(cars, car) + 1))->challenge_theme_type)
			{
				int round;

				for (round = 1; round < 4; round++)
				{
					int position;

					for (position = 0; position < 6; position++)
						check_goals(profile, GOAL_TYPE_CHALLENGE_POSITION, position, round, car, 0);
				}
			}
		}
		for (competition = 0; competition < number_of_competitions; competition++)
		{
			int position;

			for (position = 0; position < 6; position++)
				check_goals(profile, GOAL_TYPE_COMPETITION_POSITION, position, competition, 0, 0);
		}
	}
}
