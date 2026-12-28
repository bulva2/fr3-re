/* Entity system, ob_updt.c (our name, after FR2's file layout): moving an obstacle with its physics cube and putting it
   back once no car is near. FR2's update_entity_fn and overload_obstacle_update_functions; release_obstacle_physics_cube is FR3's.
   Original range 0x4d9e80-0x4da43b. */

#include <math.h>
#include <entity.h>
#include <ent_data.h>
#include <vector.h>
#include <matrix.h>

#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

/* A physics cube lent to an obstacle, see physcube.c; known members only. */
typedef struct
{
	signed char index;
	char data_1[0x17];
	float data_18;
	char data_1c[0x14];
	VECTOR *velocity;
	VECTOR *position;
	float *attitude;						/* 3x4 */
} PHYSICS_CUBE;

typedef struct
{
	char data_0[0x70];
	unsigned char data_70_0 : 1;
} OBSTACLE_OBJECT;

typedef struct
{
	struct
	{
		char data_0[0x10];
		VIEWPOINT vp;
	} *instance;
} OBSTACLE_TRACK_OBJECT;

struct DATABASE_BODY
{
	char data_0[0x4c];
	VECTOR size;
};

typedef struct
{
	char data_0[0x208];
	int vertex;
	char data_20c[0x18];
	float total_interpolant;
	float interpolant;
	char data_22c[0xf0];
} PHYSICS_OBJECT;

typedef struct
{
	char data_0[0x48];
	float length;
} TRACK_LENGTH_DATA;

extern float game_delta_time;
extern PHYSICS_OBJECT car_states[];
extern TRACK_LENGTH_DATA *do_not_use_externd_ai_track;

extern void update_track_moveable_object_sector(OBSTACLE_TRACK_OBJECT *track_object);
extern void reset_track_moveable_object(OBSTACLE_TRACK_OBJECT *track_object);
extern void set_track_object_light(char *object);
extern void update_mobile_interpolant_and_vertex(ENTITY *en);
extern void release_physics_cube(PHYSICS_CUBE *cube);
extern float vector_xyz_sqr_range(VECTOR *v1, VECTOR *v2);
extern ENTITY *get_session_entity(void);

void release_obstacle_physics_cube(ENTITY *en, int a, int b);

