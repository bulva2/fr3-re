/* \fr3\source\physics\phy_coll.c: collisions of the rigid bodies with the ground, each other, the track's walls and its obstacles.
   Function names are FR2's where it has them. Original range 0x501aa0-0x508671. */

#include <stddef.h>
#include <math.h>
#include <camera.h>
#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <flag582ab0.h>
#include <frametime.h>
#include <gameflow.h>
#include <gp_misc.h>
#include <linklist.h>
#include <matrix.h>
#include <netgame.h>
#include <random.h>
#include <trackdb.h>
#include <vector.h>
#include <phy_coll.h>
#include <db_track.h>
#include "../database/db_car.h"
#include "../database/surface.h"

#define LARGEST_FLOAT 3.402823466e+38f
#define NUMBER_OF_SURFACE_TEXTURES 256
#define NUMBER_OF_CUBE_POINTS 8
#define NUMBER_OF_CUBE_FACES 6
#define FIRST_BODY_POINT 4						/* the points before are a vehicle's wheels */
#define FIRST_UPPER_BODY_POINT 10
#define REPLAY_MODE_PLAYING 3
#define CONTROL_TYPE_NETWORK 3
#define CONTROL_TYPE_PLAYER 5

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define SIGN(x) ((x) >= 0 ? 1.0f : -1.0f)
#define RANDOM_NUMBER() (((game_random_number_seed = game_random_number_seed * 1103515245 + 12345) >> 16) & 0x7fff)
#define VECTOR_COPY(a, b) (a).x = (b).x, (a).y = (b).y, (a).z = (b).z, (a).w = (b).w
#define VECTOR_SET(v, x_value, y_value, z_value, w_value) (v).x = (x_value), (v).y = (y_value), (v).z = (z_value), (v).w = (w_value)
#define VECTOR_NEGATE(v) (v).x = -(v).x, (v).y = -(v).y, (v).z = -(v).z, (v).w = -(v).w
#define VECTOR_ADD(r, a, b) (r).x = (a).x + (b).x, (r).y = (a).y + (b).y, (r).z = (a).z + (b).z, (r).w = (a).w + (b).w
#define VECTOR_SUBTRACT(r, a, b) (r).x = (a).x - (b).x, (r).y = (a).y - (b).y, (r).z = (a).z - (b).z, (r).w = (a).w - (b).w
#define VECTOR_MULTIPLY(r, a, b) (r).x = (a).x * (b).x, (r).y = (a).y * (b).y, (r).z = (a).z * (b).z, (r).w = (a).w * (b).w
#define VECTOR_SCALE(r, a, s) (r).x = (a).x * (s), (r).y = (a).y * (s), (r).z = (a).z * (s), (r).w = (a).w * (s)
#define VECTOR_SCALE_ADD(r, a, s, b) (r).x = (a).x * (s) + (b).x, (r).y = (a).y * (s) + (b).y, (r).z = (a).z * (s) + (b).z, (r).w = (a).w * (s) + (b).w
#define OBJECT_3D_IDS_EQUAL(a, b) (((OBJECT_3D_ID *)&(a))->database == ((OBJECT_3D_ID *)&(b))->database && \
	((OBJECT_3D_ID *)&(a))->type == ((OBJECT_3D_ID *)&(b))->type && ((OBJECT_3D_ID *)&(a))->scene == ((OBJECT_3D_ID *)&(b))->scene && \
	((OBJECT_3D_ID *)&(a))->number == ((OBJECT_3D_ID *)&(b))->number)
#define SETUP(pair, axle) (((float *)&(pair))[axle])		/* 1: the front axle, 2: the rear one */
#define VEHICLE_DATA(rb) ((VEHICLE_BODY_DATA *)(rb)->body_data)
#define CUBE_DATA(rb) ((BODY_DATA *)(rb)->body_data)
#define RB_DATA_PTR(id) ((id) > -1 ? &car_states[id] : NULL)

/* What the bodies need to know besides their physics, one for every body; known members only. */
typedef struct
{
	VECTOR slip_stream_wind;
	VECTOR collision_spheres[MAX_NUMBER_OF_COLLISION_SPHERES];		/* in the world, w is the radius */
	RIGID_BODY *rb;
	char data_1f4[0x2c];
	int object_id;
	char data_224[0x4];
	float interpolant;
	char data_22c[0x64];
	DATABASE_CAR *car;
	char data_294[0xc];
	DATABASE_BODY *body;
	char data_2a4[0x8];
	struct DATABASE_MATERIAL_STRUCT *material;
	DATABASE_TYRE *tyres[NUMBER_OF_WHEELS];
	PHYSICS_POINT_MASS *point_mass_list;
	COLLISION_SPHERE *collision_sphere_list;
	int collision_spheres_valid;
	int data_2cc;
	int wall_collision;
	int car_collision;
	int ground_collision;
	char data_2dc[0x18];
	float collision_timer;						/* until the next sound */
	char data_2f8[0x24];
} CAR_STATE;

struct DATABASE_MATERIAL_STRUCT
{
	char name[DATABASE_NAME_LENGTH];
	unsigned char sparkable;
	unsigned char moveable;
};

/* a piece of the track's wall */
struct TRACK_BOUNDARY_LINE
{
	object_3d_id_number id;
	float x;
	float z;
	float direction_x;
	float direction_z;
	float length;
	float one_over_length;
};

typedef struct
{
	VECTOR data_0;
	VECTOR direction;
	VECTOR normal;
	VECTOR start;
	VECTOR end;
	VECTOR data_50[4];
	float length;
	float one_over_length;
} COLLISION_LINE;

/* the instance of a car's model */
typedef struct
{
	char data_0[0x10];
	VIEWPOINT vp;
} CAR_INSTANCE;

typedef struct
{
	int id;
	int type;
} TEXTURE_SURFACE;

extern CAR_STATE car_states[];
extern float rigid_body_delta_time;							/* the physics time step */
extern float one_over_rigid_body_delta_time;							/* 1 / the time step */

extern SURFACE_STRUCT *get_current_track_surface_info_data(void);
extern int get_number_of_track_surfaces(void);
extern TEXTURE_SURFACE *get_database_track_texture_surface_data(int index);
extern unsigned int get_3d_ground_last_elevation_system_texture(void *terrain_cache);
extern int get_3d_ground_elevation(VECTOR position, float *top, float *height, VECTOR *normal, void *terrain_cache);
extern int infinite_line_line_2d_intercept(VECTOR start1, VECTOR end1, VECTOR start2, VECTOR end2, VECTOR *intersection, float *distance1, float *distance2);
extern void vector_xyz_cross_product_function(VECTOR *result, VECTOR *a, VECTOR *b);
extern void vector_xyz_normalise_given_magnitude_function(VECTOR *result, VECTOR *v, float length);
extern void vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *v);
extern float vector_xyz_sqr_range(VECTOR *a, VECTOR *b);
extern float vector_xz_dot_product_function(VECTOR *a, VECTOR *b);
extern float get_object_3d_radius(int scene_id);
extern void release_obstacle_physics_cube(ENTITY *en, int a, int b);
extern ENTITY *get_sector_from_interpolant(float interpolant, int offset);
extern void *get_network_race_session(void);
extern int get_network_session_criteria(void *session, int index);
extern int get_replay_mode(void);
extern void *start_vibration(int controller, int type, unsigned char looping);
extern void play_any_sound(int type, VECTOR *position, VECTOR *velocity, float volume);
extern void add_sparks(VECTOR *position, VECTOR *normal, VECTOR *velocity, VECTOR *ground, float unused);
extern RIGID_BODY *get_physics_cube(RIGID_BODY *current);

/* physics.c */
extern void initialise_rigid_body(RIGID_BODY *rb, ENTITY *en, int object_id, int inertial_mass_type, struct DATABASE_MATERIAL_STRUCT *material);
extern void add_dynamic_force(VECTOR *point, VECTOR *direction, float force, int flags, RIGID_BODY *rb);
extern void calculate_friction(RIGID_BODY *rb, COLLISION_POINT *collision_point);
extern int get_physics_system_state(void);
extern void set_rigid_body_active(RIGID_BODY *rb, int active);
extern LINKED_LIST *get_rigid_body_list(int list);

void collision_check_sphere_with_ground(RIGID_BODY *rb, float delta_time);
void collision_check_cube_with_ground(RIGID_BODY *rb, float delta_time);
void collision_check_vehicle_with_ground(RIGID_BODY *rb, float delta_time);
void resolve_ground_collision(RIGID_BODY *rb, COLLISION_POINT *collision_point, VECTOR *world_collision_point);
void resolve_vehicle_ground_collision(RIGID_BODY *rb, COLLISION_POINT *collision_point, VECTOR *world_collision_point);
void physics_collision_impulse(RIGID_BODY *rb, VECTOR *impulse_force, VECTOR *point_relative_to_rb);
void physics_vehicle_collision_impulse(RIGID_BODY *rb, VECTOR *impulse_force, VECTOR *point_relative_to_rb);
void collide_rigid_bodies(RIGID_BODY *rb1, RIGID_BODY *rb2, VECTOR *entry_point, VECTOR *normal, float penetration_depth,
	int collision_flag, float delta_time);
int get_3d_sphere_sphere_intersection(COLLISION_SPHERE *sphere1, COLLISION_SPHERE *sphere2, VECTOR *entry_point, VECTOR *normal,
	float *penetration_depth);
void rewind_rigid_body_rigid_body_collision(RIGID_BODY *rb1, RIGID_BODY *rb2, VECTOR *position, float penetration_depth,
	VECTOR *entry_point, VECTOR *collision_normal);
void resolve_rigid_body_rigid_body_collision(RIGID_BODY *rb1, RIGID_BODY *rb2, VECTOR *position, VECTOR *entry_point,
	VECTOR *collision_normal, float delta_time);
void collide_rigid_body_with_wall(RIGID_BODY *rb, VECTOR *collision_point, VECTOR *collision_normal, VECTOR *sphere_position,
	float sphere_radius, COLLISION_LINE *line, float delta_time);
int line_sphere_collision_check(COLLISION_LINE *line, VECTOR *sphere_position, float sphere_radius, VECTOR *collision_point,
	VECTOR *collision_normal);
void resolve_line_rigid_body_collision(COLLISION_LINE *line, RIGID_BODY *rb, VECTOR *entry_point, VECTOR *normal, float delta_time);
void collide_rigid_body_with_obstacle(RIGID_BODY *rb, RIGID_BODY **obstacle_rb, VECTOR *entry_point, VECTOR *normal,
	COLLISION_SPHERE *sphere, float sphere_radius, float penetration_depth, int *cube_created, ENTITY *obstacle_en, float delta_time);
void calculate_terrain_elevation(RIGID_BODY *rb, COLLISION_POINT *collision_point, VECTOR *world_point, VECTOR *elevation_point,
	VECTOR *normal, float delta_time);
void calculate_terrain_look_ahead(RIGID_BODY *rb, COLLISION_POINT *collision_point, VECTOR *world_point, VECTOR *point_velocity,
	VECTOR *look_ahead_point, VECTOR *look_ahead_normal, VECTOR *look_behind_point, VECTOR *look_behind_normal, float scale);
float get_terrain_elevation_bump(COLLISION_POINT *collision_point);
void calculate_collision_spheres(CAR_STATE *rb_data, VIEWPOINT *attitude, VECTOR *position);
void physics_set_collision_type(RIGID_BODY *rb, VECTOR *centre_position, VECTOR *collision_point, float object_radius,
	float dot_product, int start_type);
void play_rigid_body_collision_effects(RIGID_BODY *rb1, RIGID_BODY *rb2, VECTOR entry_point, VECTOR normal);
void play_wall_collision_effects(RIGID_BODY *rb, VECTOR collision_point, VECTOR normal, int boundary_type);
void start_car_collision_vibration(RIGID_BODY *other_rb, RIGID_BODY *rb, float force);

float physics_look_ahead_time = 0.125f;
float number_of_terrain_checks = 0;
float maximum_number_of_terrain_checks = 0;
float average_number_of_terrain_checks = 0;
float number_of_terrain_check_frames = 0;
int do_terrain_smoothing = 1;
int do_surface_types = 1;
/* how much of a collision's force and of its distance from the centre reaches a vehicle: x, y, z */
float physics_player_spinability_factor[3] = { 0.8f, 0.2f, 1.0f };
float physics_spinability_factor[3] = { 0.3f, 0.2f, 0.2f };
float physics_wall_spinability_factor[3] = { 0.0f, 0.5f, 0.1f };
float physics_wall_rear_spinability_factor = 0.5f;
float physics_wall_friction_min_scaling_factor = 40.0f;
float physics_wall_friction_max_scaling_factor = 1000.0f;
float physics_max_wall_collision_force = 50000.0f;
float physics_max_car_collision_force = 40000.0f;
int cube_face_points[NUMBER_OF_CUBE_FACES][4] =
{
	{ 0, 1, 4, 5 },
	{ 0, 1, 2, 3 },
	{ 2, 3, 6, 7 },
	{ 4, 5, 6, 7 },
	{ 0, 2, 4, 6 },
	{ 1, 3, 5, 7 }
};
int cube_opposite_faces[NUMBER_OF_CUBE_FACES] = { 2, 3, 0, 1, 5, 4 };
int cube_point_faces[NUMBER_OF_CUBE_POINTS][3] =
{
	{ 0, 1, 4 },
	{ 0, 1, 5 },
	{ 1, 2, 4 },
	{ 1, 2, 5 },
	{ 0, 3, 4 },
	{ 0, 3, 5 },
	{ 2, 3, 4 },
	{ 2, 3, 5 }
};
float physics_coefficient_of_restitution1 = 0.05f;
float physics_coefficient_of_restitution2 = 0.05f;

int texture_surface_types[NUMBER_OF_SURFACE_TEXTURES];		/* the surface type of each texture */

// FUNCTION: 0x501aa0
void initialise_physics_collision_system(void)
{
	reset_log_file("logfile\\friction.log");
	number_of_terrain_checks = 0;
	maximum_number_of_terrain_checks = 0;
	average_number_of_terrain_checks = 0;
	number_of_terrain_check_frames = 0;
}

// FUNCTION: 0x501ad0
void deinitialise_physics_collision_system(void)
{
}

/* Every texture gets the track's own surface type, then those with one of their own. */
// FUNCTION: 0x501ae0
void initialise_ground_surface_types(void)
{
	SURFACE_STRUCT *surface = get_current_track_surface_info_data();
	int loop;

	for (loop = 0; loop < NUMBER_OF_SURFACE_TEXTURES; loop++)
		texture_surface_types[loop] = surface->type;
	if (do_surface_types)
	{
		int number_of_surfaces = get_number_of_track_surfaces();

		for (loop = 0; loop < number_of_surfaces; loop++)
		{
			TEXTURE_SURFACE *texture_surface = get_database_track_texture_surface_data(loop);

			texture_surface_types[texture_surface->id] = get_database_track_surface_info_data(texture_surface->type)->type;
		}
	}
}

