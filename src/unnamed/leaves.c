/* Falling leaves (our file name; the memory pool is called "leaf effect"): leaves that fall in a number of areas along the track,
   and leaves whirled up behind a fast car. FR3 only, so all names are ours. Original range 0x46c320-0x46d725. */

#include <stddef.h>
#include <memalloc.h>
#include <safemem.h>
#include <random.h>
#include <vector.h>
#include <3dview.h>

#define MAX_LEAF_AREAS 32
#define NUMBER_OF_LEAVES 128
#define NUMBER_OF_NEW_LEAVES 10
#define LEAF_AREA_RANGE 120.0f

#define RANDOM_NUMBER() (random_number_seed = random_number_seed * 1103515245 + 12345, (random_number_seed >> 16) & 0x7fff)
#define RANDOM_FLOAT() (RANDOM_NUMBER() * (1.0f / 32767.0f))
#define RANDOM_SIGNED_FLOAT() ((RANDOM_NUMBER() - 0x4000) * (1.0f / 16384.0f))
/* adds a vector with an expression for each component; one statement */
#define ADD_COMPONENTS(v, x_, y_, z_, w_) ((v).x += (x_), (v).y += (y_), (v).z += (z_), (v).w += (w_))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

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

extern void vector_xyz_normalise_function(VECTOR *result, VECTOR *vector);
extern void vector_xyz_cross_product_function(VECTOR *result, VECTOR *a, VECTOR *b);
extern float vector_xz_range(VECTOR *a, VECTOR *b);
extern float vector_xz_sqr_range(VECTOR *a, VECTOR *b);
extern void initialise_leaf_drawing(void);
extern void deinitialise_leaf_drawing(void);
extern void draw_leaf_system(LEAF_SYSTEM *system);

void initialise_leaf_trail(void);
void deinitialise_leaf_trail(void);
void reset_leaf_trail(void);
void reset_leaf_area(int area);
void set_leaf_area_density(float density);

int leaves_initialised = 0;
int leaf_areas_initialised = 0;
int leaf_trail_initialised = 0;
MEMORY_POOL leaf_memory_pool = NO_MEMORY_POOL;
void *leaf_texture = NULL;
int number_of_leaf_areas = 0;
LEAF_SYSTEM leaf_trail;
LEAF_SYSTEM leaf_areas[MAX_LEAF_AREAS];

// FUNCTION: 0x46c320
void initialise_leaves(void)
{
	leaf_memory_pool = create_memory_pool("leaf effect");
	initialise_leaf_drawing();
	initialise_leaf_trail();
	leaves_initialised = 1;
}

// FUNCTION: 0x46c350
void deinitialise_leaves(void)
{
	deinitialise_leaf_drawing();
	deinitialise_leaf_trail();
	leaves_initialised = 0;
}

// FUNCTION: 0x46c370
void initialise_leaf_trail(void)
{
	leaf_trail.leaves = safe_malloc_aligned_memory(leaf_memory_pool, NUMBER_OF_LEAVES * sizeof(LEAF), 128);
	leaf_trail_initialised = 1;
	reset_leaf_trail();
}

// FUNCTION: 0x46c3a0
void deinitialise_leaf_trail(void)
{
	safe_free(leaf_memory_pool, leaf_trail.leaves);
	leaf_trail_initialised = 0;
}

// FUNCTION: 0x46c3c0
void initialise_leaf_areas(int number)
{
	int loop;

	leaf_areas_initialised = 1;
	number_of_leaf_areas = number;
	for (loop = 0; loop < number_of_leaf_areas; loop++)
	{
		LEAF_SYSTEM *system = &leaf_areas[loop];

		system->leaves = safe_malloc_aligned_memory(leaf_memory_pool, NUMBER_OF_LEAVES * sizeof(LEAF), 128);
		reset_leaf_area(loop);
	}
	for (loop = 0; loop < number_of_leaf_areas; loop++)
		leaf_areas[loop].texture = leaf_texture;
	set_leaf_area_density(1.0f);
}

