/* \fr3\source\race\race.c: the setup of a race (track, rules, drivers and the things on the track), read from a script or
   filled in by the menus, and the entities made from it. Function names are ours; members from FR2's RACE_SETUP_STRUCT. */

#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <gamepool.h>
#include <safemem.h>
#include <safestr.h>
#include <debug.h>
#include <linklist.h>
#include <file_tag.h>
#include <entity.h>
#include <ent_data.h>
#include <gametype.h>
#include <gd_funcs.h>
#include <app3d.h>
#include <misc3d.h>
#include <netgame.h>
#include <random.h>
#include <flag582ab0.h>
#include <db_comp.h>
#include <db_game.h>
#include "../database/db_car.h"

#define GAME_POOL_RACE 0x17
#define GAME_POOL_OBSTACLE_OBJECTS 0x28

#define TRACK_NAME_LENGTH 16
#define PARTICIPANT_NAME_LENGTH 64
#define SCRIPT_NAME_LENGTH 256
#define MAX_PARTICIPANTS 6
#define MAX_PLAYERS 2
#define MAX_OPPONENT_CARS 20
#define NUM_BONUS_TYPES 5
#define NUM_TRIGGER_TYPES 6

#define RANDOM_NUMBER() (((game_random_number_seed = game_random_number_seed * 1103515245 + 12345) >> 16) & 0x7fff)

enum
{
	CAR_CONTROL_TYPE_INVALID,
	CAR_CONTROL_TYPE_AI_ACTIVE,
	CAR_CONTROL_TYPE_AI_INACTIVE,
	CAR_CONTROL_TYPE_PLAYER_ACTIVE = 5,
	CAR_CONTROL_TYPE_PLAYER_INACTIVE
};

enum
{
	TRIGS_TYPE_INVALID,
	TRIGS_TYPE_GATE_LEAD,
	TRIGS_TYPE_GATE_MAIN
};

typedef struct RACE_BONUS_STRUCT
{
	int type;
	float offset;
	float interpolant;
	struct RACE_BONUS_STRUCT *next;
} RACE_BONUS;

typedef struct RACE_OBSTACLE_STRUCT
{
	float interpolant;
	VECTOR position;
	struct RACE_OBSTACLE_STRUCT *next;
} RACE_OBSTACLE;

typedef struct RACE_TRIGGER_STRUCT
{
	int type;
	float offset;
	float radius;
	float interpolant;
	struct RACE_TRIGGER_STRUCT *next;
} RACE_TRIGGER;

typedef struct PARTICIPANT_STRUCT
{
	char car_name[PARTICIPANT_NAME_LENGTH];
	int machine_id;
	int player_index;
	int car_control_type;
	int car_livery_type;
	int team_index;
	int competition_points;
	int participant_index;
	float interpolant;
	float offset;
	DATABASE_CAR *car_data;
	struct PARTICIPANT_STRUCT *next;
} RACE_PARTICIPANT;

typedef struct RACE_SETUP_STRUCT
{
	char track_name[TRACK_NAME_LENGTH];
	int number_of_laps;
	int number_of_obstacles;
	int number_of_gates;
	int number_of_bonuses;
	int number_of_players;
	int number_of_triggers;
	int number_of_participants;
	int data_2c;
	int gameplay_type;
	int difficulty_level;
	RACE_BONUS *bonus_list;
	RACE_OBSTACLE *obstacle_list;
	RACE_TRIGGER *trigger_list;
	RACE_PARTICIPANT *participant_list;
} RACE_SETUP;

/* what CAR_ENTITY.data_c0 points to; known members only */
typedef struct
{
	char unknown_0[0x50];
	int super_start_type;
} CAR_MODEL;

extern LINKED_LIST_ELEMENT *get_linked_list_element_from_data(LINKED_LIST *linked_list, void *data_ptr);
extern LINKED_LIST *get_car_database(void);
extern LINKED_LIST *get_gameplay_database(void);
extern LINKED_LIST *get_track_database(void);
extern DATABASE_COMPETITION *get_current_competition(void);
extern RACE_SETUP *get_gameflow_race_setup(void);
extern int get_gameflow_gameplay_type(void);
extern int get_gameflow_gameflow_type(void);
extern int get_gameflow_ford_racing_type(void);
extern void set_gameflow_current_mode_element(LINKED_LIST_ELEMENT *gameplay);
extern LINKED_LIST_ELEMENT *get_gameflow_current_car_element(int player);
extern void set_gameflow_current_track_element(LINKED_LIST_ELEMENT *track);
extern int *get_gameflow_race_results_ptr(void);
extern int get_valid_car_livery_type_for_car(RACE_PARTICIPANT *participant_list, int number_of_players, DATABASE_CAR *car_data, int mode);
extern float get_interpolant_from_distance_along_track(float distance, int wrap);
extern float normalise_interpolant(float interpolant);		/* normalise_interpolant */
extern int calc_current_vertex(float interpolant, int vertex);
extern INSTANCE_3D *construct_3d_object(MEMORY_POOL pool, object_3d_id_number id);
extern float *get_object_3d_collision_bounds(object_3d_id_number id);
extern struct DATABASE_BODY *get_closest_database_body(float *bounding_box, float *x_scale, float *y_scale, float *z_scale,
	float *average_scale, object_3d_id_number sub_object_id);