// FUNCTION: 0x501b60
void collision_check_with_ground(RIGID_BODY *rb, float delta_time)
{
	switch (rb->type)
	{
		case RIGID_BODY_TYPE_1:
		case RIGID_BODY_TYPE_CUBE:
		case RIGID_BODY_TYPE_3:
			collision_check_cube_with_ground(rb, delta_time);
			break;
		case RIGID_BODY_TYPE_SPHERE:
			collision_check_sphere_with_ground(rb, delta_time);
			break;
		case RIGID_BODY_TYPE_VEHICLE:
			collision_check_vehicle_with_ground(rb, delta_time);
			break;
		default:
#line 385 "\fr3\source\physics\phy_coll.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown physics type %d", rb->type);
			break;
	}
}

// FUNCTION: 0x501be0
void collision_check_sphere_with_ground(RIGID_BODY *rb, float delta_time)
{
	int lowest_index = 0;
	float greatest_penetration = LARGEST_FLOAT;
	VECTOR world_point;
	int loop;
	float sphere_penetration_depth;
	unsigned char collision_flags[NUMBER_OF_COLLISION_POINTS];

	rb->collided_count = 0;
	for (loop = 0; loop < NUMBER_OF_COLLISION_POINTS; loop++)
		collision_flags[loop] = 0;
	for (loop = 0; loop < rb->number_of_collision_points; loop++)
	{
		VECTOR_ADD(world_point, *rb->position, rb->collision_points[loop].world_position);
		rb->collision_points[loop].terrain_elevation_point.x = world_point.x;
		rb->collision_points[loop].terrain_elevation_point.z = world_point.z;
		sphere_penetration_depth = world_point.y - rb->collision_points[loop].terrain_elevation_point.y;
		collision_flags[loop] = 0;
		if (sphere_penetration_depth <= 0.02f)
		{
			/* never true: the original tests the depth a second time (0x501d36) and has this branch too */
			if (sphere_penetration_depth > 0.02f)
				collision_flags[loop] = 0;
			else
			{
				collision_flags[loop] = 1;
				rb->collided_count++;
				if (sphere_penetration_depth < greatest_penetration)
				{
					greatest_penetration = sphere_penetration_depth;
					lowest_index = loop;
				}
			}
		}
	}
	if (rb->collided_count > 0)
		VECTOR_SCALE_ADD(*rb->position, rb->collision_points[lowest_index].terrain_normal, -greatest_penetration, *rb->position);
	for (loop = 0; loop < rb->number_of_collision_points; loop++)
		rb->collision_points[loop].terrain_collision = 0;
	for (loop = 0; loop < rb->number_of_collision_points; loop++)
	{
		if (collision_flags[loop])
			resolve_ground_collision(rb, &rb->collision_points[loop], &rb->collision_points[loop].world_position);
	}
}

/* The four points of the face that lies on the ground stand for the others, which aren't checked. */
// FUNCTION: 0x501dc0
void pre_check_cube_with_ground(RIGID_BODY *rb, float delta_time)
{
	int loop;

	for (loop = 0; loop < rb->number_of_collision_points; loop++)
		rb->collision_points[loop].do_terrain_check = 1;
	if (rb->collided_count >= 1)
	{
		int points_on_ground[NUMBER_OF_CUBE_FACES];
		float half_size;
		float smallest_size;
		float z_size;
		float y_size;
		float x_size;

		x_size = rb->x_max - rb->x_min;
		y_size = rb->y_max - rb->y_min;
		smallest_size = MIN(x_size, y_size);
		z_size = rb->z_max - rb->z_min;
		smallest_size = MIN(z_size, smallest_size);
		half_size = smallest_size * 0.5f;
		points_on_ground[0] = 0;
		points_on_ground[1] = 0;
		points_on_ground[2] = 0;
		points_on_ground[3] = 0;
		points_on_ground[4] = 0;
		points_on_ground[5] = 0;
		for (loop = 0; loop < NUMBER_OF_CUBE_POINTS; loop++)
		{
			float height = CUBE_DATA(rb)->position_cm.y + rb->collision_points[loop].world_position.y -
				rb->collision_points[loop].terrain_elevation_point.y;

			if (rb->collision_points[loop].terrain_collision || (smallest_size > 0.1f && height < half_size))
			{
				points_on_ground[cube_point_faces[loop][0]]++;
				points_on_ground[cube_point_faces[loop][1]]++;
				points_on_ground[cube_point_faces[loop][2]]++;
			}
		}
		for (loop = 0; loop < NUMBER_OF_CUBE_FACES; loop++)
		{
			if (points_on_ground[loop] >= 3)
			{
				int point;

				for (point = 0; point < 4; point++)
					rb->collision_points[cube_face_points[cube_opposite_faces[loop]][point]].do_terrain_check = 0;
				break;
			}
		}
	}
	for (loop = 0; loop < rb->number_of_collision_points; loop++)
	{
		if (rb->collision_points[loop].do_terrain_check)
		{
			VECTOR world_point;
			VECTOR normal;
			VECTOR elevation_point;

			VECTOR_ADD(world_point, CUBE_DATA(rb)->position_cm, rb->collision_points[loop].world_position);
			calculate_terrain_elevation(rb, &rb->collision_points[loop], &world_point, &elevation_point, &normal, delta_time);
			VECTOR_COPY(rb->collision_points[loop].terrain_elevation_point, elevation_point);
			VECTOR_COPY(rb->collision_points[loop].terrain_normal, normal);
		}
	}
}

/* The upper points of the body are only checked when the car stands steeper than the ground below. */
// FUNCTION: 0x5020a0
void pre_check_vehicle_with_ground(RIGID_BODY *rb, float delta_time)
{
	float speed = ((CAR_ENTITY *)rb->en->data)->speed;
	int loop;
	VECTOR normal;
	VECTOR elevation_point;
	VECTOR world_point;

	for (loop = 0; loop < rb->number_of_collision_points; loop++)
	{
		int check = 0;

		if (loop >= FIRST_UPPER_BODY_POINT)
		{
			if (vector_xyz_dot_product_function(&VEHICLE_DATA(rb)->attitude[0].yv,
				&rb->collision_points[loop - FIRST_UPPER_BODY_POINT].terrain_normal) > 0.92f)
				rb->collision_points[loop].do_terrain_check = 0;
			else
				check = 1;
		}
		if (loop > 5 && loop < 8)
		{
			if (speed > 25.0f)
				rb->collision_points[loop].do_terrain_check = 0;
			else
				check = 1;
		}
		if (check && !rb->collision_points[loop].do_terrain_check)
		{
			float height;
			float top;

			rb->collision_points[loop].do_terrain_check = 1;
			rb->collision_points[loop].terrain_gap = 0.5f;
			rb->collision_points[loop].one_over_terrain_gap = 1.0f / rb->collision_points[loop].terrain_gap;
			rb->collision_points[loop].terrain_t_value = 0.25f;
			VECTOR_COPY(rb->collision_points[loop].terrain_look_ahead_point, rb->collision_points[loop].world_position);
			VECTOR_ADD(rb->collision_points[loop].terrain_look_ahead_point, rb->collision_points[loop].terrain_look_ahead_point,
				VEHICLE_DATA(rb)->position_cm[0]);
			VECTOR_SCALE_ADD(rb->collision_points[loop].terrain_look_ahead_point, VEHICLE_DATA(rb)->attitude[0].zv, 0.25f,
				rb->collision_points[loop].terrain_look_ahead_point);
			VECTOR_SCALE_ADD(rb->collision_points[loop].terrain_look_behind_point, VEHICLE_DATA(rb)->attitude[0].zv, -0.25f,
				rb->collision_points[loop].terrain_look_ahead_point);
			top = rb->collision_points[loop].world_position.y + 1.0f + 10.0f;
			number_of_terrain_checks += 1.0f;
			if (get_3d_ground_elevation(rb->collision_points[loop].terrain_look_ahead_point, &top, &height,
				&rb->collision_points[loop].terrain_look_ahead_normal, rb->collision_points[loop].terrain_cache))
			{
				rb->collision_points[loop].terrain_look_ahead_point.y = height;
				rb->collision_points[loop].terrain_look_behind_point.y = height;
				VECTOR_COPY(rb->collision_points[loop].terrain_look_behind_normal, rb->collision_points[loop].terrain_look_ahead_normal);
			}
			else
			{
				rb->collision_points[loop].terrain_look_ahead_point.y = VEHICLE_DATA(rb)->position_cm[0].y;
				rb->collision_points[loop].terrain_look_behind_point.y = VEHICLE_DATA(rb)->position_cm[0].y;
				VECTOR_SET(rb->collision_points[loop].terrain_look_ahead_normal, 0.0f, 1.0f, 0.0f, 0.0f);
				VECTOR_SET(rb->collision_points[loop].terrain_look_behind_normal, 0.0f, 1.0f, 0.0f, 0.0f);
				if (rb->en->type == ENTITY_TYPE_OBSTACLE)
					release_obstacle_physics_cube(rb->en, 0, 1);
				rb->collision_points[loop].do_terrain_check = 0;
			}
		}
		if (rb->collision_points[loop].do_terrain_check)
		{
			VECTOR_ADD(world_point, VEHICLE_DATA(rb)->position_cm[0], rb->collision_points[loop].world_position);
			calculate_terrain_elevation(rb, &rb->collision_points[loop], &world_point, &elevation_point, &normal, delta_time);
			VECTOR_COPY(rb->collision_points[loop].terrain_elevation_point, elevation_point);
			VECTOR_COPY(rb->collision_points[loop].terrain_normal, normal);
		}
		else
			rb->collision_points[loop].terrain_collision = 0;
	}
}

// FUNCTION: 0x502640
void collision_check_cube_with_ground(RIGID_BODY *rb, float delta_time)
{
	int loop;
	int lowest_index = 0;
	float greatest_penetration = LARGEST_FLOAT;
	unsigned char collision_flags[NUMBER_OF_COLLISION_POINTS];
	rb->collided_count = 0;
	for (loop = 0; loop < rb->number_of_collision_points; loop++)
	{
		rb->collision_points[loop].terrain_collision = 0;
		collision_flags[loop] = 0;
		if (rb->collision_points[loop].do_terrain_check)
		{
			VECTOR penetration_vector;
			VECTOR world_point;
			float penetration_dot;

			VECTOR_ADD(world_point, CUBE_DATA(rb)->position_cm, rb->collision_points[loop].world_position);
			VECTOR_SUBTRACT(penetration_vector, world_point, rb->collision_points[loop].terrain_elevation_point);
			penetration_dot = vector_xyz_dot_product_function(&penetration_vector, &rb->collision_points[loop].terrain_normal);
			if (penetration_dot < 0)
			{
				if (penetration_dot < greatest_penetration)
				{
					greatest_penetration = penetration_dot;
					lowest_index = loop;
				}
				rb->collided_count++;
				collision_flags[loop] = 1;
			}
		}
	}
	if (rb->collided_count > 0)
		VECTOR_SCALE_ADD(CUBE_DATA(rb)->position_cm, rb->collision_points[lowest_index].terrain_normal, -greatest_penetration,
			CUBE_DATA(rb)->position_cm);
	for (loop = 0; loop < rb->number_of_collision_points; loop++)
	{
		if (collision_flags[loop])
		{
			float dot;
			VECTOR relative_point;
			VECTOR cross_result;
			VECTOR point_velocity;

			resolve_ground_collision(rb, &rb->collision_points[loop], &rb->collision_points[loop].world_position);
			VECTOR_SUBTRACT(relative_point, rb->collision_points[loop].world_position, rb->world_centre_of_gravity);
			vector_xyz_cross_product_function(&cross_result, &relative_point, &rb->world_angular_velocity_zero_depth);
			VECTOR_ADD(point_velocity, CUBE_DATA(rb)->velocity_cm, cross_result);
			dot = vector_xyz_dot_product_function(&point_velocity, &rb->collision_points[loop].terrain_normal);
			VECTOR_SCALE_ADD(point_velocity, rb->collision_points[loop].terrain_normal, -dot, point_velocity);
			VECTOR_SCALE(point_velocity, point_velocity, -rb->collision_points[loop].friction_coe);
			add_dynamic_force(&rb->collision_points[loop].world_position, &point_velocity, one_over_rigid_body_delta_time * 0.25f * rb->mass,
				FORCE_TYPE_COLLISION, rb);
			rb->collision_points[loop].terrain_collision = collision_flags[loop];
		}
	}
}

