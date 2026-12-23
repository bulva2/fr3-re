/* Object 557 (file name unknown): the per-driver-profile competition (championship) state. The field and array
   names are the original's, from the save-list strings ("&competition [driver_profile_index].setup_valid" and
   friends at 0x580540); the function names are ours. */

#include <string.h>

typedef struct
{
	unsigned char id;
	char data_1[0x4b];
	void *data_4c;
	char data_50[0x10];
	int data_60;
} CAR_DATA;

typedef struct
{
	int id;
	char data_4[0x44];
	CAR_DATA *cars[13];
	int number_of_stages;
	int data_80;
	char data_84[0x14];
	int data_98;
	int data_9c;
} COMPETITION_DATA;

typedef struct
{
	int setup_valid;
	int player_car_id;
	int current_comp_id;
	int current_stage;
	int player_car_livery;
	CAR_DATA *player_car;
	COMPETITION_DATA *competition;
	int positions[6][6];
} COMPETITION;

typedef struct
{
	int driver;
	int points;
} COMPETITION_TABLE_ENTRY;

typedef struct ENTITY_DATA
{
	char data_0[0x2c];
	int data_2c;
} ENTITY_DATA;

typedef struct ENTITY
{
	int type;
	ENTITY_DATA *data;
} ENTITY;

typedef ENTITY *(*GET_ENTITY_DATA_FN)(ENTITY *en, int list_type);
extern GET_ENTITY_DATA_FN get_entity_data_fn[];

extern ENTITY *gameplay_get_player(int type);
extern void set_competition_result(int comp_id, int position);
extern void update_driver_rating(void);
extern int get_competition_current_comp_id(void);
extern int get_competition_table_position(int driver);

extern int get_current_driver_profile_index(void);
extern void *get_car_database(void);
extern void *get_competition_database(void);
extern void *get_linked_list_element_from_id(void *list, int id);
extern void add_to_save_list(void *data, const char *name, int size, int slot);
extern void func_4f9b70(void *data, int count, int size, char (*compare)(void *, void *));

COMPETITION competition[3];
static COMPETITION_TABLE_ENTRY competition_table[6];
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
COMPETITION_DATA *get_current_competition(void)
{
	return competition[get_current_driver_profile_index()].competition;
}

// FUNCTION: 0x5274c0
void set_competition_player_car(CAR_DATA *car)
{
	int index = get_current_driver_profile_index();

	competition[index].player_car = car;
	competition[index].player_car_id = car->id;
}

// FUNCTION: 0x5274f0
CAR_DATA *get_competition_player_car(void)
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

	if (competition[index].current_stage < competition[index].competition->number_of_stages)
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

	return get_entity_data_fn[en->type * 26](en, 4)->data->data_2c;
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
