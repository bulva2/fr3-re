/* The matrix library (matrix.c and its neighbours; two more are in vector.h). Header name is ours, the function names are FR2's. A matrix is a VIEWPOINT. */
#ifndef MATRIX_H
#define MATRIX_H

#include <vector.h>

extern void get_3d_transformation_matrix(VIEWPOINT *m, float heading, float pitch, float roll);
extern void get_4d_transformation_matrix(VIEWPOINT *m, float heading, float pitch, float roll, float x, float y, float z);
extern void set_zero_matrix(VIEWPOINT *m);
extern void set_3d_identity_matrix(VIEWPOINT *m);
extern void set_4d_identity_matrix(VIEWPOINT *m);
extern void get_4d_transpose_matrix(VIEWPOINT *result, VIEWPOINT *source);
extern void multiply_3d_matrix_vector(VECTOR *result, VIEWPOINT *m, VECTOR *v);
extern void multiply_4d_matrix_vector(VECTOR *result, VIEWPOINT *m, VECTOR *v);
extern void multiply_4d_transpose_matrix_vector(VECTOR *result, VIEWPOINT *m, VECTOR *v);
extern void multiply_4d_matrix_matrix(VIEWPOINT *result, VIEWPOINT *a, VIEWPOINT *b);
extern void multiply_4d_matrix_transpose_matrix(VIEWPOINT *result, VIEWPOINT *source1, VIEWPOINT *source2);
extern void get_3d_inverse_matrix(VIEWPOINT *result, VIEWPOINT *m);
extern void get_3d_matrix_from_unit_vector(VIEWPOINT *result, VECTOR *v);
extern void get_4d_matrix_from_unit_vector(VIEWPOINT *result, VECTOR *v);
extern void get_3d_matrix_from_unit_vector_and_roll(VIEWPOINT *result, VECTOR *v, float roll);
extern void get_4d_matrix_from_unit_vector_and_roll(VIEWPOINT *result, VECTOR *v, float roll);
extern void get_3d_skew_matrix(VIEWPOINT *skew, VECTOR *v);
extern void get_4d_arbitrary_rotation_matrix(VIEWPOINT *m, VECTOR *v, float angle);
extern unsigned int pack_matrix_rotation(VIEWPOINT *m);
extern void unpack_matrix_rotation(VIEWPOINT *m, unsigned int packed);
extern void get_sin_cos_pair(float angle, float *sine, float *cosine);

#endif
