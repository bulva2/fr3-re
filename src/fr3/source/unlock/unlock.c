/* \fr3\source\unlock\unlock.c: what each driver profile has unlocked. Every reward type has a list element holding one
   byte for each reward, with a bit for each profile. Names are ours. */

#include <debug.h>
#include <gamepool.h>
#include <linklist.h>
#include <safemem.h>
#include <safestr.h>
#include <string.h>
#include <unlock.h>

#define NUMBER_OF_SHIELDS 8
#define NUMBER_OF_TROPHIES 5
#define NUMBER_OF_MOVIES 12
#define NUMBER_OF_PICTURE_PACKS 11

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
	int number_of_rewards;
	int size;
	unsigned char *unlocking_array;
} UNLOCKING_ITEM;

extern LINKED_LIST *get_car_database(void);
extern LINKED_LIST *get_track_database(void);
extern LINKED_LIST *get_gameplay_database(void);
extern int get_number_of_competitions(void);
extern int get_current_driver_profile_index(void);
extern void add_to_save_list(void *data, char *name, int size, int instance);
extern void set_driver_profile_driver_rating_points(void);
extern void set_driver_profile_driver_rating(int x);
extern void get_driver_rating_points(int x);
extern void set_competition_result(int index, int state);
extern void set_challenge_result(int index, int state);
extern void reset_completed_goals(int driver_profile_index);

LINKED_LIST *unlocking_list = 0;

int number_of_cars;
int number_of_challenges;
int number_of_competitions;
int number_of_cups;
int number_of_gamemodes;
int number_of_liveries;
int number_of_movies;
int number_of_picture_packs;
int number_of_shields;
int number_of_tokens;
int number_of_tracks;
int number_of_trophies;

void add_reward_type(char *name, int type, int number_of_rewards, int size);
void destroy_unlocking_item(void *data);
int get_number_of_rewards(int type);

// FUNCTION: 0x498570
void initialise_unlocking_list(void)
{
	unlocking_list = create_linked_list("Unlocking list", sizeof(UNLOCKING_ITEM), destroy_unlocking_item, 1, 0, 0, 0);
	number_of_cars = get_linked_list_number_of_elements(get_car_database());
	add_reward_type("Cars", REWARD_TYPE_CAR, number_of_cars, 1);
	number_of_challenges = get_linked_list_number_of_elements(get_car_database());
	add_reward_type("Challenges", REWARD_TYPE_CHALLENGE, number_of_challenges, 1);
	number_of_competitions = get_number_of_competitions() + 1;
	add_reward_type("Competitions", REWARD_TYPE_COMPETITION, number_of_competitions, 1);
	number_of_cups = get_number_of_competitions() + 1;
	add_reward_type("Cups", REWARD_TYPE_CUP, number_of_cups, 1);
	number_of_gamemodes = get_linked_list_number_of_elements(get_gameplay_database());
	number_of_gamemodes++;
	add_reward_type("Game modes", REWARD_TYPE_GAME_MODE, number_of_gamemodes, 1);
	number_of_liveries = get_linked_list_number_of_elements(get_car_database());
	add_reward_type("Liveries", REWARD_TYPE_LIVERY, number_of_liveries, 1);
	number_of_shields = NUMBER_OF_SHIELDS;
	add_reward_type("Shields", REWARD_TYPE_SHIELD, NUMBER_OF_SHIELDS, 1);
	number_of_tokens = get_linked_list_number_of_elements(get_car_database());
	add_reward_type("Tokens", REWARD_TYPE_TOKEN, number_of_tokens, 1);
	number_of_tracks = get_linked_list_number_of_elements(get_track_database());
	add_reward_type("Tracks", REWARD_TYPE_TRACK, number_of_tracks, 1);
	number_of_trophies = NUMBER_OF_TROPHIES;
	add_reward_type("Trophies", REWARD_TYPE_TROPHY, NUMBER_OF_TROPHIES, 1);
	number_of_movies = NUMBER_OF_MOVIES;
	add_reward_type("Movies", REWARD_TYPE_MOVIE, NUMBER_OF_MOVIES, 1);
	number_of_picture_packs = NUMBER_OF_PICTURE_PACKS;
	add_reward_type("Picture pack", REWARD_TYPE_PICTURE_PACK, NUMBER_OF_PICTURE_PACKS, 1);
}

