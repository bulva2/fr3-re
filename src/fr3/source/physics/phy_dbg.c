/* \fr3\source\physics\phy_dbg.c: writes rigid bodies to files, compares two such files and prints every member of a body to a log.
   The member names are the original ones, from the printed text; the function names are ours. Original range 0x508c90-0x50b1b5. */

#include <stddef.h>
#include <string.h>
#include <debug.h>
#include <files.h>
#include <safestr.h>
#include <entity.h>
#include <ent_data.h>
#include <vector.h>

#define NUMBER_OF_DEPTHS 5
#define NUMBER_OF_COLLISION_POINTS 14
#define NUMBER_OF_WHEELS 4
#define RIGID_BODY_TYPE_CAR 5
#define MAX_FILENAME_LENGTH 64
#define MAX_LOCATION_LENGTH 32

typedef struct
{
	VECTOR x;
	VECTOR y;
	VECTOR z;
	VECTOR w;
} MATRIX_4X4;

typedef struct
{
	MATRIX_4X4 world_friction_attitude;
	VECTOR original_position;
	VECTOR world_original_position;
	VECTOR friction_vector;
	VECTOR raw_applied_force;
	VECTOR dynamic_actual_applied_force;
	VECTOR actual_applied_force;
	float x_fmax;
	float z_fmax;
	float friction_max;
	float friction_value;
	float magic_grip_number;
	float gameplay_friction_value_addition;
	float model_camber_angle;
	float world_camber_angle;
	float world_camber_angle_cosine;
	float rpm;
	float delta_wheel_angle;
	float wheel_angle;
	float wheel_heading;
	float slip_angle;
	float slip_ratio;
	float raw_slip_angle;
	float raw_slip_ratio;
	float lateral_wheel_slip_angle;
	float longitudinal_wheel_slip_ratio;
	float delta_extension;
	float spring_tension[NUMBER_OF_DEPTHS];
	float spring_acceleration[NUMBER_OF_DEPTHS];
	float spring_damping[NUMBER_OF_DEPTHS];
	float spring_velocity[NUMBER_OF_DEPTHS];
	float spring_extension[NUMBER_OF_DEPTHS];
	unsigned char powered;
} WHEEL_DATA;

typedef struct
{
	VECTOR position[NUMBER_OF_DEPTHS];
	VECTOR world_position;
	int collision_type;
	int texture_index;
	int texture_id;
	float friction_coe;
	float coefficient_of_restitution;
	VECTOR terrain_normal;
	VECTOR terrain_direction;
	VECTOR terrain_elevation_point;
	VECTOR terrain_look_behind_point;
	VECTOR terrain_look_behind_normal;
	VECTOR terrain_look_ahead_point;
	VECTOR terrain_look_ahead_normal;
	float terrain_gap;
	float terrain_t_value;
	float on_surface_timer;
	float terrain_amplitude;
	float one_over_terrain_gap;
	int terrain_cache;
	unsigned char terrain_collision;
	WHEEL_DATA *wheel_data;
	unsigned char id;
	unsigned char do_terrain_check;
	unsigned char surface_type;
	unsigned char force_type;
	unsigned char sliding;
} COLLISION_POINT;

/* What changes while the physics steps run, for every depth of the integration. */
typedef struct
{
	MATRIX_4X4 attitude[NUMBER_OF_DEPTHS];
	MATRIX_4X4 delta_attitude[NUMBER_OF_DEPTHS];
	MATRIX_4X4 body_inertia_tensor;
	MATRIX_4X4 inverse_body_inertia_tensor;
	MATRIX_4X4 inverse_world_inertia_tensor[NUMBER_OF_DEPTHS];
	VECTOR torque[NUMBER_OF_DEPTHS];
	VECTOR linear_force[NUMBER_OF_DEPTHS];
	VECTOR angular_momentum[NUMBER_OF_DEPTHS];
	VECTOR angular_velocity[NUMBER_OF_DEPTHS];
	VECTOR position_cm[NUMBER_OF_DEPTHS];
	VECTOR velocity_cm[NUMBER_OF_DEPTHS];
	VECTOR acceleration_cm[NUMBER_OF_DEPTHS];
} BODY_DATA;

