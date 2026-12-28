/* \fr3\source\fader\fader.c: fades a car in, out or in cycles. Header name is ours. */
#ifndef FADER_H
#define FADER_H

#include <entity.h>

typedef enum
{
	FADE_TYPE_INVALID,
	FADE_TYPE_CYCLE,
	FADE_TYPE_IN,
	FADE_TYPE_MANUAL,
	FADE_TYPE_OUT,
	NUM_FADE_TYPES
} FADE_TYPE;

typedef void (*FADER_FUNCTION)(void *user_variable);

typedef struct OBJECT_FADER_STRUCT
{
	ENTITY *en;
	FADE_TYPE type;
	char in_use;
	char active;
	float fader_value;
	float fader_duration;
	float fader_cycles;
	float fader_cycle_count;
	float fader_cycle_direction;
	float fader_min;
	float fader_max;
	FADER_FUNCTION function_ptr;
	void *user_variable;
} OBJECT_FADER_STRUCT;

typedef OBJECT_FADER_STRUCT OBJECT_FADER;

extern void initialise_object_fader_system(void);
extern void deinitialise_object_fader_system(void);
extern OBJECT_FADER *assign_object_fader(ENTITY *en, FADE_TYPE type, float fader_duration, float fader_cycles,
	float fader_min, float fader_max, FADER_FUNCTION function_ptr, void *user_variable);
extern void release_object_fader(OBJECT_FADER *object_fader);
extern void reinitialise_object_fader(OBJECT_FADER *object_fader);
extern void set_object_fader_active(OBJECT_FADER *object_fader, int flag);
extern int get_object_fader_active(OBJECT_FADER *object_fader);
extern void set_object_fader_value(OBJECT_FADER *object_fader, float value);
extern void update_object_fader_list(void);

#endif
