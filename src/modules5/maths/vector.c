/* \\modules5\\maths\\vector.c: distances and intersections of lines and planes. Names, parameters and locals are FR2's. The file name is
   TIR's, the exe has no trace of it. */

#include <math.h>
#include <vector.h>
#include <matrix.h>

extern void vector_xyz_cross_product_function(VECTOR *result, VECTOR *a, VECTOR *b);

#define SAFE_DIVIDE(a, b) ((b) != 0.0f ? (a) / (b) : (a))

// FUNCTION: 0x4298e0
int get_2d_distance_and_intercept_of_point_and_line(VECTOR *A, VECTOR *B, VECTOR *point, VECTOR *intercept, float *distance)
{
	float dx;
	float dy;
	float dz;
	float dw;
	float sine;
	float cosine;
	float BTz;
	float PTx;
	float PTz;
	VECTOR pt;
	float result_x;
	float result_z;
	float interpolant;
	int return_flag;

	dx = B->x - A->x;
	dy = B->y - A->y;
	dz = B->z - A->z;
	dw = B->w - A->w;
	get_sin_cos_pair(-(float)atan2(dx, dz), &sine, &cosine);
	result_z = -dx * sine + dz * cosine;
	BTz = result_z;
	pt.x = point->x - A->x;
	pt.y = point->y - A->y;
	pt.z = point->z - A->z;
	pt.w = point->w - A->w;
	result_x = pt.x * cosine + pt.z * sine;
	result_z = -pt.x * sine + pt.z * cosine;
	PTx = result_x;
	PTz = result_z;
	if (PTz >= 0.0f && PTz <= BTz)
	{
		*distance = (float)fabs(PTx);
		interpolant = SAFE_DIVIDE(PTz, BTz);
		intercept->x = dx * interpolant;
		intercept->y = dy * interpolant;
		intercept->z = dz * interpolant;
		intercept->w = dw * interpolant;
		intercept->x = A->x + intercept->x;
		intercept->y = A->y + intercept->y;
		intercept->z = A->z + intercept->z;
		intercept->w = A->w + intercept->w;
		return_flag = 0;
	}
	else if (PTz < 0.0f)
	{
		*distance = (float)fabs(PTx);
		interpolant = SAFE_DIVIDE(PTz, BTz);
		intercept->x = dx * interpolant;
		intercept->y = dy * interpolant;
		intercept->z = dz * interpolant;
		intercept->w = dw * interpolant;
		intercept->x = A->x + intercept->x;
		intercept->y = A->y + intercept->y;
		intercept->z = A->z + intercept->z;
		intercept->w = A->w + intercept->w;
		return_flag = -1;
	}
	else
	{
		*distance = (float)fabs(PTx);
		interpolant = SAFE_DIVIDE(PTz, BTz);
		intercept->x = dx * interpolant;
		intercept->y = dy * interpolant;
		intercept->z = dz * interpolant;
		intercept->w = dw * interpolant;
		intercept->x = A->x + intercept->x;
		intercept->y = A->y + intercept->y;
		intercept->z = A->z + intercept->z;
		intercept->w = A->w + intercept->w;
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