// FUNCTION: 0x46c460
void deinitialise_leaf_areas(void)
{
	int loop;

	if (leaf_areas_initialised)
	{
		for (loop = 0; loop < number_of_leaf_areas; loop++)
		{
			LEAF_SYSTEM *system = &leaf_areas[loop];

			if (system->leaves)
			{
				safe_free(leaf_memory_pool, system->leaves);
				system->leaves = NULL;
			}
		}
	}
	leaf_areas_initialised = 0;
}

// FUNCTION: 0x46c4c0
void reset_leaf_area(int area)
{
	LEAF_SYSTEM *system = &leaf_areas[area];
	int loop;
	VECTOR position;
	VECTOR velocity;
	float drift;
	float fall;

	system->number_of_leaves = NUMBER_OF_LEAVES;
	system->max_leaves = NUMBER_OF_LEAVES;
	system->number_of_active_leaves = 0;
	system->time = 0.0f;
	system->frame_time = 0.0f;
	system->data_74 = 0;
	system->first_leaf = 0;
	system->data_0.x = 0.0f;
	system->data_0.y = 0.0f;
	system->data_0.z = 0.0f;
	system->data_0.w = 0.0f;
	for (loop = 0; loop < NUMBER_OF_LEAVES; loop++)
	{
		RANDOM_NUMBER();
		position.x = system->position.x;
		position.y = system->position.y;
		position.z = system->position.z;
		position.w = system->position.w;
		position.x += (RANDOM_FLOAT() - 0.5f) * system->width.x;
		position.y += (RANDOM_FLOAT() - 0.5f) * system->width.y;
		position.z += (RANDOM_FLOAT() - 0.5f) * system->width.z;
		position.w += (RANDOM_FLOAT() - 0.5f) * system->width.w;
		position.x += (RANDOM_FLOAT() * 2.0f - 0.6f) * system->height.x;
		position.y += (RANDOM_FLOAT() * 2.0f - 0.6f) * system->height.y;
		position.z += (RANDOM_FLOAT() * 2.0f - 0.6f) * system->height.z;
		position.w += (RANDOM_FLOAT() * 2.0f - 0.6f) * system->height.w;
		position.x += (RANDOM_FLOAT() - 0.5f) * system->length.x;
		position.y += (RANDOM_FLOAT() - 0.5f) * system->length.y;
		position.z += (RANDOM_FLOAT() - 0.5f) * system->length.z;
		position.w += (RANDOM_FLOAT() - 0.5f) * system->length.w;
		drift = 0.9f;
		fall = 0.25f;
		velocity.x = RANDOM_SIGNED_FLOAT() * 2.5f * drift;
		velocity.y = -(RANDOM_FLOAT() * 5.0f + 5.0f) * fall;
		velocity.z = RANDOM_SIGNED_FLOAT() * 2.5f * drift;
		velocity.w = 0.0f;
		system->leaves[loop].active = 0;
		system->leaves[loop].data_34 = 5.0f;
		system->leaves[loop].position = position;
		system->leaves[loop].movement = position;
		system->leaves[loop].velocity = velocity;
		system->leaves[loop].age = 0.0f;
		system->leaves[loop].size = RANDOM_FLOAT() * 0.35f + 0.6f;
	}
}

// FUNCTION: 0x46c940
void reset_leaf_trail(void)
{
	int loop;
	VECTOR zero;

	leaf_trail.number_of_leaves = NUMBER_OF_LEAVES;
	leaf_trail.number_of_active_leaves = 0;
	leaf_trail.texture = NULL;
	leaf_trail.time = 0.0f;
	leaf_trail.frame_time = 0.0f;
	leaf_trail.data_74 = 0;
	leaf_trail.first_leaf = 0;
	leaf_trail.data_0.x = 0.0f;
	leaf_trail.data_0.y = 0.0f;
	leaf_trail.data_0.z = 0.0f;
	leaf_trail.data_0.w = 0.0f;
	for (loop = 0; loop < NUMBER_OF_LEAVES; loop++)
	{
		RANDOM_NUMBER();
		zero.x = 0.0f;
		zero.y = 0.0f;
		zero.z = 0.0f;
		zero.w = 0.0f;
		leaf_trail.leaves[loop].active = 0;
		leaf_trail.leaves[loop].data_34 = 0.0f;
		leaf_trail.leaves[loop].position = zero;
		leaf_trail.leaves[loop].movement = zero;
		leaf_trail.leaves[loop].velocity = zero;
		leaf_trail.leaves[loop].age = 0.0f;
		leaf_trail.leaves[loop].size = RANDOM_FLOAT() * 0.35f + 0.6f;
	}
}

