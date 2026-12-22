/* Vectors and viewpoints, and the functions of the maths library that work on them. Header name is ours; the function
   names are from FR2's vector.c where it has them. */
#ifndef VECTOR_H
#define VECTOR_H

typedef struct
{
	float x;
	float y;
	float z;
	float w;
} VECTOR;

/* The axes and the position of a camera or a listener. */
typedef struct
{
	VECTOR xv;
	VECTOR yv;
	VECTOR zv;
	VECTOR position;
} VIEWPOINT;

extern void vector_xyz_safe_normalise_given_magnitude_function(VECTOR *result, VECTOR *vector, float magnitude);
extern float vector_xyz_magnitude(VECTOR *vector);
extern float vector_xyz_sqr_magnitude(VECTOR *vector);
extern float vector_xyz_dot_product_function(VECTOR *a, VECTOR *b);
extern float vector_xyz_range(VECTOR *a, VECTOR *b);
extern void copy_matrix(VIEWPOINT *dst, VIEWPOINT *src);
extern void multiply_3d_transpose_matrix_vector(VECTOR *result, VIEWPOINT *viewpoint, VECTOR *vector);

#endif