typedef struct
{
	signed char id;
	unsigned char type;
	unsigned char active_flag;
	char data_3;
	unsigned char inertial_mass_type;
	unsigned char number_of_collision_points;
	unsigned char collided_count;
	unsigned char next_free_force;
	char *name;
	ENTITY *en;
	float mass;
	float inverse_mass;
	float energy;
	float heading;
	int collision_type;
	float collision_dot_product;
	float collision_type_range;
	BODY_DATA *body_data;
	VECTOR *velocity;						/* these three point into body_data */
	VECTOR *position;
	MATRIX_4X4 *attitude;
	VECTOR centre_of_gravity;
	VECTOR delta_velocity_cm;
	VECTOR physics_angular_damping;
	VECTOR world_centre_of_gravity;
	VECTOR body_data_scaling_vector;
	VECTOR world_angular_velocity_zero_depth;
	COLLISION_POINT *collision_points;
	float x_min;
	float y_min;
	float z_min;
	float x_max;
	float y_max;
	float z_max;
	float physics_linear_damping;
} RIGID_BODY;

#define FLOAT_BITS(x) (*(int *)&(x))
#define VECTOR_BITS(v) FLOAT_BITS((v).x), FLOAT_BITS((v).y), FLOAT_BITS((v).z), FLOAT_BITS((v).w)
#define MATRIX_BITS(m) VECTOR_BITS((m).x), VECTOR_BITS((m).y), VECTOR_BITS((m).z), VECTOR_BITS((m).w)

#define VECTOR_FORMAT "[%#08x, %#08x, %#08x, %#08x]"
#define MATRIX_FORMAT "x-" VECTOR_FORMAT " y-" VECTOR_FORMAT " z-" VECTOR_FORMAT " w-" VECTOR_FORMAT

