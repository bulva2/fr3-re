/* \modules5\effects\parteff.c: the types of particle effects. Header name is ours. */
#ifndef PARTEFF_H
#define PARTEFF_H

#include <rgb.h>

#define MAX_PARTICLE_EFFECTS 32
#define MAX_PARTICLE_VALUES 3

typedef enum
{
	PARTICLE_ANIM_NONE,
	PARTICLE_ANIM_LINEAR_UP,
	PARTICLE_ANIM_LINEAR_DOWN,
	PARTICLE_ANIM_SQUARE_UP_ACC,
	PARTICLE_ANIM_SQUARE_UP_DEC,
	PARTICLE_ANIM_SQUARE_DOWN,
	PARTICLE_ANIM_SQUARE_UP_DOWN_20,
	PARTICLE_ANIM_SQUARE_UP_20,
	PARTICLE_ANIM_SIN,
	PARTICLE_ANIM_SIN_HS,
	PARTICLE_ANIM_SIN_RAMP_SUSTAIN
} PARTICLE_ANIM_TYPES;

typedef struct
{
	unsigned int valid : 1;
	unsigned int index : 31;
} PARTICLE_TYPE;

/* a command of the effects' scripts */
typedef struct
{
	char name[0x40];
	void (*function)(char *text);
} SCRIPT_COMMAND;

typedef struct
{
	char name[0x80];
	float start_size[MAX_PARTICLE_VALUES];
	float end_size[MAX_PARTICLE_VALUES];
	RGB_COLOUR start_colour[MAX_PARTICLE_VALUES];
	RGB_COLOUR end_colour[MAX_PARTICLE_VALUES];
	float life[MAX_PARTICLE_VALUES];
	float inverse_life[MAX_PARTICLE_VALUES];
	float gravity;
	float spread;					/* radians */
	float rate;
	float fade_distance;
	float inverse_fade_distance;
	float update_radius_squared;
	int texture_slot;
	int number_of_sizes;
	int number_of_colours;
	int number_of_lives;
	unsigned char growth;			/* PARTICLE_ANIM_TYPES */
	unsigned char colour_change;
	unsigned char fade;
	unsigned char roll : 1;
	unsigned char growth_origin : 1;	/* 0 centre, 1 base */
	unsigned char bounce;
	unsigned char drag;
	unsigned char zwrite;
	unsigned char additive;
} PARTICLE_EFFECT;

extern PARTICLE_EFFECT particle_effects[MAX_PARTICLE_EFFECTS];

extern void load_particle_effect_include_file(char *filename);
extern PARTICLE_TYPE load_particle_effect_file(char *filename);
extern PARTICLE_TYPE get_particle_effect_type(char *name);

#endif
