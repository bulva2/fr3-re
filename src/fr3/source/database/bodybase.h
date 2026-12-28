/* db_body.c: finding things in the database of car bodies. Header name is ours. */
#ifndef BODYBASE_H
#define BODYBASE_H

#include <objectid.h>
#include "database.h"
#include "car_parts.h"

extern DATABASE_BODY *get_closest_database_body(float *bounding_box, float *x_scale, float *y_scale, float *z_scale, float *average_scale,
	OBJECT_3D_ID_BITS sub_object_id);
extern DATABASE_BODY *get_database_body_data_from_database_name(char *name);
extern void set_body_database_dimensions(DATABASE_BODY *body_data, int object_number);
extern PHYSICS_POINT_MASS *get_database_body_point_mass_list(DATABASE_BODY *body_data);
extern COLLISION_SPHERE *get_database_body_collision_sphere_list(DATABASE_BODY *body_data);

#endif
