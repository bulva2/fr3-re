/* Object 519 (file name unknown): a pool of 20 physics cubes that obstacles borrow while they are knocked about. A free
   cube is taken first, otherwise the one that has rested longest. Names ours. */

#include <entity.h>
#include <ent_data.h>

typedef struct
{
	signed char index;
	char data_1[0xb];
	ENTITY *obstacle;
	char data_10[0x8];
	float data_18;
} PHYSICS_CUBE;

#define NUMBER_OF_PHYSICS_CUBES 20
#define FIRST_PHYSICS_CUBE_INDEX 6

extern PHYSICS_CUBE *create_rigid_body(char *name, int a, int b, int index, int c, int d, int e);
extern void set_rigid_body_active(PHYSICS_CUBE *cube, int a);
extern float get_game_loop_time(void);
extern ENTITY *get_sector_from_interpolant(float interpolant, int a);

void release_physics_cube(PHYSICS_CUBE *cube);

PHYSICS_CUBE *released_physics_cube = 0;
PHYSICS_CUBE *physics_cubes[NUMBER_OF_PHYSICS_CUBES];
float physics_cube_times[NUMBER_OF_PHYSICS_CUBES];

// FUNCTION: 0x50b1c0
void initialise_physics_cubes(void)
{
	int i;

	released_physics_cube = 0;
	for (i = 0; i < NUMBER_OF_PHYSICS_CUBES; i++)
	{
		physics_cube_times[i] = 0;
		physics_cubes[i] = create_rigid_body("CUBE", 0, 2, i + FIRST_PHYSICS_CUBE_INDEX, -1, 2, -1);
		set_rigid_body_active(physics_cubes[i], 0);
	}
}

// FUNCTION: 0x50b220
void free_physics_cubes(void)
{
	int i;

	for (i = 0; i < NUMBER_OF_PHYSICS_CUBES; i++)
	{
		if (physics_cubes[i])
			physics_cubes[i] = 0;
	}
}

// FUNCTION: 0x50b250
PHYSICS_CUBE *get_physics_cube(PHYSICS_CUBE *current)
{
	int i;
	int best = -1;
	float best_value = 3.402823466e+38f;
	PHYSICS_CUBE *cube;

	if (released_physics_cube)
	{
		cube = released_physics_cube;
		physics_cube_times[cube->index - FIRST_PHYSICS_CUBE_INDEX] = get_game_loop_time();
		released_physics_cube = 0;
		return cube;
	}
	for (i = 0; i < NUMBER_OF_PHYSICS_CUBES; i++)
	{
		cube = physics_cubes[i];
		if (cube != current)
		{
			float value;
			float age2;
			float age = get_game_loop_time() - physics_cube_times[i];

			if (cube->data_18 < 2.0f && age > 0.0f)
			{
				best = i;
				break;
			}
			age2 = age * age;
			value = 3.402823466e+38f;
			if (age > 0.0f)
				value = cube->data_18 / age2;
			else if (age > 0.0f)	/* never true; the original has this dead branch */
				value = cube->data_18 / (age2 * age * age);
			if (!(value > best_value))
			{
				best = i;
				best_value = value;
			}
		}
	}
	cube = physics_cubes[best];
	if (cube->obstacle)
		release_physics_cube(cube);
	if (cube == released_physics_cube)
		released_physics_cube = 0;
	physics_cube_times[best] = get_game_loop_time();
	return cube;
}

// FUNCTION: 0x50b360
void release_physics_cube(PHYSICS_CUBE *cube)
{
	ENTITY *en = cube->obstacle;
	ENTITY *parent;
	float interpolant;

	((OBSTACLE_ENTITY *)en->data)->physics_object = 0;
	cube->obstacle = 0;
	set_rigid_body_active(cube, 0);
	released_physics_cube = cube;
	interpolant = ((OBSTACLE_ENTITY *)en->data)->interpolant;
	parent = get_sector_from_interpolant(interpolant, 0);
	if (parent != fn_get_entity_parent[en->type][LIST_TYPE_OBSTACLE](en, LIST_TYPE_OBSTACLE))
	{
		delete_entity_from_parents_child_list(en, LIST_TYPE_OBSTACLE);
		insert_entity_into_parents_child_list(en, LIST_TYPE_OBSTACLE, parent, 0);
	}
}
