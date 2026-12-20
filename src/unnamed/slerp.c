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
	float y;
	float ax;
	float cosom;
	float aw;
	float ay;
	float scale0;
	float sinom;
	float x;
	float omega;
	float w;
	float az;
	float scale1;
	float z;

	cosom = vector_xyzw_dot_product_function(from, to);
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
	ax = from->x * scale0;
	ay = from->y * scale0;
	az = from->z * scale0;
	aw = from->w * scale0;
	result->x = ax + x * scale1;
	result->y = ay + y * scale1;
	result->z = az + z * scale1;
	result->w = aw + w * scale1;
}
