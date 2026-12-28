/* obj081.c: 2D/3D vector rotation and angle helpers. Header name is ours. */
#ifndef OBJ081_H
#define OBJ081_H

#include <vector.h>

extern void rotate_vector_in_xz_plane(VECTOR *v, float angle);
extern void get_vector_heading_and_pitch(VECTOR *v, float *angle1, float *angle2);
extern float get_vector_pitch(VECTOR *v);
extern void get_vector_from_heading_and_pitch(VECTOR *out, float angle1, float angle2);
extern void get_vector_from_heading(VECTOR *out, float angle);

#endif