// FUNCTION: 0x4d9e80
static void update_obstacle_entity_fn(ENTITY *en)
{
	OBSTACLE_ENTITY *raw = en->data;
	float timer;
	float update_timer;
	float sqr_interpolant;
	VIEWPOINT vp;
	OBSTACLE_TRACK_OBJECT *track_object;
	PHYSICS_CUBE *released;
	VIEWPOINT attitude;

	if (raw->active)
	{
		timer = raw->update_timer;
		timer -= game_delta_time;
		update_timer = CLAMP(timer, 0, 10000.0f);
		if (raw->physics_object)
		{
			PHYSICS_OBJECT *object;
			PHYSICS_CUBE *cube;
			OBSTACLE_TRACK_OBJECT *track;
			VECTOR pos;

			track = (OBSTACLE_TRACK_OBJECT *)((OBSTACLE_ENTITY *)en->data)->track_object;
			if (track)
				update_track_moveable_object_sector(track);
			else
				set_track_object_light(((OBSTACLE_ENTITY *)en->data)->object);
			update_mobile_interpolant_and_vertex(en);
			if (!(((PHYSICS_CUBE *)raw->physics_object)->index > -1))
				object = 0;
			else
				object = &car_states[((PHYSICS_CUBE *)raw->physics_object)->index];
			cube = (PHYSICS_CUBE *)raw->physics_object;
			pos.x = cube->position->x;
			pos.y = cube->position->y;
			pos.z = cube->position->z;
			vp.xv.x = cube->attitude[0];
			vp.xv.y = ((PHYSICS_CUBE *)raw->physics_object)->attitude[1];
			vp.xv.z = ((PHYSICS_CUBE *)raw->physics_object)->attitude[2];
			vp.xv.w = ((PHYSICS_CUBE *)raw->physics_object)->attitude[3];
			vp.yv.x = ((PHYSICS_CUBE *)raw->physics_object)->attitude[4];
			vp.yv.y = ((PHYSICS_CUBE *)raw->physics_object)->attitude[5];
			vp.yv.z = ((PHYSICS_CUBE *)raw->physics_object)->attitude[6];
			vp.yv.w = ((PHYSICS_CUBE *)raw->physics_object)->attitude[7];
			vp.zv.x = ((PHYSICS_CUBE *)raw->physics_object)->attitude[8];
			vp.zv.y = ((PHYSICS_CUBE *)raw->physics_object)->attitude[9];
			vp.zv.z = ((PHYSICS_CUBE *)raw->physics_object)->attitude[10];
			vp.zv.w = ((PHYSICS_CUBE *)raw->physics_object)->attitude[11];
			vp.position.x = pos.x;
			vp.position.y = pos.y;
			vp.position.z = pos.z;
			vp.position.w = 1.0f;
			copy_matrix(&((OBSTACLE_ENTITY *)en->data)->viewpoint, &vp);
			((OBSTACLE_ENTITY *)en->data)->viewpoint.position = *((PHYSICS_CUBE *)raw->physics_object)->position;
			((OBSTACLE_ENTITY *)en->data)->velocity = *((PHYSICS_CUBE *)raw->physics_object)->velocity;
			object->total_interpolant = ((OBSTACLE_ENTITY *)en->data)->total_interpolant;
			object->interpolant = ((OBSTACLE_ENTITY *)en->data)->interpolant;
			object->vertex = ((OBSTACLE_ENTITY *)en->data)->current_vertex;
		}
		if (update_timer <= 0)
		{
			PHYSICS_CUBE *cube;
			unsigned char flag;

			update_timer = 5.0f;
			cube = (PHYSICS_CUBE *)raw->physics_object;
			if (cube && cube->data_18 * 10.0f / raw->nearest_sqr_range < 2.75f)
				release_physics_cube(cube);
			flag = ((OBSTACLE_ENTITY *)en->data)->collided;
			if (flag || raw->physics_object)
			{
				int valid_to_reset = 1;
				ENTITY *session = get_session_entity();
				ENTITY *car_en = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](get_session_entity(),
					LIST_TYPE_SESSION_CAR);

				while (car_en)
				{
					CAR_ENTITY *car = car_en->data;
					float initial_interpolant;
					float sqr_delta_distance;
					float car_interpolant;
					VECTOR *position;

					position = &car->viewpoint.position;
					car_interpolant = car->interpolant;
					initial_interpolant = ((OBSTACLE_ENTITY *)en->data)->start_interpolant;
					sqr_delta_distance = vector_xyz_sqr_range(&((OBSTACLE_ENTITY *)en->data)->viewpoint.position, position);
					sqr_interpolant = (car_interpolant - initial_interpolant) * do_not_use_externd_ai_track->length;
					sqr_interpolant *= sqr_interpolant;
					if ((sqr_delta_distance < sqr_interpolant ? sqr_delta_distance : sqr_interpolant) < 10000.0)
					{
						valid_to_reset = 0;
						break;
					}
					car_en = fn_get_entity_child_succ[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR);
				}
				track_object = (OBSTACLE_TRACK_OBJECT *)((OBSTACLE_ENTITY *)en->data)->track_object;
				if (valid_to_reset && track_object)
				{
					if (raw->resettable)
					{
						((OBSTACLE_ENTITY *)en->data)->collided = 0;
						reset_track_moveable_object(track_object);
						copy_matrix(&((OBSTACLE_ENTITY *)en->data)->viewpoint, &track_object->instance->vp);
						copy_matrix(&attitude, &((OBSTACLE_ENTITY *)en->data)->start_viewpoint);
						copy_matrix(&((OBSTACLE_ENTITY *)en->data)->viewpoint, &attitude);
						if (((OBSTACLE_ENTITY *)en->data)->physics_object)
							release_physics_cube((PHYSICS_CUBE *)raw->physics_object);
					}
					else
					{
						struct DATABASE_BODY *body = ((OBSTACLE_ENTITY *)en->data)->body;
						VECTOR a;
						VECTOR b;
						VECTOR c;
						int hide;

						copy_matrix(&vp, &((OBSTACLE_ENTITY *)en->data)->viewpoint);
						a.x = body->size.x;
						a.y = body->size.y;
						a.z = body->size.z;
						a.w = body->size.w;
						b.x = body->size.x;
						b.y = body->size.y;
						b.z = body->size.z;
						b.w = body->size.w;
						b.x = -body->size.x;
						c.x = body->size.x;
						c.y = body->size.y;
						c.z = body->size.z;
						c.w = body->size.w;
						c.z = -body->size.z;
						multiply_3d_matrix_vector(&a, &vp, &a);
						multiply_3d_matrix_vector(&b, &vp, &b);
						multiply_3d_matrix_vector(&c, &vp, &c);
						((OBSTACLE_OBJECT *)raw->object)->data_70_0 = 1;
						if ((float)fabs(a.y) > 0.3f)
							hide = 1;
						else if ((float)fabs(b.y) > 0.3f)
							hide = 1;
						else if ((float)fabs(c.y) > 0.3f)
							hide = 1;
						else
							hide = 0;
						release_obstacle_physics_cube(en, 1, hide);
						released = (PHYSICS_CUBE *)((OBSTACLE_ENTITY *)en->data)->physics_object;
						if (released)
						{
							release_physics_cube(released);
							((OBSTACLE_ENTITY *)en->data)->physics_object = 0;
						}
					}
				}
			}
		}
		((OBSTACLE_ENTITY *)en->data)->update_timer = update_timer;
	}
}

// FUNCTION: 0x4da3d0
void release_obstacle_physics_cube(ENTITY *en, int a, int b)
{
	OBSTACLE_OBJECT *object;
	PHYSICS_CUBE *cube;

	if (a)
		((OBSTACLE_ENTITY *)en->data)->active = 0;
	object = (OBSTACLE_OBJECT *)((OBSTACLE_ENTITY *)en->data)->object;
	if (b)
		object->data_70_0 = 0;
	cube = (PHYSICS_CUBE *)((OBSTACLE_ENTITY *)en->data)->physics_object;
	((OBSTACLE_ENTITY *)en->data)->update_timer = 0;
	if (cube)
	{
		cube->position->x = 0;
		cube->position->y = 9000.0f;
		cube->position->z = 0;
		cube->position->w = 0;
	}
}

// FUNCTION: 0x4da430
void overload_obstacle_update_functions(void)
{
	fn_update_entity[ENTITY_TYPE_OBSTACLE] = update_obstacle_entity_fn;
}