extern struct DATABASE_MATERIAL_STRUCT *get_database_material_data(char *name);
extern ENTITY *create_obstacle_entity(int sub_type, float interpolant, VECTOR *position, INSTANCE_3D *object, int update, int on_ground);
extern ENTITY *get_sector_from_interpolant(float interpolant, int a);
extern ENTITY *place_bonus_entity(int bonus_type, char *object_name, char *unused, float interpolant, float offset, int update);
extern ENTITY *create_trigs_entity(int type, float interpolant, float offset, float radius, int update);
extern ENTITY *create_driver_entity(ENTITY *team, int player_index, RACE_PARTICIPANT *participant);
extern ENTITY *create_car_entity(ENTITY *driver_en, DATABASE_CAR *car_data, int livery, int control_type, float total_interpolant,
	float offset, int position, int machine_id);
extern ENTITY *get_entity_last_child(ENTITY *en, LIST_TYPES type);
extern void start_car_model_super_start(CAR_MODEL *model, int type);
extern void destroy_car_entities(void);
extern void destroy_all_car_models(void);
extern void destroy_physics_constraints(void);
extern void destroy_driver_entities(void);
extern void destroy_trigger_entities(void);
extern void destroy_bonus_entities(void);
extern void destroy_team_entities(void);
extern void destroy_script_positioned_obstacle_entities(void);
extern void destroy_obstacle_entities(void);
extern void clear_network_race_machine_cars(void);
extern void destroy_session_car_ghosts(void);
extern void destroy_all_rigid_bodies(void);

extern char *bonus_type_names[];
extern char *trigs_type_names[];

char *player_index_names[MAX_PLAYERS] =
{
	"PLAYER_ONE",
	"PLAYER_TWO"
};

int number_of_races_created;
MEMORY_POOL race_memory_pool;

void destroy_race_setup_lists(RACE_SETUP *setup);
void remove_all_race_setup_participants(RACE_SETUP *setup);
void set_race_participant_car_livery_type(RACE_PARTICIPANT *participant, int car_livery_type);
void create_race_bonuses(RACE_BONUS *bonus);
void create_race_obstacles(RACE_OBSTACLE *obstacle);
void create_race_triggers(RACE_TRIGGER *trigger);
void create_race_drivers_and_cars(RACE_PARTICIPANT *participant);
int compare_race_participants(const void *a, const void *b);
void initialise_race_participant_position(int gameplay_type, RACE_PARTICIPANT *participant, int number_of_players, int number_of_participants);
float get_grid_position_interpolant(int position);
float get_grid_position_offset(int position);
void initialise_race_super_starts(void);

// FUNCTION: 0x525cb0
void initialise_race_system(void)
{
	race_memory_pool = get_game_memory_pool(GAME_POOL_RACE);
	number_of_races_created = 0;
}

// FUNCTION: 0x525cd0
void deinitialise_race_system(void)
{
	if (number_of_races_created > 0)
	{
#line 83 "\fr3\source\race\race.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("You've not destroyed all of the races that you created");
	}
}

// FUNCTION: 0x525d00
RACE_PARTICIPANT *get_race_setup_participant(RACE_SETUP *setup, int machine_id)
{
	RACE_PARTICIPANT *participant;

	for (participant = setup->participant_list; participant; participant = participant->next)
		if (participant->machine_id == machine_id)
			break;
	return participant;
}

// FUNCTION: 0x525d20
RACE_SETUP *create_race_setup(void)
{
	RACE_SETUP *setup = safe_malloc_aligned_memory(race_memory_pool, sizeof(RACE_SETUP), 0);

	memset(setup, 0, sizeof(RACE_SETUP));
	number_of_races_created++;
	return setup;
}

// FUNCTION: 0x525d60
void set_race_setup_track_name(RACE_SETUP *setup, char *track_name)
{
	safe_sprintf(setup->track_name, TRACK_NAME_LENGTH, track_name);
}

// FUNCTION: 0x525d70
void set_race_setup_gameplay_type(RACE_SETUP *setup, int gameplay_type)
{
	setup->gameplay_type = gameplay_type;
}

// FUNCTION: 0x525d80
void set_race_setup_difficulty_level(RACE_SETUP *setup, int difficulty_level)
{
	setup->difficulty_level = difficulty_level;
}

// FUNCTION: 0x525d90
void set_race_setup_number_of_laps(RACE_SETUP *setup, int number_of_laps)
{
	setup->number_of_laps = number_of_laps;
}

// FUNCTION: 0x525da0
void reset_race_setup(RACE_SETUP *setup)
{
	destroy_race_setup_lists(setup);
	memset(setup, 0, sizeof(RACE_SETUP));
}

// FUNCTION: 0x525dc0
void destroy_race_setup(RACE_SETUP *setup)
{
	destroy_race_setup_lists(setup);
	safe_free(race_memory_pool, setup);
	number_of_races_created--;
}

// FUNCTION: 0x525de0
void destroy_race_setup_lists(RACE_SETUP *setup)
{
	RACE_BONUS *bonus;
	RACE_OBSTACLE *obstacle;
	RACE_TRIGGER *trigger;

	remove_all_race_setup_participants(setup);
	bonus = setup->bonus_list;
	while (bonus)
	{
		RACE_BONUS *destroy_bonus = bonus;

		bonus = bonus->next;
		safe_free(race_memory_pool, destroy_bonus);
	}
	obstacle = setup->obstacle_list;
	while (obstacle)
	{
		RACE_OBSTACLE *destroy_obstacle = obstacle;

		obstacle = obstacle->next;
		safe_free(race_memory_pool, destroy_obstacle);
	}
	trigger = setup->trigger_list;
	while (trigger)
	{
		RACE_TRIGGER *destroy_trigger = trigger;

		trigger = trigger->next;
		safe_free(race_memory_pool, destroy_trigger);
	}
}

