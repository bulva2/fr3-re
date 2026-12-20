/* Object 84 (file name unknown, probably \modules5\maths\vector.c): the vector maths library.
   Names and parameter names from FR2's ../modules4/maths/ps2/vector.c where it has them, ours otherwise. */

#include <math.h>
#include <vector.h>

// FUNCTION: 0x42b520
void vector_xyz_normalise_function(VECTOR *result, VECTOR *v)
{
	float t1 = v->x * v->x;
	float t2 = v->y * v->y;
	float t3 = v->z * v->z;
	float length = (float)sqrt(t1 + t2 + t3);
	float inverse = 1.0f / length;

	result->x = v->x * inverse;
	result->y = v->y * inverse;
	result->z = v->z * inverse;
}

// FUNCTION: 0x42b560
void vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *v)
{
	float t1 = v->x * v->x;
	float t2 = v->y * v->y;
	float t3 = v->z * v->z;
	float length = (float)sqrt(t1 + t2 + t3);
	float inverse;

	if (0.0f < length)
	{
		inverse = 1.0f / length;
		result->x = v->x * inverse;
		result->y = v->y * inverse;
		result->z = v->z * inverse;
	}
	else
	{
		result->x = 0.0f;
		result->y = 0.0f;
		result->z = 0.0f;
	}
}

// FUNCTION: 0x42b5d0
void vector_xyz_normalise_given_magnitude_function(VECTOR *result, VECTOR *v, float length)
{
	float inverse = 1.0f / length;

	result->x = v->x * inverse;
	result->y = v->y * inverse;
	result->z = v->z * inverse;
}

// FUNCTION: 0x42b600
void vector_xyz_safe_normalise_given_magnitude_function(VECTOR *result, VECTOR *v, float length)
{
	if (0.0f < length)
	{
		float inverse = 1.0f / length;

		result->x = v->x * inverse;
		result->y = v->y * inverse;
		result->z = v->z * inverse;
	}
	else
	{
		result->x = 0.0f;
		result->y = 0.0f;
		result->z = 0.0f;
	}
}

// FUNCTION: 0x42b660
float vector_xy_magnitude(VECTOR *v)
{
	float t = v->x * v->x;

	t += v->y * v->y;
	return (float)sqrt(t);
}

// FUNCTION: 0x42b680
float vector_xz_magnitude(VECTOR *v)
{
	float t = v->x * v->x;

	t += v->z * v->z;
	return (float)sqrt(t);
}

// FUNCTION: 0x42b6a0
float vector_yz_magnitude(VECTOR *v)
{
	float t = v->y * v->y;

	t += v->z * v->z;
	return (float)sqrt(t);
}

// FUNCTION: 0x42b6c0
float vector_xyz_magnitude(VECTOR *v)
{
	float t1 = v->x * v->x;
	float t2 = v->y * v->y;
	float t3 = v->z * v->z;

	return (float)sqrt(t1 + t2 + t3);
}

// FUNCTION: 0x42b6f0
float vector_xy_sqr_magnitude(VECTOR *v)
{
	float t = v->x * v->x;

	t += v->y * v->y;
	return t;
}

// FUNCTION: 0x42b710
float vector_xz_sqr_magnitude(VECTOR *v)
{
	float t = v->x * v->x;

	t += v->z * v->z;
	return t;
}

// FUNCTION: 0x42b730
float vector_yz_sqr_magnitude(VECTOR *v)
{
	float t = v->y * v->y;

	t += v->z * v->z;
	return t;
}

// FUNCTION: 0x42b750
float vector_xyz_sqr_magnitude(VECTOR *v)
{
	float t1 = v->x * v->x;
	float t2 = v->y * v->y;
	float t3 = v->z * v->z;

	return t1 + t2 + t3;
}

// FUNCTION: 0x42b780
float vector_xyz_dot_product_function(VECTOR *v1, VECTOR *v2)
{
	return v1->x * v2->x + v1->y * v2->y + v1->z * v2->z;
}

// FUNCTION: 0x42b7a0
float vector_xz_dot_product_function(VECTOR *v1, VECTOR *v2)
{
	return v1->x * v2->x + v1->z * v2->z;
}

// FUNCTION: 0x42b7b0
float vector_xz_plane_distance_function(VECTOR *v, VECTOR *plane)
{
	return v->x * plane->x + v->z * plane->z - plane->w;
}

// FUNCTION: 0x42b7c0
float vector_xyzw_dot_product_function(VECTOR *v1, VECTOR *v2)
{
	return v1->x * v2->x + v1->y * v2->y + v1->z * v2->z + v1->w * v2->w;
}

// FUNCTION: 0x42b7e0
void vector_xyz_cross_product_function(VECTOR *result, VECTOR *v1, VECTOR *v2)
{
	result->x = v1->y * v2->z - v2->y * v1->z;
	result->y = v1->z * v2->x - v2->z * v1->x;
	result->z = v1->x * v2->y - v2->x * v1->y;
	result->w = 0.0f;
}

// FUNCTION: 0x42b820
void vector_xyzw_interpolate_function(VECTOR *result, VECTOR *v1, VECTOR *v2, float interpolant)
{
	result->x = (v2->x - v1->x) * interpolant + v1->x;
	result->y = (v2->y - v1->y) * interpolant + v1->y;
	result->z = (v2->z - v1->z) * interpolant + v1->z;
	result->w = (v2->w - v1->w) * interpolant + v1->w;
}

// FUNCTION: 0x42b860
float vector_xy_range(VECTOR *v1, VECTOR *v2)
{
	float dx = v1->x - v2->x;
	float dy = v1->y - v2->y;

	return (float)sqrt(dx * dx + dy * dy);
}

// FUNCTION: 0x42b880
float vector_xz_range(VECTOR *v1, VECTOR *v2)
{
	float dx = v1->x - v2->x;
	float dz = v1->z - v2->z;

	return (float)sqrt(dx * dx + dz * dz);
}

// FUNCTION: 0x42b8a0
float vector_yz_range(VECTOR *v1, VECTOR *v2)
{
	float dy = v1->y - v2->y;
	float dz = v1->z - v2->z;

	return (float)sqrt(dy * dy + dz * dz);
}

// FUNCTION: 0x42b8c0
float vector_xyz_range(VECTOR *v1, VECTOR *v2)
{
	float dx = v1->x - v2->x;
	float dy = v1->y - v2->y;
	float dz = v1->z - v2->z;

	return (float)sqrt(dx * dx + dy * dy + dz * dz);
}

// FUNCTION: 0x42b8f0
float vector_xy_sqr_range(VECTOR *v1, VECTOR *v2)
{
	float dx = v1->x - v2->x;
	float dy = v1->y - v2->y;

	return dx * dx + dy * dy;
}

// FUNCTION: 0x42b910
float vector_xz_sqr_range(VECTOR *v1, VECTOR *v2)
{
	float dx = v1->x - v2->x;
	float dz = v1->z - v2->z;

	return dx * dx + dz * dz;
}

// FUNCTION: 0x42b930
float vector_yz_sqr_range(VECTOR *v1, VECTOR *v2)
{
	float dy = v1->y - v2->y;
	float dz = v1->z - v2->z;

	return dy * dy + dz * dz;
}

// FUNCTION: 0x42b950
float vector_xyz_sqr_range(VECTOR *v1, VECTOR *v2)
{
	float dx = v1->x - v2->x;
	float dy = v1->y - v2->y;
	float dz = v1->z - v2->z;

	return dx * dx + dy * dy + dz * dz;
}
