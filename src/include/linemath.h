/* vector.c: where lines cross, and how far a point is from a line. Header name is ours. */
#ifndef LINEMATH_H
#define LINEMATH_H

#include <vector.h>

extern int get_2d_distance_and_intercept_of_point_and_line(VECTOR *A, VECTOR *B, VECTOR *point, VECTOR *intercept, float *distance);
extern int infinite_line_line_2d_intercept(VECTOR p1, VECTOR p2, VECTOR q1, VECTOR q2, VECTOR *intercept_point, float *t, float *s);

#endif