// FUNCTION: 0x525e40
void remove_all_race_setup_participants(RACE_SETUP *setup)
{
	RACE_PARTICIPANT *participant = setup->participant_list;

	while (participant)
	{
		RACE_PARTICIPANT *destroy_participant = participant;

		participant = participant->next;
		safe_free(race_memory_pool, destroy_participant);
	}
	setup->participant_list = NULL;
	setup->number_of_participants = 0;
	setup->number_of_players = 0;
}

// FUNCTION: 0x525e80
RACE_PARTICIPANT *set_race_setup_participant_car(RACE_SETUP *setup, int machine_id, char *car_name)
{
	RACE_PARTICIPANT *participant;

	for (participant = setup->participant_list; participant; participant = participant->next)
		if (participant->machine_id == machine_id)
		{
			safe_sprintf(participant->car_name, PARTICIPANT_NAME_LENGTH, car_name);
			participant->car_data = get_database_car_data(car_name);
			break;
		}
	return participant;
}

// FUNCTION: 0x525ec0
void remove_race_setup_participant(RACE_SETUP *setup, RACE_PARTICIPANT *remove)
{
	RACE_PARTICIPANT *prev = NULL;
	RACE_PARTICIPANT *participant = setup->participant_list;

	while (participant)
	{
		if (remove == participant)
		{
			if (prev)
				prev->next = participant->next;
			if (participant == setup->participant_list)
				setup->participant_list = setup->participant_list->next;
			safe_free(race_memory_pool, participant);
			setup->number_of_participants--;
			if (participant->player_index >= 0 && participant->player_index < maximum_local_players)
				setup->number_of_players--;
			return;
		}
		prev = participant;
		participant = participant->next;
	}
}

// FUNCTION: 0x525f20
RACE_PARTICIPANT *add_race_setup_participant(RACE_SETUP *setup, char *car_name, int car_control_type, int player_index, int team_index)
{
	RACE_PARTICIPANT *participant;

	if (player_index >= 0 && player_index < maximum_local_players)
		for (participant = setup->participant_list; participant; participant = participant->next)
			if (participant->player_index == player_index)
			{
				safe_sprintf(participant->car_name, PARTICIPANT_NAME_LENGTH, car_name);
				participant->car_data = get_database_car_data(car_name);
				return participant;
			}
	participant = safe_malloc_aligned_memory(race_memory_pool, sizeof(RACE_PARTICIPANT), 0);
	memset(participant, 0, sizeof(RACE_PARTICIPANT));
	participant->participant_index = setup->number_of_participants;
	setup->number_of_participants++;
	safe_sprintf(participant->car_name, PARTICIPANT_NAME_LENGTH, car_name);
	participant->car_data = get_database_car_data(car_name);
	participant->player_index = player_index;
	participant->car_control_type = car_control_type;
	if (player_index >= 0 && player_index < maximum_local_players)
		setup->number_of_players++;
	participant->team_index = team_index;
	participant->next = setup->participant_list;
	setup->participant_list = participant;
	return participant;
}

// FUNCTION: 0x526000
void set_race_participant_car_livery_type(RACE_PARTICIPANT *participant, int car_livery_type)
{
	participant->car_livery_type = car_livery_type;
}

// FUNCTION: 0x526010
void set_race_participant_machine_id(RACE_PARTICIPANT *participant, int machine_id)
{
	participant->machine_id = machine_id;
}

// FUNCTION: 0x526020
void add_race_setup_bonus(RACE_SETUP *setup, int type, float interpolant, float offset)
{
	RACE_BONUS *bonus = safe_malloc_aligned_memory(race_memory_pool, sizeof(RACE_BONUS), 0);

	memset(bonus, 0, sizeof(RACE_BONUS));
	setup->number_of_bonuses++;
	bonus->type = type;
	bonus->interpolant = interpolant;
	bonus->offset = offset;
	bonus->next = setup->bonus_list;
	setup->bonus_list = bonus;
}

// FUNCTION: 0x526070
void add_race_setup_obstacle(RACE_SETUP *setup, VECTOR *position, float interpolant)
{
	RACE_OBSTACLE *obstacle = safe_malloc_aligned_memory(race_memory_pool, sizeof(RACE_OBSTACLE), 0);

	memset(obstacle, 0, sizeof(RACE_OBSTACLE));
	setup->number_of_obstacles++;
	obstacle->position.x = position->x;
	obstacle->position.y = position->y;
	obstacle->position.z = position->z;
	obstacle->position.w = position->w;
	obstacle->interpolant = interpolant;
	obstacle->next = setup->obstacle_list;
	setup->obstacle_list = obstacle;
}

// FUNCTION: 0x5260d0
void add_race_setup_trigger(RACE_SETUP *setup, int type, float interpolant, float offset, float radius)
{
	RACE_TRIGGER *trigger = safe_malloc_aligned_memory(race_memory_pool, sizeof(RACE_TRIGGER), 0);

	memset(trigger, 0, sizeof(RACE_TRIGGER));
	setup->number_of_triggers++;
	if (type == TRIGS_TYPE_GATE_MAIN)
		setup->number_of_gates++;
	trigger->type = type;
	trigger->interpolant = interpolant;
	trigger->offset = offset;
	trigger->radius = radius;
	trigger->next = setup->trigger_list;
	setup->trigger_list = trigger;
}

