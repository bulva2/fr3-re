/* Original names and file unknown (names are addresses). */

#include <entity.h>
#include <ent_data.h>
#include <soundgrp.h>

// FUNCTION: 0x4e4c40
void update_director_sound_listener(ENTITY *director)
{
	ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director, LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	SOUND_LISTENER *listener = ((DIRECTOR_ENTITY *)director->data)->listener;
	ENTITY *mounting;
	VECTOR velocity;

	set_sound_listener_viewpoint(listener, &((CAMERA_ENTITY *)camera->data)->viewpoint);
	mounting = fn_get_entity_first_child[camera->type][LIST_TYPE_CAMERA_MOUNTING](camera, LIST_TYPE_CAMERA_MOUNTING);
	velocity = *(VECTOR *)((char *)mounting->data + 0x54);
	set_sound_listener_velocity(listener, &velocity);
}

// FUNCTION: 0x4e4cd0
void director_sound_stub_4e4cd0(void)
{
}
