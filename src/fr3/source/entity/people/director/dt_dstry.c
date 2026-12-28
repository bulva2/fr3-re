/* \fr3\source\entity\people\director\dt_dstry.c (name ours, after FR2's per-type destroy files): destroying directors.
   destroy_director_entities and the overload are FR2's names, the others ours. */

#include <stddef.h>
#include <safemem.h>
#include <gamepool.h>
#include <entity.h>
#include <ent_data.h>
#include <app3d.h>
#include <soundgrp.h>
#include <director.h>

extern void deinitialise_director_entity(ENTITY *director);

typedef DIRECTOR_VIEWPORT DIRECTOR_VIEWPORT_SET[2][2];

void destroy_director_viewports(ENTITY *director);

// FUNCTION: 0x4e3780
void destroy_director_entities(void)
{
	ENTITY *session = get_session_entity();
	ENTITY *succ = fn_get_entity_first_child[session->type][LIST_TYPE_DIRECTOR](session, LIST_TYPE_DIRECTOR);

	while (succ)
	{
		ENTITY *en = succ;

		succ = fn_get_entity_child_succ[en->type][LIST_TYPE_DIRECTOR](en, LIST_TYPE_DIRECTOR);
		destroy_entity(en);
	}
}

// FUNCTION: 0x4e37e0
void destroy_director_entity_fn(ENTITY *en)
{
	DIRECTOR_ENTITY *data = en->data;
	int loop;

	{
		SESSION_ENTITY *session = get_session_entity()->data;
		int count = session->number_of_directors;

		count--;
		session->number_of_directors = count;
	}
	destroy_sound_listener(get_game_memory_pool(0x22), data->listener);
	for (loop = 0; loop < 2; loop++)
		destroy_application_render_target(loop, 0);
	for (loop = 0; loop < 2; loop++)
		destroy_application_render_target(loop, 1);
	destroy_director_viewports(en);
	deinitialise_director_entity(en);
	unlink_entity_children(en, LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	unlink_entity_children(en, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
	unlink_entity_children(en, LIST_TYPE_DIRECTOR_CAMERA_HISTORY);
	destroy_entity_children(en, LIST_TYPE_DIRECTOR_CAMERA);
	delete_entity_from_parents_child_list(en, LIST_TYPE_DIRECTOR);
	delete_entity_from_parents_child_list(en, LIST_TYPE_UPDATE);
	safe_free(get_game_memory_pool(0x22), data);
	set_free_entity(en);
}

// FUNCTION: 0x4e38b0
void destroy_director_entity_family_fn(ENTITY *en)
{
	destroy_entity_children(en, LIST_TYPE_DIRECTOR_CAMERA);
	destroy_entity_children(en, LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	destroy_entity_children(en, LIST_TYPE_DIRECTOR_CAMERA_HISTORY);
	destroy_entity(en);
}

// FUNCTION: 0x4e38e0
void kill_director_entity_fn(ENTITY *en)
{
}

// FUNCTION: 0x4e38f0
void destroy_director_viewports(ENTITY *director)
{
	DIRECTOR_VIEWPORT_SET **viewports = ((DIRECTOR_ENTITY *)director->data)->viewports;
	int loop;

	for (loop = 1; loop < 3; loop++)
	{
		if (viewports[loop])
		{
			safe_free(get_game_memory_pool(0x22), viewports[loop]);
			viewports[loop] = NULL;
		}
	}
}

// FUNCTION: 0x4e3940
void overload_director_destroy_functions(void)
{
	fn_destroy_entity[ENTITY_TYPE_DIRECTOR] = destroy_director_entity_fn;
	fn_destroy_entity_family[ENTITY_TYPE_DIRECTOR] = destroy_director_entity_family_fn;
	fn_kill_entity[ENTITY_TYPE_DIRECTOR] = kill_director_entity_fn;
}