// FUNCTION: 0x526130
void create_race_entities(RACE_SETUP *setup)
{
	create_race_obstacles(setup->obstacle_list);
	create_race_triggers(setup->trigger_list);
	create_race_bonuses(setup->bonus_list);
	create_race_drivers_and_cars(setup->participant_list);
}

// FUNCTION: 0x526170
void create_race_bonuses(RACE_BONUS *bonus)
{
	while (bonus)
	{
		switch (bonus->type)
		{
			case 1:
			case 2:
			case 3:
			case 4:
				place_bonus_entity(bonus->type, "TIMER5", "CONE", bonus->interpolant, bonus->offset, 1);
				break;
			default:
#line 713 "\fr3\source\race\race.c"
				set_error_location(__FILE__, __LINE__, 0); error_printf("Unknown entity sub type");
				break;
		}
		bonus = bonus->next;
	}
}

// FUNCTION: 0x5261e0
void create_race_obstacles(RACE_OBSTACLE *obstacle)
{
	object_3d_id_number id = get_object_3d_id_from_name(get_misc_3d_database_id(), "LEADERCONE");

	while (obstacle)
	{
		INSTANCE_3D *instance = construct_3d_object(get_game_memory_pool(GAME_POOL_OBSTACLE_OBJECTS), id);
		ENTITY *en = create_obstacle_entity(2, obstacle->interpolant, &obstacle->position, instance, 1, 1);
		float *bounding_box = get_object_3d_collision_bounds(id);
		float x_scale;
		float y_scale;
		float z_scale;
		float average_scale;
		VECTOR scale;

		((OBSTACLE_ENTITY *)en->data)->body = get_closest_database_body(bounding_box, &x_scale, &y_scale, &z_scale, &average_scale, id);
		scale.x = x_scale;
		scale.y = y_scale;
		scale.z = z_scale;
		scale.w = average_scale;
		((OBSTACLE_ENTITY *)en->data)->scale = scale;
		((OBSTACLE_ENTITY *)en->data)->object_shape = id;
		((OBSTACLE_ENTITY *)en->data)->material = get_database_material_data("RUBBER");
		((OBSTACLE_ENTITY *)en->data)->resettable = 1;
		insert_entity_into_parents_child_list(en, LIST_TYPE_OBSTACLE, get_sector_from_interpolant(0.0f, 0), 0);
		obstacle = obstacle->next;
	}
}

// FUNCTION: 0x526300
void create_race_triggers(RACE_TRIGGER *trigger)
{
	while (trigger)
	{
		create_trigs_entity(trigger->type, trigger->interpolant, trigger->offset, trigger->radius, 1);
		trigger = trigger->next;
	}
}

// FUNCTION: 0x526330
void create_race_drivers_and_cars(RACE_PARTICIPANT *participant)
{
	ENTITY *track_en = get_track_entity();
	ENTITY *team_en = create_entity(ENTITY_TYPE_TEAM, ENTITY_ATTR_END);

	while (participant)
	{
		ENTITY *driver_en = create_driver_entity(team_en, participant->player_index, participant);
		ENTITY *car_en = create_car_entity(driver_en, participant->car_data, participant->car_livery_type,
			participant->car_control_type, participant->interpolant, participant->offset, participant->participant_index,
			participant->machine_id);

		((CAR_ENTITY *)car_en->data)->team_index = participant->team_index;
		if (get_gameflow_gameflow_type() == 6)
		{
			NETWORK_RACE_MACHINE *machine = get_network_race_machine_from_id(participant->machine_id);

			if (machine)
			{
				NETWORK_PLAYER *player;

				machine->car = car_en;
				player = get_network_machine_first_player(machine->machine);
				if (player)
					safe_wcscpy(((CAR_ENTITY *)car_en->data)->player_name, 16, player->name);
			}
		}
		participant = participant->next;
	}
	initialise_race_super_starts();
}

// FUNCTION: 0x5263e0
void destroy_race_entities(void)
{
	destroy_session_car_ghosts();
	destroy_car_entities();
	destroy_all_car_models();
	destroy_all_rigid_bodies();
	destroy_physics_constraints();
	if (get_gameflow_gameflow_type() == 6)
		clear_network_race_machine_cars();
	destroy_driver_entities();
	destroy_trigger_entities();
	destroy_bonus_entities();
	destroy_team_entities();
	destroy_script_positioned_obstacle_entities();
	destroy_obstacle_entities();
}

// FUNCTION: 0x526430
void sort_race_setup_participants(RACE_SETUP *setup)
{
	RACE_PARTICIPANT *participants[MAX_PARTICIPANTS];
	DATABASE_COMPETITION *competition = NULL;
	RACE_PARTICIPANT *participant;
	int count;
	int loop;

	if (get_gameflow_ford_racing_type() == 1)
		competition = get_current_competition();
	count = 0;
	for (participant = setup->participant_list; participant; participant = participant->next)
	{
		participants[count] = participant;
		if (get_gameflow_ford_racing_type() == 1 && competition)
			participants[count]->competition_points = competition->number_of_cars - count;
		count++;
	}
	if (count > 1)
		qsort(participants, count, sizeof(RACE_PARTICIPANT *), compare_race_participants);
	for (loop = 0; loop < count; loop++)
		participants[loop]->participant_index = loop;
	setup->participant_list = participants[count - 1];
	for (loop = count - 1; loop >= 0; loop--)
	{
		if (loop > 0)
			participants[loop]->next = participants[loop - 1];
		else
			participants[loop]->next = NULL;
	}
}

