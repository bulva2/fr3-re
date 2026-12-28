/* Object 558 (file name unknown): the per-driver-profile competition (championship) state. The field and array
   names are the original's, from the save-list strings ("&competition [driver_profile_index].setup_valid" and
   friends at 0x580540); the function names are ours. */

#include <string.h>
#include <linklist.h>
#include <db_comp.h>
#include <db_track.h>
#include <ent_data.h>
#include <entity.h>
#include <gd_funcs.h>
#include <gp_misc.h>
#include "../fr3/source/database/db_car.h"

#define NUM_DRIVER_PROFILES 3
#define NUM_COMPETITION_DRIVERS 6
#define NUM_COMPETITION_STAGES 6

#define ADD_TO_SAVE_LIST(data, size, slot) add_to_save_list(data, #data, size, slot)

typedef struct
{
	int setup_valid;
	int player_car_id;
	int current_comp_id;
	int current_stage;
	int player_car_livery;
	DATABASE_CAR *player_car;
	DATABASE_COMPETITION *competition;
	int positions[NUM_COMPETITION_DRIVERS][NUM_COMPETITION_STAGES];
} COMPETITION;

typedef struct
{
	int driver;
	int points;
} COMPETITION_TABLE_ENTRY;

typedef struct RACE_SETUP_STRUCT RACE_SETUP;
typedef struct RACE_SETUP_CAR_STRUCT RACE_SETUP_CAR;

extern LINKED_LIST *get_car_database(void);
extern void add_to_save_list(void *data, const char *name, int size, int slot);
extern void bubble_sort(void *data, int count, int size, int (*compare)());
extern int compare_competition_stage_cars(ENTITY **a, ENTITY **b);
extern RACE_SETUP *get_gameflow_next_race_setup(void);
extern void reset_gameflow_race_setups(void);
extern void set_gameflow_current_car_element(LINKED_LIST_ELEMENT *car, int player);
extern int get_gameflow_current_competition_id(void);
extern int get_gameflow_race_results_race_completed_flag(int player);
extern void set_race_setup_track_name(RACE_SETUP *setup, char *track_name);
extern void set_race_setup_gameplay_type(RACE_SETUP *setup, int game_type);
extern void set_race_setup_difficulty_level(RACE_SETUP *setup, int difficulty_level);
extern void set_race_setup_number_of_laps(RACE_SETUP *setup, int laps);
extern RACE_SETUP_CAR *add_race_setup_participant(RACE_SETUP *setup, char *car_name, int a, int b, int c);
extern void set_race_participant_car_livery_type(RACE_SETUP_CAR *car, int livery);

int get_competition_current_comp_id(void);
int get_competition_number_of_drivers(void);
int get_competition_table_position(int driver);
int compare_competition_points(COMPETITION_TABLE_ENTRY *a, COMPETITION_TABLE_ENTRY *b);

COMPETITION competition[NUM_DRIVER_PROFILES];
static COMPETITION_TABLE_ENTRY competition_table[NUM_COMPETITION_DRIVERS];
static int competition_table_sorted = 0;
static int competition_points[6] = { 10, 6, 4, 2, 1, 0 };

// FUNCTION: 0x527430
void initialise_competition(int driver_profile_index)
{
	clear_competition(driver_profile_index);
}

// FUNCTION: 0x527440
void clear_competition(int driver_profile_index)
{
	memset(&competition[driver_profile_index], 0, sizeof(COMPETITION));
	competition[driver_profile_index].player_car_id = -1;
	competition[driver_profile_index].player_car_livery = 0;
	competition[driver_profile_index].setup_valid = 0;
}

// FUNCTION: 0x527480
int is_valid_competition_id(int id)
{
	if (id > 0 && id <= 14)
		return 1;
	return 0;
}

// FUNCTION: 0x5274a0
DATABASE_COMPETITION *get_current_competition(void)
{
	return competition[get_current_driver_profile_index()].competition;
}

// FUNCTION: 0x5274c0
void set_competition_player_car(DATABASE_CAR *car)
{
	int index = get_current_driver_profile_index();

	competition[index].player_car = car;
	competition[index].player_car_id = car->car_id;
}

// FUNCTION: 0x5274f0
DATABASE_CAR *get_competition_player_car(void)
{
	return competition[get_current_driver_profile_index()].player_car;
}

// FUNCTION: 0x527510
void set_competition_player_car_livery(int livery)
{
	competition[get_current_driver_profile_index()].player_car_livery = livery;
}

// FUNCTION: 0x527530
int get_competition_player_car_livery(void)
{
	return competition[get_current_driver_profile_index()].player_car_livery;
}