// FUNCTION: 0x498740
void deinitialise_unlocking_list(void)
{
	destroy_linked_list(unlocking_list);
	unlocking_list = 0;
	number_of_cars = 0;
	number_of_cups = 0;
	number_of_tokens = 0;
	number_of_tracks = 0;
	number_of_movies = 0;
	number_of_shields = 0;
	number_of_liveries = 0;
	number_of_trophies = 0;
	number_of_gamemodes = 0;
	number_of_challenges = 0;
	number_of_competitions = 0;
	number_of_picture_packs = 0;
}

// FUNCTION: 0x4987a0
void add_reward_type(char *name, int type, int number_of_rewards, int size)
{
	LINKED_LIST_ELEMENT *element = create_linked_list_element(unlocking_list, type, 0, 0);
	UNLOCKING_ITEM *item;

	insert_linked_list_element_into_linked_list(element, unlocking_list, 0);
	item = (UNLOCKING_ITEM *)(element + 1);
	memset(item, 0, sizeof(UNLOCKING_ITEM));
	safe_sprintf(item->name, sizeof(item->name), name);
	item->number_of_rewards = number_of_rewards;
	item->size = size;
	item->unlocking_array = safe_malloc_aligned_memory(get_game_memory_pool(0x48), number_of_rewards * size, 0);
	memset(item->unlocking_array, 0, number_of_rewards * size);
}

// FUNCTION: 0x498820
void destroy_unlocking_item(void *data)
{
	UNLOCKING_ITEM *item = data;

	safe_free(get_game_memory_pool(0x48), item->unlocking_array);
	item->unlocking_array = 0;
	item->number_of_rewards = 0;
}

// FUNCTION: 0x498850
void set_reward_unlocked(int type, int driver_profile_index, int index, int unlocked)
{
	UNLOCKING_ITEM *item = (UNLOCKING_ITEM *)(get_linked_list_element_from_id(unlocking_list, type) + 1);
	unsigned char *byte = &item->unlocking_array[index * item->size];
	unsigned char bit = 1 << driver_profile_index;

	if (unlocked)
		*byte |= bit;
	else
		*byte &= ~bit;
}

// FUNCTION: 0x4988a0
int get_profile_reward_unlocked(int type, int driver_profile_index, int index)
{
	UNLOCKING_ITEM *item = (UNLOCKING_ITEM *)(get_linked_list_element_from_id(unlocking_list, type) + 1);
	unsigned char *byte = &item->unlocking_array[index * item->size];

	return *byte & 1 << driver_profile_index;
}

// FUNCTION: 0x4988d0
int get_reward_unlocked(int type, int index)
{
	return get_profile_reward_unlocked(type, get_current_driver_profile_index(), index);
}

// FUNCTION: 0x498920
int get_number_of_unlocked_rewards(int type)
{
	int first;
	int number;
	int count;
	int i;

	switch (type)
	{
		case REWARD_TYPE_CAR:
		case REWARD_TYPE_CHALLENGE:
		case REWARD_TYPE_LIVERY:
		case REWARD_TYPE_MOVIE:
		case REWARD_TYPE_PICTURE_PACK:
		case REWARD_TYPE_SHIELD:
		case REWARD_TYPE_TOKEN:
		case REWARD_TYPE_TRACK:
		default:
			first = 0;
			break;
		case REWARD_TYPE_COMPETITION:
		case REWARD_TYPE_CUP:
		case REWARD_TYPE_GAME_MODE:
		case REWARD_TYPE_TROPHY:
			first = 1;
			break;
	}
	number = get_number_of_rewards(type);
	count = 0;
	for (i = first; i < number; i++)
		if (get_reward_unlocked(type, i))
			count++;
	return count;
}

