/* \modules5\maths\matrix.c: products, projections and quaternions; the rest of the matrix library is in matrix.h. Header name is ours. */
#ifndef MATMATH_H
#define MATMATH_H

#include <vector.h>

extern void get_3d_transformation_heading_pitch_matrix(VIEWPOINT *m, float heading, float pitch);
extern void get_3d_transformation_heading_matrix(VIEWPOINT *m, float heading);
extern void get_4d_projection_matrix(VIEWPOINT *m, float near_plane, float far_plane, float fov_width, float fov_height);
extern void multiply_3d_matrix_matrix(VIEWPOINT *result, VIEWPOINT *a, VIEWPOINT *b);
extern void multiply_3d_matrix_transpose_matrix(VIEWPOINT *result, VIEWPOINT *a, VIEWPOINT *b);
extern void orthonormalize_3d_matrix(VIEWPOINT *attitude);
extern void get_3d_transformation_matrix_from_face_normal_and_heading_function(VIEWPOINT *result, VECTOR *normal, float heading);
extern void convert_quaternion_to_matrix(VIEWPOINT *result, VECTOR *q);
extern void convert_matrix_to_quaternion(VECTOR *result, VIEWPOINT *mat);

#endif