// FUNCTION: 0x526510
int compare_race_participants(const void *a, const void *b)
{
	RACE_PARTICIPANT *participant_a = *(RACE_PARTICIPANT **)a;
	RACE_PARTICIPANT *participant_b = *(RACE_PARTICIPANT **)b;

	if (participant_a->car_control_type == participant_b->car_control_type)
		return 0;
	if (participant_a->car_control_type == CAR_CONTROL_TYPE_PLAYER_ACTIVE)
		return -1;
	return 1;
}

// FUNCTION: 0x526540
void position_race_setup_participants(RACE_SETUP *setup)
{
	int connection;
	int gameflow_type;
	RACE_PARTICIPANT *participant;

	if (setup->gameplay_type != GAME_TYPE_RELAY)
		sort_race_setup_participants(setup);
	connection = get_network_connection_type();
	gameflow_type = get_gameflow_gameflow_type();
	for (participant = setup->participant_list; participant; participant = participant->next)
	{
		if (connection && gameflow_type == 6)
		{
			NETWORK_RACE_MACHINE *machine = get_network_race_machine_from_id(participant->machine_id);

			if (machine)
			{
				participant->interpolant = get_grid_position_interpolant(setup->number_of_participants - (machine->start_position + 1));
				participant->offset = get_grid_position_offset(machine->start_position);
			}
		}
		else
			initialise_race_participant_position(setup->gameplay_type, participant, setup->number_of_players,
				setup->number_of_participants);
	}
}

// FUNCTION: 0x5265d0
void add_race_setup_opponents(RACE_SETUP *setup, int number_of_opponents, int opponent_car_type)
{
	int livery_mode;
	int gameplay_type;
	DATABASE_CAR *player_cars[MAX_PLAYERS];
	int car_group_type;
	LINKED_LIST *car_database;
	RACE_PARTICIPANT *participant;

	player_cars[0] = NULL;
	player_cars[1] = NULL;
	car_database = get_car_database();
	car_group_type = 0;
	participant = setup->participant_list;
	if (participant)
		car_group_type = participant->car_data->car_group_type;
	for (; participant; participant = participant->next)
		if (participant->car_control_type == CAR_CONTROL_TYPE_PLAYER_ACTIVE)
			player_cars[participant->player_index] = participant->car_data;
	gameplay_type = setup->gameplay_type;
	if (gameplay_type == GAME_TYPE_RELAY)
	{
		if (setup->number_of_players == 1)
		{
			add_race_setup_participant(setup, player_cars[0]->name, CAR_CONTROL_TYPE_PLAYER_INACTIVE, -1, 0);
			add_race_setup_participant(setup, player_cars[0]->name, CAR_CONTROL_TYPE_PLAYER_INACTIVE, -1, 0);
			add_race_setup_participant(setup, player_cars[0]->name, CAR_CONTROL_TYPE_AI_ACTIVE, -1, 1);
			add_race_setup_participant(setup, player_cars[0]->name, CAR_CONTROL_TYPE_AI_INACTIVE, -1, 1);
			add_race_setup_participant(setup, player_cars[0]->name, CAR_CONTROL_TYPE_AI_INACTIVE, -1, 1);
		}
		else if (setup->number_of_players == 2)
		{
			add_race_setup_participant(setup, player_cars[0]->name, CAR_CONTROL_TYPE_PLAYER_INACTIVE, -1, 0);
			add_race_setup_participant(setup, player_cars[0]->name, CAR_CONTROL_TYPE_PLAYER_INACTIVE, -1, 0);
			add_race_setup_participant(setup, player_cars[1]->name, CAR_CONTROL_TYPE_PLAYER_INACTIVE, -1, 1);
			add_race_setup_participant(setup, player_cars[1]->name, CAR_CONTROL_TYPE_PLAYER_INACTIVE, -1, 1);
		}
		else
		{
#line 1280 "\fr3\source\race\race.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("Relay should have 1 or 2 players");
		}
	}
	else
	{
		int player_index = 0;
		int loop;

		for (loop = 0; loop < number_of_opponents; loop++)
		{
			add_race_setup_participant(setup, player_cars[player_index]->name, CAR_CONTROL_TYPE_AI_ACTIVE, -1, 0);
			if (setup->number_of_players > 1)
			{
				if (player_index == 0)
					player_index = 1;
				else
					player_index = 0;
			}
		}
	}
	switch (opponent_car_type)
	{
		case 1:
		{
			int times_used[MAX_OPPONENT_CARS];
			DATABASE_CAR *cars[MAX_OPPONENT_CARS];
			int number_of_cars;
			LINKED_LIST_ELEMENT *element;
			int car_livery_mode;

			memset(times_used, 0, sizeof(times_used));
			memset(cars, 0, sizeof(cars));
			number_of_cars = 0;
			for (element = car_database->first_element; element; element = element->next)
			{
				DATABASE_CAR *car_data = (DATABASE_CAR *)(element + 1);

				if (car_data->car_group_type == car_group_type)
				{
					int loop;

					cars[number_of_cars] = car_data;
					for (loop = 0; loop < MAX_PLAYERS; loop++)
						if (car_data == player_cars[loop])
							times_used[number_of_cars]++;
					number_of_cars++;
				}
			}
			car_livery_mode = 3;
			for (participant = setup->participant_list; participant; participant = participant->next)
				if (participant->car_control_type == CAR_CONTROL_TYPE_AI_ACTIVE
					|| participant->car_control_type == CAR_CONTROL_TYPE_AI_INACTIVE
					|| participant->car_control_type == CAR_CONTROL_TYPE_PLAYER_INACTIVE)
				{
					int minimum = times_used[0];
					int loop;
					int index;

					for (loop = 0; loop < number_of_cars; loop++)
						if (minimum > times_used[loop])
							minimum = times_used[loop];
					index = RANDOM_NUMBER() % number_of_cars;
					while (times_used[index] != minimum)
						index = RANDOM_NUMBER() % number_of_cars;
					participant->car_data = cars[index];
					safe_strcpy(participant->car_name, PARTICIPANT_NAME_LENGTH, participant->car_data->name);
					times_used[index]++;
					set_race_participant_car_livery_type(participant, get_valid_car_livery_type_for_car(setup->participant_list, setup->number_of_players,
						participant->car_data, car_livery_mode));
					if (car_livery_mode == 3)
						car_livery_mode = 1;
				}
			break;
		}
		case 2:
		{
			livery_mode = 3;
			for (participant = setup->participant_list; participant; participant = participant->next)
				if (participant->car_control_type == CAR_CONTROL_TYPE_AI_ACTIVE)
				{
					set_race_participant_car_livery_type(participant, get_valid_car_livery_type_for_car(setup->participant_list, setup->number_of_players,
						participant->car_data, livery_mode));
					if (livery_mode == 3)
						livery_mode = 1;
				}
			break;
		}
		default:
#line 1471 "\fr3\source\race\race.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("Illegal opponent_car_type");
			break;
	}
}

