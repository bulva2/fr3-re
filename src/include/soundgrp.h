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

#endif