// FUNCTION: 0x46ca40
void set_leaf_texture(void *texture)
{
	leaf_texture = texture;
	leaf_trail.texture = texture;
}

// FUNCTION: 0x46ca50
void set_leaf_area_density(float density)
{
	int number = (int)(density * (float)NUMBER_OF_LEAVES);
	int loop;

	for (loop = 0; loop < number_of_leaf_areas; loop++)
	{
		reset_leaf_area(loop);
		leaf_areas[loop].number_of_leaves = number;
	}
}

// FUNCTION: 0x46cab0
void set_leaf_trail_density(float density)
{
	int number = (int)(density * (float)NUMBER_OF_LEAVES);

	reset_leaf_trail();
	leaf_trail.number_of_leaves = number;
}

// FUNCTION: 0x46cae0
void set_leaf_area(int area, VECTOR *position, VECTOR *width, VECTOR *height, VECTOR *length)
{
	VECTOR diagonal;

	leaf_areas[area].position.x = position->x;
	leaf_areas[area].position.y = position->y;
	leaf_areas[area].position.z = position->z;
	leaf_areas[area].position.w = position->w;
	leaf_areas[area].width.x = width->x;
	leaf_areas[area].width.y = width->y;
	leaf_areas[area].width.z = width->z;
	leaf_areas[area].width.w = width->w;
	leaf_areas[area].height.x = height->x;
	leaf_areas[area].height.y = height->y;
	leaf_areas[area].height.z = height->z;
	leaf_areas[area].height.w = height->w;
	leaf_areas[area].length.x = length->x;
	leaf_areas[area].length.y = length->y;
	leaf_areas[area].length.z = length->z;
	leaf_areas[area].length.w = length->w;
	diagonal.x = 0.0f;
	diagonal.y = 0.0f;
	diagonal.z = 0.0f;
	diagonal.w = 0.0f;
	diagonal.x = leaf_areas[area].width.x;
	diagonal.y = leaf_areas[area].width.y;
	diagonal.z = leaf_areas[area].width.z;
	diagonal.w = leaf_areas[area].width.w;
	diagonal.x += leaf_areas[area].height.x;
	diagonal.y += leaf_areas[area].height.y;
	diagonal.z += leaf_areas[area].height.z;
	diagonal.w += leaf_areas[area].height.w;
	diagonal.x += leaf_areas[area].length.x;
	diagonal.y += leaf_areas[area].length.y;
	diagonal.z += leaf_areas[area].length.z;
	diagonal.w += leaf_areas[area].length.w;
	leaf_areas[area].radius = vector_xyz_magnitude(&diagonal);
}

// FUNCTION: 0x46cc40
void set_number_of_leaf_areas(int number)
{
	number_of_leaf_areas = number;
}