// FUNCTION: 0x526a50
void initialise_race_participant_position(int gameplay_type, RACE_PARTICIPANT *participant, int number_of_players, int number_of_participants)
{
	switch (gameplay_type)
	{
		case GAME_TYPE_RACING:
		case GAME_TYPE_RACING_BOOST:
		case GAME_TYPE_ELIMINATION:
		case GAME_TYPE_RACELINE:
			participant->interpolant = get_grid_position_interpolant(number_of_participants - (participant->participant_index + 1));
			if (number_of_participants <= 2 && number_of_players == 2)
				participant->interpolant = 0.0f;
			participant->offset = get_grid_position_offset(participant->participant_index);
			break;
		case GAME_TYPE_DRAFTING:
			participant->interpolant = get_interpolant_from_distance_along_track(0.0f, 0);
			participant->offset = 0.0f;
			break;
		case GAME_TYPE_OVERTAKE:
		case GAME_TYPE_DRIVING_SKILLS:
		case GAME_TYPE_SECONDS_OUT:
			participant->interpolant = get_interpolant_from_distance_along_track(0.0001f, 0);
			participant->offset = 0.0f;
			break;
		case GAME_TYPE_TIMEATTACK:
		{
			RACE_SETUP *setup = get_gameflow_race_setup();
			float interpolant;

			if (setup && setup->track_name && !stricmp(setup->track_name, "JAPCF"))
				participant->interpolant = get_interpolant_from_distance_along_track(-375.0f, 0);
			else
				participant->interpolant = get_interpolant_from_distance_along_track(-450.0f, 0);
			interpolant = normalise_interpolant(participant->interpolant);
			calc_current_vertex(interpolant, 0);
			participant->offset = 0.0f;
			break;
		}
		case GAME_TYPE_DUEL:
		case GAME_TYPE_RELAY:
			participant->interpolant = get_interpolant_from_distance_along_track(-20.0f, 0);
			participant->offset = get_grid_position_offset(participant->participant_index);
			break;
		default:
#line 1588 "\fr3\source\race\race.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("Unknown gameplay type");
			break;
	}
}

// FUNCTION: 0x526b70
float get_grid_position_interpolant(int position)
{
	float distance = position * 20.0f + 10.0f;

	distance *= -1.0;
	distance = get_interpolant_from_distance_along_track(distance, 0);
	while (distance > 1.0f)
		distance -= 1.0f;
	return distance;
}

// FUNCTION: 0x526bd0
float get_grid_position_offset(int position)
{
	float offset;

	if (position % 2 == 0)
		offset = -2.5f;
	else
		offset = 2.5f;
	return offset;
}

