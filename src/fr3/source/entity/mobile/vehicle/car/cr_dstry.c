/* \fr3\source\entity\mobile\vehicle\car\cr_dstry.c (name ours, after FR2's per-type destroy files): destroying cars.
   destroy_car_entities and the overload follow FR2's pattern, the others are ours. Original range 0x4df200-0x4df5f7. */

#include <stddef.h>
#include <safemem.h>
#include <gamepool.h>
#include <entity.h>
#include <ent_data.h>
#include <flares.h>

#define GAME_POOL_CAR 0x21

extern void deinitialise_car_entity(ENTITY *en);
extern void destroy_particle_emitter(void *a);
extern void particle_emitter_disable(void *a);

void destroy_car(ENTITY *en);

// FUNCTION: 0x4df200
void destroy_car_entity_fn(ENTITY *en)
{
	CAR_ENTITY *raw = en->data;

	deinitialise_car_entity(en);
	unlink_entity_children(en, LIST_TYPE_GHOST);
	delete_entity_from_parents_child_list(en, LIST_TYPE_CAR);
	delete_entity_from_parents_child_list(en, LIST_TYPE_SESSION_CAR);
	delete_entity_from_parents_child_list(en, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
	delete_entity_from_parents_child_list(en, LIST_TYPE_UPDATE);
	safe_free(get_game_memory_pool(GAME_POOL_CAR), raw);
	set_free_entity(en);
}

// FUNCTION: 0x4df270
void destroy_car_entity_family_fn(ENTITY *en)
{
	destroy_entity(en);
}

// FUNCTION: 0x4df280
void kill_car_entity_fn(ENTITY *en)
{
}

// FUNCTION: 0x4df290
void overload_car_destroy_functions(void)
{
	fn_destroy_entity[ENTITY_TYPE_CAR] = destroy_car_entity_fn;
	fn_destroy_entity_family[ENTITY_TYPE_CAR] = destroy_car_entity_family_fn;
	fn_kill_entity[ENTITY_TYPE_CAR] = kill_car_entity_fn;
}

// FUNCTION: 0x4df2c0
void destroy_car_entities(void)
{
	ENTITY *session = get_session_entity();
	ENTITY *succ = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR);

	while (succ)
	{
		ENTITY *en = succ;

		succ = fn_get_entity_child_succ[en->type][LIST_TYPE_SESSION_CAR](en, LIST_TYPE_SESSION_CAR);
		destroy_car(en);
	}
	reset_car_light_slots();
}

// FUNCTION: 0x4df320
void destroy_car(ENTITY *en)
{
	CAR_ENTITY *raw = en->data;
	int player;
	int loop;

	for (player = 0; player < NUMBER_OF_SESSION_PLAYER_CARS; player++)
	{
		ENTITY *player_car = ((SESSION_ENTITY *)get_session_entity()->data)->player_cars[player];

		if (player_car == en)
			((SESSION_ENTITY *)get_session_entity()->data)->player_cars[player] = NULL;
	}
	destroy_entity_children(en, LIST_TYPE_GHOST);
	if (raw->data_314)
	{
		for (loop = 0; loop < raw->number_of_flares; loop++)
			particle_emitter_disable(raw->flares[loop]);
		destroy_particle_emitter(raw->data_314);
	}
	if (raw->data_310)
	{
		particle_emitter_disable(raw->data_308);
		particle_emitter_disable(raw->data_30c);
		destroy_particle_emitter(raw->data_310);
	}
	destroy_entity(en);
}

// FUNCTION: 0x4df3f0
void free_car_entity_data(ENTITY *en)
{
	CAR_ENTITY *raw = en->data;
	int loop;

	for (loop = 0; loop < 4; loop++)
	{
		safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->data_284[loop].data_8);
		raw->data_284[loop].data_8 = NULL;
		safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->data_284[loop].data_10);
		raw->data_284[loop].data_10 = NULL;
		safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->data_284[loop].data_14);
		raw->data_284[loop].data_14 = NULL;
		safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->data_284[loop].data_4);
		raw->data_284[loop].data_4 = NULL;
		if (raw->data_284[loop].data_c)
		{
			safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->data_284[loop].data_c);
			raw->data_284[loop].data_c = NULL;
		}
		if (raw->data_284[loop].data_18)
		{
			safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->data_284[loop].data_18);
			raw->data_284[loop].data_18 = NULL;
		}
	}
	if (raw->data_318)
	{
		safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->data_318);
		raw->data_318 = NULL;
	}
	if (raw->data_31c)
	{
		safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->data_31c);
		raw->data_31c = NULL;
	}
	if (raw->data_320)
	{
		safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->data_320);
		raw->data_320 = NULL;
	}
	if (raw->left_exhaust_flash_depth[0] > 0)
	{
		for (loop = 0; loop < 4; loop++)
		{
			safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->data_32c[loop]);
			raw->data_32c[loop] = NULL;
		}
	}
	if (raw->right_exhaust_flash_depth[0] > 0)
	{
		for (loop = 0; loop < 4; loop++)
		{
			safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->data_33c[loop]);
			raw->data_33c[loop] = NULL;
		}
	}
	if (raw->data_324)
	{
		safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->data_324);
		raw->data_324 = NULL;
	}
	if (raw->data_328)
	{
		safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->data_328);
		raw->data_328 = NULL;
	}
}
