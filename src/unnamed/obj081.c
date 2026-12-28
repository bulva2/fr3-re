/* Object 81 (original file name unknown): 2D/3D vector rotation and angle helpers. Names are ours. */

#include <math.h>
#include <vector.h>
#include <matrix.h>

// FUNCTION: 0x42ac90
void rotate_vector_in_xy_plane(VECTOR *v, float angle)
{
	float c;
	float s;
	float x;
	float y;

	get_sin_cos_pair(angle, &s, &c);
	x = v->x;
	y = v->y;
	v->x = x * c + y * s;
	v->y = y * c + (-x) * s;
}

// FUNCTION: 0x42acf0
void rotate_vector_in_xz_plane(VECTOR *v, float angle)
{
	float c;
	float s;
	float x;
	float z;

	get_sin_cos_pair(angle, &s, &c);
	x = v->x;
	z = v->z;
	v->x = x * c + z * s;
	v->z = z * c + (-x) * s;
}

// FUNCTION: 0x42ad50
void get_vector_heading_and_pitch(VECTOR *v, float *angle1, float *angle2)
{
	float x;
	float y;
	float z;
	float clamped;

	x = v->x;
	y = v->y;
	z = v->z;
	*angle1 = (float)atan2(x, z);
	clamped = y < -1.0f ? -1.0f : y > 1.0f ? 1.0f : y;
	*angle2 = (float)asin(clamped);
}

// FUNCTION: 0x42add0
float get_vector_heading(VECTOR *v)
{
	float x;
	float z;

	x = v->x;
	z = v->z;
	return (float)atan2(x, z);
}

// FUNCTION: 0x42ae00
float get_vector_pitch(VECTOR *v)
{
	float y;

	y = v->y;
	y = y < -1.0f ? -1.0f : y > 1.0f ? 1.0f : y;
	return (float)asin(y);
}

// FUNCTION: 0x42ae70
void get_vector_from_heading_and_pitch(VECTOR *out, float angle1, float angle2)
{
	float s1;
	float c1;
	float s2;
	float c2;

	get_sin_cos_pair(angle1, &s1, &c1);
	get_sin_cos_pair(angle2, &s2, &c2);
	out->x = c2 * s1;
	out->y = s2;
	out->z = c2 * c1;
	out->w = 0.0f;
}

// FUNCTION: 0x42aec0
void get_vector_from_heading(VECTOR *out, float angle)
{
	float s;
	float c;

	get_sin_cos_pair(angle, &s, &c);
	out->x = s;
	out->y = 0.0f;
	out->z = c;
	out->w = 0.0f;
}
