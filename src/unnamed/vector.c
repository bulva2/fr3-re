/* Object 84 (file name unknown, probably \modules5\maths\vector.c): the vector maths library.
   Names and parameter names from FR2's ../modules4/maths/ps2/vector.c where it has them, ours otherwise. */

#include <math.h>
#include <vector.h>

#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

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

/* A direction in 32 bits: 11 for x, 10 for y and 11 for z, each from -1 to 1. */
// FUNCTION: 0x42b980
unsigned int pack_vector_direction(VECTOR vector)
{
	float x;
	float y;
	float z;
	unsigned int packed_x;
	unsigned int packed_y;
	unsigned int packed_z;
	VECTOR direction;

	vector_xyz_safe_normalise_function(&direction, &vector);
	x = direction.x;
	y = direction.y;
	z = direction.z;
	x = CLAMP(x, -1.0f, 1.0f);
	y = CLAMP(y, -1.0f, 1.0f);
	z = CLAMP(z, -1.0f, 1.0f);
	x -= -1.0;
	x /= 2.0;
	y -= -1.0;
	y /= 2.0;
	z -= -1.0;
	z /= 2.0;
	x *= 2047.0f;
	y *= 1023.0f;
	z *= 2047.0f;
	packed_x = (unsigned int)x;
	packed_y = (unsigned int)y;
	packed_z = (unsigned int)z;
	packed_x &= 0x7ff;
	packed_y &= 0x3ff;
	packed_z &= 0x7ff;
	packed_x <<= 21;
	packed_y <<= 11;
	return packed_x | packed_y | packed_z;
}

/* The length of a vector in 16 bits, from minimum to maximum. */
// FUNCTION: 0x42bb20
unsigned short pack_vector_magnitude(VECTOR vector, float minimum, float maximum)
{
	int result;
	float magnitude;
	unsigned int packed;

	magnitude = vector_xyz_magnitude(&vector);
	magnitude = CLAMP(magnitude, minimum, maximum);
	magnitude -= minimum;
	magnitude /= maximum - minimum;
	magnitude *= 65535.0f;
	packed = (unsigned short)(unsigned int)magnitude;
	result = packed & 0xffff;
	return result;
}

/* The vector packed by the two functions above. */
// FUNCTION: 0x42bb90
VECTOR unpack_vector(unsigned int packed_direction, unsigned short packed_magnitude, float minimum, float maximum)
{
	VECTOR vector;
	float x;
	float y;
	float z;
	float magnitude;
	unsigned int packed_x;
	unsigned int packed_y;
	unsigned int packed_z;

	packed_z = packed_direction;
	packed_x = packed_direction >> 21;
	packed_y = packed_direction >> 11;
	packed_z &= 0x7ff;
	packed_y &= 0x3ff;
	packed_x &= 0x7ff;
	x = packed_x;
	y = packed_y;
	z = packed_z;
	x /= 2047.0f;
	y /= 1023.0f;
	z /= 2047.0f;
	x *= 2.0;
	x += -1.0;
	y *= 2.0;
	y += -1.0;
	z *= 2.0;
	z += -1.0;
	x = CLAMP(x, -1.0f, 1.0f);
	y = CLAMP(y, -1.0f, 1.0f);
	z = CLAMP(z, -1.0f, 1.0f);
	vector.x = x;
	vector.y = y;
	vector.z = z;
	vector.w = 0.0f;
	vector_xyz_safe_normalise_function(&vector, &vector);
	magnitude = packed_magnitude;
	magnitude /= 65535.0f;
	magnitude *= maximum - minimum;
	magnitude += minimum;
	magnitude = CLAMP(magnitude, minimum, maximum);
	vector.x *= magnitude;
	vector.y *= magnitude;
	vector.z *= magnitude;
	vector.w *= magnitude;
	return vector;
}

/* A position relative to another one in 32 bits: 11 for x, 10 for y and 11 for z, each up to its range either way. */
// FUNCTION: 0x42bde0
unsigned int pack_relative_position(VECTOR origin, VECTOR position, float x_range, float y_range, float z_range)
{
	float z;
	VECTOR offset;
	float z_maximum;
	unsigned int packed_y;
	unsigned int packed_z;
	float y_maximum;
	float y_minimum;
	float y;
	float z_minimum;
	float x_maximum;
	float x;
	float x_minimum;
	unsigned int packed_x;

	x_maximum = x_range;
	x_minimum = -x_range;
	y_maximum = y_range;
	y_minimum = -y_range;
	z_maximum = z_range;
	z_minimum = -z_range;
	offset.x = position.x - origin.x;
	offset.y = position.y - origin.y;
	offset.z = position.z - origin.z;
	offset.w = position.w - origin.w;
	x = offset.x;
	y = offset.y;
	z = offset.z;
	x = CLAMP(x, x_minimum, x_maximum);
	y = CLAMP(y, y_minimum, y_maximum);
	z = CLAMP(z, z_minimum, z_maximum);
	y -= y_minimum;
	x -= x_minimum;
	z -= z_minimum;
	z /= z_maximum - z_minimum;
	x /= x_maximum - x_minimum;
	y /= y_maximum - y_minimum;
	x *= 2047.0f;
	y *= 1023.0f;
	z *= 2047.0f;
	packed_x = (unsigned int)x;
	packed_y = (unsigned int)y;
	packed_z = (unsigned int)z;
	packed_x &= 0x7ff;
	packed_y &= 0x3ff;
	packed_z &= 0x7ff;
	packed_x <<= 21;
	packed_y <<= 11;
	return packed_x | packed_y | packed_z;
}

/* The position packed by pack_relative_position. */
// FUNCTION: 0x42bfd0
VECTOR unpack_relative_position(VECTOR origin, unsigned int packed, float x_range, float y_range, float z_range)
{
	float z_minimum;
	VECTOR position;
	float x_minimum;
	float z;
	float x;
	unsigned int packed_z;
	unsigned int packed_x;
	float y;
	float x_maximum;
	float y_maximum;
	float z_maximum;
	float y_minimum;
	unsigned int packed_y;

	x_minimum = -x_range;
	y_minimum = -y_range;
	z_minimum = -z_range;
	y_maximum = y_range;
	x_maximum = x_range;
	z_maximum = z_range;
	packed_z = packed;
	packed_y = packed >> 11;
	packed_x = packed >> 21;
	packed_y &= 0x3ff;
	packed_x &= 0x7ff;
	packed_z &= 0x7ff;
	x = packed_x;
	y = packed_y;
	z = packed_z;
	z /= 2047.0f;
	x /= 2047.0f;
	y /= 1023.0f;
	z *= z_maximum - z_minimum;
	z += z_minimum;
	x *= x_maximum - x_minimum;
	x += x_minimum;
	y *= y_maximum - y_minimum;
	y += y_minimum;
	x = CLAMP(x, x_minimum, x_maximum);
	y = CLAMP(y, y_minimum, y_maximum);
	z = CLAMP(z, z_minimum, z_maximum);
	position.x = origin.x + x;
	position.y = origin.y + y;
	position.z = origin.z + z;
	position.w = origin.w;
	return position;
}

// FUNCTION: 0x42c190
void debug_log_vector(VECTOR vector)
{
}