// FUNCTION: 0x5029d0
void collision_check_vehicle_with_ground(RIGID_BODY *rb, float delta_time)
{
	float penetration_dot;
	int lowest_index;
	float greatest_penetration;
	int depth_loop;
	VECTOR penetration_vector;
	CAR_STATE *rb_data;
	float wheel_penetration_min;
	float min_extension;
	int axle_index;
	VECTOR world_point;
	float max_extension;
	DATABASE_SETUP *car_setup_data;
	int loop;
	DATABASE_TYRE *tyre_data = NULL;				/* source uncertain: never read, but the stack slots need it */
	float biggest_wheel_penetration;
	float wheel_penetration;
	VECTOR relative_point;
	VECTOR local_normal;
	int body_collided;
	float spring_velocity;
	unsigned char collision_flags[NUMBER_OF_COLLISION_POINTS];

	for (loop = 0; loop < NUMBER_OF_COLLISION_POINTS; loop++)
		collision_flags[loop] = 0;
	rb_data = RB_DATA_PTR(rb->id);
	rb->collided_count = 0;
	lowest_index = 0;
	biggest_wheel_penetration = 0;
	greatest_penetration = LARGEST_FLOAT;
	body_collided = 0;
	for (loop = FIRST_BODY_POINT; loop <= NUMBER_OF_COLLISION_POINTS - 1; loop++)
	{
		rb->collision_points[loop].terrain_collision = 0;
		collision_flags[loop] = 0;
		if (rb->collision_points[loop].do_terrain_check)
		{
			VECTOR_ADD(world_point, VEHICLE_DATA(rb)->position_cm[0], rb->collision_points[loop].world_position);
			VECTOR_SUBTRACT(penetration_vector, world_point, rb->collision_points[loop].terrain_elevation_point);
			penetration_dot = vector_xyz_dot_product_function(&penetration_vector, &rb->collision_points[loop].terrain_normal);
			if (penetration_dot < 0)
			{
				if (penetration_dot < greatest_penetration)
				{
					greatest_penetration = penetration_dot;
					lowest_index = loop;
				}
				rb->collided_count++;
				collision_flags[loop] = 1;
				body_collided = 1;
			}
		}
	}
	if (rb->collided_count > 0)
		VECTOR_SCALE_ADD(VEHICLE_DATA(rb)->position_cm[0], rb->collision_points[lowest_index].terrain_normal, -greatest_penetration,
			VEHICLE_DATA(rb)->position_cm[0]);
	for (loop = 0; loop < NUMBER_OF_WHEELS; loop++)
	{
		tyre_data = rb_data->tyres[loop];
		rb->collision_points[loop].terrain_collision = 0;
		VECTOR_SET(rb->collision_points[loop].wheel_data->raw_applied_force, 0, 0, 0, 0);
		VECTOR_ADD(world_point, VEHICLE_DATA(rb)->position_cm[0], rb->collision_points[loop].world_position);
		VECTOR_SUBTRACT(penetration_vector, world_point, rb->collision_points[loop].terrain_elevation_point);
		penetration_dot = vector_xyz_dot_product_function(&penetration_vector, &rb->collision_points[loop].terrain_normal);
		if (penetration_dot <= tyre_data->tyre_grip_depth)
		{
			rb->collided_count++;
			collision_flags[loop] = 1;
		}
		else
			collision_flags[loop] = 0;
	}
	if (body_collided)
	{
		for (loop = FIRST_BODY_POINT; loop <= NUMBER_OF_COLLISION_POINTS - 1; loop++)
		{
			VECTOR point_velocity;
			VECTOR cross_result;
			float dot;

			if (collision_flags[loop])
			{
				resolve_vehicle_ground_collision(rb, &rb->collision_points[loop], &rb->collision_points[loop].world_position);
				if (rb->collision_points[loop].friction_coe > 0)
				{
					vector_xyz_cross_product_function(&cross_result, &rb->collision_points[loop].world_position,
						&rb->world_angular_velocity_zero_depth);
					VECTOR_ADD(point_velocity, VEHICLE_DATA(rb)->velocity_cm[0], cross_result);
					dot = vector_xyz_dot_product_function(&point_velocity, &rb->collision_points[loop].terrain_normal);
					VECTOR_SCALE_ADD(point_velocity, rb->collision_points[loop].terrain_normal, -dot, point_velocity);
					VECTOR_SCALE(point_velocity, point_velocity, -rb->collision_points[loop].friction_coe);
					add_dynamic_force(&rb->collision_points[loop].world_position, &point_velocity, one_over_rigid_body_delta_time * rb->mass,
						FORCE_TYPE_VEHICLE_COLLISION, rb);
					rb->collision_points[loop].terrain_collision = collision_flags[loop];
					if (get_physics_system_state() != 5)
						rb_data->ground_collision = 1;
				}
			}
		}
	}
	for (loop = 0; loop < NUMBER_OF_WHEELS; loop++)
	{
		VECTOR point_velocity;
		VECTOR cross_result;
		float body_penetration;
		float wheel_penetration_max;

		if (collision_flags[loop])
		{
			tyre_data = rb_data->tyres[loop];
			VECTOR_ADD(world_point, VEHICLE_DATA(rb)->position_cm[0], rb->collision_points[loop].world_position);
			VECTOR_SUBTRACT(penetration_vector, rb->collision_points[loop].terrain_elevation_point, world_point);
			penetration_dot = vector_xyz_dot_product_function(&penetration_vector, &rb->collision_points[loop].terrain_normal);
			multiply_3d_transpose_matrix_vector(&local_normal, &VEHICLE_DATA(rb)->attitude[0], &rb->collision_points[loop].terrain_normal);
			penetration_dot *= 1.0f - (float)fabs(local_normal.x);
			wheel_penetration = penetration_dot;
			if (penetration_dot > 0)
			{
				axle_index = loop < 2 ? 1 : 2;
				car_setup_data = ((DATABASE_CAR *)((CAR_ENTITY *)rb->en->data)->car_data)->setup;
				VECTOR_SUBTRACT(relative_point, rb->collision_points[loop].world_position, rb->world_centre_of_gravity);
				vector_xyz_cross_product_function(&cross_result, &relative_point, &rb->world_angular_velocity_zero_depth);
				VECTOR_ADD(point_velocity, VEHICLE_DATA(rb)->velocity_cm[0], cross_result);
				spring_velocity = penetration_dot * one_over_rigid_body_delta_time - vector_xyz_dot_product_function(&rb->attitude->yv, &point_velocity);
				min_extension = SETUP(car_setup_data->suspension_min_extension, axle_index) + 2.0f * tyre_data->radius;
				max_extension = SETUP(car_setup_data->suspension_max_extension, axle_index) + 2.0f * tyre_data->radius;
				wheel_penetration_max = min_extension + rb->collision_points[loop].wheel_data->spring_extension[0];
				wheel_penetration_min = max_extension - rb->collision_points[loop].wheel_data->spring_extension[0];
				wheel_penetration = CLAMP(penetration_dot, wheel_penetration_min, wheel_penetration_max);
				for (depth_loop = 0; depth_loop < NUMBER_OF_DEPTHS; depth_loop++)
				{
					rb->collision_points[loop].position[depth_loop].y += penetration_dot;
					rb->collision_points[loop].wheel_data->spring_velocity[depth_loop] = MAX(spring_velocity,
						rb->collision_points[loop].wheel_data->spring_velocity[depth_loop]);
					rb->collision_points[loop].wheel_data->spring_acceleration[depth_loop] = 0;
					rb->collision_points[loop].wheel_data->spring_damping[depth_loop] =
						SETUP(car_setup_data->suspension_damping, axle_index) *
						rb->collision_points[loop].wheel_data->spring_velocity[depth_loop];
					rb->collision_points[loop].wheel_data->spring_tension[depth_loop] =
						-((rb->collision_points[loop].wheel_data->spring_extension[depth_loop] + penetration_dot) *
						SETUP(car_setup_data->suspension_moe, axle_index)) *
						SETUP(car_setup_data->suspension_natural_length_reciprocal, axle_index);
				}
			}
			body_penetration = penetration_dot - wheel_penetration;
			if (body_penetration > 0 && body_penetration > biggest_wheel_penetration)
				biggest_wheel_penetration = body_penetration;
			calculate_friction(rb, &rb->collision_points[loop]);
			rb->collision_points[loop].terrain_collision = collision_flags[loop];
		}
		else
		{
			rb->collision_points[loop].wheel_data->friction_max = 0;
			rb->collision_points[loop].wheel_data->slip_ratio = 0;
			rb->collision_points[loop].wheel_data->slip_angle = 1.0f;
			rb->collision_points[loop].wheel_data->raw_slip_angle = 1.0f;
			rb->collision_points[loop].wheel_data->lateral_wheel_slip_angle = 1.0f;
			rb->collision_points[loop].wheel_data->longitudinal_wheel_slip_ratio = 1.0f;
			rb->collision_points[loop].wheel_data->friction_value = 0;
			VECTOR_SET(rb->collision_points[loop].wheel_data->actual_applied_force, 0, 0, 0, 0);
		}
	}
}

// FUNCTION: 0x5034c0
void resolve_ground_collision(RIGID_BODY *rb, COLLISION_POINT *collision_point, VECTOR *world_collision_point)
{
	VECTOR cross_result;
	VECTOR relative_point;
	VECTOR point_velocity;
	float impulse_numerator;
	VECTOR inertia_result;
	float dot;
	float impulse_magnitude;
	VECTOR impulse_force;
	float impulse_denominator;
	float value;

	VECTOR_SUBTRACT(relative_point, *world_collision_point, rb->world_centre_of_gravity);
	vector_xyz_cross_product_function(&cross_result, &relative_point, &rb->world_angular_velocity_zero_depth);
	VECTOR_ADD(point_velocity, CUBE_DATA(rb)->velocity_cm, cross_result);
	value = vector_xyz_dot_product_function(&point_velocity, &collision_point->terrain_normal);
	if (value > 0)
		return;
	impulse_numerator = -(1.0f + collision_point->coefficient_of_restitution) * value;
	vector_xyz_cross_product_function(&cross_result, &relative_point, &collision_point->terrain_normal);
	multiply_3d_matrix_vector(&inertia_result, &CUBE_DATA(rb)->inverse_world_inertia_tensor, &cross_result);
	vector_xyz_cross_product_function(&cross_result, &inertia_result, &relative_point);
	dot = vector_xyz_dot_product_function(&cross_result, &collision_point->terrain_normal);
	impulse_denominator = rb->inverse_mass + dot;
	impulse_magnitude = impulse_numerator / impulse_denominator;
	VECTOR_SCALE(impulse_force, collision_point->terrain_normal, impulse_magnitude);
	physics_collision_impulse(rb, &impulse_force, &relative_point);
	dot = vector_xyz_dot_product_function(&CUBE_DATA(rb)->acceleration_cm, &collision_point->terrain_normal);
	if (dot < 0)
		VECTOR_SCALE_ADD(CUBE_DATA(rb)->acceleration_cm, collision_point->terrain_normal, -dot, CUBE_DATA(rb)->acceleration_cm);
}

// FUNCTION: 0x503670
void resolve_vehicle_ground_collision(RIGID_BODY *rb, COLLISION_POINT *collision_point, VECTOR *world_collision_point)
{
	VECTOR cross_result;
	VECTOR relative_point;
	VECTOR point_velocity;
	float impulse_numerator;
	VECTOR inertia_result;
	float dot;
	float impulse_magnitude;
	VECTOR impulse_force;
	float impulse_denominator;
	float value;

	VECTOR_SUBTRACT(relative_point, *world_collision_point, rb->world_centre_of_gravity);
	vector_xyz_cross_product_function(&cross_result, &relative_point, &rb->world_angular_velocity_zero_depth);
	VECTOR_ADD(point_velocity, VEHICLE_DATA(rb)->velocity_cm[0], cross_result);
	value = vector_xyz_dot_product_function(&point_velocity, &collision_point->terrain_normal);
	if (value > 0)
		return;
	impulse_numerator = -(1.0f + collision_point->coefficient_of_restitution) * value;
	vector_xyz_cross_product_function(&cross_result, &relative_point, &collision_point->terrain_normal);
	multiply_3d_matrix_vector(&inertia_result, &VEHICLE_DATA(rb)->inverse_world_inertia_tensor[0], &cross_result);
	vector_xyz_cross_product_function(&cross_result, &inertia_result, &relative_point);
	dot = vector_xyz_dot_product_function(&cross_result, &collision_point->terrain_normal);
	impulse_denominator = rb->inverse_mass + dot;
	impulse_magnitude = impulse_numerator / impulse_denominator;
	VECTOR_SCALE(impulse_force, collision_point->terrain_normal, impulse_magnitude);
	physics_vehicle_collision_impulse(rb, &impulse_force, &relative_point);
	dot = vector_xyz_dot_product_function(&VEHICLE_DATA(rb)->acceleration_cm[0], &collision_point->terrain_normal);
	if (dot < 0)
		VECTOR_SCALE_ADD(VEHICLE_DATA(rb)->acceleration_cm[0], collision_point->terrain_normal, -dot,
			VEHICLE_DATA(rb)->acceleration_cm[0]);
}

// FUNCTION: 0x503820
void physics_collision_impulse(RIGID_BODY *rb, VECTOR *impulse_force, VECTOR *point_relative_to_rb)
{
	VECTOR cross_result;
	VECTOR local_result;

	VECTOR_SCALE_ADD(CUBE_DATA(rb)->velocity_cm, *impulse_force, rb->inverse_mass, CUBE_DATA(rb)->velocity_cm);
	vector_xyz_cross_product_function(&cross_result, impulse_force, point_relative_to_rb);
	multiply_3d_transpose_matrix_vector(&local_result, &CUBE_DATA(rb)->attitude, &cross_result);
	VECTOR_ADD(CUBE_DATA(rb)->angular_momentum, CUBE_DATA(rb)->angular_momentum, local_result);
	multiply_3d_matrix_vector(&CUBE_DATA(rb)->angular_velocity, &CUBE_DATA(rb)->inverse_world_inertia_tensor,
		&CUBE_DATA(rb)->angular_momentum);
}

// FUNCTION: 0x503900
void physics_vehicle_collision_impulse(RIGID_BODY *rb, VECTOR *impulse_force, VECTOR *point_relative_to_rb)
{
	VECTOR cross_result;
	VECTOR local_result;

	VECTOR_SCALE_ADD(VEHICLE_DATA(rb)->velocity_cm[0], *impulse_force, rb->inverse_mass, VEHICLE_DATA(rb)->velocity_cm[0]);
	vector_xyz_cross_product_function(&cross_result, impulse_force, point_relative_to_rb);
	multiply_3d_transpose_matrix_vector(&local_result, &VEHICLE_DATA(rb)->attitude[0], &cross_result);
	VECTOR_ADD(VEHICLE_DATA(rb)->angular_momentum[0], VEHICLE_DATA(rb)->angular_momentum[0], local_result);
	multiply_3d_matrix_vector(&VEHICLE_DATA(rb)->angular_velocity[0], &VEHICLE_DATA(rb)->inverse_world_inertia_tensor[0],
		&VEHICLE_DATA(rb)->angular_momentum[0]);
	VECTOR_COPY(VEHICLE_DATA(rb)->angular_velocity[1], VEHICLE_DATA(rb)->angular_velocity[0]);
	VECTOR_COPY(VEHICLE_DATA(rb)->angular_velocity[2], VEHICLE_DATA(rb)->angular_velocity[0]);
	VECTOR_COPY(VEHICLE_DATA(rb)->angular_velocity[3], VEHICLE_DATA(rb)->angular_velocity[0]);
}

