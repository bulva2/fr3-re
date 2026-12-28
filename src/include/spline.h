/* spline.c: interpolants, spline indices and Catmull-Rom splines. Header name is ours. */
#ifndef SPLINE_H
#define SPLINE_H

#include <vector.h>

extern float normalise_interpolant(float interpolant);	/* normalise_interpolant */
extern void get_spline_indices_from_base_index(int *indices, int max_index);
extern void get_1d_float_from_catmull_rom_spline(float *value, float p1, float p2, float p3, float p4, float u);
extern void get_3d_vector_from_catmull_rom_spline(VECTOR *vertex, VECTOR *p1, VECTOR *p2, VECTOR *p3, VECTOR *p4, float u);

#endif
