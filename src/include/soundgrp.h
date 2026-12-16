/* Sound groups (the sounds of one thing, such as a car) and the listeners that hear them (src/unnamed/soundgrp.c).
   Header name is ours; function names are from FR2. */
#ifndef SOUNDGRP_H
#define SOUNDGRP_H

#include <memalloc.h>
#include <vector.h>
#include <sndbank.h>

/* Effects a listener hears everything with. */
enum SOUND_SPECIAL_EFFECTS
{
	SOUND_SPECIAL_EFFECT_CHANGED = 1,
	SOUND_SPECIAL_EFFECT_ECHO = 2,
	SOUND_SPECIAL_EFFECT_REVERB = 4,
	SOUND_SPECIAL_EFFECT_DISTORTION = 8
};

typedef struct SOUND_LISTENER_STRUCT
{
	VIEWPOINT viewpoint;
	VECTOR velocity;
	int special_effects;
	float echo_delay;
	struct SOUND_LISTENER_LIST_STRUCT *item;
} SOUND_LISTENER;

typedef struct SOUND_LISTENER_LIST_STRUCT
{
	SOUND_LISTENER *listener;
	struct SOUND_LISTENER_LIST_STRUCT *prev;
	struct SOUND_LISTENER_LIST_STRUCT *next;
} SOUND_LISTENER_LIST;

typedef struct SOUND_GROUP_STRUCT
{
	VECTOR position;
	VECTOR velocity;
	MEMORY_POOL pool;
	float volume_fade_start_distance;
	float volume_fade_end_distance;
	SOUND_LISTENER *listener;
	SOUND_SAMPLE *samples;
	struct SOUND_GROUP_LIST_STRUCT *item;
} SOUND_GROUP;

typedef struct SOUND_GROUP_LIST_STRUCT
{
	SOUND_GROUP *group;
	struct SOUND_GROUP_LIST_STRUCT *prev;
	struct SOUND_GROUP_LIST_STRUCT *next;
} SOUND_GROUP_LIST;

extern SOUND_GROUP_LIST *get_sound_system_group_list(void);
extern void destroy_all_sound_groups(void);
extern SOUND_GROUP *create_sound_group(MEMORY_POOL pool, int unused1, int unused2);
extern void destroy_sound_group(MEMORY_POOL pool, SOUND_GROUP *group);
extern void play_sound_group(SOUND_GROUP *group, int flags);
extern void resume_sound_group(SOUND_GROUP *group);
extern void pause_sound_group(SOUND_GROUP *group);
extern void pause_all_sound_groups(void);
extern void resume_all_sound_groups(void);
extern void stop_sound_group(SOUND_GROUP *group);
extern void set_sound_group_priority(SOUND_GROUP *group, float priority);
extern void set_sound_group_volume(SOUND_GROUP *group, float volume);
extern void set_sound_group_frequency(SOUND_GROUP *group, int frequency);
extern void set_sound_group_pan(SOUND_GROUP *group, float pan);
extern void set_sound_group_listener(SOUND_GROUP *group, SOUND_LISTENER *listener);
extern void set_sound_group_position(SOUND_GROUP *group, VECTOR *position);
extern void set_sound_group_velocity(SOUND_GROUP *group, VECTOR *velocity);
extern void set_sound_group_volume_fade_start_distance(SOUND_GROUP *group, float distance);
extern void set_sound_group_volume_fade_end_distance(SOUND_GROUP *group, float distance);
extern void set_sound_group_volume_range(SOUND_GROUP *group, float min_distance, float max_distance);
extern void stop_all_sound_groups(void);
extern SOUND_LISTENER *create_sound_listener(MEMORY_POOL pool);
extern void destroy_sound_listener(MEMORY_POOL pool, SOUND_LISTENER *listener);
extern void destroy_all_sound_listeners(void);
extern void set_sound_listener_viewpoint(SOUND_LISTENER *listener, VIEWPOINT *viewpoint);
extern void set_sound_listener_velocity(SOUND_LISTENER *listener, VECTOR *velocity);
extern void set_sound_listener_special_effect(SOUND_LISTENER *listener, int special_effect, int enabled);
extern void set_sound_listener_echo_delay(SOUND_LISTENER *listener, float delay);
extern void clear_sound_listener_special_effects(SOUND_LISTENER *listener);

#endif