/* Two bodies of the lists: their spheres are compared pair by pair, each also mirrored to the other side. */
// FUNCTION: 0x503aa0
void collision_check_rigid_body_rigid_body(RIGID_BODY *current_rb, LINKED_LIST_ELEMENT *current_element, LINKED_LIST *test_list, float delta_time)
{
	VIEWPOINT test_attitude;
	ENTITY *en;
	float current_rb_radius;
	ENTITY *test_en;
	int test_loop;
	CAR_STATE *current_rb_data;
	ENTITY *obstacle_en;
	LINKED_LIST_ELEMENT *list_element;
	CAR_INSTANCE *instance;
	VIEWPOINT current_attitude;
	float test_rb_radius;
	int collision_flag;

	if (!current_rb->collision_flag)
		return;
	/* a car from the network collides where it is drawn */
	en = current_rb->en;
	if (en->type == ENTITY_TYPE_CAR && ((CAR_ENTITY *)en->data)->control_type == CONTROL_TYPE_NETWORK)
	{
		instance = ((CAR_ENTITY *)en->data)->instance;
		copy_matrix(&current_attitude, current_rb->attitude);
		VECTOR_COPY(current_attitude.position, *current_rb->position);
		copy_matrix(current_rb->attitude, &instance->vp);
		VECTOR_SET(current_rb->attitude->position, 0, 0, 0, 0);
		VECTOR_COPY(*current_rb->position, instance->vp.position);
	}
	current_rb_data = RB_DATA_PTR(current_rb->id);
	current_rb_radius = get_object_3d_radius(current_rb_data->object_id);
	if (test_list)
		list_element = test_list->first_element;
	else
		list_element = current_element->next;
	while (list_element)
	{
		RIGID_BODY *test_rb;
		float sqr_range;

		test_rb = (RIGID_BODY *)(list_element + 1);
		if (test_rb->collision_flag)
		{
			float min_sqr_range;
			CAR_STATE *test_rb_data;

			test_en = test_rb->en;
			if (test_en->type == ENTITY_TYPE_CAR && ((CAR_ENTITY *)test_en->data)->control_type == CONTROL_TYPE_NETWORK)
			{
				CAR_INSTANCE *instance = ((CAR_ENTITY *)test_en->data)->instance;

				copy_matrix(&test_attitude, test_rb->attitude);
				VECTOR_COPY(test_attitude.position, *test_rb->position);
				copy_matrix(test_rb->attitude, &instance->vp);
				VECTOR_SET(test_rb->attitude->position, 0, 0, 0, 0);
				VECTOR_COPY(*test_rb->position, instance->vp.position);
			}
			test_rb_data = RB_DATA_PTR(test_rb->id);
			test_rb_radius = get_object_3d_radius(test_rb_data->object_id);
			min_sqr_range = (current_rb_radius + test_rb_radius) * (current_rb_radius + test_rb_radius);
			sqr_range = vector_xyz_sqr_range(current_rb->position, test_rb->position);
			if (test_rb->type == RIGID_BODY_TYPE_VEHICLE)
			{
				OBSTACLE_ENTITY *obstacle;

				obstacle_en = current_rb->en;
				if (obstacle_en->type == ENTITY_TYPE_OBSTACLE)
				{
					obstacle = obstacle_en->data;
					if (sqr_range < obstacle->nearest_sqr_range)
						obstacle->nearest_sqr_range = sqr_range;
				}
			}
			else if (current_rb->type == RIGID_BODY_TYPE_VEHICLE)
			{
				OBSTACLE_ENTITY *obstacle;

				obstacle_en = test_rb->en;
				if (obstacle_en->type == ENTITY_TYPE_OBSTACLE)
				{
					obstacle = obstacle_en->data;
					if (sqr_range < obstacle->nearest_sqr_range)
						obstacle->nearest_sqr_range = sqr_range;
				}
			}
			if (sqr_range < min_sqr_range)
			{
				int check_left;
				int current_loop;
				COLLISION_SPHERE current_sphere;
				int check_right;
				COLLISION_SPHERE *current_sphere_data;

				physics_set_collision_type(current_rb, current_rb->position, test_rb->position, test_rb_radius, 0, COLLISION_TYPE_NEAR_BODY);
				physics_set_collision_type(test_rb, test_rb->position, current_rb->position, current_rb_radius, 0, COLLISION_TYPE_NEAR_BODY);
				if (!current_rb_data->collision_spheres_valid)
					calculate_collision_spheres(current_rb_data, current_rb->attitude, current_rb->position);
				if (!test_rb_data->collision_spheres_valid)
					calculate_collision_spheres(test_rb_data, test_rb->attitude, test_rb->position);
				check_left = 1;
				check_right = 1;
				if (current_rb->type == RIGID_BODY_TYPE_VEHICLE)
				{
					VECTOR delta_position;
					float dot_product;

					VECTOR_SUBTRACT(delta_position, *test_rb->position, *current_rb->position);
					dot_product = vector_xyz_dot_product_function(&delta_position, &current_rb->attitude->xv);
					if (current_rb->x_max + test_rb->x_max < dot_product)
						check_right = 0;
					else if (dot_product < current_rb->x_min + test_rb->x_min)
						check_left = 0;
				}
				current_loop = 0;
				current_sphere_data = current_rb_data->collision_sphere_list;
				while (current_sphere_data)
				{
					COLLISION_SPHERE *test_sphere_data;

					VECTOR_COPY(current_sphere.position, current_rb_data->collision_spheres[current_loop]);
					current_sphere.radius = current_rb_data->collision_spheres[current_loop].w;
					test_loop = 0;
					test_sphere_data = test_rb_data->collision_sphere_list;
					while (test_sphere_data)
					{
						COLLISION_SPHERE test_sphere;
						VECTOR entry_point;
						VECTOR normal;
						float penetration_depth;

						VECTOR_COPY(test_sphere.position, test_rb_data->collision_spheres[test_loop]);
						test_sphere.radius = test_rb_data->collision_spheres[test_loop].w;
						if (check_left)
						{
							collision_flag = get_3d_sphere_sphere_intersection(&current_sphere, &test_sphere, &entry_point, &normal, &penetration_depth);
							if (collision_flag)
								collide_rigid_bodies(current_rb, test_rb, &entry_point, &normal, penetration_depth, collision_flag, delta_time);
							VECTOR_SCALE_ADD(test_sphere.position, test_rb->attitude->xv, test_sphere_data->position.x * -2.0f,
								test_rb_data->collision_spheres[test_loop]);
							collision_flag = get_3d_sphere_sphere_intersection(&current_sphere, &test_sphere, &entry_point, &normal, &penetration_depth);
							if (collision_flag)
								collide_rigid_bodies(current_rb, test_rb, &entry_point, &normal, penetration_depth, collision_flag, delta_time);
						}
						if (check_right)
						{
							VECTOR_SCALE_ADD(current_sphere.position, current_rb->attitude->xv, current_sphere_data->position.x * -2.0f,
								current_rb_data->collision_spheres[current_loop]);
							collision_flag = get_3d_sphere_sphere_intersection(&current_sphere, &test_sphere, &entry_point, &normal, &penetration_depth);
							if (collision_flag)
								collide_rigid_bodies(current_rb, test_rb, &entry_point, &normal, penetration_depth, collision_flag, delta_time);
							VECTOR_COPY(test_sphere.position, test_rb_data->collision_spheres[test_loop]);
							collision_flag = get_3d_sphere_sphere_intersection(&current_sphere, &test_sphere, &entry_point, &normal, &penetration_depth);
							if (collision_flag)
								collide_rigid_bodies(current_rb, test_rb, &entry_point, &normal, penetration_depth, collision_flag, delta_time);
						}
						VECTOR_COPY(current_sphere.position, current_rb_data->collision_spheres[current_loop]);
						test_sphere_data = test_sphere_data->next;
						test_loop++;
					}
					current_sphere_data = current_sphere_data->next;
					current_loop++;
				}
			}
			en = test_rb->en;
			if (en->type == ENTITY_TYPE_CAR && ((CAR_ENTITY *)en->data)->control_type == CONTROL_TYPE_NETWORK)
			{
				copy_matrix(test_rb->attitude, &test_attitude);
				VECTOR_SET(test_rb->attitude->position, 0, 0, 0, 0);
				VECTOR_COPY(*test_rb->position, test_attitude.position);
			}
		}
		list_element = list_element->next;
	}
	if (current_rb->en->type == ENTITY_TYPE_CAR && ((CAR_ENTITY *)current_rb->en->data)->control_type == CONTROL_TYPE_NETWORK)
	{
		copy_matrix(current_rb->attitude, &current_attitude);
		VECTOR_SET(current_rb->attitude->position, 0, 0, 0, 0);
		VECTOR_COPY(*current_rb->position, current_attitude.position);
	}
}

// FUNCTION: 0x504260
void collide_rigid_bodies(RIGID_BODY *rb1, RIGID_BODY *rb2, VECTOR *entry_point, VECTOR *normal, float penetration_depth,
	int collision_flag, float delta_time)
{
	int sparks;
	CAR_STATE *rb_data2;
	VECTOR velocity1;
	VECTOR velocity2;
	float radius2;
	float radius1;
	void *session;
	CAR_STATE *rb_data1;
	VECTOR relative_point;
	float dot;

	session = get_network_race_session();
	/* the players of a network game can switch off the collisions between cars */
	if (session && !get_network_session_criteria(session, 3) && rb1->type == RIGID_BODY_TYPE_VEHICLE && rb2->type == RIGID_BODY_TYPE_VEHICLE)
		return;
	rb_data1 = RB_DATA_PTR(rb1->id);
	rb_data2 = RB_DATA_PTR(rb2->id);
	radius2 = get_object_3d_radius(rb_data2->object_id);
	radius1 = get_object_3d_radius(rb_data1->object_id);
	dot = vector_xyz_dot_product_function(&rb1->attitude->zv, normal);
	physics_set_collision_type(rb1, rb1->position, rb2->position, radius2, dot, COLLISION_TYPE_BODY);
	dot = vector_xyz_dot_product_function(&rb2->attitude->zv, normal);
	physics_set_collision_type(rb2, rb2->position, rb1->position, radius1, dot, COLLISION_TYPE_BODY);
	VECTOR_SUBTRACT(relative_point, *entry_point, *rb1->position);
	rewind_rigid_body_rigid_body_collision(rb1, rb2, rb1->position, penetration_depth, &relative_point, normal);
	resolve_rigid_body_rigid_body_collision(rb1, rb2, rb1->position, &relative_point, normal, delta_time);
	calculate_collision_spheres(rb_data1, rb1->attitude, rb1->position);
	calculate_collision_spheres(rb_data2, rb2->attitude, rb2->position);
	play_rigid_body_collision_effects(rb1, rb2, *entry_point, *normal);
	VECTOR_SCALE(velocity1, *rb1->velocity, 0.8f);
	VECTOR_SCALE(velocity2, *rb2->velocity, 0.8f);
	if (vector_xyz_sqr_magnitude(&velocity2) > vector_xyz_sqr_magnitude(&velocity1))
		VECTOR_COPY(velocity1, velocity2);
	sparks = 0;
	if (rb1->en->type == ENTITY_TYPE_OBSTACLE)
		sparks = ((OBSTACLE_ENTITY *)rb1->en->data)->material->sparkable;
	if (rb2->en->type == ENTITY_TYPE_OBSTACLE)
	{
		int sparks2 = ((OBSTACLE_ENTITY *)rb2->en->data)->material->sparkable;

		sparks = MAX(sparks, sparks2);
	}
	if (sparks)
		add_sparks(entry_point, &rb1->attitude->yv, &velocity2, &rb1->collision_points[0].terrain_elevation_point, frame_time);
}

// FUNCTION: 0x504520
int get_3d_sphere_sphere_intersection(COLLISION_SPHERE *sphere1, COLLISION_SPHERE *sphere2, VECTOR *entry_point, VECTOR *normal,
	float *penetration_depth)
{
	float range;
	float sqr_radius = (sphere1->radius + sphere2->radius) * (sphere1->radius + sphere2->radius);
	float sqr_range = vector_xyz_sqr_range(&sphere2->position, &sphere1->position);

	if (sqr_range > sqr_radius)
		return 0;
	range = (float)sqrt(sqr_range);
	VECTOR_SUBTRACT(*normal, sphere2->position, sphere1->position);
	vector_xyz_safe_normalise_given_magnitude_function(normal, normal, range);
	VECTOR_SCALE_ADD(*entry_point, *normal, sphere1->radius, sphere1->position);
	*penetration_depth = sphere1->radius + sphere2->radius - range;
	return 1;
}

/* Moves two bodies apart, the faster one more. A light body doesn't move a vehicle. */
// FUNCTION: 0x5045e0
void rewind_rigid_body_rigid_body_collision(RIGID_BODY *rb1, RIGID_BODY *rb2, VECTOR *position, float penetration_depth,
	VECTOR *entry_point, VECTOR *collision_normal)
{
	VECTOR relative_point;
	int move_rb1;
	VECTOR penetration1;
	int move_rb2;
	VECTOR penetration2;
	float total_speed;
	VECTOR velocity1;
	float speed1;
	float speed2;
	VECTOR point1;
	VECTOR normal;
	VECTOR velocity2;

	VECTOR_SET(velocity1, 0, 0, 0, 0);
	VECTOR_SET(velocity2, 0, 0, 0, 0);
	speed1 = 0;
	speed2 = 0;
	VECTOR_COPY(point1, *entry_point);
	VECTOR_COPY(normal, *collision_normal);
	move_rb1 = 1;
	move_rb2 = 1;
	if (rb1 && rb1->type == RIGID_BODY_TYPE_VEHICLE && rb2->type != RIGID_BODY_TYPE_VEHICLE && rb2->mass < 2000.0f)
		move_rb1 = 0;
	if (rb1 && rb2->type == RIGID_BODY_TYPE_VEHICLE && rb1->type != RIGID_BODY_TYPE_VEHICLE && rb1->mass < 2000.0f)
		move_rb2 = 0;
	if (move_rb1 && !move_rb2)
	{
		VECTOR_SCALE(penetration1, normal, penetration_depth * 1.0f + 0.000002f);
		VECTOR_SET(penetration2, 0, 0, 0, 0);
	}
	else if (move_rb2 && !move_rb1)
	{
		VECTOR_SCALE(penetration2, normal, penetration_depth * 1.0f + 0.000002f);
		VECTOR_SET(penetration1, 0, 0, 0, 0);
	}
	else if (rb1 && rb2)
	{
		VECTOR_SCALE(penetration1, normal, penetration_depth * 0.5f + 0.000001f);
		VECTOR_COPY(penetration2, penetration1);
	}
	else
	{
		VECTOR_SCALE(penetration1, normal, penetration_depth * 1.0f + 0.000002f);
		VECTOR_COPY(penetration2, penetration1);
	}
	if (rb1)
	{
		VECTOR_SUBTRACT(relative_point, point1, rb1->world_centre_of_gravity);
		vector_xyz_cross_product_function(&velocity1, &relative_point, &rb1->world_angular_velocity_zero_depth);
		VECTOR_ADD(velocity1, velocity1, *rb1->velocity);
		speed1 = (float)fabs(vector_xyz_dot_product_function(&normal, &velocity1));
	}
	if (rb2)
	{
		VECTOR point2;

		VECTOR_ADD(point2, point1, *position);
		VECTOR_SUBTRACT(point2, point2, *rb2->position);
		VECTOR_SUBTRACT(point2, point2, rb2->world_centre_of_gravity);
		vector_xyz_cross_product_function(&velocity2, &point2, &rb2->world_angular_velocity_zero_depth);
		VECTOR_ADD(velocity2, *rb2->velocity, velocity2);
		speed2 = (float)fabs(vector_xyz_dot_product_function(&normal, &velocity2));
	}
	total_speed = speed1 + speed2;
	if (total_speed)
	{
		float one_over_total_speed;

		one_over_total_speed = 1.0f / total_speed;
		speed1 *= one_over_total_speed;
		speed2 *= one_over_total_speed;
		VECTOR_SCALE(penetration1, penetration1, speed1);
		VECTOR_SCALE(penetration2, penetration2, speed2);
	}
	if (rb1)
		VECTOR_SUBTRACT(*rb1->position, *rb1->position, penetration1);
	if (rb2)
		VECTOR_ADD(*rb2->position, *rb2->position, penetration2);
}