// FUNCTION: 0x46cc50
void update_leaf_areas(VECTOR **positions, int number, float delta_time)
{
	int loop;
	int index;
	int area;

	for (area = 0; area < number_of_leaf_areas; area++)
	{
		LEAF_SYSTEM *system = &leaf_areas[area];
		float ground;

		system->visible = 0;
		system->frame_time += delta_time;
		system->time += delta_time;
		for (loop = 0; loop < number; loop++)
		{
			if (positions[loop] && vector_xz_sqr_range(&system->position, positions[loop]) < 14400.0)
			{
				system->visible = 1;
				break;
			}
		}
		if (system->visible)
		{
			system->number_of_leaves = system->max_leaves;
			system->number_of_active_leaves = system->max_leaves;
			ground = system->position.y;
			for (index = 0; index < system->number_of_leaves; index++)
			{
				LEAF *leaf = &system->leaves[index];

				leaf->active = 1;
				if (ground - 11.5f - RANDOM_FLOAT() > leaf->position.y)
				{
					leaf->position.x = system->position.x;
					leaf->position.y = system->position.y;
					leaf->position.z = system->position.z;
					leaf->position.w = system->position.w;
					leaf->position.x += (RANDOM_FLOAT() - 0.5f) * system->width.x;
					leaf->position.y += (RANDOM_FLOAT() - 0.5f) * system->width.y;
					leaf->position.z += (RANDOM_FLOAT() - 0.5f) * system->width.z;
					leaf->position.w += (RANDOM_FLOAT() - 0.5f) * system->width.w;
					leaf->position.x += (2.0f - RANDOM_FLOAT() * 0.3f) * system->height.x;
					leaf->position.y += (2.0f - RANDOM_FLOAT() * 0.3f) * system->height.y;
					leaf->position.z += (2.0f - RANDOM_FLOAT() * 0.3f) * system->height.z;
					leaf->position.w += (2.0f - RANDOM_FLOAT() * 0.3f) * system->height.w;
					leaf->position.x += (RANDOM_FLOAT() - 0.5f) * system->length.x;
					leaf->position.y += (RANDOM_FLOAT() - 0.5f) * system->length.y;
					leaf->position.z += (RANDOM_FLOAT() - 0.5f) * system->length.z;
					leaf->position.w += (RANDOM_FLOAT() - 0.5f) * system->length.w;
					leaf->age = 0.0f;
				}
				leaf->position.x += leaf->velocity.x * delta_time;
				leaf->position.y += leaf->velocity.y * delta_time;
				leaf->position.z += leaf->velocity.z * delta_time;
				leaf->position.w += leaf->velocity.w * delta_time;
				leaf->age += delta_time;
			}
		}
		else
		{
			system->number_of_leaves = 0;
			system->number_of_active_leaves = 0;
		}
	}
}

// FUNCTION: 0x46d080
void update_leaf_trail(float delta_time)
{
	LEAF_SYSTEM *system = &leaf_trail;
	int loop;

	if (system->number_of_active_leaves)
	{
		system->number_of_active_leaves = 0;
		system->frame_time += delta_time * 15.0f;
		system->time += delta_time * 1.0f;
		while (system->frame_time > 1.0f)
		{
			system->frame_time -= 1.0f;
			system->first_leaf++;
		}
		if (system->first_leaf > NUMBER_OF_LEAVES - NUMBER_OF_NEW_LEAVES)
			system->first_leaf = 0;
		for (loop = 0; loop < system->number_of_leaves; loop++)
		{
			LEAF *leaf = &system->leaves[loop];

			if (leaf->active)
			{
				VECTOR gravity;
				float resistance;

				gravity.x = 0.0f;
				gravity.y = -1.2f;
				gravity.z = 0.0f;
				gravity.w = 0.0f;
				leaf->movement.x += gravity.x * delta_time;
				leaf->movement.y += gravity.y * delta_time;
				leaf->movement.z += gravity.z * delta_time;
				leaf->movement.w += gravity.w * delta_time;
				leaf->position.x += leaf->movement.x * delta_time;
				leaf->position.y += leaf->movement.y * delta_time;
				leaf->position.z += leaf->movement.z * delta_time;
				leaf->position.w += leaf->movement.w * delta_time;
				resistance = -delta_time * 0.81f;
				leaf->movement.x += leaf->movement.x * resistance;
				leaf->movement.y += leaf->movement.y * resistance;
				leaf->movement.z += leaf->movement.z * resistance;
				leaf->movement.w += leaf->movement.w * resistance;
				leaf->age += 1.0f * delta_time;
				if (leaf->age > 4.0f)
					leaf->active = 0;
				else
					system->number_of_active_leaves++;
			}
		}
	}
}