// FUNCTION: 0x527550
int get_competition_setup_valid(void)
{
	return competition[get_current_driver_profile_index()].setup_valid;
}

// FUNCTION: 0x527570
int get_competition_current_stage(void)
{
	return competition[get_current_driver_profile_index()].current_stage;
}

// FUNCTION: 0x527590
int competition_has_more_stages(void)
{
	int index = get_current_driver_profile_index();

	if (competition[index].current_stage < competition[index].competition->number_of_tracks)
		return 1;
	return 0;
}

// FUNCTION: 0x5275c0
void update_competition_results(void)
{
	int position = get_competition_table_position(0);

	set_competition_result(get_competition_current_comp_id(), position);
	if (position >= 1 && position <= 3)
		update_driver_rating();
}

// FUNCTION: 0x5275f0
int get_competition_number_of_cars(void)
{
	ENTITY *en = gameplay_get_player(0);

	return ((DRIVER_ENTITY *)fn_get_entity_parent[en->type][LIST_TYPE_CAR](en, LIST_TYPE_CAR)->data)->participant_index;
}

// FUNCTION: 0x527620
void set_competition_position(int index, int position)
{
	int profile = get_current_driver_profile_index();

	competition[profile].positions[index][competition[profile].current_stage] = position;
	competition_table_sorted = 0;
}

// FUNCTION: 0x527660
int get_competition_position(int index)
{
	int profile = get_current_driver_profile_index();

	return competition[profile].positions[index][competition[profile].current_stage];
}

// FUNCTION: 0x527690
int get_competition_stage_position(int index, int stage)
{
	return competition[get_current_driver_profile_index()].positions[index][stage - 1];
}

// FUNCTION: 0x5276c0
int get_competition_points_for_position(int position)
{
	return competition_points[position - 1];
}

// FUNCTION: 0x5276d0
int get_competition_total_points(int index)
{
	int profile = get_current_driver_profile_index();
	int total = 0;
	int stages = competition[profile].current_stage;
	int i;

	if (competition[profile].setup_valid)
		for (i = 0; i < stages; i++)
			total += get_competition_points_for_position(competition[profile].positions[index][i]);
	return total;
}

// FUNCTION: 0x527730
void advance_competition_stage(void)
{
	competition[get_current_driver_profile_index()].current_stage++;
}

// FUNCTION: 0x527750
void update_competition_stage_positions(void)
{
	ENTITY *cars[NUM_COMPETITION_DRIVERS];
	ENTITY *session;
	ENTITY *car;
	int number_of_cars = 0;
	int position;
	int i;

	get_competition_number_of_drivers();
	session = get_session_entity();
	car = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR);
	while (car)
	{
		int index;

		cars[number_of_cars] = car;
		index = ((DRIVER_ENTITY *)fn_get_entity_parent[car->type][LIST_TYPE_CAR](car, LIST_TYPE_CAR)->data)->competition_points;
		position = ((CAR_ENTITY *)car->data)->position;
		set_competition_position(index, position);
		number_of_cars++;
		car = fn_get_entity_child_succ[car->type][LIST_TYPE_SESSION_CAR](car, LIST_TYPE_SESSION_CAR);
	}
	if (get_gameflow_race_results_race_completed_flag(0))
		return;
	bubble_sort(cars, number_of_cars, sizeof(ENTITY *), compare_competition_stage_cars);
	for (i = 0; i < number_of_cars; i++)
	{
		int index = ((DRIVER_ENTITY *)fn_get_entity_parent[cars[i]->type][LIST_TYPE_CAR](cars[i], LIST_TYPE_CAR)->data)->competition_points;

		position = i + 1;
		((CAR_ENTITY *)cars[i]->data)->position = position;
		set_competition_position(index, position);
	}
}

// FUNCTION: 0x527850
int get_competition_number_of_drivers(void)
{
	return competition[get_current_driver_profile_index()].competition->number_of_cars + 1;
}

// FUNCTION: 0x527870
int get_competition_current_comp_id(void)
{
	return competition[get_current_driver_profile_index()].current_comp_id;
}

// FUNCTION: 0x527890
int get_competition_difficulty_level(void)
{
	return competition[get_current_driver_profile_index()].competition->difficulty_level;
}

// FUNCTION: 0x5278b0
void update_competition_table(void)
{
	int number_of_drivers;
	int i;

	get_current_driver_profile_index();
	number_of_drivers = get_competition_number_of_drivers();
	for (i = 0; i < number_of_drivers; i++)
	{
		competition_table[i].driver = i;
		competition_table[i].points = get_competition_total_points(i);
	}
	bubble_sort(competition_table, number_of_drivers, sizeof(COMPETITION_TABLE_ENTRY), compare_competition_points);
	competition_table_sorted = 1;
}

