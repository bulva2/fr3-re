/* Falling and whirled up leaves (leaves.c, drawn by leafdraw.c). Header name is ours. */
#ifndef _LEAVES_H
#define _LEAVES_H

#include <vector.h>

typedef struct
{
	VECTOR position;
	VECTOR velocity;
	VECTOR movement;	/* the velocity of a whirled up leaf, where a falling one started */
	int active;
	float data_34;
	float age;
	float size;
} LEAF;

/* The leaves of one area, or those behind the cars. */
typedef struct
{
	VECTOR data_0;
	VECTOR position;
	VECTOR width;	/* the three sides of the area */
	VECTOR height;
	VECTOR length;
	LEAF *leaves;
	float time;
	float frame_time;
	float radius;
	float alpha;
	int visible;
	int number_of_leaves;
	int max_leaves;
	int number_of_active_leaves;
	int data_74;
	int first_leaf;
	void *texture;
} LEAF_SYSTEM;

extern void initialise_leaf_drawing(void);
extern void deinitialise_leaf_drawing(void);
extern void draw_leaf_system(LEAF_SYSTEM *system);
extern void initialise_leaf_areas(int number);
extern void deinitialise_leaf_areas(void);
extern void reset_leaf_area(int area);
extern void set_leaf_trail_density(float density);
extern void set_leaf_area(int area, VECTOR *position, VECTOR *width, VECTOR *height, VECTOR *length);
extern void set_number_of_leaf_areas(int number);
extern void update_leaf_areas(VECTOR **positions, int number, float delta_time);
extern void update_leaf_trail(float delta_time);
extern void emit_leaf_trail(VECTOR *position, VECTOR *velocity);
extern void draw_leaf_areas(void);
extern void draw_leaf_trail(void);
extern void initialise_leaves(void);
extern void set_leaf_texture(void *texture);

#endif