// FUNCTION: 0x504aa0
void resolve_rigid_body_rigid_body_collision(RIGID_BODY *rb1, RIGID_BODY *rb2, VECTOR *position, VECTOR *entry_point,
	VECTOR *collision_normal, float delta_time)
{
	VECTOR velocity2;
	VECTOR interpolant;
	float impulse_denominator1;
	float impulse_denominator2;
	VECTOR point2;
	float normal_test;
	float impulse_numerator1;
	float impulse_magnitude1;
	VECTOR inertia_result;
	VIEWPOINT inertia_tensor2;
	VECTOR delta_velocity;
	float impulse_numerator2;
	VECTOR temp;
	VECTOR point1;
	VECTOR impulse_force2;
	float impulse_magnitude2;
	VIEWPOINT inertia_tensor1;
	VECTOR velocity1;
	float impulse_denominator;
	VECTOR cross_result;
	VECTOR impulse_force1;
	float one_over_impulse_denominator;
	float one_over_delta_time;
	int push_rb1;
	VECTOR relative_point1;
	int push_rb2;
	float force;
	VECTOR relative_point2;

	push_rb1 = 1;
	push_rb2 = 1;
	if (rb1 && rb1->type == RIGID_BODY_TYPE_VEHICLE && rb2->type != RIGID_BODY_TYPE_VEHICLE && rb2->mass < 2000.0f)
		push_rb1 = 0;
	if (rb1 && rb2->type == RIGID_BODY_TYPE_VEHICLE && rb1->type != RIGID_BODY_TYPE_VEHICLE && rb1->mass < 2000.0f)
		push_rb2 = 0;
	VECTOR_SET(relative_point1, 0, 0, 0, 0);
	VECTOR_SET(velocity1, 0, 0, 0, 0);
	impulse_numerator1 = 0;
	impulse_denominator1 = 0;
	if (rb1)
	{
		if (rb1->type == RIGID_BODY_TYPE_VEHICLE)
			copy_matrix(&inertia_tensor1, &VEHICLE_DATA(rb1)->inverse_world_inertia_tensor[0]);
		else
			copy_matrix(&inertia_tensor1, &CUBE_DATA(rb1)->inverse_world_inertia_tensor);
	}
	if (rb2->type == RIGID_BODY_TYPE_VEHICLE)
		copy_matrix(&inertia_tensor2, &VEHICLE_DATA(rb2)->inverse_world_inertia_tensor[0]);
	else
		copy_matrix(&inertia_tensor2, &CUBE_DATA(rb2)->inverse_world_inertia_tensor);
	VECTOR_SET(point1, 0, 0, 0, 0);
	VECTOR_COPY(point1, *entry_point);
	VECTOR_ADD(point2, point1, *position);
	VECTOR_SUBTRACT(point2, point2, *rb2->position);
	point2.w = 0;
	if (rb1)
	{
		VECTOR_SUBTRACT(relative_point1, point1, rb1->world_centre_of_gravity);
		vector_xyz_cross_product_function(&cross_result, &relative_point1, &rb1->world_angular_velocity_zero_depth);
		VECTOR_ADD(velocity1, *rb1->velocity, cross_result);
	}
	VECTOR_SUBTRACT(relative_point2, point2, rb2->world_centre_of_gravity);
	vector_xyz_cross_product_function(&cross_result, &relative_point2, &rb2->world_angular_velocity_zero_depth);
	VECTOR_ADD(velocity2, *rb2->velocity, cross_result);
	VECTOR_SUBTRACT(delta_velocity, velocity1, velocity2);
	normal_test = vector_xyz_dot_product_function(&delta_velocity, collision_normal);
	if (normal_test > 0)
	{
		if (rb1)
			impulse_numerator1 = -(1.0f + physics_coefficient_of_restitution1) * normal_test;
		impulse_numerator2 = -(1.0f + physics_coefficient_of_restitution2) * normal_test;
		if (rb1)
		{
			vector_xyz_cross_product_function(&cross_result, &relative_point1, collision_normal);
			multiply_3d_matrix_vector(&inertia_result, &inertia_tensor1, &cross_result);
			vector_xyz_cross_product_function(&cross_result, &inertia_result, &relative_point1);
			impulse_denominator1 = vector_xyz_dot_product_function(&cross_result, collision_normal);
		}
		vector_xyz_cross_product_function(&cross_result, &relative_point2, collision_normal);
		multiply_3d_matrix_vector(&inertia_result, &inertia_tensor2, &cross_result);
		vector_xyz_cross_product_function(&cross_result, &inertia_result, &relative_point2);
		impulse_denominator2 = vector_xyz_dot_product_function(&cross_result, collision_normal);
		impulse_denominator = 0;
		if (rb1)
			impulse_denominator = rb1->inverse_mass;
		impulse_denominator += rb2->inverse_mass;
		impulse_denominator += impulse_denominator1 + impulse_denominator2;
		one_over_impulse_denominator = 1.0f / impulse_denominator;
		one_over_delta_time = 1.0f / delta_time;
		if (rb1)
		{
			impulse_magnitude1 = impulse_numerator1 * one_over_impulse_denominator;
			impulse_magnitude1 = SIGN(impulse_magnitude1) * physics_max_car_collision_force * (1.0f - (float)exp(-(float)fabs(impulse_magnitude1) / physics_max_car_collision_force));
			VECTOR_SCALE(impulse_force1, *collision_normal, impulse_magnitude1);
			if (rb1->type == RIGID_BODY_TYPE_VEHICLE)
			{
				if (((CAR_ENTITY *)rb1->en->data)->control_type == 1)
					VECTOR_SET(interpolant, physics_player_spinability_factor[0], physics_player_spinability_factor[1], physics_player_spinability_factor[2], 0);
				else
					VECTOR_SET(interpolant, physics_spinability_factor[0], physics_spinability_factor[1], physics_spinability_factor[2], 0);
				force = impulse_force1.y * interpolant.y;
				impulse_force1.y = force;
				VECTOR_SUBTRACT(temp, point1, rb1->world_centre_of_gravity);
				VECTOR_MULTIPLY(temp, temp, interpolant);
				VECTOR_ADD(point1, rb1->world_centre_of_gravity, temp);
			}
			if (push_rb1)
				add_dynamic_force(&point1, &impulse_force1, one_over_delta_time, FORCE_TYPE_VEHICLE_COLLISION, rb1);
		}
		impulse_magnitude2 = impulse_numerator2 * one_over_impulse_denominator;
		impulse_magnitude2 = SIGN(impulse_magnitude2) * physics_max_car_collision_force * (1.0f - (float)exp(-(float)fabs(impulse_magnitude2) / physics_max_car_collision_force));
		VECTOR_SCALE(impulse_force2, *collision_normal, impulse_magnitude2);
		if (rb2->type == RIGID_BODY_TYPE_VEHICLE)
		{
			if (((CAR_ENTITY *)rb2->en->data)->control_type == 1)
				VECTOR_SET(interpolant, physics_player_spinability_factor[0], physics_player_spinability_factor[1], physics_player_spinability_factor[2], 0);
			else
				VECTOR_SET(interpolant, physics_spinability_factor[0], physics_spinability_factor[1], physics_spinability_factor[2], 0);
			force = impulse_force2.y * interpolant.y;
			impulse_force2.y = force;
			VECTOR_SUBTRACT(temp, point2, rb2->world_centre_of_gravity);
			VECTOR_MULTIPLY(temp, temp, interpolant);
			VECTOR_ADD(point2, rb2->world_centre_of_gravity, temp);
		}
		if (push_rb2)
			add_dynamic_force(&point2, &impulse_force2, -one_over_delta_time, FORCE_TYPE_VEHICLE_COLLISION, rb2);
	}
}

// FUNCTION: 0x505260
void collision_check_rigid_body_wall(RIGID_BODY *rb, float delta_time)
{
	int number_of_lines = 0;
	float dot;
	TRACK_BOUNDARY_LINE *lines;
	VECTOR *position = rb->position;
	float rb_radius;
	int loop;
	CAR_STATE *rb_data;

	lines = get_track_boundary_lines(position->x, position->z, &number_of_lines);
	rb_data = RB_DATA_PTR(rb->id);
	rb_radius = get_object_3d_radius(rb_data->object_id) * 1.5f;
	for (loop = 0; loop < number_of_lines; loop++)
	{
		COLLISION_SPHERE *sphere;
		VECTOR collision_point;
		COLLISION_LINE line;
		VECTOR collision_normal;

		VECTOR_SET(line.start, lines[loop].x, 0, lines[loop].z, 0);
		line.length = lines[loop].length;
		line.one_over_length = lines[loop].one_over_length;
		VECTOR_SET(line.direction, lines[loop].direction_x, 0, lines[loop].direction_z, 0);
		VECTOR_SCALE_ADD(line.end, line.direction, line.length, line.start);
		VECTOR_SET(line.normal, -line.direction.z, 0, line.direction.x, 0);
		if (line_sphere_collision_check(&line, rb->position, rb_radius, &collision_point, &collision_normal))
		{
			int sphere_loop;

			dot = vector_xyz_dot_product_function(&rb->attitude->zv, &collision_normal);
			collision_point.y = rb->position->y;
			physics_set_collision_type(rb, rb->position, &collision_point, 0, dot, COLLISION_TYPE_NEAR_WALL);
			sphere_loop = 0;
			sphere = rb_data->collision_sphere_list;
			while (sphere)
			{
				VECTOR sphere_position;
				float sphere_radius;

				if (!rb_data->collision_spheres_valid)
					calculate_collision_spheres(rb_data, rb->attitude, rb->position);
				VECTOR_COPY(sphere_position, rb_data->collision_spheres[sphere_loop]);
				sphere_radius = rb_data->collision_spheres[sphere_loop].w;
				if (line_sphere_collision_check(&line, &sphere_position, sphere_radius, &collision_point, &collision_normal))
				{
					collide_rigid_body_with_wall(rb, &collision_point, &collision_normal, &sphere_position, sphere_radius, &line, delta_time);
					play_wall_collision_effects(rb, collision_point, collision_normal, get_track_boundary_type(&lines[loop].id));
				}
				VECTOR_SCALE_ADD(sphere_position, rb->attitude->xv, sphere->position.x * -2.0f, sphere_position);
				if (line_sphere_collision_check(&line, &sphere_position, sphere_radius, &collision_point, &collision_normal))
				{
					collide_rigid_body_with_wall(rb, &collision_point, &collision_normal, &sphere_position, sphere_radius, &line, delta_time);
					play_wall_collision_effects(rb, collision_point, collision_normal, get_track_boundary_type(&lines[loop].id));
				}
				sphere_loop++;
				sphere = sphere->next;
			}
		}
	}
}

/* Moves the body out of the wall. */
// FUNCTION: 0x5055b0
void collide_rigid_body_with_wall(RIGID_BODY *rb, VECTOR *collision_point, VECTOR *collision_normal, VECTOR *sphere_position,
	float sphere_radius, COLLISION_LINE *line, float delta_time)
{
	float dot = vector_xyz_dot_product_function(&rb->attitude->zv, collision_normal);
	VECTOR penetration;

	collision_point->y = rb->position->y;
	physics_set_collision_type(rb, rb->position, collision_point, 0, dot, COLLISION_TYPE_WALL);
	VECTOR_SUBTRACT(penetration, *collision_point, *sphere_position);
	VECTOR_SCALE_ADD(penetration, *collision_normal, sphere_radius, penetration);
	penetration.y = 0;
	VECTOR_SCALE_ADD(*rb->position, penetration, 1.001f, *rb->position);
	resolve_line_rigid_body_collision(line, rb, collision_point, collision_normal, delta_time);
}

// FUNCTION: 0x5056b0
int line_sphere_collision_check(COLLISION_LINE *line, VECTOR *sphere_position, float sphere_radius, VECTOR *collision_point,
	VECTOR *collision_normal)
{
	VECTOR start;
	VECTOR end;
	float t;
	float distance;

	VECTOR_SUBTRACT(start, line->start, *sphere_position);
	VECTOR_SUBTRACT(end, line->end, *sphere_position);
	distance = vector_xyz_dot_product_function(&start, &line->normal);
	if (distance > -sphere_radius && distance < 0)
	{
		if (vector_xyz_dot_product_function(&start, &line->direction) < sphere_radius)
		{
			t = vector_xyz_dot_product_function(&end, &line->direction);
			if (t > -sphere_radius)
			{
				VECTOR_COPY(*collision_normal, line->normal);
				VECTOR_SCALE_ADD(*collision_point, line->direction, -t, line->end);
				return 1;
			}
		}
	}
	return 0;
}

// FUNCTION: 0x5057d0
void resolve_line_rigid_body_collision(COLLISION_LINE *line, RIGID_BODY *rb, VECTOR *entry_point, VECTOR *normal, float delta_time)
{
	float impulse_denominator;
	VECTOR inertia_result;
	VECTOR cube_collision_point;
	VECTOR point_velocity;
	VECTOR interpolant;
	VECTOR cross_result;
	VECTOR local_point;
	float local_z;
	float impulse_magnitude;
	float one_over_impulse_denominator;
	float impulse_numerator;
	float value;
	float one_over_delta_time;
	VECTOR friction_force;
	VECTOR impulse_force;
	VIEWPOINT inertia_tensor;
	VECTOR collision_normal;

	if (rb->type == RIGID_BODY_TYPE_VEHICLE)
		copy_matrix(&inertia_tensor, &VEHICLE_DATA(rb)->inverse_world_inertia_tensor[0]);
	else
		copy_matrix(&inertia_tensor, &CUBE_DATA(rb)->inverse_world_inertia_tensor);
	VECTOR_COPY(cube_collision_point, *entry_point);
	VECTOR_COPY(collision_normal, *normal);
	VECTOR_SUBTRACT(cube_collision_point, cube_collision_point, *rb->position);
	cube_collision_point.y = rb->centre_of_gravity.y;
	vector_xyz_cross_product_function(&cross_result, &cube_collision_point, &rb->world_angular_velocity_zero_depth);
	VECTOR_ADD(point_velocity, *rb->velocity, cross_result);
	if (vector_xyz_sqr_magnitude(&point_velocity) <= 0)
		return;
	value = vector_xyz_dot_product_function(&point_velocity, &collision_normal);
	if (value < 0)
	{
		CAR_STATE *rb_data = RB_DATA_PTR(rb->id);
		VECTOR position;

		impulse_numerator = -(1.0f + rb->collision_points[FIRST_BODY_POINT].coefficient_of_restitution) * value;
		vector_xyz_cross_product_function(&cross_result, &cube_collision_point, &collision_normal);
		multiply_3d_matrix_vector(&inertia_result, &inertia_tensor, &cross_result);
		vector_xyz_cross_product_function(&cross_result, &inertia_result, &cube_collision_point);
		impulse_denominator = vector_xyz_dot_product_function(&cross_result, &collision_normal) + rb->inverse_mass;
		one_over_impulse_denominator = 1.0f / impulse_denominator;
		impulse_magnitude = one_over_impulse_denominator * impulse_numerator;
		impulse_magnitude = CLAMP(impulse_magnitude, 0, physics_max_wall_collision_force);
		one_over_delta_time = 1.0f / delta_time;
		VECTOR_SCALE(impulse_force, collision_normal, impulse_magnitude);
		multiply_3d_transpose_matrix_vector(&local_point, rb->attitude, &cube_collision_point);
		VECTOR_SET(interpolant, physics_wall_spinability_factor[0], physics_wall_spinability_factor[1], physics_wall_spinability_factor[2], 0);
		VECTOR_SUBTRACT(local_point, local_point, rb->centre_of_gravity);
		VECTOR_MULTIPLY(local_point, local_point, interpolant);
		local_z = local_point.z;
		if (local_z < 0)
			local_z *= physics_wall_rear_spinability_factor;
		local_point.z = local_z;
		multiply_3d_matrix_vector(&cube_collision_point, rb->attitude, &local_point);
		physics_vehicle_collision_impulse(rb, &impulse_force, &cube_collision_point);
		if (!rb->collision_points[0].terrain_collision && !rb->collision_points[1].terrain_collision &&
			!rb->collision_points[2].terrain_collision && !rb->collision_points[3].terrain_collision)
		{
			float vel_y = rb->velocity->y;

			rb->velocity->y = MIN(vel_y, 0);
		}
		if (rb->en->type == ENTITY_TYPE_CAR)
		{
			float sign;
			float friction_scaling_factor;
			float speed_factor;

			VECTOR_SET(friction_force, -collision_normal.z, 0, collision_normal.x, 0);
			speed_factor = vector_xyz_dot_product_function(&friction_force, rb->velocity);
			sign = -SIGN(speed_factor);
			speed_factor = (float)fabs(speed_factor * 0.01f);
			friction_scaling_factor = physics_wall_friction_min_scaling_factor + (physics_wall_friction_max_scaling_factor -
				physics_wall_friction_min_scaling_factor) * speed_factor;
			if (!rb_data->wall_collision)
				friction_scaling_factor *= 2.0f;
			VECTOR_SCALE_ADD(position, rb->attitude->zv, -2.0f, rb->world_centre_of_gravity);
			add_dynamic_force(&position, &friction_force, sign * one_over_delta_time * friction_scaling_factor, FORCE_TYPE_VEHICLE_COLLISION, rb);
		}
		rb_data->wall_collision = 1;
	}
}

