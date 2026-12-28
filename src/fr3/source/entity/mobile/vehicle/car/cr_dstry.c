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
	if (raw->exhaust_particle_emitter)
	{
		for (loop = 0; loop < raw->number_of_flares; loop++)
			particle_emitter_disable(raw->flares[loop]);
		destroy_particle_emitter(raw->exhaust_particle_emitter);
	}
	if (raw->boost_particle_emitter)
	{
		particle_emitter_disable(raw->left_boost_emitter);
		particle_emitter_disable(raw->right_boost_emitter);
		destroy_particle_emitter(raw->boost_particle_emitter);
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
		safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->wheel_objects[loop].wheels);
		raw->wheel_objects[loop].wheels = NULL;
		safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->wheel_objects[loop].moving_wheels);
		raw->wheel_objects[loop].moving_wheels = NULL;
		safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->wheel_objects[loop].static_wheels);
		raw->wheel_objects[loop].static_wheels = NULL;
		safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->wheel_objects[loop].hubs);
		raw->wheel_objects[loop].hubs = NULL;
		if (raw->wheel_objects[loop].suspensions)
		{
			safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->wheel_objects[loop].suspensions);
			raw->wheel_objects[loop].suspensions = NULL;
		}
		if (raw->wheel_objects[loop].supports)
		{
			safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->wheel_objects[loop].supports);
			raw->wheel_objects[loop].supports = NULL;
		}
	}
	if (raw->spoilers)
	{
		safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->spoilers);
		raw->spoilers = NULL;
	}
	if (raw->brake_lights_on_list)
	{
		safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->brake_lights_on_list);
		raw->brake_lights_on_list = NULL;
	}
	if (raw->brake_lights_off_list)
	{
		safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->brake_lights_off_list);
		raw->brake_lights_off_list = NULL;
	}
	if (raw->left_exhaust_flash_depth[0] > 0)
	{
		for (loop = 0; loop < 4; loop++)
		{
			safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->left_exhaust_flash[loop]);
			raw->left_exhaust_flash[loop] = NULL;
		}
	}
	if (raw->right_exhaust_flash_depth[0] > 0)
	{
		for (loop = 0; loop < 4; loop++)
		{
			safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->right_exhaust_flash[loop]);
			raw->right_exhaust_flash[loop] = NULL;
		}
	}
	if (raw->reverse_lights_on_list)
	{
		safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->reverse_lights_on_list);
		raw->reverse_lights_on_list = NULL;
	}
	if (raw->reverse_lights_off_list)
	{
		safe_free(get_game_memory_pool(GAME_POOL_CAR), raw->reverse_lights_off_list);
		raw->reverse_lights_off_list = NULL;
	}
}
