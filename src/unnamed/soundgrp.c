/* The sound groups and the sound listeners. Original name unknown; function names are from FR2. */

#include <string.h>
#include <stdio.h>
#include <memalloc.h>
#include <safemem.h>
#include <asyncf.h>
#include <soundsys.h>
#include <soundgrp.h>

SOUND_GROUP_LIST *sound_system_group_list = 0;
SOUND_LISTENER_LIST *sound_system_listener_list = 0;

// FUNCTION: 0x472190
SOUND_GROUP_LIST *get_sound_system_group_list(void)
{
	return sound_system_group_list;
}

// FUNCTION: 0x4721a0
SOUND_GROUP *create_sound_group(MEMORY_POOL pool, int unused1, int unused2)
{
	SOUND_GROUP *new_sound_group;
	SOUND_GROUP_LIST *new_list_item = safe_malloc_aligned_memory(pool, sizeof(SOUND_GROUP_LIST), 0);

	memset(new_list_item, 0, sizeof(SOUND_GROUP_LIST));
	new_list_item->prev = 0;
	new_list_item->next = sound_system_group_list;
	if (sound_system_group_list)
		sound_system_group_list->prev = new_list_item;
	sound_system_group_list = new_list_item;
	new_sound_group = safe_malloc_aligned_memory(pool, sizeof(SOUND_GROUP), 0);
	memset(new_sound_group, 0, sizeof(SOUND_GROUP));
	new_sound_group->pool = pool;
	new_list_item->group = new_sound_group;
	new_sound_group->volume_fade_start_distance = 1.0f;
	new_sound_group->volume_fade_end_distance = 50.0f;
	new_sound_group->item = new_list_item;
	return new_sound_group;
}

// FUNCTION: 0x472220
void destroy_sound_group(MEMORY_POOL pool, SOUND_GROUP *group)
{
	SOUND_GROUP_LIST *item = group->item;
	SOUND_SAMPLE *instance;

	if (item->prev)
		item->prev->next = item->next;
	else
		sound_system_group_list = item->next;
	if (item->next)
		item->next->prev = item->prev;
	instance = group->samples;
	while (instance)
	{
		SOUND_SAMPLE *next = instance->next;

		destroy_sound_instance(pool, instance);
		instance = next;
	}
	safe_free(pool, group);
	safe_free(pool, item);
}

// FUNCTION: 0x472290
void play_sound_group(SOUND_GROUP *group, int flags)
{
	SOUND_SAMPLE *instance;

	for (instance = group->samples; instance; instance = instance->next)
		play_sound_instance(instance, flags);
}

// FUNCTION: 0x4722c0
void resume_sound_group(SOUND_GROUP *group)
{
	SOUND_SAMPLE *instance;

	for (instance = group->samples; instance; instance = instance->next)
		resume_sound_instance(instance);
}

// FUNCTION: 0x4722e0
void pause_sound_group(SOUND_GROUP *group)
{
	SOUND_SAMPLE *instance;

	for (instance = group->samples; instance; instance = instance->next)
		pause_sound_instance(instance);
}

// FUNCTION: 0x472300
void pause_all_sound_groups(void)
{
	SOUND_GROUP_LIST *item;

	for (item = sound_system_group_list; item; item = item->next)
		pause_sound_group(item->group);
}

// FUNCTION: 0x472320
void resume_all_sound_groups(void)
{
	SOUND_GROUP_LIST *item;

	for (item = sound_system_group_list; item; item = item->next)
		resume_sound_group(item->group);
}

// FUNCTION: 0x472340
void stop_sound_group(SOUND_GROUP *group)
{
	SOUND_SAMPLE *instance;

	for (instance = group->samples; instance; instance = instance->next)
		stop_sound_instance(instance);
}

// FUNCTION: 0x472360
void set_sound_group_priority(SOUND_GROUP *group, float priority)
{
	SOUND_SAMPLE *instance;

	for (instance = group->samples; instance; instance = instance->next)
		set_sound_instance_priority(instance, priority);
}

// FUNCTION: 0x472390
void set_sound_group_volume(SOUND_GROUP *group, float volume)
{
	SOUND_SAMPLE *instance;

	for (instance = group->samples; instance; instance = instance->next)
		set_sound_instance_volume(instance, volume);
}

// FUNCTION: 0x4723c0
void set_sound_group_frequency(SOUND_GROUP *group, int frequency)
{
	SOUND_SAMPLE *instance;

	for (instance = group->samples; instance; instance = instance->next)
		set_sound_instance_frequency(instance, frequency);
}

// FUNCTION: 0x4723f0
void set_sound_group_pan(SOUND_GROUP *group, float pan)
{
	SOUND_SAMPLE *instance;

	for (instance = group->samples; instance; instance = instance->next)
		set_sound_instance_pan(instance, pan);
}

// FUNCTION: 0x472420
void set_sound_group_listener(SOUND_GROUP *group, SOUND_LISTENER *listener)
{
	group->listener = listener;
}

