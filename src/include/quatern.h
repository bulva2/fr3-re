/* slerp.c: turning from one quaternion to another. Header name is ours. */
#ifndef QUATERN_H
#define QUATERN_H

#include <vector.h>

extern void slerp_quaternion(VECTOR *result, VECTOR *from, VECTOR *to, float t);

#endif