/* One line of the log: where the member lies in the file (body, collision point, offset), its name and its value. */
#define PRINT_INT(tabs, base, member) \
	print_data_location((base), &(base)->member); \
	log_printf(filename, "%s" tabs #member " : %d", data_location, (base)->member)
#define PRINT_FLOAT(tabs, base, member) \
	print_data_location((base), &(base)->member); \
	log_printf(filename, "%s" tabs #member " : %#08x", data_location, FLOAT_BITS((base)->member))
#define PRINT_VECTOR(tabs, base, member) \
	print_data_location((base), &(base)->member); \
	log_printf(filename, "%s" tabs #member " : " VECTOR_FORMAT, data_location, VECTOR_BITS((base)->member))

/* The body's own data has one value for every depth. */
#define PRINT_BODY_VECTORS(member) \
	for (depth = 0; depth < NUMBER_OF_DEPTHS; depth++) \
	{ \
		print_data_location(body, &body->body_data->member[depth]); \
		log_printf(filename, "%s\t" #member " depth %d: " VECTOR_FORMAT, data_location, depth, VECTOR_BITS(body->body_data->member[depth])); \
	}

/* These print the number of the collision point as the depth. */
#define PRINT_WHEEL_FLOATS(member) \
	for (depth = 0; depth < NUMBER_OF_DEPTHS; depth++) \
	{ \
		print_data_location(WHEEL, &WHEEL->member[depth]); \
		log_printf(filename, "%s\t\t\t\t" #member " depth %d : %#08x", data_location, loop, FLOAT_BITS(WHEEL->member[depth])); \
	}

#define POINT (&body->collision_points[loop])
#define WHEEL (body->collision_points[loop].wheel_data)

extern char *car_wheel_names[];
extern char *car_body_position_names[];
extern float rigid_body_delta_time;							/* the physics time step */
extern int get_rigid_body_frame_count(void);						/* frame number */
extern char *get_gameflow_track_name(void);						/* the race's track name */
extern float get_game_loop_time(void);
extern int get_entity_list_size(ENTITY *en, LIST_TYPES type);

void print_rigid_body(RIGID_BODY *body, char *filename);
void print_data_location(void *base, void *member);

int printed_body_id = 0;
int printed_collision_point = 0;
VECTOR phy_dbg_unread_vector = { 0.0f, 0.0f, 0.0f, 0.0f }; /* nothing reads it; type and file are guesses */
char data_location[MAX_LOCATION_LENGTH];

/* Writes a body, its data, its collision points and its wheels. */
// FUNCTION: 0x508c90
int write_rigid_body(RIGID_BODY *body, char *name, int number)
{
	RIGID_BODY file_body;
	BODY_DATA file_data;
	COLLISION_POINT point;
	char filename[MAX_FILENAME_LENGTH];
	int loop;
	FILE *fp;

	safe_sprintf(filename, MAX_FILENAME_LENGTH, "physics\\%s%d%d.dmp", name, body->id, number);
	fp = safe_fopen(filename, "wb");
	memcpy(&file_body, body, sizeof(RIGID_BODY));
	memcpy(&file_data, body->body_data, sizeof(BODY_DATA));
	file_body.en = NULL;
	file_body.name = NULL;
	file_body.collision_points = NULL;
	file_body.body_data = NULL;
	file_body.velocity = NULL;
	file_body.position = NULL;
	file_body.attitude = NULL;
	safe_fwrite(&file_body, sizeof(RIGID_BODY), 1, fp);
	safe_fwrite(&file_data, sizeof(BODY_DATA), 1, fp);
	for (loop = 0; loop < body->number_of_collision_points; loop++)
	{
		memcpy(&point, &body->collision_points[loop], sizeof(COLLISION_POINT));
		point.wheel_data = (WHEEL_DATA *)(body->collision_points[loop].wheel_data != NULL);
		point.terrain_cache = 0;
		safe_fwrite(&point, sizeof(COLLISION_POINT), 1, fp);
		if (body->collision_points[loop].wheel_data)
			safe_fwrite(body->collision_points[loop].wheel_data, sizeof(WHEEL_DATA), 1, fp);
	}
	safe_fclose(fp);
	return number;
}

/* Reports the first difference between two files of the same body. */
// FUNCTION: 0x508e50
int compare_rigid_body_files(int id, int number1, int number2)
{
	RIGID_BODY body2;
	FILE *fp2;
	FILE *fp1;
	COLLISION_POINT points2[NUMBER_OF_COLLISION_POINTS];
	int loop2;
	int byte;
	unsigned char *data1;
	char filename2[MAX_FILENAME_LENGTH];
	int loop;
	unsigned char *data2;
	COLLISION_POINT points1[NUMBER_OF_COLLISION_POINTS];
	WHEEL_DATA wheels1[NUMBER_OF_WHEELS];
	char filename1[MAX_FILENAME_LENGTH];
	WHEEL_DATA wheels2[NUMBER_OF_WHEELS];
	RIGID_BODY body1;

	memset(&body1, 0, sizeof(body1));
	memset(&body2, 0, sizeof(body2));
	memset(points1, 0, sizeof(points1));
	memset(points2, 0, sizeof(points2));
	memset(wheels1, 0, sizeof(wheels1));
	memset(wheels2, 0, sizeof(wheels2));
	safe_sprintf(filename1, MAX_FILENAME_LENGTH, "physics\\rb_%d%d.dmp", id, number1);
	fp1 = safe_fopen(filename1, "rb");
	safe_fread(&body1, sizeof(RIGID_BODY), 1, fp1);
	safe_fread(&body1.body_data, sizeof(BODY_DATA), 1, fp1);
	body1.velocity = body1.body_data->velocity_cm;
	body1.position = body1.body_data->position_cm;
	body1.attitude = body1.body_data->attitude;
	for (loop = 0; loop < body1.number_of_collision_points; loop++)
	{
		safe_fread(&points1[loop], sizeof(COLLISION_POINT), 1, fp1);
		if (points1[loop].wheel_data)
			safe_fread(&wheels1[loop], sizeof(WHEEL_DATA), 1, fp1);
	}
	safe_fclose(fp1);
	safe_sprintf(filename2, MAX_FILENAME_LENGTH, "physics\\rb_%d%d.dmp", id, number2);
	fp2 = safe_fopen(filename2, "rb");
	safe_fread(&body2, sizeof(RIGID_BODY), 1, fp2);
	for (loop2 = 0; loop2 < body2.number_of_collision_points; loop2++)
	{
		safe_fread(&points2[loop2], sizeof(COLLISION_POINT), 1, fp2);
		if (points2[loop2].wheel_data)
			safe_fread(&wheels2[loop2], sizeof(WHEEL_DATA), 1, fp2);
	}
	safe_fclose(fp2);
	data1 = (unsigned char *)&body1;
	data2 = (unsigned char *)&body2;
	for (loop = 0; loop < sizeof(RIGID_BODY); data1++, data2++, loop++)
	{
		if (*data1 != *data2)
		{
#line 3984 "\fr3\source\physics\phy_dbg.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("There are differences between %s and %s in the Rigid_Body at %d:0:%#08x. Value1 %d, Value2 %d", filename1,
				filename2, id, loop, *data1, *data2);
			return 0;
		}
	}
	data1 = (unsigned char *)points1;
	data2 = (unsigned char *)points2;
	for (loop = 0; loop < NUMBER_OF_COLLISION_POINTS; data1++, data2++, loop++)
	{
		for (byte = 0; byte < sizeof(COLLISION_POINT); byte++)
		{
			if (*data1 != *data2)
			{
#line 4004 "\fr3\source\physics\phy_dbg.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("There are differences between %s and %s in Collision Data at %d:%d:%#08x. Value1 %d, Value2 %d", filename1,
					filename2, id, loop, byte, *data1, *data2);
				return 0;
			}
		}
	}
	data1 = (unsigned char *)wheels1;
	data2 = (unsigned char *)wheels2;
	for (loop2 = 0; loop2 < NUMBER_OF_WHEELS; data1++, data2++, loop2++)
	{
		for (byte = 0; byte < sizeof(WHEEL_DATA); byte++)
		{
			if (*data1 != *data2)
			{
#line 4025 "\fr3\source\physics\phy_dbg.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("There are differences between %s and %s in Wheel data at %d:%d:%#08x. Value1 %d, Value2 %d", filename1,
					filename2, id, loop2, byte, *data1, *data2);
				return 0;
			}
		}
	}
	return 1;
}

// FUNCTION: 0x509240
void print_rigid_body(RIGID_BODY *body, char *filename)
{
	int loop;
	int depth;

	log_printf(filename, "=========================================================================================================");
	if (body->type == RIGID_BODY_TYPE_CAR)
	{
		log_printf(filename, "Frame %d : Dumping RB %d [%s : car %s], game_time %.20f, rb_delta_time %.20f", get_rigid_body_frame_count(), body, body->name,
			body->en ? entity_type_database[body->en->type].name : "NONE", get_game_loop_time(), rigid_body_delta_time);
		log_printf(filename, "Track %s, No_of_cars %d, No_of_players %d, position %d", get_gameflow_track_name(),
			get_entity_list_size(get_session_entity(), LIST_TYPE_SESSION_CAR), ((SESSION_ENTITY *)get_session_entity()->data)->number_of_players,
			body->en ? ((CAR_ENTITY *)body->en->data)->position : 0);
	}
	printed_body_id = body->id;
	PRINT_INT("\t", body, id);
	PRINT_INT("\t", body, type);
	PRINT_INT("\t", body, active_flag);
	PRINT_INT("\t", body, inertial_mass_type);
	PRINT_INT("\t", body, number_of_collision_points);
	PRINT_INT("\t", body, collided_count);
	PRINT_INT("\t", body, next_free_force);
	print_data_location(body, &body->en);
	log_printf(filename, "%s\ten : %08x [type %s]", data_location, body->en, body->en ? entity_type_database[body->en->type].name : "NONE");
	PRINT_FLOAT("\t", body, mass);
	PRINT_FLOAT("\t", body, inverse_mass);
	PRINT_FLOAT("\t", body, heading);
	PRINT_FLOAT("\t", body, energy);
	PRINT_INT("\t", body, collision_type);
	PRINT_FLOAT("\t", body, collision_dot_product);
	PRINT_FLOAT("\t", body, collision_type_range);
	for (depth = 0; depth < NUMBER_OF_DEPTHS; depth++)
	{
		print_data_location(body, &body->body_data->attitude[depth]);
		log_printf(filename, "%s\tattitude depth %d: " MATRIX_FORMAT, data_location, depth, MATRIX_BITS(body->body_data->attitude[depth]));
	}
	for (depth = 0; depth < NUMBER_OF_DEPTHS; depth++)
	{
		print_data_location(body, &body->body_data->delta_attitude[depth]);
		log_printf(filename, "%s\tdelta_attitude depth %d: " MATRIX_FORMAT, data_location, depth, MATRIX_BITS(body->body_data->delta_attitude[depth]));
	}
	print_data_location(body, &body->body_data->body_inertia_tensor);
	log_printf(filename, "%s\tbody_inertia_tensor: " MATRIX_FORMAT, data_location, MATRIX_BITS(body->body_data->body_inertia_tensor));
	print_data_location(body, &body->body_data->inverse_body_inertia_tensor);
	log_printf(filename, "%s\tinverse_body_inertia_tensor: " MATRIX_FORMAT, data_location, MATRIX_BITS(body->body_data->inverse_body_inertia_tensor));
	for (depth = 0; depth < NUMBER_OF_DEPTHS; depth++)
	{
		print_data_location(body, &body->body_data->inverse_world_inertia_tensor[depth]);
		log_printf(filename, "%s\tinverse_world_inertia_tensor: depth %d : " MATRIX_FORMAT, data_location, depth, MATRIX_BITS(body->body_data->inverse_world_inertia_tensor[depth]));
	}
	PRINT_BODY_VECTORS(torque);
	PRINT_BODY_VECTORS(linear_force);
	PRINT_BODY_VECTORS(angular_momentum);
	PRINT_BODY_VECTORS(angular_velocity);
	PRINT_BODY_VECTORS(position_cm);
	PRINT_BODY_VECTORS(velocity_cm);
	PRINT_BODY_VECTORS(acceleration_cm);
	PRINT_VECTOR("\t", body, centre_of_gravity);
	PRINT_VECTOR("\t", body, delta_velocity_cm);
	PRINT_VECTOR("\t", body, physics_angular_damping);
	PRINT_VECTOR("\t", body, world_centre_of_gravity);
	PRINT_VECTOR("\t", body, body_data_scaling_vector);
	PRINT_VECTOR("\t", body, world_angular_velocity_zero_depth);
	print_data_location(&body->collision_points, &body->collision_points);
	log_printf(filename, "%s\tCollision Points...", data_location);
	for (loop = 0; loop < body->number_of_collision_points; loop++)
	{
		printed_collision_point = loop + 1;
		log_printf(filename, "\t\t--------------------------------------------------------------------------------------");
		print_data_location(POINT, POINT);
		log_printf(filename, "%s\t\tCollision Point %d [%s]", data_location, loop,
			loop < NUMBER_OF_WHEELS ? car_wheel_names[loop] : car_body_position_names[loop - NUMBER_OF_WHEELS]);
		for (depth = 0; depth < NUMBER_OF_DEPTHS; depth++)
		{
			print_data_location(POINT, &POINT->position[depth]);
			log_printf(filename, "%s\t\t\tposition depth %d : " VECTOR_FORMAT, data_location, loop, VECTOR_BITS(POINT->position[depth]));
		}
		PRINT_VECTOR("\t\t\t", POINT, world_position);
		PRINT_INT("\t\t\t", POINT, collision_type);
		PRINT_INT("\t\t\t", POINT, texture_index);
		PRINT_INT("\t\t\t", POINT, texture_id);
		PRINT_FLOAT("\t\t\t", POINT, friction_coe);
		PRINT_FLOAT("\t\t\t", POINT, coefficient_of_restitution);
		print_data_location(POINT, &POINT->terrain_normal);
		log_printf(filename, "%s\t\t\tTerrain Cache...", data_location);
		PRINT_VECTOR("\t\t\t\t", POINT, terrain_normal);
		PRINT_VECTOR("\t\t\t\t", POINT, terrain_direction);
		PRINT_VECTOR("\t\t\t\t", POINT, terrain_elevation_point);
		PRINT_VECTOR("\t\t\t\t", POINT, terrain_look_behind_point);
		PRINT_VECTOR("\t\t\t\t", POINT, terrain_look_behind_normal);
		PRINT_VECTOR("\t\t\t\t", POINT, terrain_look_ahead_point);
		PRINT_VECTOR("\t\t\t\t", POINT, terrain_look_ahead_normal);
		PRINT_FLOAT("\t\t\t\t", POINT, terrain_gap);
		PRINT_FLOAT("\t\t\t\t", POINT, terrain_t_value);
		PRINT_FLOAT("\t\t\t\t", POINT, on_surface_timer);
		PRINT_FLOAT("\t\t\t\t", POINT, terrain_amplitude);
		PRINT_FLOAT("\t\t\t\t", POINT, one_over_terrain_gap);
		PRINT_INT("\t\t\t\t", POINT, terrain_cache);
		PRINT_INT("\t\t\t\t", POINT, terrain_collision);
		if (WHEEL)
		{
			log_printf(filename, "\t\t\t\t----------------------------------------------------------------------------");
			print_data_location(WHEEL, WHEEL);
			log_printf(filename, "%s\t\t\tWheel Data...", data_location);
			print_data_location(WHEEL, &WHEEL->world_friction_attitude);
			log_printf(filename, "%s\t\t\t\tworld_friction_attitude : " MATRIX_FORMAT, data_location, MATRIX_BITS(WHEEL->world_friction_attitude));
			PRINT_VECTOR("\t\t\t\t", WHEEL, original_position);
			PRINT_VECTOR("\t\t\t\t", WHEEL, world_original_position);
			PRINT_VECTOR("\t\t\t\t", WHEEL, friction_vector);
			PRINT_VECTOR("\t\t\t\t", WHEEL, raw_applied_force);
			PRINT_VECTOR("\t\t\t\t", WHEEL, dynamic_actual_applied_force);
			PRINT_VECTOR("\t\t\t\t", WHEEL, actual_applied_force);
			PRINT_FLOAT("\t\t\t\t", WHEEL, x_fmax);
			PRINT_FLOAT("\t\t\t\t", WHEEL, z_fmax);
			PRINT_FLOAT("\t\t\t\t", WHEEL, friction_max);
			PRINT_FLOAT("\t\t\t\t", WHEEL, friction_value);
			PRINT_FLOAT("\t\t\t\t", WHEEL, magic_grip_number);
			PRINT_FLOAT("\t\t\t\t", WHEEL, gameplay_friction_value_addition);
			PRINT_FLOAT("\t\t\t\t", WHEEL, model_camber_angle);
			PRINT_FLOAT("\t\t\t\t", WHEEL, world_camber_angle);
			PRINT_FLOAT("\t\t\t\t", WHEEL, world_camber_angle_cosine);
			PRINT_FLOAT("\t\t\t\t", WHEEL, rpm);
			PRINT_FLOAT("\t\t\t\t", WHEEL, delta_wheel_angle);
			PRINT_FLOAT("\t\t\t\t", WHEEL, wheel_angle);
			PRINT_FLOAT("\t\t\t\t", WHEEL, wheel_heading);
			PRINT_FLOAT("\t\t\t\t", WHEEL, slip_angle);
			PRINT_FLOAT("\t\t\t\t", WHEEL, slip_ratio);
			PRINT_FLOAT("\t\t\t\t", WHEEL, raw_slip_angle);
			PRINT_FLOAT("\t\t\t\t", WHEEL, raw_slip_ratio);
			PRINT_FLOAT("\t\t\t\t", WHEEL, lateral_wheel_slip_angle);
			PRINT_FLOAT("\t\t\t\t", WHEEL, longitudinal_wheel_slip_ratio);
			PRINT_FLOAT("\t\t\t\t", WHEEL, delta_extension);
			PRINT_WHEEL_FLOATS(spring_tension);
			PRINT_WHEEL_FLOATS(spring_acceleration);
			PRINT_WHEEL_FLOATS(spring_damping);
			PRINT_WHEEL_FLOATS(spring_velocity);
			PRINT_WHEEL_FLOATS(spring_extension);
			PRINT_INT("\t\t\t\t", WHEEL, powered);
		}
		PRINT_INT("\t\t\t", POINT, id);
		PRINT_INT("\t\t\t", POINT, do_terrain_check);
		PRINT_INT("\t\t\t", POINT, surface_type);
		PRINT_INT("\t\t\t", POINT, force_type);
		PRINT_INT("\t\t\t", POINT, sliding);
	}
	printed_collision_point = 0;
	PRINT_FLOAT("\t", body, x_min);
	PRINT_FLOAT("\t", body, y_min);
	PRINT_FLOAT("\t", body, z_min);
	PRINT_FLOAT("\t", body, x_max);
	PRINT_FLOAT("\t", body, y_max);
	PRINT_FLOAT("\t", body, z_max);
	PRINT_FLOAT("\t", body, physics_linear_damping);
	log_printf(filename, "=========================================================================================================");
}

// FUNCTION: 0x50ad50
void print_data_location(void *base, void *member)
{
	safe_sprintf(data_location, MAX_LOCATION_LENGTH, "%d:%d:%#08x", printed_body_id, printed_collision_point, (char *)member - (char *)base);
}

/* Compares a body with the one in a file; when they differ both are printed. */
// FUNCTION: 0x50ad80
int compare_rigid_body_with_file(char *name, int id, int number, RIGID_BODY *body)
{
	RIGID_BODY body1;
	char filename[MAX_FILENAME_LENGTH];
	BODY_DATA data2;
	COLLISION_POINT points2[NUMBER_OF_COLLISION_POINTS];
	unsigned char *points1_ptr;
	int loop3;
	WHEEL_DATA wheels1[NUMBER_OF_WHEELS];
	int loop2;
	unsigned char *data2_ptr;
	unsigned char *data1_ptr;
	FILE *fp;
	unsigned char *body1_ptr;
	unsigned char *wheels1_ptr;
	BODY_DATA data1;
	unsigned char *points2_ptr;
	unsigned char *wheels2_ptr;
	RIGID_BODY body2;
	int loop;
	unsigned char *body2_ptr;
	WHEEL_DATA wheels2[NUMBER_OF_WHEELS];
	COLLISION_POINT points1[NUMBER_OF_COLLISION_POINTS];
	int equal = 1;

	memset(&body1, 0, sizeof(body1));
	memset(&body2, 0, sizeof(body2));
	memset(points1, 0, sizeof(points1));
	memset(points2, 0, sizeof(points2));
	memset(wheels1, 0, sizeof(wheels1));
	memset(wheels2, 0, sizeof(wheels2));
	safe_sprintf(filename, MAX_FILENAME_LENGTH, "physics\\%s%d%d.dmp", name, id, number);
	fp = safe_fopen(filename, "rb");
	if (!fp)
		return 1;
	safe_fread(&body1, sizeof(RIGID_BODY), 1, fp);
	safe_fread(&data1, sizeof(BODY_DATA), 1, fp);
	for (loop = 0; loop < body1.number_of_collision_points; loop++)
	{
		safe_fread(&points1[loop], sizeof(COLLISION_POINT), 1, fp);
		if (points1[loop].wheel_data)
			safe_fread(&wheels1[loop], sizeof(WHEEL_DATA), 1, fp);
	}
	safe_fclose(fp);
	memcpy(&body2, body, sizeof(RIGID_BODY));
	body2.en = NULL;
	body2.name = NULL;
	body2.collision_points = NULL;
	body2.body_data = NULL;
	body2.velocity = NULL;
	body2.position = NULL;
	body2.attitude = NULL;
	memcpy(&data2, body->body_data, sizeof(BODY_DATA));
	for (loop2 = 0; loop2 < body2.number_of_collision_points; loop2++)
	{
		memcpy(&points2[loop2], &body->collision_points[loop2], sizeof(COLLISION_POINT));
		points2[loop2].terrain_cache = 0;
		points2[loop2].wheel_data = NULL;
		if (body->collision_points[loop2].wheel_data)
		{
			points2[loop2].wheel_data = (WHEEL_DATA *)1;
			memcpy(&wheels2[loop2], body->collision_points[loop2].wheel_data, sizeof(WHEEL_DATA));
		}
	}
	body1_ptr = (unsigned char *)&body1;
	body2_ptr = (unsigned char *)&body2;
	for (loop = 0; loop < sizeof(RIGID_BODY); loop++, body2_ptr++, body1_ptr++)
	{
		if (*body1_ptr != *body2_ptr)
			equal = 0;
	}
	data1_ptr = (unsigned char *)&data1;
	data2_ptr = (unsigned char *)&data2;
	for (loop3 = 0; loop3 < sizeof(BODY_DATA); loop3++, data2_ptr++, data1_ptr++)
	{
		if (*data1_ptr != *data2_ptr)
			equal = 0;
	}
	points1_ptr = (unsigned char *)points1;
	points2_ptr = (unsigned char *)points2;
	for (loop = 0; loop < NUMBER_OF_COLLISION_POINTS; loop++)
	{
		for (loop2 = 0; loop2 < sizeof(COLLISION_POINT); loop2++, points2_ptr++, points1_ptr++)
		{
			if (*points1_ptr != *points2_ptr)
				equal = 0;
		}
	}
	wheels1_ptr = (unsigned char *)wheels1;
	wheels2_ptr = (unsigned char *)wheels2;
	for (loop3 = 0; loop3 < NUMBER_OF_WHEELS; loop3++)
	{
		for (loop2 = 0; loop2 < sizeof(WHEEL_DATA); loop2++, wheels2_ptr++, wheels1_ptr++)
		{
			if (*wheels1_ptr != *wheels2_ptr)
				equal = 0;
		}
	}
	if (!equal)
	{
		body1.collision_points = points1;
		for (loop3 = 0; loop3 < NUMBER_OF_WHEELS; loop3++)
			body1.collision_points[loop3].wheel_data = &wheels1[loop3];
		body2.collision_points = points2;
		for (loop = 0; loop < NUMBER_OF_WHEELS; loop++)
			body2.collision_points[loop].wheel_data = &wheels2[loop];
		body1.body_data = &data1;
		body2.body_data = &data2;
		safe_sprintf(filename, MAX_FILENAME_LENGTH, "physics\\%s%d1.map", name, id);
		reset_log_file(filename);
		print_rigid_body(&body1, filename);
		safe_sprintf(filename, MAX_FILENAME_LENGTH, "physics\\%s%d2.map", name, id);
		reset_log_file(filename);
		print_rigid_body(&body2, filename);
	}
	return equal;
}