/* The obstacles that stand in the sectors around each body. */
// FUNCTION: 0x505c70
void collision_check_rigid_body_and_obstacle_entities(void)
{
	int sector;
	CAR_STATE *current_rb_data;
	int mirror_test;
	int mirror_current;
	VECTOR entry_point;
	RIGID_BODY *obstacle_rb;
	float interpolant;
	VIEWPOINT obstacle_attitude;
	COLLISION_SPHERE *current_rb_sphere;
	COLLISION_SPHERE *obstacle_sphere;
	DATABASE_BODY *obstacle_body;
	int object_id;
	RIGID_BODY *current_rb;
	LINKED_LIST_ELEMENT *list_element;
	ENTITY *obstacle_en;
	float current_rb_radius;
	VECTOR *scale;
	COLLISION_SPHERE current_sphere;
	float penetration_depth;
	float delta_time;
	unsigned char active;
	int list;
	int loop;
	ENTITY *sector_en;
	float obstacle_radius;
	VECTOR normal;
	VECTOR sphere_position;
	float sqr_range;
	int cube_created;
	COLLISION_SPHERE test_sphere;
	VECTOR *obstacle_position;

	delta_time = rigid_body_delta_time;
	if (!get_track_entity())
		return;
	for (list = 0; list < NUMBER_OF_RIGID_BODY_LISTS; list++)
	{
		list_element = get_rigid_body_list(list)->first_element;
		if (list_element)
			do
			{
				current_rb = (RIGID_BODY *)(list_element + 1);
				current_rb_data = RB_DATA_PTR(current_rb->id);
				current_rb_radius = get_object_3d_radius(current_rb_data->object_id);
				interpolant = current_rb_data->interpolant;
				sector = -1;
				sector_en = get_sector_from_interpolant(interpolant, sector);
				if (sector_en)
					do
					{
						if (sector <= 1)
						{
							obstacle_en = fn_get_entity_first_child[sector_en->type][LIST_TYPE_OBSTACLE](sector_en, LIST_TYPE_OBSTACLE);
							if (obstacle_en)
								do
								{
									if (current_rb->en != obstacle_en)
									{
										active = ((OBSTACLE_ENTITY *)obstacle_en->data)->active;
										if (active)
										{
											obstacle_rb = (RIGID_BODY *)((OBSTACLE_ENTITY *)obstacle_en->data)->physics_object;
											if (!obstacle_rb)
											{
												cube_created = 0;
												object_id = ((OBSTACLE_ENTITY *)obstacle_en->data)->object_shape;
												obstacle_position = &((OBSTACLE_ENTITY *)obstacle_en->data)->viewpoint.position;
												obstacle_radius = get_object_3d_radius(object_id);
												obstacle_body = ((OBSTACLE_ENTITY *)obstacle_en->data)->body;
												copy_matrix(&obstacle_attitude, &((OBSTACLE_ENTITY *)obstacle_en->data)->viewpoint);
												sqr_range = vector_xyz_sqr_range(obstacle_position, current_rb->position);
												if (sqr_range <= (current_rb_radius + obstacle_radius) * (current_rb_radius + obstacle_radius))
												{
													if (!current_rb_data->collision_spheres_valid)
														calculate_collision_spheres(current_rb_data, current_rb->attitude, current_rb->position);
													obstacle_sphere = obstacle_body->collision_sphere_list;
													if (obstacle_sphere)
														do
														{
															scale = &((OBSTACLE_ENTITY *)obstacle_en->data)->scale;
															VECTOR_MULTIPLY(sphere_position, obstacle_sphere->position, *scale);
															multiply_3d_matrix_vector(&test_sphere.position, &obstacle_attitude, &sphere_position);
															VECTOR_ADD(test_sphere.position, test_sphere.position, *obstacle_position);
															test_sphere.radius = obstacle_sphere->radius * scale->w;
															loop = 0;
															current_rb_sphere = current_rb_data->collision_sphere_list;
															if (current_rb_sphere)
																do
																{
																	VECTOR_COPY(current_sphere.position, current_rb_data->collision_spheres[loop]);
																	current_sphere.radius = current_rb_data->collision_spheres[loop].w;
																	mirror_current = 1;
																	mirror_test = 1;
																	if (current_rb_sphere->position.x == 0)
																		mirror_current = 0;
																	if (sphere_position.x == 0)
																		mirror_test = 0;
																	if (get_3d_sphere_sphere_intersection(&test_sphere, &current_sphere,
																		&entry_point, &normal, &penetration_depth))
																	{
																		collide_rigid_body_with_obstacle(current_rb, &obstacle_rb, &entry_point, &normal, &test_sphere,
																			test_sphere.radius, penetration_depth, &cube_created, obstacle_en, delta_time);
																		current_rb_data->collision_spheres_valid = 0;
																	}
																	if (mirror_test)
																	{
																		VECTOR_SCALE_ADD(test_sphere.position, obstacle_attitude.xv,
																			sphere_position.x * -2.0f, test_sphere.position);
																		if (get_3d_sphere_sphere_intersection(&test_sphere,
																			&current_sphere, &entry_point, &normal, &penetration_depth))
																		{
																			collide_rigid_body_with_obstacle(current_rb, &obstacle_rb,
																				&entry_point, &normal, &test_sphere,
																				test_sphere.radius, penetration_depth, &cube_created, obstacle_en, delta_time);
																			current_rb_data->collision_spheres_valid = 0;
																		}
																		VECTOR_SCALE_ADD(test_sphere.position, obstacle_attitude.xv,
																			sphere_position.x * 2.0f, test_sphere.position);
																	}
																	if (mirror_test && mirror_current)
																	{
																		VECTOR_SCALE_ADD(current_sphere.position, current_rb->attitude->xv,
																			current_rb_sphere->position.x * -2.0f * current_rb->body_data_scaling_vector.x,
																			current_rb_data->collision_spheres[loop]);
																		if (get_3d_sphere_sphere_intersection(&test_sphere,
																			&current_sphere, &entry_point, &normal, &penetration_depth))
																		{
																			collide_rigid_body_with_obstacle(current_rb, &obstacle_rb,
																				&entry_point, &normal, &test_sphere,
																				test_sphere.radius, penetration_depth, &cube_created, obstacle_en, delta_time);
																			current_rb_data->collision_spheres_valid = 0;
																		}
																		VECTOR_SCALE_ADD(current_sphere.position, current_rb->attitude->xv,
																			current_rb_sphere->position.x * 2.0f * current_rb->body_data_scaling_vector.x,
																			current_rb_data->collision_spheres[loop]);
																	}
																	if (mirror_current)
																	{
																		VECTOR_SCALE_ADD(current_sphere.position, current_rb->attitude->xv,
																			current_rb_sphere->position.x * -2.0f * current_rb->body_data_scaling_vector.x,
																			current_rb_data->collision_spheres[loop]);
																		if (get_3d_sphere_sphere_intersection(&test_sphere,
																			&current_sphere, &entry_point, &normal, &penetration_depth))
																		{
																			collide_rigid_body_with_obstacle(current_rb, &obstacle_rb,
																				&entry_point, &normal, &test_sphere,
																				test_sphere.radius, penetration_depth, &cube_created, obstacle_en, delta_time);
																			current_rb_data->collision_spheres_valid = 0;
																		}
																	}
																	multiply_3d_matrix_vector(&test_sphere.position, &obstacle_attitude, &sphere_position);
																	VECTOR_ADD(test_sphere.position, test_sphere.position, *obstacle_position);
																	loop++;
																	current_rb_sphere = current_rb_sphere->next;
																}
																while (current_rb_sphere);
															obstacle_sphere = obstacle_sphere->next;
														}
														while (obstacle_sphere);
												}
											}
										}
									}
									obstacle_en = fn_get_entity_child_succ[obstacle_en->type][LIST_TYPE_OBSTACLE](obstacle_en, LIST_TYPE_OBSTACLE);
								}
								while (obstacle_en);
							sector++;
							sector_en = get_sector_from_interpolant(interpolant, sector);
						}
						else
							break;
					}
					while (sector_en);
				list_element = list_element->next;
			}
			while (list_element);
	}
}
// FUNCTION: 0x506350
void collide_rigid_body_with_obstacle(RIGID_BODY *rb, RIGID_BODY **obstacle_rb, VECTOR *entry_point, VECTOR *normal,
	COLLISION_SPHERE *sphere, float sphere_radius, float penetration_depth, int *cube_created, ENTITY *obstacle_en, float delta_time)
{
	CAR_STATE *fragment_rb_data;
	VECTOR cross_result;
	RIGID_BODY *fragment_rb;
	VECTOR point_velocity;
	ENTITY *en;
	float speed;
	VECTOR relative_point;
	VECTOR obstacle_point;
	struct DATABASE_MATERIAL_STRUCT *material;
	VECTOR *obstacle_position;
	VECTOR point;
	short rb_id;
	CAR_STATE *obstacle_rb_data;

	obstacle_position = &((OBSTACLE_ENTITY *)obstacle_en->data)->viewpoint.position;
	VECTOR_SUBTRACT(point, *entry_point, *rb->position);
	VECTOR_SUBTRACT(relative_point, point, rb->world_centre_of_gravity);
	vector_xyz_cross_product_function(&cross_result, &relative_point, &rb->world_angular_velocity_zero_depth);
	VECTOR_ADD(point_velocity, *rb->velocity, cross_result);
	speed = (float)fabs(vector_xyz_dot_product_function(normal, &point_velocity));
	material = ((OBSTACLE_ENTITY *)obstacle_en->data)->material;
	((OBSTACLE_ENTITY *)obstacle_en->data)->collided = 1;
	if ((speed > 0.25f || penetration_depth > 0.03f) && material->moveable)
	{
		if (!*cube_created)
		{
			int object_id;

			object_id = ((OBSTACLE_ENTITY *)obstacle_en->data)->object_shape;
			*obstacle_rb = get_physics_cube(rb);
			obstacle_rb_data = RB_DATA_PTR((*obstacle_rb)->id);
			obstacle_rb_data->object_id = object_id;
			obstacle_rb_data->body = ((OBSTACLE_ENTITY *)obstacle_en->data)->body;
			obstacle_rb_data->material = material;
			obstacle_rb_data->point_mass_list = obstacle_rb_data->body->point_mass_list;
			obstacle_rb_data->collision_sphere_list = obstacle_rb_data->body->collision_sphere_list;
			obstacle_rb_data->interpolant = ((OBSTACLE_ENTITY *)obstacle_en->data)->interpolant;
			set_rigid_body_active(*obstacle_rb, 1);
			rb_id = (*obstacle_rb)->id;
			((OBSTACLE_ENTITY *)obstacle_en->data)->physics_id = rb_id;
			(*obstacle_rb)->type = RIGID_BODY_TYPE_CUBE;
			initialise_rigid_body(*obstacle_rb, obstacle_en, object_id, 2, material);
			*cube_created = 1;
			obstacle_rb_data->collision_spheres_valid = 0;
			en = fn_get_entity_first_child[obstacle_en->type][LIST_TYPE_FRAGMENT](obstacle_en, LIST_TYPE_FRAGMENT);
			if (!en)
				en = fn_get_entity_parent[obstacle_en->type][LIST_TYPE_FRAGMENT](obstacle_en, LIST_TYPE_FRAGMENT);
			while (en)
			{
				((OBSTACLE_ENTITY *)en->data)->collided = 1;
				if (!((OBSTACLE_ENTITY *)en->data)->physics_object && en != obstacle_en)
				{
					fragment_rb = get_physics_cube(rb);
					fragment_rb_data = RB_DATA_PTR(fragment_rb->id);
					fragment_rb_data->object_id = ((OBSTACLE_ENTITY *)en->data)->object_shape;
					fragment_rb_data->body = ((OBSTACLE_ENTITY *)en->data)->body;
					fragment_rb_data->material = ((OBSTACLE_ENTITY *)en->data)->material;
					fragment_rb_data->point_mass_list = fragment_rb_data->body->point_mass_list;
					fragment_rb_data->collision_sphere_list = fragment_rb_data->body->collision_sphere_list;
					fragment_rb_data->interpolant = ((OBSTACLE_ENTITY *)en->data)->interpolant;
					set_rigid_body_active(fragment_rb, 1);
					((OBSTACLE_ENTITY *)en->data)->physics_id = fragment_rb->id;
					fragment_rb->type = RIGID_BODY_TYPE_CUBE;
					initialise_rigid_body(fragment_rb, en, fragment_rb_data->object_id, 2, material);
					fragment_rb_data->collision_spheres_valid = 0;
					delete_entity_from_parents_child_list(en, LIST_TYPE_FRAGMENT);
				}
				if (fn_get_entity_parent[en->type][LIST_TYPE_FRAGMENT](en, LIST_TYPE_FRAGMENT) &&
					fn_get_entity_child_succ[en->type][LIST_TYPE_FRAGMENT](en, LIST_TYPE_FRAGMENT))
					en = fn_get_entity_child_succ[en->type][LIST_TYPE_FRAGMENT](en, LIST_TYPE_FRAGMENT);
				else
					en = fn_get_entity_first_child[en->type][LIST_TYPE_FRAGMENT](en, LIST_TYPE_FRAGMENT);
			}
		}
	}
	else
		*obstacle_rb = (RIGID_BODY *)((OBSTACLE_ENTITY *)obstacle_en->data)->physics_object;
	VECTOR_SUBTRACT(obstacle_point, *entry_point, *obstacle_position);
	rewind_rigid_body_rigid_body_collision(*obstacle_rb, rb, obstacle_position, penetration_depth, &obstacle_point, normal);
	resolve_rigid_body_rigid_body_collision(*obstacle_rb, rb, obstacle_position, &obstacle_point, normal, delta_time);
}

