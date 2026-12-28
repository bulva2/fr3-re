/* \fr3\source\entity\mobile\vehicle\car\cr_init.c (our file name, after FR2's layout; the function names are FR2's).
   Original range 0x4df760-0x4dfa54. */

#include <stddef.h>
#include <string.h>
#include <entity.h>
#include <ent_data.h>
#include <gameflow.h>
#include <vector.h>
#include <wheeleff.h>
#include <app3d.h>
#include <matrix.h>

#define GAME_POOL_CAR 0x21
#define NUMBER_OF_VIEWS 2
#define DIFFICULTY_CATCHUP 13
#define DIFFICULTY_CATCHUP_RANGE 14
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

/* What the car's controls point to. */
typedef struct
{
	char data_0[0xc];
	ENTITY *car_en;
} CONTROL_OWNER;

extern void free_car_entity_data(ENTITY *en);
extern int destruct_game_3d_object(int pool, void *a);

void initialise_car_per_player_fader_values(ENTITY *car_en);
void initialise_car_catchup_values(ENTITY *car_en);

// FUNCTION: 0x4df760
void initialise_car_entity(ENTITY *en)
{
	CAR_ENTITY *raw;

	set_entity_list_no_parent_on_insert_flag(0);
	raw = en->data;
	memset(&raw->car_model, 0, sizeof(CAR_ENTITY) - offsetof(CAR_ENTITY, car_model));
	memset(&raw->visibility_flags, 0, 0x8);
	memset(&raw->sub_type, 0, 0x70);
	raw->wheel_effects = create_car_wheel_effect_data();
	insert_entity_into_parents_child_list(en, LIST_TYPE_CAR, raw->car_link.parent, NULL);
	insert_entity_into_parents_child_list(en, LIST_TYPE_SESSION_CAR, get_session_entity(), NULL);
	get_session_entity();
	insert_entity_into_parents_child_list(en, LIST_TYPE_UPDATE, update_entity[ENTITY_SUB_TYPE_UPDATE_CAR], NULL);
	((CAR_ENTITY *)en->data)->finished_flag = -1;
	initialise_car_per_player_fader_values(en);
	initialise_car_catchup_values(en);
	set_entity_list_no_parent_on_insert_flag(1);
}

// FUNCTION: 0x4df820
void deinitialise_car_entity(ENTITY *en)
{
	CAR_ENTITY *raw = en->data;
	VIEWPOINT attitude;

	set_4d_identity_matrix(&attitude);
	copy_matrix(&((CAR_ENTITY *)en->data)->viewpoint, &attitude);
	if (raw->instance)
	{
		destruct_game_3d_object(GAME_POOL_CAR, raw->instance);
		raw->instance = NULL;
	}
	if (raw->wheel_effects)
	{
		destroy_car_wheel_effect_data(raw->wheel_effects);
		raw->wheel_effects = NULL;
	}
	free_car_entity_data(en);
	(*(CONTROL_OWNER **)((CAR_ENTITY *)en->data)->car_model)->car_en = NULL;
	((CAR_ENTITY *)en->data)->car_data = NULL;
}

// FUNCTION: 0x4df8c0
void initialise_car_per_player_fader_values(ENTITY *car_en)
{
	CAR_ENTITY *raw = car_en->data;
	int player_loop;

	for (player_loop = 0; player_loop < NUMBER_OF_VIEWS; player_loop++)
	{
		raw->player_translucency[player_loop] = 1.0f;
		set_application_car_object_translucency_value(car_en, player_loop, 1.0f);
	}
	((CAR_ENTITY *)car_en->data)->translucency = 1.0f;
}

// FUNCTION: 0x4df900
void initialise_car_catchup_values(ENTITY *car_en)
{
	float offset;
	float player_count;
	ENTITY *driver = fn_get_entity_parent[car_en->type][LIST_TYPE_CAR](car_en, LIST_TYPE_CAR);
	float range;
	ENTITY *session = get_session_entity();
	float catchup;
	int mode;
	int level;

	level = ((SESSION_ENTITY *)session->data)->difficulty_level;
	catchup = ((SESSION_ENTITY *)session->data)->difficulty[level][DIFFICULTY_CATCHUP];
	mode = get_gameflow_gameplay_type();
	if (mode == 1 || mode == 8 || mode == 3 || mode == 2 || mode == 5)
	{
		float tuning = ((SESSION_ENTITY *)session->data)->ai_tuning_value;

		if (tuning != 0.0f)
		{
			tuning = CLAMP(tuning, 0.0f, 1.0f);
			catchup = tuning;
		}
	}
	range = ((SESSION_ENTITY *)session->data)->difficulty[level][DIFFICULTY_CATCHUP_RANGE];
	player_count = ((DRIVER_ENTITY *)driver->data)->participant_index;
	offset = player_count * 0.2f * range - range * 0.5f;
	offset = catchup + offset;
	((CAR_ENTITY *)car_en->data)->catchup_value = CLAMP(offset, 0.0f, 1.0f);
}
