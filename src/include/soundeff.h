/* \fr3\source\entity\mobile\soundeff: the sounds of a track. Header and names are ours. */
#ifndef SOUNDEFF_H
#define SOUNDEFF_H

#include <entity.h>
#include <ent_data.h>
#include <linklist.h>
#include <soundgrp.h>

#define SOUND_EFFECT_NAME_LENGTH 64
#define MAX_SOUND_EFFECT_LISTENERS 2

typedef enum
{
	SOUND_EFFECT_SUB_TYPE_INVALID,
	SOUND_EFFECT_SUB_TYPE_REVERB,
	SOUND_EFFECT_SUB_TYPE_ANIMATED,
	SOUND_EFFECT_SUB_TYPE_STATIC,
	NUM_SOUND_EFFECT_SUB_TYPES
} SOUND_EFFECT_SUB_TYPE;

/* How a static sound plays: when a car passes it, or all the time. */
enum
{
	STATIC_SOUND_PLAY_ONCE,
	STATIC_SOUND_PLAY_LOOPING
};

/* The laps on which a static sound plays. */
enum
{
	SOUND_EFFECT_LAP_PLAY_INVALID,
	SOUND_EFFECT_LAP_PLAY_ALWAYS,
	SOUND_EFFECT_LAP_PLAY_EVERY_N_LAPS,
	SOUND_EFFECT_LAP_PLAY_RANDOM
};

/* A sphere in which sounds have reverberation. */
typedef struct
{
	float radius;
	VECTOR position;
} REVERB_RANGE;

/* A sound that comes from an animating object of the track. */
typedef struct
{
	int object_index;
} ANIMATED_SOUND;

/* A sound at a place on the track. */
typedef struct
{
	float interpolant;
	int play_type;
	int number_of_laps;
	int lap_play_type;
	VECTOR position;
} STATIC_SOUND;

typedef struct
{
	int triggered;
	float volume;
	float volume_fade_start_distance;
	float volume_fade_end_distance;
	int data_10;
	ANIMATED_SOUND *animated_sound;
	STATIC_SOUND *static_sound;
	SOUND_GROUP *groups[MAX_SOUND_EFFECT_LISTENERS];
	SOUND_SAMPLE *instances[MAX_SOUND_EFFECT_LISTENERS];
	SOUND_ID sound;
} SOUND_EFFECT_SAMPLE;

/* An animating object of the track (0x45e6a0, not decompiled yet). */
typedef struct
{
	char data_0[0x40];
	VECTOR position;
} TRACK_OBJECT;

typedef struct
{
	int type;
	TRACK_OBJECT *object;
	char data_8[0x20];
} TRACK_ANIMATING_OBJECT;

/* soundeff.c */
extern void play_sound_effect_samples(ENTITY *en);
extern void play_sound_effect_sample(SOUND_EFFECT_SAMPLE *sample, int listener, int sub_type);
extern void play_sound_effect_group(int listener, SOUND_GROUP *group, int flags);
extern void play_static_sound(STATIC_SOUND *sound, int listener, SOUND_GROUP **groups);
extern void play_animated_sound(ANIMATED_SOUND *sound, int listener, SOUND_GROUP **groups);
extern int get_static_sound_reached(STATIC_SOUND *sound, ENTITY *car);
extern int get_static_sound_lap_play(STATIC_SOUND *sound, int lap);
extern int get_static_sound_lap_play_every_n_laps(STATIC_SOUND *sound, int lap);
extern int get_static_sound_lap_play_random(void);
extern int get_reverb_range_active(REVERB_RANGE *range, ENTITY *camera);
extern int get_number_of_active_reverb_ranges(ENTITY *en, ENTITY *director);
extern SOUND_ID find_sound_effect_sample(ENTITY *en, char *name);
extern ENTITY *get_sound_effect_entity(int sub_type);
extern int get_sound_effect_listener_active(int listener);

/* se_creat.c */
extern ENTITY *create_sound_effect_entity(ENTITY *parent, int sub_type);
extern void create_sound_effect_list(ENTITY *en);
extern SOUND_EFFECT_SAMPLE *create_animated_sound(ENTITY *en, SOUND_ID *sound, float volume, float volume_fade_start_distance,
	float volume_fade_end_distance, int object_index);
extern SOUND_EFFECT_SAMPLE *create_static_sound(ENTITY *en, SOUND_ID *sound, int data_10, VECTOR *position, float interpolant,
	float volume, float volume_fade_start_distance, float volume_fade_end_distance, int play_type, int lap_play_type,
	int number_of_laps);
extern SOUND_EFFECT_SAMPLE *create_sound_effect_sample(ENTITY *en, SOUND_ID *sound, int data_10, float volume,
	float volume_fade_start_distance, float volume_fade_end_distance, int play_type);
extern void create_sound_effect_sample_groups(ENTITY *en, SOUND_EFFECT_SAMPLE *sample);
extern SOUND_GROUP *create_sound_effect_sample_group(ENTITY *en, ENTITY *director, SOUND_EFFECT_SAMPLE *sample, int listener);
extern SOUND_SAMPLE *create_sound_effect_sample_instance(ENTITY *en, SOUND_EFFECT_SAMPLE *sample, int listener);
extern void create_reverb_range(ENTITY *en, VECTOR *position, float radius);

/* se_dstry.c */
extern void destroy_sound_effect_samples(ENTITY *en);
extern void destroy_sound_effect_sample(ENTITY *en, SOUND_EFFECT_SAMPLE *sample);
extern void destroy_sound_effect_sample_data(ENTITY *en, SOUND_EFFECT_SAMPLE *sample);
extern void destroy_reverb_range(ENTITY *en, REVERB_RANGE *range);

/* se_init.c */
extern int initialise_sound_effect_entity(ENTITY *en, int sub_type);
extern void start_sound_effect_entity(ENTITY *en);
extern void deinitialise_sound_effect_entity(ENTITY *en);

/* se_load.c */
extern int load_sound_effect_entity(ENTITY *en);
extern SOUND_BANK get_sound_effect_bank(ENTITY *en);

/* se_updt.c */
extern void update_static_sounds(ENTITY *en);
extern void update_static_sound(ENTITY *en, SOUND_EFFECT_SAMPLE *sample);
extern void update_animated_sounds(ENTITY *en);
extern void update_reverb_ranges(ENTITY *en);

/* not decompiled yet */
extern int get_track_number_of_animating_objects(void);
extern TRACK_ANIMATING_OBJECT *get_track_animating_objects(void);
extern char *get_gameflow_track_name(void);
extern ENTITY *get_director_entity(ENTITY *session, int player_index);
extern void director_sound_stub_4e4cd0(ENTITY *director, int active);
extern void set_sound_group_balanced_volumes_from_desired_volume(SOUND_GROUP *group, float volume);

#endif
