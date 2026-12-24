/* Object 83 (file name unknown): spherical linear interpolation between two quaternions. The quaternion
   functions of object 84 follow it. Names ours. */

#include <math.h>

typedef struct
{
	float x;
	float y;
	float z;
	float w;
	float ax;
	float ay;
	float az;
	float aw;
} QUATERNION;

float vector_xyzw_dot_product_function(QUATERNION *v1, QUATERNION *v2);

// FUNCTION: 0x42b3d0
void slerp_quaternion(QUATERNION *result, QUATERNION *from, QUATERNION *to, float t)
{
	float scaled[4];
	float omega;
	float scale0;
	float z;
	float x;
	float y;
	float cosom = vector_xyzw_dot_product_function(from, to);
	float sinom;
	float scale1;
	float w;

	if (cosom < 0.0f)
	{
		cosom = -cosom;
		x = -to->x;
		y = -to->y;
		z = -to->z;
		w = -to->w;
	}
	else
	{
		x = to->x;
		y = to->y;
		z = to->z;
		w = to->w;
	}
	if (1.0f - cosom > 0.00001f)
	{
		omega = (float)acos(cosom);
		sinom = (float)sin(omega);
		scale0 = (float)sin((1.0f - t) * omega) / sinom;
		scale1 = (float)sin(t * omega) / sinom;
	}
	else
	{
		scale0 = 1.0f - t;
		scale1 = t;
	}
	scaled[0] = from->x * scale0;
	scaled[1] = from->y * scale0;
	scaled[2] = from->z * scale0;
	scaled[3] = from->w * scale0;
	result->x = scaled[0] + x * scale1;
	result->y = scaled[1] + y * scale1;
	result->z = scaled[2] + z * scale1;
	result->w = scaled[3] + w * scale1;
}