// FUNCTION: 0x526c10
void load_race_setup_script(RACE_SETUP *setup, char *script_name, int reset)
{
	TAG_MEMORY_FILE *previous_file_ptr;
	int finished;
	char filename[SCRIPT_NAME_LENGTH];
	TAG_MEMORY_FILE *file_ptr;

	finished = 0;
	previous_file_ptr = NULL;
	if (reset)
		reset_race_setup(setup);
	safe_sprintf(filename, 64, "%s", script_name);
	file_ptr = load_game_tag_memory_file(GAME_POOL_RACE, filename, TAG_FILE_ASCII, application_file_tags, NUMBER_OF_APPLICATION_FILE_TAGS);
	while (!finished)
	{
		int tag = get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);

		switch (tag)
		{
			case FILE_TAG_CONE:
			{
				float x;
				float y;
				float z;
				VECTOR position;
				float interpolant;

				interpolant = get_next_file_float(file_ptr);
				x = get_next_file_float(file_ptr);
				y = get_next_file_float(file_ptr);
				z = get_next_file_float(file_ptr);
				position.x = x;
				position.y = y;
				position.z = z;
				position.w = 0.0f;
				add_race_setup_obstacle(setup, &position, interpolant);
				break;
			}
			case FILE_TAG_TRACK:
			{
				char track_name[TRACK_NAME_LENGTH];

				get_next_file_word(file_ptr, track_name, 64);
				set_race_setup_track_name(setup, track_name);
				break;
			}
			case FILE_TAG_GAMEPLAY:
				set_race_setup_gameplay_type(setup, get_next_file_enum(file_ptr, game_type_names, NUM_GAME_TYPES));
				break;
			case FILE_TAG_NUMBER_OF_LAPS:
				set_race_setup_number_of_laps(setup, get_next_file_int(file_ptr));
				break;
			case FILE_TAG_PARTICIPANT:
			{
				int team_index;
				int next_tag;
				char car_name[PARTICIPANT_NAME_LENGTH];
				int car_livery_type;
				int player_index = -1;
				DATABASE_CAR *car_data;
				int car_control_type;

				if (check_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE) == FILE_TAG_PLAYER_INDEX)
				{
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					player_index = get_next_file_enum(file_ptr, player_index_names, MAX_PLAYERS);
				}
				next_tag = check_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
				team_index = 0;
				if (next_tag == FILE_TAG_TEAM)
				{
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					team_index = get_next_file_int(file_ptr);
				}
				get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
				get_next_file_word(file_ptr, car_name, PARTICIPANT_NAME_LENGTH);
				car_data = get_database_car_data(car_name);
				get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
				car_control_type = get_next_file_enum(file_ptr, car_control_type_names, NUM_CAR_CONTROL_TYPES);
				next_tag = check_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
				if (car_control_type == CAR_CONTROL_TYPE_PLAYER_ACTIVE || car_control_type == CAR_CONTROL_TYPE_PLAYER_INACTIVE)
					car_livery_type = car_data->liveries[0].type;
				else
					car_livery_type = 0;
				if (next_tag == FILE_TAG_VALID_LIVERY)
				{
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					car_livery_type = get_next_file_enum(file_ptr, car_livery_type_names, NUM_CAR_LIVERY_TYPES);
				}
				add_race_setup_participant(setup, car_name, car_control_type, player_index, team_index)->car_livery_type = car_livery_type;
				break;
			}
			case FILE_TAG_BONUS_SCRIPT:
			case FILE_TAG_CONE_SCRIPT:
			case FILE_TAG_LEAD_GATE_SCRIPT:
			case FILE_TAG_MAIN_GATE_SCRIPT:
			{
				char sub_script_name[SCRIPT_NAME_LENGTH];

				switch (tag)
				{
					case FILE_TAG_CONE_SCRIPT:
						safe_sprintf(sub_script_name, SCRIPT_NAME_LENGTH, "cones\\");
						break;
					case FILE_TAG_MAIN_GATE_SCRIPT:
						safe_sprintf(sub_script_name, SCRIPT_NAME_LENGTH, "gate\\main\\");
						break;
					case FILE_TAG_LEAD_GATE_SCRIPT:
						safe_sprintf(sub_script_name, SCRIPT_NAME_LENGTH, "gate\\lead\\");
						break;
					case FILE_TAG_BONUS_SCRIPT:
						safe_sprintf(sub_script_name, SCRIPT_NAME_LENGTH, "bonus\\");
						break;
					default:
#line 1998 "\fr3\source\race\race.c"
						set_error_location(__FILE__, __LINE__, 0); error_printf("Unknown file tag");
						break;
				}
				safe_strcat(sub_script_name, SCRIPT_NAME_LENGTH, setup->track_name);
				previous_file_ptr = file_ptr;
				file_ptr = load_game_tag_memory_file(GAME_POOL_RACE, sub_script_name, TAG_FILE_ASCII, application_file_tags,
					NUMBER_OF_APPLICATION_FILE_TAGS);
				break;
			}
			case FILE_TAG_TRIGGER:
			{
				float interpolant;
				float offset = 0.0f;
				int type;
				float radius = 0.0f;

				get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
				type = get_next_file_enum(file_ptr, trigs_type_names, NUM_TRIGGER_TYPES);
				get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
				interpolant = get_next_file_float(file_ptr);
				if (type == TRIGS_TYPE_GATE_MAIN || type == TRIGS_TYPE_GATE_LEAD)
				{
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					offset = get_next_file_float(file_ptr);
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					radius = get_next_file_float(file_ptr);
				}
				add_race_setup_trigger(setup, type, interpolant, offset, radius);
				break;
			}
			case FILE_TAG_BONUS:
			{
				float interpolant;
				float offset;
				int type;

				get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
				type = get_next_file_enum(file_ptr, bonus_type_names, NUM_BONUS_TYPES);
				get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
				interpolant = get_next_file_float(file_ptr);
				get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
				offset = get_next_file_float(file_ptr);
				add_race_setup_bonus(setup, type, interpolant, offset);
				break;
			}
			case FILE_TAG_DIFFICULTY_LEVEL:
				set_race_setup_difficulty_level(setup, get_next_file_enum(file_ptr, difficulty_level_type_names, NUM_DIFFICULTY_LEVEL_TYPES));
				break;
			case FILE_TAG_END:
				if (previous_file_ptr)
				{
					close_game_tag_memory_file(GAME_POOL_RACE, file_ptr);
					file_ptr = previous_file_ptr;
					previous_file_ptr = NULL;
				}
				else
				{
					close_game_tag_memory_file(GAME_POOL_RACE, file_ptr);
					finished = 1;
				}
				break;
			case FILE_TAG_END_SUB_SCRIPT:
				if (previous_file_ptr)
				{
					close_game_tag_memory_file(GAME_POOL_RACE, file_ptr);
					file_ptr = previous_file_ptr;
					previous_file_ptr = NULL;
				}
				else
				{
					close_game_tag_memory_file(GAME_POOL_RACE, file_ptr);
					finished = 1;
				}
				break;
			default:
#line 2114 "\fr3\source\race\race.c"
				set_error_location(__FILE__, __LINE__, 0); error_printf("Unknown file tag %d - %s", tag, application_file_tags[tag]);
				break;
		}
	}
}

