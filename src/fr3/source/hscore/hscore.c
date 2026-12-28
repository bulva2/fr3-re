/* \fr3\source\hscore\hscore.c (the path is FR2's): the best lap times, five for each track and car group in every driver profile.
   The names of the initialise, deinitialise, create and insert functions are FR2's, the others ours. Original range
   0x5325c0-0x532bf5. */

#include <stddef.h>
#include <string.h>
#include <linklist.h>
#include <safemem.h>
#include <safestr.h>
#include <gamepool.h>
#include <db_track.h>
#include <parser.h>

#define GAME_POOL_HIGHSCORE 0x39
#define NUMBER_OF_PROFILES 3
#define NUMBER_OF_CAR_GROUPS 6
#define NO_HIGHSCORE -1
#define RANDOM_NUMBER() (game_random_number_seed = game_random_number_seed * 1103515245 + 12345, (game_random_number_seed >> 16) & 0x7fff)
/* tracks of these types are only raced with cars of group 3 */
#define ONE_CAR_GROUP_TRACK(track_group_type) ((track_group_type) == 6 || (track_group_type) == 1)

/* All the times of one track. */
typedef struct
{
	TRACK_HIGHSCORES table[NUMBER_OF_CAR_GROUPS];
} HIGHSCORE_TRACK;

/* Known members only, see db_car.c. */
typedef struct
{
	char data_0[0x44];
	int text_enum;
	char data_48[0x10c];
	int car_group_type;
} DATABASE_CAR;

extern int game_random_number_seed;

extern LINKED_LIST *get_car_database(void);
extern LINKED_LIST *get_track_database(void);
extern int get_current_driver_profile_index(void);
extern HIGHSCORE_TRACK *get_driver_profile_high_score_database(int profile_index);
extern void set_driver_profile_high_score_database(int profile_index, HIGHSCORE_TRACK *highscores);

void set_default_highscore(TRACK_HIGHSCORES *highscores, int car_group, int index, LINKED_LIST *cars, float time);
void set_random_highscore_car(HIGHSCORE_ITEM *item, LINKED_LIST *cars);
LINKED_LIST *create_highscore_car_list(int car_group);
void create_highscore_table(HIGHSCORE_TRACK *track);
void move_highscores_down(TRACK_HIGHSCORES *highscores, int index);
int get_new_highscore_index(TRACK_HIGHSCORES *highscores, int score);

static int number_of_highscore_tracks;

// FUNCTION: 0x5325c0
void initialise_highscore_tables(void)
{
	LINKED_LIST_ELEMENT *list_element;
	int profile_index;

	LINKED_LIST *track_database = get_track_database();

	number_of_highscore_tracks = 0;
	for (list_element = track_database->first_element; list_element; list_element = list_element->next)
		number_of_highscore_tracks++;
	for (profile_index = 0; profile_index < NUMBER_OF_PROFILES; profile_index++)
	{
		if (number_of_highscore_tracks > 0)
		{
			HIGHSCORE_TRACK *tracks = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_HIGHSCORE),
				number_of_highscore_tracks * sizeof(HIGHSCORE_TRACK), 0);
			int loop;

			for (loop = 0; loop < number_of_highscore_tracks; loop++)
				create_highscore_table(&tracks[loop]);
			set_driver_profile_high_score_database(profile_index, tracks);
		}
		else
			set_driver_profile_high_score_database(profile_index, NULL);
	}
}

// FUNCTION: 0x532660
void set_track_database_highscores(int profile_index)
{
	LINKED_LIST *track_database = get_track_database();
	HIGHSCORE_TRACK *tracks = get_driver_profile_high_score_database(profile_index);
	LINKED_LIST_ELEMENT *list_element;
	int index = 0;

	for (list_element = track_database->first_element; list_element; list_element = list_element->next)
	{
		DATABASE_TRACK *track_data = (DATABASE_TRACK *)(list_element + 1);

		track_data->highscores = tracks[index].table;
		index++;
	}
}

// FUNCTION: 0x5326a0
void reset_highscore_tables(int profile_index)
{
	HIGHSCORE_TRACK *tracks = get_driver_profile_high_score_database(profile_index);
	int loop;

	for (loop = 0; loop < number_of_highscore_tracks; loop++)
		create_highscore_table(&tracks[loop]);
}

// FUNCTION: 0x5326e0
void clear_highscore_flags(void)
{
	HIGHSCORE_TRACK *tracks = get_driver_profile_high_score_database(get_current_driver_profile_index());
	int loop;

	for (loop = 0; loop < number_of_highscore_tracks; loop++)
	{
		int index;

		for (index = 0; index < NUMBER_OF_HIGHSCORES; index++)
		{
			int car_group;

			for (car_group = 0; car_group < NUMBER_OF_CAR_GROUPS; car_group++)
				tracks[loop].table[car_group].items[index].player_flag = 0;
		}
	}
}

// FUNCTION: 0x532760
void set_default_highscores(void)
{
	LINKED_LIST_ELEMENT *list_element;

	for (list_element = get_track_database()->first_element; list_element; list_element = list_element->next)
	{
		DATABASE_TRACK *track_data = (DATABASE_TRACK *)(list_element + 1);
		int car_group;

		for (car_group = 1; car_group < NUMBER_OF_CAR_GROUPS; car_group++)
		{
			if (!ONE_CAR_GROUP_TRACK(track_data->track_group_type) || car_group == 3)
			{
				float time = get_target_lap_time(track_data, car_group, 3);
				LINKED_LIST *cars = create_highscore_car_list(car_group);
				int index;

				for (index = 0; index < NUMBER_OF_HIGHSCORES; index++)
					set_default_highscore(track_data->highscores, car_group, index, cars, time);
				destroy_linked_list(cars);
			}
		}
	}
}