// FUNCTION: 0x4989a0
int get_number_of_rewards(int type)
{
	int number = 0;

	switch (type)
	{
		case REWARD_TYPE_CAR:
			number = number_of_cars;
			break;
		case REWARD_TYPE_CHALLENGE:
			number = number_of_challenges;
			break;
		case REWARD_TYPE_COMPETITION:
			number = number_of_competitions;
			break;
		case REWARD_TYPE_CUP:
			number = number_of_cups;
			break;
		case REWARD_TYPE_GAME_MODE:
			number = number_of_gamemodes;
			break;
		case REWARD_TYPE_LIVERY:
			number = number_of_liveries;
			break;
		case REWARD_TYPE_MOVIE:
			number = number_of_movies;
			break;
		case REWARD_TYPE_PICTURE_PACK:
			number = number_of_picture_packs;
			break;
		case REWARD_TYPE_SHIELD:
			number = number_of_shields;
			break;
		case REWARD_TYPE_TOKEN:
			number = number_of_tokens;
			break;
		case REWARD_TYPE_TRACK:
			number = number_of_tracks;
			break;
		case REWARD_TYPE_TROPHY:
			number = number_of_trophies;
			break;
		default:
#line 515 "\fr3\source\unlock\unlock.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unhandled reward type %d", type);
			break;
	}
	return number;
}

// FUNCTION: 0x498a80
void add_unlocking_list_to_save_list(void)
{
	int type;

	for (type = REWARD_TYPE_CAR; type < NUM_REWARD_TYPES; type++)
	{
		LINKED_LIST_ELEMENT *element = get_linked_list_element_from_id(unlocking_list, type);
		UNLOCKING_ITEM *item = (UNLOCKING_ITEM *)(element + 1);

		add_to_save_list(item->unlocking_array, "unlocking_item->unlocking_array", item->number_of_rewards * item->size,
			element->element_id);
	}
}

// FUNCTION: 0x498af0
void unlock_all_rewards(int type, int driver_profile_index)
{
	LINKED_LIST_ELEMENT *element = get_linked_list_element_from_id(unlocking_list, type);
	UNLOCKING_ITEM *item;
	int i;
	int first = 0;
	int challenges;
	int competitions;

	switch (type)
	{
		case REWARD_TYPE_CAR:
		case REWARD_TYPE_CHALLENGE:
		case REWARD_TYPE_LIVERY:
		case REWARD_TYPE_MOVIE:
		case REWARD_TYPE_PICTURE_PACK:
		case REWARD_TYPE_SHIELD:
		case REWARD_TYPE_TOKEN:
		case REWARD_TYPE_TRACK:
		default:
			first = 0;
			break;
		case REWARD_TYPE_COMPETITION:
		case REWARD_TYPE_CUP:
		case REWARD_TYPE_GAME_MODE:
		case REWARD_TYPE_TROPHY:
			first = 1;
			break;
	}
	item = (UNLOCKING_ITEM *)(element + 1);
	i = first;
	if (i < item->number_of_rewards)
	{
		do
		{
			if (!(type == REWARD_TYPE_TROPHY && i == 2))
				set_reward_unlocked(type, driver_profile_index, i, 1);
			i++;
		} while (i < item->number_of_rewards);
	}
	set_driver_profile_driver_rating(6);
	get_driver_rating_points(6);
	set_driver_profile_driver_rating_points();
	challenges = get_number_of_rewards(REWARD_TYPE_CHALLENGE);
	competitions = get_number_of_rewards(REWARD_TYPE_COMPETITION);
	for (i = 0; i < challenges; i++)
		set_challenge_result(i, 3);
	for (i = 1; i < competitions; i++)
		set_competition_result(i, 1);
}

// FUNCTION: 0x498be0
void lock_all_rewards(int driver_profile_index)
{
	int type;

	for (type = REWARD_TYPE_CAR; type < NUM_REWARD_TYPES; type++)
	{
		UNLOCKING_ITEM *item = (UNLOCKING_ITEM *)(get_linked_list_element_from_id(unlocking_list, type) + 1);
		int i;

		for (i = 0; i < item->number_of_rewards; i++)
			set_reward_unlocked(type, driver_profile_index, i, 0);
	}
	reset_completed_goals(driver_profile_index);
}