// FUNCTION: 0x5271d0
void set_gameflow_elements_from_race_setup(RACE_SETUP *setup)
{
	DATABASE_GAMEPLAY *gameplay_data;
	struct DATABASE_TRACK_STRUCT *track_data;

	gameplay_data = get_database_gameplay_data(game_type_names[setup->gameplay_type]);
	if (gameplay_data)
		set_gameflow_current_mode_element(get_linked_list_element_from_data(get_gameplay_database(), gameplay_data));
	track_data = get_database_track_data(setup->track_name);
	if (track_data)
		set_gameflow_current_track_element(get_linked_list_element_from_data(get_track_database(), track_data));
}

// FUNCTION: 0x527220
void set_race_setup_participant_liveries(RACE_SETUP *setup)
{
	int livery_mode = 3;
	RACE_PARTICIPANT *participant;

	for (participant = setup->participant_list; participant; participant = participant->next)
		if (participant->car_livery_type == 0)
		{
			set_race_participant_car_livery_type(participant, get_valid_car_livery_type_for_car(setup->participant_list, setup->number_of_players, participant->car_data,
				livery_mode));
			if (livery_mode == 3)
				livery_mode = 1;
		}
	for (participant = setup->participant_list; participant; participant = participant->next)
		;
}

// FUNCTION: 0x527290
void initialise_race_super_starts(void)
{
	int number_of_slow_starts = 0;
	int gameplay_type = get_gameflow_gameplay_type();
	int number_of_normal_starts = 0;
	ENTITY *car_en;
	int difficulty_level = ((SESSION_ENTITY *)get_session_entity()->data)->difficulty_level;

	if (gameplay_type == GAME_TYPE_RACING || gameplay_type == GAME_TYPE_ELIMINATION || gameplay_type == GAME_TYPE_RACING_BOOST
		|| gameplay_type == GAME_TYPE_RELAY || gameplay_type == GAME_TYPE_RACELINE)
	{
		switch (difficulty_level)
		{
			case 1:
				number_of_normal_starts = 2;
				number_of_slow_starts = 0;
				break;
			case 2:
				number_of_slow_starts = 1;
				number_of_normal_starts = 2;
				break;
			case 3:
				number_of_normal_starts = 2;
				number_of_slow_starts = 3;
				break;
			default:
#line 2298 "\fr3\source\race\race.c"
				set_error_location(__FILE__, __LINE__, 0); error_printf("Illegal difficulty type! (%d)", difficulty_level);
				break;
		}
	}
	else if (gameplay_type == GAME_TYPE_DUEL)
	{
		switch (difficulty_level)
		{
			case 1:
				number_of_normal_starts = 5;
				break;
			case 2:
			case 3:
				number_of_slow_starts = 5;
				break;
			default:
#line 2323 "\fr3\source\race\race.c"
				set_error_location(__FILE__, __LINE__, 0); error_printf("Illegal difficulty type! (%d)", difficulty_level);
				break;
		}
	}
	for (car_en = get_entity_last_child(get_session_entity(), LIST_TYPE_SESSION_CAR); car_en;
		car_en = fn_get_entity_child_pred[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR))
	{
		CAR_ENTITY *raw = car_en->data;
		int control_type = raw->control_type;

		if (control_type != CAR_CONTROL_TYPE_PLAYER_ACTIVE && control_type != CAR_CONTROL_TYPE_PLAYER_INACTIVE)
		{
			CAR_MODEL *model = (CAR_MODEL *)raw->car_model;

			if (number_of_slow_starts > 0)
			{
				start_car_model_super_start(model, 4);
				number_of_slow_starts--;
			}
			else if (number_of_normal_starts > 0)
			{
				start_car_model_super_start(model, 1);
				number_of_normal_starts--;
			}
			else
				model->super_start_type = 0;
		}
	}
}

// FUNCTION: 0x527400
void store_challenge_result(void)
{
	int *results = get_gameflow_race_results_ptr();

	if (*results)
	{
		int car_id = get_gameflow_current_car_element(0)->element_id;

		set_challenge_result(car_id, get_game_skill_level());
		update_driver_rating();
	}
}