// FUNCTION: 0x532810
void set_default_highscore(TRACK_HIGHSCORES *highscores, int car_group, int index, LINKED_LIST *cars, float time)
{
	HIGHSCORE_ITEM *item = &highscores[car_group].items[index];
	int step;
	int score;

	if (item->valid)
		return;
	set_random_highscore_car(item, cars);
	safe_swprintf(item->name, 4, L"FR3");
	score = (int)(time * 1000.0f);
	step = (int)(score * 0.01f);
	item->valid = 1;
	item->latest = 0;
	item->player_flag = 0;
	item->score = score + step * 2 * index;
}

// FUNCTION: 0x5328b0
void set_random_highscore_car(HIGHSCORE_ITEM *item, LINKED_LIST *cars)
{
	int number_of_cars;

	item->score = 0;
	number_of_cars = get_linked_list_number_of_elements(cars);
	if (number_of_cars > 0)
	{
		int random;

		game_random_number_seed = game_random_number_seed * 1103515245 + 12345;
		random = (game_random_number_seed >> 16) & 0x7fff;
		random %= number_of_cars;
		item->car_name_enum = *(int *)(get_linked_list_element_from_id(cars, random) + 1);
	}
}

// FUNCTION: 0x532910
LINKED_LIST *create_highscore_car_list(int car_group)
{
	LINKED_LIST *cars = create_linked_list("Hscore Random Car Txt Types List", sizeof(int), NULL, 1, 0, 0, 0);
	LINKED_LIST_ELEMENT *list_element;
	int index = 0;

	for (list_element = get_car_database()->first_element; list_element; list_element = list_element->next)
	{
		DATABASE_CAR *car_data = (DATABASE_CAR *)(list_element + 1);

		if (car_data->car_group_type == car_group)
		{
			LINKED_LIST_ELEMENT *new_element = create_linked_list_element(cars, index, 0, 0);

			index++;
			insert_linked_list_element_into_linked_list(new_element, cars, NULL);
			*(int *)(new_element + 1) = car_data->text_enum;
		}
	}
	return cars;
}

// FUNCTION: 0x5329a0
void deinitialise_highscore_tables(void)
{
	int profile_index;

	for (profile_index = 0; profile_index < NUMBER_OF_PROFILES; profile_index++)
	{
		HIGHSCORE_TRACK *tracks = get_driver_profile_high_score_database(profile_index);

		if (tracks)
			safe_free(get_game_memory_pool(GAME_POOL_HIGHSCORE), tracks);
		set_driver_profile_high_score_database(profile_index, NULL);
	}
}

// FUNCTION: 0x5329e0
void create_highscore_table(HIGHSCORE_TRACK *track)
{
	int index;

	for (index = 0; index < NUMBER_OF_HIGHSCORES; index++)
	{
		int car_group;

		for (car_group = 0; car_group < NUMBER_OF_CAR_GROUPS; car_group++)
		{
			HIGHSCORE_ITEM *item = &track->table[car_group].items[index];

			item->valid = 0;
			item->latest = 0;
			item->player_flag = 0;
			item->score = 0;
			item->car_name_enum = 0;
			memset(item->name, 0, sizeof(item->name));
		}
	}
}

// FUNCTION: 0x532a50
int insert_highscore_into_highscore_table(TRACK_HIGHSCORES *highscores, wchar_t *name, int car_name_enum, int car_group, int score)
{
	int inserted = 0;
	int index = get_new_highscore_index(&highscores[car_group], score);

	move_highscores_down(&highscores[car_group], index);
	if (index > NO_HIGHSCORE && index < NUMBER_OF_HIGHSCORES)
	{
		HIGHSCORE_ITEM *item = &highscores[car_group].items[index];

		item->valid = 1;
		item->latest = 1;
		item->player_flag = 1;
		item->score = score;
		item->car_name_enum = car_name_enum;
		safe_swprintf(item->name, 4, name);
		inserted = 1;
	}
	return inserted;
}

// FUNCTION: 0x532af0
void move_highscores_down(TRACK_HIGHSCORES *highscores, int index)
{
	if (index > NO_HIGHSCORE && index < NUMBER_OF_HIGHSCORES)
	{
		int loop;

		for (loop = NUMBER_OF_HIGHSCORES - 1; loop > index; loop--)
			highscores->items[loop] = highscores->items[loop - 1];
	}
}

// FUNCTION: 0x532b30
int get_new_highscore_index(TRACK_HIGHSCORES *highscores, int score)
{
	int index = NO_HIGHSCORE;

	if (score > 0.0f)
	{
		int loop;

		for (loop = 0; loop < NUMBER_OF_HIGHSCORES; loop++)
		{
			if (score < highscores->items[loop].score || !highscores->items[loop].valid)
			{
				index = loop;
				break;
			}
		}
	}
	return index;
}

// FUNCTION: 0x532b80
int get_number_of_highscore_tracks(void)
{
	return number_of_highscore_tracks;
}

// FUNCTION: 0x532b90
HIGHSCORE_ITEM *get_best_latest_highscore(TRACK_HIGHSCORES *highscores, int track_group_type)
{
	HIGHSCORE_ITEM *best = NULL;
	int car_group;

	for (car_group = 0; car_group < NUMBER_OF_CAR_GROUPS; car_group++)
	{
		if (!ONE_CAR_GROUP_TRACK(track_group_type) || car_group == 3)
		{
			int index;

			for (index = 0; index < NUMBER_OF_HIGHSCORES; index++)
			{
				HIGHSCORE_ITEM *item = &highscores[car_group].items[index];

				if (item->latest == 1)
				{
					if (!best)
						best = item;
					else if (item->score < best->score)
						best = item;
				}
			}
		}
	}
	return best;
}