/* Tells the game when a player's car drives through a bonus. */
// FUNCTION: 0x506790
void check_cars_with_bonuses(void)
{
	ENTITY *bonus_en;
	BONUS_ENTITY *raw;
	int active;
	int collected;
	int object_id;
	VECTOR *bonus_position;
	float bonus_radius;
	DATABASE_BODY *bonus_body;
	VIEWPOINT bonus_attitude;
	int list;
	LINKED_LIST_ELEMENT *list_element;
	RIGID_BODY *current_rb;
	CAR_STATE *current_rb_data;
	float sqr_range;
	float min_sqr_range;
	float current_rb_radius;
	COLLISION_SPHERE *bonus_sphere;
	VECTOR *scale;
	VECTOR sphere_position;
	COLLISION_SPHERE test_sphere;
	COLLISION_SPHERE *current_rb_sphere;
	int loop;
	COLLISION_SPHERE current_sphere;
	VECTOR entry_point;
	float penetration_depth;
	VECTOR normal;

	if (!get_track_entity())
		return;
	bonus_en = fn_get_entity_first_child[get_track_entity()->type][LIST_TYPE_BONUS](get_track_entity(), LIST_TYPE_BONUS);
	while (bonus_en)
	{
		raw = bonus_en->data;
		active = raw->active;
		collected = raw->collected;
		if (active && !collected)
		{
			object_id = ((BONUS_ENTITY *)bonus_en->data)->object_id;
			bonus_position = &((BONUS_ENTITY *)bonus_en->data)->viewpoint.position;
			bonus_radius = get_object_3d_radius(object_id);
			bonus_body = ((BONUS_ENTITY *)bonus_en->data)->body;
			copy_matrix(&bonus_attitude, &((BONUS_ENTITY *)bonus_en->data)->viewpoint);
			for (list = 0; list < NUMBER_OF_RIGID_BODY_LISTS; list++)
			{
				list_element = get_rigid_body_list(list)->first_element;
				while (list_element)
				{
					current_rb = (RIGID_BODY *)(list_element + 1);
					if (current_rb->en->type == ENTITY_TYPE_CAR)
					{
						current_rb_data = RB_DATA_PTR(current_rb->id);
						current_rb_radius = get_object_3d_radius(current_rb_data->object_id);
						sqr_range = vector_xyz_sqr_range(bonus_position, current_rb->position);
						min_sqr_range = (current_rb_radius + bonus_radius) * (current_rb_radius + bonus_radius);
						if (sqr_range <= min_sqr_range)
						{
							if (!current_rb_data->collision_spheres_valid)
								calculate_collision_spheres(current_rb_data, current_rb->attitude, current_rb->position);
							bonus_sphere = bonus_body->collision_sphere_list;
							while (bonus_sphere)
							{
								scale = &((BONUS_ENTITY *)bonus_en->data)->scale;
								VECTOR_MULTIPLY(sphere_position, bonus_sphere->position, *scale);
								multiply_3d_matrix_vector(&test_sphere.position, &bonus_attitude, &sphere_position);
								VECTOR_ADD(test_sphere.position, test_sphere.position, *bonus_position);
								test_sphere.radius = bonus_sphere->radius * scale->w;
								loop = 0;
								current_rb_sphere = current_rb_data->collision_sphere_list;
								while (current_rb_sphere)
								{
									VECTOR_COPY(current_sphere.position, current_rb_data->collision_spheres[loop]);
									current_sphere.radius = current_rb_data->collision_spheres[loop].w;
									if (get_3d_sphere_sphere_intersection(&test_sphere, &current_sphere, &entry_point, &normal, &penetration_depth))
									{
										if (((CAR_ENTITY *)current_rb->en->data)->control_type == CONTROL_TYPE_PLAYER)
											notify_entity(MESSAGE_TYPE_GAMEPLAY_AI, get_gameplay_entity(), current_rb->en, bonus_en);
									}
									VECTOR_SCALE_ADD(current_sphere.position, current_rb->attitude->xv,
										current_rb_sphere->position.x * -2.0f * current_rb->body_data_scaling_vector.x,
										current_rb_data->collision_spheres[loop]);
									if (get_3d_sphere_sphere_intersection(&test_sphere, &current_sphere, &entry_point, &normal, &penetration_depth))
									{
										if (((CAR_ENTITY *)current_rb->en->data)->control_type == CONTROL_TYPE_PLAYER)
											notify_entity(MESSAGE_TYPE_GAMEPLAY_AI, get_gameplay_entity(), current_rb->en, bonus_en);
									}
									loop++;
									current_rb_sphere = current_rb_sphere->next;
								}
								bonus_sphere = bonus_sphere->next;
							}
						}
					}
					list_element = list_element->next;
				}
			}
		}
		bonus_en = fn_get_entity_child_succ[bonus_en->type][LIST_TYPE_BONUS](bonus_en, LIST_TYPE_BONUS);
	}
}
/* The ground under a collision point, from the heights a little ahead of it and behind it. */
// FUNCTION: 0x506b10
void calculate_terrain_elevation(RIGID_BODY *rb, COLLISION_POINT *collision_point, VECTOR *world_point, VECTOR *elevation_point,
	VECTOR *normal, float delta_time)
{
	VECTOR relative_point;
	float distance_value;
	unsigned int texture_id;
	VECTOR tangent;
	float t;
	float sink_factor;
	VECTOR sideways;
	VECTOR cross_result;
	float amplitude;
	VECTOR temp;
	VECTOR point_velocity;
	VECTOR temp2;
	int texture_index;
	VECTOR distance_vector;
	float vel_mag;
	float interpolant;

	if (rb->type == RIGID_BODY_TYPE_VEHICLE)
	{
		VECTOR_SUBTRACT(relative_point, collision_point->world_position, rb->world_centre_of_gravity);
		vector_xyz_cross_product_function(&cross_result, &relative_point, &rb->world_angular_velocity_zero_depth);
	}
	else
		vector_xyz_cross_product_function(&cross_result, &collision_point->world_position, &CUBE_DATA(rb)->angular_velocity);
	VECTOR_ADD(point_velocity, *rb->velocity, cross_result);
	/* the original makes both calls and uses neither result */
	vel_mag = vector_xyz_dot_product_function(&point_velocity, &collision_point->terrain_direction);
	vel_mag = vector_xyz_dot_product_function(&rb->attitude->zv, &collision_point->terrain_direction);
	VECTOR_SET(sideways, collision_point->terrain_direction.z, 0, -collision_point->terrain_direction.x, 0);
	VECTOR_SUBTRACT(distance_vector, *world_point, collision_point->terrain_look_ahead_point);
	distance_value = vector_xyz_dot_product_function(&sideways, &distance_vector);
	if (collision_point->terrain_t_value > collision_point->terrain_gap || collision_point->terrain_t_value < 0 ||
		(float)fabs(distance_value) > collision_point->terrain_gap * 0.25f)
		calculate_terrain_look_ahead(rb, collision_point, world_point, &point_velocity, &collision_point->terrain_look_ahead_point,
			&collision_point->terrain_look_ahead_normal, &collision_point->terrain_look_behind_point,
			&collision_point->terrain_look_behind_normal, 1.0f);
	VECTOR_SUBTRACT(tangent, *world_point, collision_point->terrain_look_behind_point);
	collision_point->terrain_t_value = vector_xz_dot_product_function(&tangent, &collision_point->terrain_direction);
	t = collision_point->terrain_t_value * collision_point->one_over_terrain_gap;
	VECTOR_SUBTRACT(temp, collision_point->terrain_look_ahead_point, collision_point->terrain_look_behind_point);
	VECTOR_SCALE_ADD(*elevation_point, temp, t, collision_point->terrain_look_behind_point);
	interpolant = CLAMP(t, 0, 1.0f);
	VECTOR_SUBTRACT(temp2, collision_point->terrain_look_ahead_normal, collision_point->terrain_look_behind_normal);
	VECTOR_SCALE_ADD(*normal, temp2, interpolant, collision_point->terrain_look_behind_normal);
	amplitude = 0;
	if (collision_point->collision_type == 2)
	{
		amplitude = get_terrain_elevation_bump(collision_point);
		VECTOR_SCALE_ADD(*elevation_point, *normal, amplitude, *elevation_point);
	}
	/* the surface changes when the wheel is no longer deep in the last one */
	sink_factor = get_database_track_surface_info_data(collision_point->surface_type)->surface_ai_grip_modifier;
	if ((float)fabs(amplitude) - sink_factor < 0.01f)
	{
		texture_id = get_3d_ground_last_elevation_system_texture(collision_point->terrain_cache);
		if (OBJECT_3D_ID_VALID(texture_id) && !OBJECT_3D_IDS_EQUAL(texture_id, collision_point->texture_id))
		{
			int new_surface_type;

			texture_index = ((OBJECT_3D_ID *)&texture_id)->number;
			new_surface_type = texture_surface_types[texture_index];
			if (collision_point->surface_type != new_surface_type)
			{
				collision_point->on_surface_timer = 0;
				collision_point->texture_id = texture_id;
				collision_point->texture_index = texture_index;
				if (collision_point->wheel_data)
				{
					collision_point->wheel_data->delta_wheel_angle = 0;
					collision_point->wheel_data->wheel_angle = 0;
				}
			}
			collision_point->surface_type = new_surface_type;
		}
	}
}

/* Finds the heights ahead of a collision point and behind it, in the direction it moves; a vehicle's don't cross the walls. */
// FUNCTION: 0x506fd0
void calculate_terrain_look_ahead(RIGID_BODY *rb, COLLISION_POINT *collision_point, VECTOR *world_point, VECTOR *point_velocity,
	VECTOR *look_ahead_point, VECTOR *look_ahead_normal, VECTOR *look_behind_point, VECTOR *look_behind_normal, float scale)
{
	float nearest_w;
	int number_of_lines;
	VECTOR delta;
	int loop;
	float nearest_z;
	VECTOR line_start;
	float distance1;
	VECTOR second_normal;
	VECTOR end;
	VECTOR second_delta;
	float top;
	VECTOR intersection;
	float distance2;
	float height;
	float nearest_distance;
	VECTOR relative_point;
	VECTOR direction;
	VECTOR cross_result;
	VECTOR line_normal;
	float nearest_x;
	VECTOR start;
	float nearest_y;
	VECTOR line_end;
	TRACK_BOUNDARY_LINE *lines;

	VECTOR_COPY(direction, *point_velocity);
	direction.y = 0;
	if (vector_xyz_sqr_magnitude(&direction) > 1.0f)
		vector_xyz_safe_normalise_function(&direction, &direction);
	else
	{
		VECTOR_COPY(direction, rb->attitude->zv);
		if (vector_xyz_dot_product_function(&rb->attitude->zv, point_velocity) < 0)
			VECTOR_NEGATE(direction);
	}
	collision_point->terrain_gap = (float)fabs(vector_xyz_dot_product_function(rb->velocity, &rb->attitude->zv)) * physics_look_ahead_time;
	collision_point->terrain_gap = CLAMP(collision_point->terrain_gap, 0.25f, 5.0f);
	VECTOR_SCALE_ADD(*look_ahead_point, direction, collision_point->terrain_gap, *world_point);
	VECTOR_SUBTRACT(relative_point, *look_ahead_point, *rb->position);
	if (rb->type == RIGID_BODY_TYPE_VEHICLE)
		vector_xyz_cross_product_function(&cross_result, &relative_point, &VEHICLE_DATA(rb)->angular_velocity[0]);
	else
		vector_xyz_cross_product_function(&cross_result, &relative_point, &CUBE_DATA(rb)->angular_velocity);
	VECTOR_SCALE_ADD(*look_ahead_point, cross_result, rigid_body_delta_time, *look_ahead_point);
	if (rb->type == RIGID_BODY_TYPE_VEHICLE)
	{
		VECTOR_SET(line_start, 0, 0, 0, 0);
		VECTOR_SET(line_end, 0, 0, 0, 0);
		nearest_x = look_behind_point->x, nearest_y = look_behind_point->y, nearest_z = look_behind_point->z, nearest_w = look_behind_point->w;
		nearest_distance = 1.0f;
		lines = get_track_boundary_lines(world_point->x, world_point->z, &number_of_lines);
		VECTOR_COPY(start, *world_point);
		VECTOR_COPY(end, *look_behind_point);
		start.y = 0;
		end.y = 0;
		for (loop = 0; loop < number_of_lines; loop++)
		{
			line_start.x = lines[loop].x;
			line_start.y = 0;
			line_start.z = lines[loop].z;
			VECTOR_COPY(line_end, line_start);
			line_end.x += lines[loop].direction_x * lines[loop].length;
			line_end.z += lines[loop].direction_z * lines[loop].length;
			if (infinite_line_line_2d_intercept(line_start, line_end, start, end, &intersection, &distance1, &distance2) &&
				distance1 >= 0 && distance1 <= 1.0f && distance2 >= 0 && distance2 <= 1.0f && distance1 < nearest_distance)
			{
				delta.x = line_start.x - line_end.x;
				delta.z = line_start.z - line_end.z;
				VECTOR_SET(line_normal, delta.z, 0, -delta.x, 0);
				vector_xyz_safe_normalise_function(&line_normal, &line_normal);
				nearest_distance = distance1;
				nearest_x = line_normal.x * 0.01f + intersection.x, nearest_y = line_normal.y * 0.01f + intersection.y,
					nearest_z = line_normal.z * 0.01f + intersection.z, nearest_w = line_normal.w * 0.01f + intersection.w;
			}
		}
		if (nearest_distance < 1.0f)
			start.x = nearest_x, start.y = nearest_y, start.z = nearest_z, start.w = nearest_w;
		VECTOR_COPY(*look_behind_point, start);
		VECTOR_COPY(*look_behind_normal, *look_ahead_normal);
		if (get_3d_ground_elevation(*look_behind_point, &top, &height, look_behind_normal, collision_point->terrain_cache))
			look_behind_point->y = height;
		else
		{
			look_behind_point->y = world_point->y;
			if (rb->en->type == ENTITY_TYPE_OBSTACLE)
				release_obstacle_physics_cube(rb->en, 0, 1);
		}
		lines = get_track_boundary_lines(look_ahead_point->x, look_ahead_point->z, &number_of_lines);
		VECTOR_COPY(start, *look_ahead_point);
		VECTOR_COPY(end, *look_behind_point);
		start.y = 0;
		end.y = 0;
		for (loop = 0; loop < number_of_lines; loop++)
		{
			line_start.x = lines[loop].x;
			line_start.y = 0;
			line_start.z = lines[loop].z;
			VECTOR_COPY(line_end, line_start);
			line_end.x += lines[loop].direction_x * lines[loop].length;
			line_end.z += lines[loop].direction_z * lines[loop].length;
			if (infinite_line_line_2d_intercept(line_start, line_end, start, end, &intersection, &distance1, &distance2) &&
				distance1 >= 0 && distance1 <= 1.0f && distance2 >= 0 && distance2 <= 1.0f)
			{
				second_delta.x = line_start.x - line_end.x;
				second_delta.z = line_start.z - line_end.z;
				VECTOR_SET(second_normal, second_delta.z, 0, -second_delta.x, 0);
				vector_xyz_safe_normalise_function(&second_normal, &second_normal);
				VECTOR_COPY(*look_ahead_point, intersection);
				VECTOR_SCALE_ADD(*look_ahead_point, second_normal, 0.05f, *look_ahead_point);
				VECTOR_COPY(start, *look_ahead_point);
				start.y = 0;
			}
		}
	}
	else
	{
		VECTOR_COPY(*look_behind_point, *world_point);
		VECTOR_COPY(*look_behind_normal, *look_ahead_normal);
		VECTOR_SCALE_ADD(*look_behind_point, collision_point->terrain_direction, -0.1f, *look_behind_point);
		if (get_3d_ground_elevation(*look_behind_point, &top, &height, look_behind_normal, collision_point->terrain_cache))
			look_behind_point->y = height;
		else if (rb->en->type == ENTITY_TYPE_OBSTACLE)
			release_obstacle_physics_cube(rb->en, 0, 1);
	}
	top = look_ahead_point->y + 1.0f;
	top += 10.0f;
	number_of_terrain_checks += 1.0f;
	if (get_3d_ground_elevation(*look_ahead_point, &top, &height, look_ahead_normal, collision_point->terrain_cache))
		look_ahead_point->y = height;
	else
	{
		look_ahead_point->y = world_point->y;
		if (rb->en->type == ENTITY_TYPE_OBSTACLE)
			release_obstacle_physics_cube(rb->en, 0, 1);
	}
	collision_point->terrain_gap = vector_xyz_range(look_behind_point, look_ahead_point);
	if (collision_point->terrain_gap <= 0)
	{
		collision_point->one_over_terrain_gap = 1.0f;
		VECTOR_SET(collision_point->terrain_direction, 0, 0, 1.0f, 0);
	}
	else
	{
		collision_point->one_over_terrain_gap = 1.0f / collision_point->terrain_gap;
		VECTOR_SUBTRACT(collision_point->terrain_direction, *look_ahead_point, *look_behind_point);
		vector_xyz_normalise_given_magnitude_function(&collision_point->terrain_direction, &collision_point->terrain_direction,
			collision_point->terrain_gap);
	}
}
/* How far the ground's bumps are above the surface a wheel has sunk into. */
// FUNCTION: 0x507a60
float get_terrain_elevation_bump(COLLISION_POINT *collision_point)
{
	SURFACE_STRUCT *surface_info = get_database_track_surface_info_data(collision_point->surface_type);
	float on_surface_timer;
	float sink_factor;
	float sink_depth;

	sink_factor = surface_info->surface_ai_grip_modifier;
	collision_point->on_surface_timer += rigid_body_delta_time;
	if (collision_point->on_surface_timer < 0)
		on_surface_timer = 0;
	else
		on_surface_timer = collision_point->on_surface_timer > 0.5f ? 0.5f : collision_point->on_surface_timer;
	if (sink_factor)
		sink_factor = on_surface_timer * 2.0f * sink_factor;
	if (sink_factor < -surface_info->bump_amplitude)
		sink_depth = -surface_info->bump_amplitude;
	else
		sink_depth = sink_factor > surface_info->bump_amplitude ? surface_info->bump_amplitude : sink_factor;
	collision_point->terrain_amplitude = (float)sin(surface_info->bump_frequency * collision_point->wheel_data->wheel_angle) *
		surface_info->bump_amplitude;
	return collision_point->terrain_amplitude - sink_depth;
}