// FUNCTION: 0x527910
int compare_competition_points(COMPETITION_TABLE_ENTRY *a, COMPETITION_TABLE_ENTRY *b)
{
	return a->points > b->points;
}

// FUNCTION: 0x527930
void get_competition_table_entry(int *driver, int *points, int position)
{
	*driver = competition_table[position - 1].driver;
	*points = competition_table[position - 1].points;
}

// FUNCTION: 0x527950
int get_competition_table_position(int driver)
{
	int i;

	for (i = 0; i < NUM_COMPETITION_DRIVERS; i++)
		if (competition_table[i].driver == driver)
			return i + 1;
	return -1;
}

// FUNCTION: 0x527980
void set_up_competition(void)
{
	int index = get_current_driver_profile_index();
	DATABASE_COMPETITION *data;

	clear_competition(index);
	data = (DATABASE_COMPETITION *)(get_linked_list_element_from_id(get_competition_database(), get_gameflow_current_competition_id()) + 1);
	competition[index].player_car = data->car_type;
	competition[index].player_car_id = data->car_type->car_id;
	competition[index].player_car_livery = data->car_type->liveries[0].type;
	competition[index].competition = data;
	competition[index].current_comp_id = data->id;
	competition[index].setup_valid = 1;
}

// FUNCTION: 0x5279f0
void set_up_competition_race(void)
{
	int index = get_current_driver_profile_index();
	RACE_SETUP *setup;
	DATABASE_COMPETITION *data;
	DATABASE_CAR *car;
	RACE_SETUP_CAR *setup_car;
	DATABASE_TRACK *track;
	LINKED_LIST *car_database;
	int stage;
	int i;

	reset_gameflow_race_setups();
	setup = get_gameflow_next_race_setup();
	data = competition[index].competition;
	stage = competition[index].current_stage;
	track = (DATABASE_TRACK *)data->tracks[stage];
	set_race_setup_track_name(setup, track->name);
	set_race_setup_gameplay_type(setup, data->track_game_types[stage]);
	set_race_setup_difficulty_level(setup, data->difficulty_level);
	set_race_setup_number_of_laps(setup, data->track_laps[stage]);
	car = get_competition_player_car();
	setup_car = add_race_setup_participant(setup, car->name, 5, 0, 0);
	set_race_participant_car_livery_type(setup_car, competition[index].player_car_livery);
	car_database = get_car_database();
	set_gameflow_current_car_element(get_linked_list_element_from_id(car_database, car->car_id), 0);
	for (i = 0; i < data->number_of_cars; i++)
		add_race_setup_participant(setup, data->cars[i]->name, 1, -1, 0);
	set_driver_profile_skill_level(data->difficulty_level);
}

// FUNCTION: 0x527b00
void add_competition_to_save_list(int driver_profile_index, int slot)
{
	ADD_TO_SAVE_LIST(&competition [driver_profile_index].setup_valid, sizeof(int), slot);
	ADD_TO_SAVE_LIST(&competition [driver_profile_index].current_stage, sizeof(int), slot);
	ADD_TO_SAVE_LIST(&competition [driver_profile_index].player_car_id, sizeof(int), slot);
	ADD_TO_SAVE_LIST(&competition [driver_profile_index].player_car_livery, sizeof(int), slot);
	ADD_TO_SAVE_LIST(&competition [driver_profile_index].current_comp_id, sizeof(int), slot);
	ADD_TO_SAVE_LIST(competition [driver_profile_index].positions, sizeof(competition[driver_profile_index].positions),
		slot);
}

// FUNCTION: 0x527b90
void restore_competition_database_pointers(void)
{
	int i;

	for (i = 0; i < NUM_DRIVER_PROFILES; i++)
		if (competition[i].setup_valid)
		{
			competition[i].player_car = (DATABASE_CAR *)(get_linked_list_element_from_id(get_car_database(),
				competition[i].player_car_id) + 1);
			competition[i].competition = (DATABASE_COMPETITION *)(get_linked_list_element_from_id(get_competition_database(),
				competition[i].current_comp_id) + 1);
		}
}

// FUNCTION: 0x527bf0
int get_competition_driver_car_text_enum(int driver)
{
	if (driver == 0)
		return get_competition_player_car()->short_text_enum;
	return get_current_competition()->cars[driver - 1]->short_text_enum;
}