// FUNCTION: 0x472430
void set_sound_group_position(SOUND_GROUP *group, VECTOR *position)
{
	group->position.x = position->x;
	group->position.y = position->y;
	group->position.z = position->z;
	group->position.w = position->w;
}

// FUNCTION: 0x472450
void set_sound_group_velocity(SOUND_GROUP *group, VECTOR *velocity)
{
	group->velocity.x = velocity->x;
	group->velocity.y = velocity->y;
	group->velocity.z = velocity->z;
	group->velocity.w = velocity->w;
}

// FUNCTION: 0x472470
void set_sound_group_volume_fade_start_distance(SOUND_GROUP *group, float distance)
{
	group->volume_fade_start_distance = distance;
}

// FUNCTION: 0x472480
void set_sound_group_volume_fade_end_distance(SOUND_GROUP *group, float distance)
{
	group->volume_fade_end_distance = distance;
}

// FUNCTION: 0x472490
void set_sound_group_volume_range(SOUND_GROUP *group, float min_distance, float max_distance)
{
	group->volume_fade_start_distance = min_distance;
	group->volume_fade_end_distance = max_distance;
}

// FUNCTION: 0x4724b0
void stop_all_sound_groups(void)
{
	SOUND_GROUP_LIST *item = sound_system_group_list;

	while (item)
	{
		SOUND_GROUP_LIST *next = item->next;

		stop_sound_group(item->group);
		item = next;
	}
}

// FUNCTION: 0x4724d0
void destroy_all_sound_groups(void)
{
	SOUND_GROUP_LIST *item = sound_system_group_list;

	while (item)
	{
		SOUND_GROUP_LIST *next = item->next;

		destroy_sound_group(item->group->pool, item->group);
		item = next;
	}
	update_sound_system();
	asynchronous_file_system_idle();
}

// FUNCTION: 0x472500
SOUND_LISTENER *create_sound_listener(MEMORY_POOL pool)
{
	SOUND_LISTENER *new_sound_listener;
	SOUND_LISTENER_LIST *new_list_item = safe_malloc_aligned_memory(pool, sizeof(SOUND_LISTENER_LIST), 0);

	memset(new_list_item, 0, sizeof(SOUND_LISTENER_LIST));
	new_list_item->prev = 0;
	new_list_item->next = sound_system_listener_list;
	if (sound_system_listener_list)
		sound_system_listener_list->prev = new_list_item;
	sound_system_listener_list = new_list_item;
	new_sound_listener = safe_malloc_aligned_memory(pool, sizeof(SOUND_LISTENER), 0);
	memset(new_sound_listener, 0, sizeof(SOUND_LISTENER));
	new_list_item->listener = new_sound_listener;
	new_sound_listener->special_effects = 0;
	new_sound_listener->item = new_list_item;
	return new_sound_listener;
}

// FUNCTION: 0x472570
void destroy_sound_listener(MEMORY_POOL pool, SOUND_LISTENER *listener)
{
	SOUND_LISTENER_LIST *item = listener->item;

	if (item->prev)
		item->prev->next = item->next;
	else
		sound_system_listener_list = item->next;
	if (item->next)
		item->next->prev = item->prev;
	safe_free(pool, listener);
	safe_free(pool, item);
}

// FUNCTION: 0x4725c0
void destroy_all_sound_listeners(void)
{
	MEMORY_POOL pool = NO_MEMORY_POOL;
	SOUND_LISTENER_LIST *item = sound_system_listener_list;

	while (item)
	{
		SOUND_LISTENER_LIST *next = item->next;

		destroy_sound_listener(pool, item->listener);
		item = next;
	}
}

// FUNCTION: 0x4725f0
void set_sound_listener_viewpoint(SOUND_LISTENER *listener, VIEWPOINT *viewpoint)
{
	copy_viewpoint(&listener->viewpoint, viewpoint);
}

// FUNCTION: 0x472600
void set_sound_listener_velocity(SOUND_LISTENER *listener, VECTOR *velocity)
{
	listener->velocity.x = velocity->x;
	listener->velocity.y = velocity->y;
	listener->velocity.z = velocity->z;
	listener->velocity.w = velocity->w;
}

// FUNCTION: 0x472620
void set_sound_listener_special_effect(SOUND_LISTENER *listener, int special_effect, int enabled)
{
	if (enabled)
		listener->special_effects |= special_effect;
	else
		listener->special_effects &= ~special_effect;
}

// FUNCTION: 0x472630
void set_sound_listener_echo_delay(SOUND_LISTENER *listener, float delay)
{
	listener->special_effects |= SOUND_SPECIAL_EFFECT_CHANGED;
	listener->echo_delay = delay;
}

// FUNCTION: 0x472650
void clear_sound_listener_special_effects(SOUND_LISTENER *listener)
{
	listener->special_effects = 0;
}