// FUNCTION: 0x46d240
void emit_leaf_trail(VECTOR *position, VECTOR *velocity)
{
	float speed;

	speed = vector_xyz_magnitude(velocity);
	leaf_trail.position = *position;
	if (speed > 15.0f)
	{
		float strength;
		VECTOR direction;
		int loop;
		VECTOR side;
		VECTOR up;
		VECTOR movement;

		speed -= 14.0f;
		speed = MIN(8.0f, speed);
		strength = speed * 0.7f * (1.0f / 15.0f) * 1.7f;
		up.x = 0.0f;
		up.y = 1.0f;
		up.z = 0.0f;
		up.w = 0.0f;
		direction.x = velocity->x;
		direction.y = velocity->y;
		direction.z = velocity->z;
		direction.w = velocity->w;
		vector_xyz_normalise_function(&direction, &direction);
		vector_xyz_cross_product_function(&side, &direction, &up);
		direction.x *= speed * 0.7f;
		direction.y *= speed * 0.7f;
		direction.z *= speed * 0.7f;
		direction.w *= speed * 0.7f;
		for (loop = leaf_trail.first_leaf; loop < leaf_trail.first_leaf + NUMBER_OF_NEW_LEAVES; loop++)
		{
			LEAF *leaf = &leaf_trail.leaves[loop];

			movement.x = direction.x;
			movement.y = direction.y;
			movement.z = direction.z;
			movement.w = direction.w;
			if (RANDOM_FLOAT() < 0.1f)
				strength *= RANDOM_FLOAT() * 0.5f + 1.2f;
			ADD_COMPONENTS(movement, (RANDOM_FLOAT() * 2.8f + 1.9f) * strength * up.x,
				(RANDOM_FLOAT() * 2.8f + 1.9f) * strength * up.y,
				(RANDOM_FLOAT() * 2.8f + 1.9f) * strength * up.z,
				(RANDOM_FLOAT() * 2.8f + 1.9f) * strength * up.w);
			ADD_COMPONENTS(movement, (RANDOM_FLOAT() * 20.0f - 10.0f) * strength * side.x,
				(RANDOM_FLOAT() * 20.0f - 10.0f) * strength * side.y,
				(RANDOM_FLOAT() * 20.0f - 10.0f) * strength * side.z,
				(RANDOM_FLOAT() * 20.0f - 10.0f) * strength * side.w);
			leaf->active = 1;
			leaf->position = *position;
			leaf->movement = movement;
			leaf->age = 0.0f;
			leaf_trail.number_of_active_leaves++;
		}
	}
}

// FUNCTION: 0x46d640
void draw_leaf_areas(void)
{
	VECTOR position;
	int loop;

	position.x = visual_3d_vp->position.x;
	position.y = visual_3d_vp->position.y;
	position.z = visual_3d_vp->position.z;
	position.w = visual_3d_vp->position.w;
	for (loop = 0; loop < number_of_leaf_areas; loop++)
	{
		LEAF_SYSTEM *system = &leaf_areas[loop];

		if (system->visible)
		{
			float range = vector_xz_range(&leaf_areas[loop].position, &position);

			if (range <= LEAF_AREA_RANGE)
			{
				if (range <= 90.0f)
					system->alpha = 1.0f;
				else
					system->alpha = (LEAF_AREA_RANGE - range) * (1.0f / 30.0f);
				draw_leaf_system(system);
			}
		}
	}
}

// FUNCTION: 0x46d6f0
void draw_leaf_trail(void)
{
	if (leaf_trail.number_of_active_leaves > 0)
	{
		leaf_trail.alpha = 1.0f;
		draw_leaf_system(&leaf_trail);
	}
}

// FUNCTION: 0x46d720
void *get_leaf_texture(void)
{
	return leaf_texture;
}