// FUNCTION: 0x507b40
void calculate_collision_spheres(CAR_STATE *rb_data, VIEWPOINT *attitude, VECTOR *position)
{
	COLLISION_SPHERE *sphere = rb_data->collision_sphere_list;
	int loop = 0;

	rb_data->collision_spheres_valid = 1;
	while (sphere)
	{
		VECTOR sphere_position;

		VECTOR_MULTIPLY(sphere_position, sphere->position, rb_data->rb->body_data_scaling_vector);
		multiply_3d_matrix_vector(&rb_data->collision_spheres[loop], attitude, &sphere_position);
		VECTOR_ADD(rb_data->collision_spheres[loop], rb_data->collision_spheres[loop], *position);
		rb_data->collision_spheres[loop].w = sphere->radius * rb_data->rb->body_data_scaling_vector.w;
		loop++;
		sphere = sphere->next;
	}
}

/* Remembers on which side a body touches something and how near that is. */
// FUNCTION: 0x507c20
void physics_set_collision_type(RIGID_BODY *rb, VECTOR *centre_position, VECTOR *collision_point, float object_radius,
	float dot_product, int start_type)
{
	VECTOR rb_to_collision;
	float range;
	float dot;

	VECTOR_SUBTRACT(rb_to_collision, *collision_point, *centre_position);
	range = vector_xyz_magnitude(&rb_to_collision);
	if (range > 0)
		vector_xyz_normalise_given_magnitude_function(&rb_to_collision, &rb_to_collision, range);
	range -= object_radius;
	dot = vector_xyz_dot_product_function(&rb_to_collision, &rb->attitude->zv);
	if (dot > 0.707f)
	{
		range -= (1.0f - dot) * rb->x_max + dot * rb->z_max;
		rb->collision_type |= start_type;
	}
	else if (dot < -0.707)
	{
		range -= -dot * -rb->z_min + (1.0f + dot) * rb->x_max;
		rb->collision_type |= start_type << 1;
	}
	else
	{
		dot = vector_xyz_dot_product_function(&rb_to_collision, &rb->attitude->xv);
		if (dot > 0)
		{
			range -= (1.0f - dot) * rb->z_max + dot * rb->x_max;
			rb->collision_type |= start_type << 3;
		}
		else
		{
			range -= -dot * -rb->x_min + (1.0f + dot) * rb->z_max;
			rb->collision_type |= start_type << 2;
		}
	}
	rb->collision_type_range = MIN(rb->collision_type_range, range);
	rb->collision_type_range = MAX(rb->collision_type_range, 0);
	rb->collision_dot_product = dot_product;
}

/* For a camera's sphere against a car's: where the camera has to go instead. */
// FUNCTION: 0x507de0
int collision_check_sphere_with_rigid_body(COLLISION_SPHERE *sphere, RIGID_BODY *rb, VECTOR *new_position)
{
	if (rb->active_flag)
	{
		float penetration_depth;
		VECTOR entry_point;
		VECTOR normal;
		COLLISION_SPHERE current_sphere;
		CAR_STATE *current_rb_data = RB_DATA_PTR(rb->id);

		VECTOR_COPY(current_sphere.position, *rb->position);
		current_sphere.radius = current_rb_data->car->camera_collision_sphere_radius;
		current_sphere.next = NULL;
		if (get_3d_sphere_sphere_intersection(&current_sphere, sphere, &entry_point, &normal, &penetration_depth))
		{
			VECTOR_SCALE_ADD(*new_position, normal, sphere->radius, entry_point);
			return 1;
		}
	}
	return 0;
}

/* Sounds, vibrations and the messages to the game for two bodies that hit each other. */
// FUNCTION: 0x507eb0
void play_rigid_body_collision_effects(RIGID_BODY *rb1, RIGID_BODY *rb2, VECTOR entry_point, VECTOR normal)
{
	float force;
	float volume;
	CAR_STATE *rb_data;

	force = vector_xyz_dot_product_function(&normal, rb1->velocity);
	force -= vector_xyz_dot_product_function(&normal, rb2->velocity);
	force = (float)fabs(force);
	if (rb1->en->type == ENTITY_TYPE_CAR)
	{
		rb_data = RB_DATA_PTR(rb1->id);
		rb_data->car_collision = 1;
		if (rb2->en->type == ENTITY_TYPE_CAR)
		{
			if (!rb_data->collision_timer)
			{
				if (force < 3.0f)
				{
					volume = force / 3.0f;
					volume = CLAMP(volume, 0, 1.0f);
					play_any_sound(RANDOM_NUMBER() % 2 + 14, &entry_point, rb1->velocity, volume);
				}
				else if (force < 10.0f)
				{
					volume = force / 10.0f;
					volume = CLAMP(volume, 0.8f, 1.0f);
					play_any_sound(RANDOM_NUMBER() % 2 + 16, &entry_point, rb1->velocity, volume);
				}
				else
				{
					volume = force / 17.0f;
					volume = CLAMP(volume, 1.0f, 1.0f);
					play_any_sound(RANDOM_NUMBER() % 2 + 12, &entry_point, rb1->velocity, volume);
				}
				start_car_collision_vibration(rb1, rb2, force);
				start_car_collision_vibration(rb2, rb1, force);
				rb_data->collision_timer = 0.5f;
			}
			if (((CAR_ENTITY *)rb1->en->data)->control_type == CONTROL_TYPE_PLAYER ||
				((CAR_ENTITY *)rb2->en->data)->control_type == CONTROL_TYPE_PLAYER)
				notify_entity(MESSAGE_TYPE_GAMEPLAY_PER_CAR_COLLISION, get_gameplay_entity(), rb1->en, rb2->en);
		}
	}
	if (rb2->en->type == ENTITY_TYPE_CAR && ((CAR_ENTITY *)rb2->en->data)->control_type == CONTROL_TYPE_PLAYER &&
		rb1->en->type == ENTITY_TYPE_OBSTACLE)
	{
		rb_data = RB_DATA_PTR(rb2->id);
		if (!rb_data->collision_timer)
		{
			volume = force / 10.0f;
			volume = CLAMP(volume, 0, 1.0f);
			play_any_sound(RANDOM_NUMBER() % 3 + 9, &entry_point, rb1->velocity, volume);
			start_car_collision_vibration(rb1, rb2, force);
			rb_data->collision_timer = 0.2f;
		}
		((OBSTACLE_ENTITY *)rb1->en->data)->collided = 1;
		notify_entity(MESSAGE_TYPE_GAMEPLAY_364, get_gameplay_entity(), rb2->en, rb1->en, force);
	}
}

// FUNCTION: 0x508280
void play_wall_collision_effects(RIGID_BODY *rb, VECTOR collision_point, VECTOR normal, int boundary_type)
{
	float force;
	float speed;
	CAR_STATE *rb_data;
	struct CAR_CONTROL_STRUCT *car_model;
	float volume;

	if (rb->en->type == ENTITY_TYPE_CAR && ((CAR_ENTITY *)rb->en->data)->control_type == CONTROL_TYPE_PLAYER)
	{
		car_model = ((CAR_ENTITY *)rb->en->data)->car_model;
		rb_data = RB_DATA_PTR(rb->id);
		if (car_model)
		{
			force = (float)fabs(vector_xyz_dot_product_function(&normal, rb->velocity));
			if (!rb_data->collision_timer)
			{
				if (force < 1.0f)
				{
					volume = force * 1.0f;
					volume = CLAMP(volume, 0, 1.0f);
					play_any_sound(RANDOM_NUMBER() % 2 + 14, &collision_point, rb->velocity, volume);
				}
				else if (force < 3.0f)
				{
					volume = force / 3.0f;
					volume = CLAMP(volume, 0.8f, 1.0f);
					play_any_sound(RANDOM_NUMBER() % 2 + 16, &collision_point, rb->velocity, volume);
				}
				else
				{
					volume = force / 5.0f;
					volume = CLAMP(volume, 1.0f, 1.0f);
					play_any_sound(RANDOM_NUMBER() % 2 + 12, &collision_point, rb->velocity, volume);
				}
				rb_data->collision_timer = 0.5f;
				if (get_replay_mode() != REPLAY_MODE_PLAYING)
				{
					int player_id;

					player_id = gameplay_get_car_player_id(rb->en);
					speed = (float)fabs(((CAR_ENTITY *)rb->en->data)->speed);
					if (speed > 2.0f)
					{
						player_id = gameplay_get_car_player_id(rb->en);
						if (force < 1.0f)
							start_vibration(player_id, 1, 0);
						else if (force < 3.0f)
							start_vibration(player_id, 2, 0);
						else
							start_vibration(player_id, 3, 0);
					}
				}
			}
			switch (boundary_type)
			{
				case TRACK_BOUNDARY_METAL:
				case TRACK_BOUNDARY_STONE:
					add_sparks(&collision_point, &rb->attitude->yv, rb->velocity, &rb->collision_points[0].terrain_elevation_point, frame_time);
					break;
			}
		}
	}
}

// FUNCTION: 0x508550
void start_car_vibration(RIGID_BODY *rb)
{
	if (rb->en->type == ENTITY_TYPE_CAR)
	{
		DATABASE_TRACK *track_data = (DATABASE_TRACK *)((LINKED_LIST_ELEMENT *)get_gameflow_current_track_element() + 1);

		if (track_data->track_group_type == 1 || track_data->track_group_type == 6)
		{
			CAR_STATE *rb_data = RB_DATA_PTR(rb->id);
			int player_id = gameplay_get_car_player_id(rb->en);

			if (!rb_data->collision_timer && player_id >= 0 && player_id < maximum_local_players)
			{
				start_vibration(player_id, 10, 0);
				rb_data->collision_timer = 0.5f;
			}
		}
	}
}

// FUNCTION: 0x5085d0
void start_car_collision_vibration(RIGID_BODY *other_rb, RIGID_BODY *rb, float force)
{
	if (get_replay_mode() != REPLAY_MODE_PLAYING && rb->en->type == ENTITY_TYPE_CAR &&
		((CAR_ENTITY *)rb->en->data)->control_type == CONTROL_TYPE_PLAYER)
	{
		int player_id = gameplay_get_car_player_id(rb->en);

		if ((float)fabs(((CAR_ENTITY *)rb->en->data)->speed) > 2.0f)
		{
			if (force < 3.0f)
				start_vibration(player_id, 1, 0);
			else if (force < 10.0f)
				start_vibration(player_id, 2, 0);
			else
				start_vibration(player_id, 3, 0);
		}
	}
}
