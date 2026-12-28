/* vector.c: the vector maths: normalising, products, distances and interpolation. The types are in vector.h. Header name is ours. */
#ifndef VECMATH_H
#define VECMATH_H

#include <vector.h>

extern void vector_xyz_normalise_function(VECTOR *result, VECTOR *v);
extern void vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *v);
extern void vector_xyz_normalise_given_magnitude_function(VECTOR *result, VECTOR *v, float length);
extern float vector_xz_dot_product_function(VECTOR *v1, VECTOR *v2);
extern float vector_xz_plane_distance_function(VECTOR *v, VECTOR *plane);
extern void vector_xyz_cross_product_function(VECTOR *result, VECTOR *v1, VECTOR *v2);
extern void vector_xyzw_interpolate_function(VECTOR *result, VECTOR *v1, VECTOR *v2, float interpolant);
extern float vector_xz_range(VECTOR *v1, VECTOR *v2);
extern float vector_xz_sqr_range(VECTOR *v1, VECTOR *v2);
extern float vector_xyz_sqr_range(VECTOR *v1, VECTOR *v2);
extern unsigned int pack_vector_direction(VECTOR vector);
extern unsigned short pack_vector_magnitude(VECTOR vector, float minimum, float maximum);
extern VECTOR unpack_vector(unsigned int packed_direction, unsigned short packed_magnitude, float minimum, float maximum);

#endif
