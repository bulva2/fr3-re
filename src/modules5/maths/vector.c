/* \\modules5\\maths\\vector.c: distances and intersections of lines and planes. Names, parameters and locals are FR2's. The file name is
   TIR's, the exe has no trace of it. */

#include <math.h>
#include <vector.h>
#include <matrix.h>

extern void vector_xyz_cross_product_function(VECTOR *result, VECTOR *a, VECTOR *b);

#define SAFE_DIVIDE(a, b) ((b) != 0.0f ? (a) / (b) : (a))
#define VECTOR_ADD(result, a, b) \
	(result).x = (a).x + (b).x, (result).y = (a).y + (b).y, (result).z = (a).z + (b).z, (result).w = (a).w + (b).w
#define VECTOR_SUBTRACT(result, a, b) \
	(result).x = (a).x - (b).x, (result).y = (a).y - (b).y, (result).z = (a).z - (b).z, (result).w = (a).w - (b).w
#define VECTOR_SCALE(result, v, scale) \
	(result).x = (v).x * (scale), (result).y = (v).y * (scale), (result).z = (v).z * (scale), (result).w = (v).w * (scale)
/* Rotates a point on the ground in place. TIR has the same steps in an inline function. */
#define ROTATE_2D(point_x, point_z) \
	x = point_x; \
	z = point_z; \
	result_x = x * cosine + z * sine; \
	result_z = -x * sine + z * cosine; \
	point_x = result_x; \
	point_z = result_z

// FUNCTION: 0x4298e0
int get_2d_distance_and_intercept_of_point_and_line(VECTOR *A, VECTOR *B, VECTOR *point, VECTOR *intercept, float *distance)
{
	float BTx;
	float PTx;
	float BTz;
	float PTz;
	VECTOR pt;
	VECTOR displacement;
	float angle;
	float cosine;
	float sine;
	float x;
	float z;
	float result_x;
	float result_z;
	float interpolant;
	int return_flag;

	VECTOR_SUBTRACT(displacement, *B, *A);
	angle = (float)atan2(displacement.x, displacement.z);
	get_sin_cos_pair(-angle, &sine, &cosine);
	BTx = displacement.x;
	BTz = displacement.z;
	ROTATE_2D(BTx, BTz);
	VECTOR_SUBTRACT(pt, *point, *A);
	ROTATE_2D(pt.x, pt.z);
	PTx = pt.x;
	PTz = pt.z;
	if (PTz >= 0.0f && PTz <= BTz)
	{
		*distance = (float)fabs(PTx);
		interpolant = SAFE_DIVIDE(PTz, BTz);
		VECTOR_SCALE(*intercept, displacement, interpolant);
		VECTOR_ADD(*intercept, *A, *intercept);
		return_flag = 0;
	}
	else if (PTz < 0.0f)
	{
		*distance = (float)fabs(PTx);
		interpolant = SAFE_DIVIDE(PTz, BTz);
		VECTOR_SCALE(*intercept, displacement, interpolant);
		VECTOR_ADD(*intercept, *A, *intercept);
		return_flag = -1;
	}
	else
	{
		*distance = (float)fabs(PTx);
		interpolant = SAFE_DIVIDE(PTz, BTz);
		VECTOR_SCALE(*intercept, displacement, interpolant);
		VECTOR_ADD(*intercept, *A, *intercept);
		return_flag = 1;
	}
	*distance = (float)fabs(PTx);
	return return_flag;
}

// FUNCTION: 0x429b40
int infinite_line_line_2d_intercept(VECTOR p1, VECTOR p2, VECTOR q1, VECTOR q2, VECTOR *intercept_point, float *t, float *s)
{
	VECTOR dc;
	VECTOR da;
	VECTOR db;
	VECTOR cross;
	VECTOR result;
	VECTOR point;
	float ta;
	float z;
	float x;
	float dy;
	float w;
	float dz;
	float dw;
	float tb;
	float dx;
	float y;
	float inv;
	float ma;
	float mb;

	da.x = p2.x - p1.x;
	da.y = p2.y - p1.y;
	da.z = p2.z - p1.z;
	da.w = p2.w - p1.w;
	db.x = q2.x - q1.x;
	db.y = q2.y - q1.y;
	db.z = q2.z - q1.z;
	db.w = q2.w - q1.w;
	vector_xyz_cross_product_function(&cross, &db, &da);
	if (cross.y == 0.0f)
		return 0;
	inv = 1.0f / cross.y;
	dc.x = p1.x - q1.x;
	dc.y = p1.y - q1.y;
	dc.z = p1.z - q1.z;
	dc.w = p1.w - q1.w;
	vector_xyz_cross_product_function(&result, &dc, &db);
	ma = result.y;
	vector_xyz_cross_product_function(&result, &dc, &da);
	mb = result.y;
	tb = ma * inv;
	ta = mb * inv;
	point.x = da.x * tb;
	point.y = da.y * tb;
	point.z = da.z * tb;
	point.w = da.w * tb;
	intercept_point->x = p1.x + point.x;
	intercept_point->y = p1.y + point.y;
	intercept_point->z = p1.z + point.z;
	intercept_point->w = p1.w + point.w;
	*s = tb;
	*t = ta;
	return 1;
}

// FUNCTION: 0x429cc0
int get_2d_plane_plane_intersection(VECTOR *pl1, VECTOR *pl2, VECTOR *xdir, VECTOR *xpt)
{
	float inv = 0.0f;
	float temp[2];
	float z2;
	float y2;
	float x2;

	vector_xyz_cross_product_function(xdir, pl1, pl2);
	x2 = xdir->x * xdir->x;
	y2 = xdir->y * xdir->y;
	z2 = xdir->z * xdir->z;
	if (z2 > y2 && z2 > x2 && z2 > 0.0001f)
	{
		inv = 1.0f / xdir->z;
		temp[1] = pl1->y * pl2->w - pl2->y * pl1->w;
		temp[0] = pl2->x * pl1->w - pl1->x * pl2->w;
		xpt->x = temp[1];
		xpt->y = temp[0];
		xpt->z = 0.0f;
		xpt->w = 0.0f;
	}
	else if (y2 > x2 && y2 > 0.0001f)
	{
		inv = 1.0f / xdir->y;
		temp[1] = pl1->z * pl2->w - pl2->z * pl1->w;
		temp[0] = pl2->x * pl1->w - pl1->x * pl2->w;
		xpt->x = temp[1];
		xpt->y = 0.0f;
		xpt->z = temp[0];
		xpt->w = 0.0f;
	}
	else if (x2 > 0.0001f)
	{
		inv = 1.0f / xdir->x;
		temp[1] = pl1->z * pl2->w - pl2->z * pl1->w;
		temp[0] = pl2->y * pl1->w - pl1->y * pl2->w;
		xpt->x = 0.0f;
		xpt->y = temp[1];
		xpt->z = temp[0];
		xpt->w = 0.0f;
	}
	else
		return 0;
	xpt->x *= inv;
	xpt->y *= inv;
	xpt->z *= inv;
	xpt->w *= inv;
	inv = 1.0f / (float)sqrt(x2 + y2 + z2);
	xdir->x *= inv;
	xdir->y *= inv;
	xdir->z *= inv;
	xdir->w *= inv;
	return 1;
}
